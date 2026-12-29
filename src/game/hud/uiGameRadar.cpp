#include "audio/atmosphere.h"
#include "camera/camera.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/hud.h"
#include "landscape/landscape.h"
#include "level_data/level_data.h"
#include "level_data/object_create.h"
#include "math/angle.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "scripts/script.h"
#include "shading/tev.h"
#include "weapons/laser.h"
#include "graphics_numbers.h"

enum { RADAR_LENS_SIZE = 64, RADAR_NOISE_SIZE = 32 }; // the pixels on each side of these two textures

// How far the radar is tilted back when it lies in front of the picture, in degrees; on a panel of the cockpit it stands upright.
#define RADAR_TILT 51.84f

// Where its middle is then, from the camera.
#define RADAR_PLACE_X 0.014f
#define RADAR_PLACE_Y 0.175f
#define RADAR_PLACE_Z -2.835f

// How wide the mark of the goal is while the goal is far away: 25 degrees, in radians.
#define RADAR_GOAL_WIDTH 0.43633232f

#define LIMIT(x, l, h) ((x) < (l) ? (l) : (x) > (h) ? (h) : (x))

enum {
    ALWAYS_LEFT_OUT = 10000000,
    MOST_LEFT_OUT = 999 // the goal is not shown if there are more
};

// The radars, which are off until RS_radarsInit makes them, and their pictures.
Radars radars_switch;

IMGextended radar_frame_image;
IMGextended radar_glow_image;
IMGextended radar_arrow_image;
IMGextended radar_flash_image;
float radar_lens_power = logf(0.0005f) / logf(0.5f); // the power that makes 0.0005 of 0.5
ScreenImage radar_alpha_image;
ScreenImage radar_lens_image;
ScreenImage radar_goal_image;
ScreenImage radar_noise_image;
RadarMap radar_map;

// Makes the radar of a player.
Radar::Radar(int player)
{
    this->player = player;
    RS_transformReset(&transform);
    has_no_goal_direction = 1;
    goal_object = -1;
    goal_count = -1;
    goal_index = -1;
    is_on = 0;
    fade = 0.0f;
    shown_part = 0.0f;
    delay = 0.0f;
    arrow_state = RADAR_ARROWS_OFF;
    arrow_opacity = 0.0f;
    is_goal_waiting = 0;
    only_goal = 0;
    has_goal = 0;
    blink_time = 0.0f;
    is_blink_on = 0;
    glow.RS_setLight(1.7f, 0, radar_glow_color, 70, 200);
    marks_goal_with_arrow = 0;
    warning_opacity = 0.0f;
    warning_angle = 0.0f;
    is_warning_on = 0;
    RS_radarResetArrows(this);
}

// Works out the lens of the radars, which lets things move together towards the edge: how much of the map is shown, a texture that says for each
// of its 64 x 64 pixels how far away from there the map is read, and a texture of random pixels for the noise.
void RS_radarsMakeLens()
{
    float distance = 0.0f; // that RS_radarFindBlips draws half way to the edge: there the map and the blips fit together

    while (distance < radar_range) {
        if ((1.0f - powf(1.0f - distance / radar_range, radar_lens_power)) * 0.8f > 0.5f)
            break;
        distance += 1.0f;
    }
    radar_map_reach = distance * 2.0f;
    if (radar_map.is_loaded)
        radar_map.RS_updateScale(radar_map.pixel_size);

    unsigned short *colors = radar_lens_image.RS_getColors();

    int x;
    int y;

    for (y = 0; y < RADAR_LENS_SIZE; y++) {
        for (x = 0; x < RADAR_LENS_SIZE; x++) {
            int row = (y >> 2) * 16; // the texture is made of tiles of 4 x 4 pixels, 16 in a row: the number of the first one in this row
            int place = ((x >> 2) + row) * 16 + (x & 3) + (y & 3) * 4;
            float way_y = (y - RADAR_LENS_SIZE / 2.0f) * (2.0f / RADAR_LENS_SIZE); // from the middle, -1 to 1
            float way_x = (x - RADAR_LENS_SIZE / 2.0f) * (2.0f / RADAR_LENS_SIZE);
            float scale = powf(RS_sqrt(way_x * way_x + way_y * way_y) * 1.25f, radar_lens_power);

            float moved_x = way_x * scale;

            if (moved_x >= -4.0f) {
                way_x = moved_x;
                if (way_x > 4.0f)
                    way_x = 4.0f;
            } else {
                way_x = -4.0f;
            }
            float moved_y = way_y * scale;

            if (moved_y >= -4.0f) {
                way_y = moved_y;
                if (way_y > 4.0f)
                    way_y = 4.0f;
            } else {
                way_y = -4.0f;
            }

            // 128 stands for no change
            unsigned char shown_x = (unsigned char)(way_x * 32.0f + 128.0f);
            unsigned char shown_y = (unsigned char)(way_y * 32.0f + 128.0f);

            colors[place] = shown_y | shown_x << 8;
        }
    }
    DCStoreRange(colors, RADAR_LENS_SIZE * RADAR_LENS_SIZE * sizeof(unsigned short));

    TextureFile *noise = radar_noise_image.file;

    for (x = 0; x < noise->width * noise->height / 2; x++) // two pixels in each
        noise->pixels[x] = RS_randInt();
    DCStoreRange(noise->pixels, noise->width * noise->height / 2);
}

// Loads the map of the level for the radars, if the level has one. Its place and size are in the registry. Returns whether there is one.
int RS_radarMapLoad()
{
    if (!RS_packagesFindFile("extra/ovRMap", 0))
        return 0;

    float pixel_size = 16.0f;
    int is_repeated = 1;

    radar_lens_strength = 0.4f;
    radar_map.place.RS_set(0.0f, 0.0f, 0.0f);

    RegistryKey *key = RS_regFind(level_registry, "Radar");

    if (key) {
        RS_regGetFloat(key, "meters per pixel", &pixel_size);
        RS_regGetFloat(key, "indirect scale", &radar_lens_strength);
        RS_regGetFloat(key, "mapOffset X", &radar_map.place.u.values[0]);
        RS_regGetFloat(key, "mapOffset Y", &radar_map.place.u.values[1]);
        RS_regGetFloat(key, "mapOffset Z", &radar_map.place.u.values[2]);
        RS_regGetBool(key, "repeat", &is_repeated);
    }
    radar_map.opacity = 0.75f;
    radar_map.is_repeated = is_repeated;
    radar_map.uses_texture_alpha = 0;
    radar_map.RS_init("extra/ovRMap", is_repeated ^ 1);
    radar_map.pixel_size = pixel_size;
    radar_map.RS_updateScale(pixel_size);
    radar_map.is_loaded = 1;
    return 1;
}

// Makes the map of the radars from the heights of the landscape, if the level has no picture for it.
void RS_radarMapMake()
{
    if (!current_landscape)
        return;

    LandscapeData *data = current_landscape->data;
    float width = data->map->width * data->grids[1].cell_size;
    float depth = data->map->height * data->grids[1].cell_size;
    float pixel_size = (depth >= width ? depth : width) * 0.0025f; // so the longer side has 400 pixels
    int column_count = (int)(width / pixel_size + 0.5f);
    int row_count = (int)(depth / pixel_size + 0.5f);

    column_count = column_count + 7 & ~7; // a whole number of tiles
    row_count = row_count + 7 & ~7;

    RS_imageCreateBlank(&radar_map, (unsigned short)column_count, (unsigned short)row_count, TEXTURE_FILE_I4, 0, 1);

    float left = data->corner.u.values[0];
    float front = data->corner.u.values[2];
    float middle = data->corner.u.values[1];
    unsigned char *pixels = radar_map.file->pixels;
    float offset = -middle;
    float low = middle;
    float high = low;
    float scale = 1.0f / data->height_range;
    float z = front;

    for (int row = 0; row < row_count; row++) {
        float next_z = z + pixel_size;
        // A byte has two pixels, and a tile of 8 x 8 pixels has 32 bytes, 4 for each of its rows.
        int i = (row >> 3) * (column_count >> 3) * 32;

        i += (row & 7) * 4;

        float x = left;

        for (int column = 0; column < column_count >> 1;) {
            float height;
            float next_height;

            if (!RS_landscapeSampleHeight(x, z, &height, 0))
                height = 0.0f;
            if (!RS_landscapeSampleHeight(x + pixel_size, z, &next_height, 0))
                next_height = 0.0f;
            low = height < low ? height : low > next_height ? next_height : low;
            high = height > high ? height : high < next_height ? next_height : high;

            // The higher, the brighter
            height = (height + offset) * scale + 0.5f;
            height *= height;
            next_height = (next_height + offset) * scale + 0.5f;
            next_height *= next_height;

            int light = LIMIT((int)(height * 255.0f) + 8, 0, 255);
            int next_light = LIMIT((int)(next_height * 255.0f) + 8, 0, 255);
            pixels[i] = light & ~15 | next_light >> 4;

            column++;
            if ((column & 3) == 0) // the next one is in another tile
                i += 29;
            else
                i++;
            x += pixel_size * 2.0f;
        }
        z = next_z;
    }

    radar_map.pixel_size = pixel_size;
    radar_map.opacity = 1.0f;
    radar_map.is_repeated = 0;
    radar_map.uses_texture_alpha = 0;
    radar_map.RS_updateScale(pixel_size);
    radar_map.place.RS_set(left, data->corner.u.values[1], front);
    radar_map.is_loaded = 1;
    if (radar_height == 0.0f)
        radar_height = low;
}

// Works out how the radar is drawn as a flat thing in space: the projection, moved to its place in the picture, and the matrix that tilts it in
// front of the camera and turns it, or puts it on its panel in the cockpit.
// angle: the direction that the player looks in, in radians. is_turned: for the blips, whose places RS_radarFindBlips has already turned like that:
// the matrix only scales and moves them, and angle isn't used.
void RS_radarGetMatrices(Radar *radar, float projection[4][4], Matrix34 matrix, float angle, int is_turned)
{
    float x;
    float y;
    float scale_x;
    float scale_y;
    Matrix34 *panel = RS_hudGetPanel(); // where it is drawn in the cockpit

    RS_hudGetScreenPlace(&x, &y, &scale_x, &scale_y, 0.0f, 0.0f);
    if (matrix) {
        if (is_turned) {
            RS_mtxIdentity(matrix);
        } else if (panel) {
            RS_mtxFromRotY(matrix, RS_toDegrees(angle - 3.1415927f));
            RS_mtxRotX(matrix, -90.0f);
        } else {
            RS_mtxFromRotY(matrix, RS_toDegrees(angle - 3.1415927f));
            RS_mtxRotX(matrix, RADAR_TILT);
        }
        RS_mtxScaleAxes(matrix, scale_x, scale_y, 1.0f);
        if (!panel) {
            fn_8003ED90(matrix, RADAR_PLACE_X, RADAR_PLACE_Y, RADAR_PLACE_Z);
        } else {
            fn_8003ED14(matrix, 0.55f);
            PSMTXConcat(matrix, *panel, matrix);
        }
    }
    RS_makePerspective(projection, 100.4f, 4.0f / 3.0f, 1.0f, 1000.0f);
    projection[0][2] -= x;
    projection[1][2] -= y;
}

// Loads the texture of one of the four pictures.
static inline void RS_loadPicture(ScreenImage *image, int texture_map)
{
    fn_7F63A210(&image->texture, texture_map);
}

// Draws a radar's map: the part of it around the player, distorted by the lens towards the edge of the round picture. While something disturbs
// the radar (Radar::fade), there is noise in it.
void RS_radarDrawMap(Radar *radar, float opacity)
{
    int is_on_panel = RS_hudGetPanel() ? 1 : 0;
    Viewport *viewport;
    float projection[4][4];
    Matrix34 matrix;
    Matrix34 texture_matrix;
    float distortion[2][3];
    HudPlace corner; // of the part that is shown, in the texture
    float roll;
    float pitch;
    float heading;
    Color color;

    if (is_on_panel)
        viewport = 0;
    else
        viewport = RS_screenGet()->viewport;
    if (!radar_map.is_loaded)
        return;
    opacity *= radar_map.opacity;
    if (opacity <= 0.0f)
        return;

    RS_shadingResetMaterial(shading_state);
    RS_transformGetAngles(&radar->transform, &roll, &pitch, &heading);
    RS_radarGetMatrices(radar, projection, matrix, heading, 0);
    // These two matrices for the texture coordinates are not used: the corners already have the place in the texture.
    RS_mtxFromTranslation(texture_matrix, radar->transform.position.u.values[0] / radar_range * 2.0f,
        radar->transform.position.u.values[2] / radar_range * 2.0f, 0.0f);
    GXLoadTexMtxImm(texture_matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);
    if (!is_on_panel)
        RS_viewportPushProjection(viewport, projection, 0, 1);
    GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
    GXSetCurrentMtx(POSITION_MATRIX_0);

    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetZCompLoc(1);
    GXSetNumChans(0);
    GXSetNumTexGens(2);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_1, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B268(1);
    fn_7F63B17C(0, 1, 2);
    fn_7F63B2D4(0, 0, 1, 0, 1);
    RS_memClear(distortion, sizeof(distortion));
    distortion[0][0] = distortion[1][1] = radar_lens_strength;
    fn_7F63AEC0(INDIRECT_MATRIX_0, distortion, 1);

    corner.x = (radar->transform.position.u.values[0] - radar_map.place.u.values[0] - radar_map_reach) * radar_map.world_to_u;
    corner.y = (radar->transform.position.u.values[2] - radar_map.place.u.values[2] - radar_map_reach) * radar_map.world_to_v;
    RS_mtxFromTranslation(texture_matrix, corner.x, corner.y, 0.0f);
    RS_mtxScaleAxes(texture_matrix, radar_map.shown_u, radar_map.shown_v, 1.0f);
    GXLoadTexMtxImm(texture_matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);

    // The color is that of the map, the opacity that of the round picture.
    GXSetNumTevStages(2);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63B978(1, 1, 1, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    if (radar_map.uses_texture_alpha)
        setTevAlpha(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    else
        setTevAlpha(0, GX_CA_ZERO, GX_CA_A0, GX_CA_KONST, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_1, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_1, TEXTURE_ST, NUMBER_U8, 0);
    color.r = color.g = color.b = 255;
    color.a = (unsigned char)(opacity * 220.0f);
    setTevRegister(GX_TEVREG0, color);
    RS_loadPicture(&radar_map, 0);
    RS_loadPicture(&radar_alpha_image, 1);
    RS_loadPicture(&radar_lens_image, 2);
    GXSetCullMode(HIDE_NO_SIDES);

    if (radar->fade != 0.0f) {
        // One more stage mixes the noise in. Its texture is moved at random in each frame, and repeated four times.
        GXSetNumTevStages(3);
        GXSetNumTexGens(3);
        GXSetTexCoordGen2(2, COORDS_BY_2X4, COORDS_OF_TEXTURE_2, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_2, STORED_DIRECTLY);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_2, TEXTURE_ST, NUMBER_F32, 0);
        fn_7F63B978(2, 2, 3, CHANNEL_NONE);
        RS_loadPicture(&radar_noise_image, 3);
        setTevColor(2, GX_CC_CPREV, GX_CC_TEXC, GX_CC_C1, GX_CC_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        setTevAlpha(2, GX_CA_APREV, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        color.r = color.g = color.b = color.a = (unsigned char)(RS_abs(radar->fade) * 160.0f);
        setTevRegister(GX_TEVREG1, color);

        float noise_u = RS_randIntMax(100) * 0.01f;
        float noise_v = RS_randIntMax(100) * 0.01f;

        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writePosition(-1.0f, 0.0f, -1.0f);
        RS_writeTexCoordFloat(corner.x, corner.y);
        RS_writeTexCoord(0, 0);
        RS_writeTexCoordFloat(noise_u, noise_v);
        RS_writePosition(1.0f, 0.0f, -1.0f);
        RS_writeTexCoordFloat(corner.x + radar_map.shown_u, corner.y);
        RS_writeTexCoord(1, 0);
        RS_writeTexCoordFloat(noise_u + 4.0f, noise_v);
        RS_writePosition(1.0f, 0.0f, 1.0f);
        RS_writeTexCoordFloat(corner.x + radar_map.shown_u, corner.y + radar_map.shown_v);
        RS_writeTexCoord(1, 1);
        RS_writeTexCoordFloat(noise_u + 4.0f, noise_v + 4.0f);
        RS_writePosition(-1.0f, 0.0f, 1.0f);
        RS_writeTexCoordFloat(corner.x, corner.y + radar_map.shown_v);
        RS_writeTexCoord(0, 1);
        RS_writeTexCoordFloat(noise_u, noise_v + 4.0f);
    } else {
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writePosition(-1.0f, 0.0f, -1.0f);
        RS_writeTexCoordFloat(corner.x, corner.y);
        RS_writeTexCoord(0, 0);
        RS_writePosition(1.0f, 0.0f, -1.0f);
        RS_writeTexCoordFloat(corner.x + radar_map.shown_u, corner.y);
        RS_writeTexCoord(1, 0);
        RS_writePosition(1.0f, 0.0f, 1.0f);
        RS_writeTexCoordFloat(corner.x + radar_map.shown_u, corner.y + radar_map.shown_v);
        RS_writeTexCoord(1, 1);
        RS_writePosition(-1.0f, 0.0f, 1.0f);
        RS_writeTexCoordFloat(corner.x, corner.y + radar_map.shown_v);
        RS_writeTexCoord(0, 1);
    }
    fn_7F63B268(0);
    fn_7F63B28C(0);
    if (!is_on_panel)
        RS_viewportPopProjection(viewport, 1);
}

// Between a (part = 0) and b (part = 1).
inline int RS_mixChannel(int a, int b, float part)
{
    return a + (int)((b - a) * part);
}

// Draws the mark that shows on a radar where the goal is: a narrow sector while the goal is far away, which gets wider and disappears
// when it is near. When the radar builds up, the mark blinks six times and flies from the middle of the picture to its place, with a trail and a shadow.
void RS_radarDrawGoal(Radar *radar, float opacity)
{
    if (radar->goal_object < 0 && (!radar_marks || radar->goal_index < 0 || radar->is_goal_waiting) && !radar->has_goal)
        return;
    if (radar->shown_part < 1.0f && radar->delay > 0.0f)
        return;
    if (radar->has_no_goal_direction)
        return;

    float roll;
    float pitch;
    float heading;

    RS_transformGetAngles(&radar->transform, &roll, &pitch, &heading);

    Color color;
    float value;

    if (radar->shown_part < 1.0f) {
        value = (fn_8003E108(radar->shown_part * 6.0f * 2.0f * 3.1415927f - 1.5707964f) + 1.0f) * 0.5f;

        color.r = RS_mixChannel(radar_goal_color.r, radar_blink_color.r, value);
        color.g = RS_mixChannel(radar_goal_color.g, radar_blink_color.g, value);
        color.b = RS_mixChannel(radar_goal_color.b, radar_blink_color.b, value);
        value = radar->shown_part * 6.0f;

        if (value < 1.0f)
            color.a = (unsigned char)(value * 255.0f);
        else
            color.a = 255;
    } else {
        color = radar_goal_color;
    }
    color.a = (unsigned char)(color.a * opacity);

    Vec3 way;

    way.RS_setDifference(radar->shown_goal, radar->transform.position);

    value = RS_vec3Length(&way);

    float fade = RS_abs(radar->fade) * radar_range;
    // The mark is gone when the goal is nearer than start, and can be seen fully from end on.
    float start = radar_range * radar_goal_fade_start + fade;
    float end = radar_range * radar_goal_fade_end + fade;
    float width;
    float angle;

    if (value > start) {
        if (value > end)
            value = end;
        value = 1.0f - (value - start) / (end - start);

        if (value < 0.0f)
            return;
        angle = RS_remainder((float)atan2(radar->goal_direction.u.values[0], radar->goal_direction.u.values[2]) + 12.566371f,
                             6.2831855f) - 3.1415927f;
        width = RS_toRadians(value * 135.0f + 25.0f);
        value = 1.0f - value;
    } else {
        angle = 0.0f;
        width = 0.0f;
        value = 0.0f;
    }
    color.a = (unsigned char)(color.a * value * (1.0f - radar->arrow_opacity));
    if (color.a == 0)
        return;

    RS_shadingResetMaterial(shading_state);

    int is_on_panel = RS_hudGetPanel() != 0;
    float projection[4][4];
    Matrix34 matrix;

    RS_radarGetMatrices(radar, projection, matrix, 3.1415927f, 0);
    if (is_on_panel) {
        angle = 6.2831855f - angle;
    } else if (!RS_hintsIsAnyShown(&hints_switch, radar->player) && radar->shown_part < 1.0f && color.a > 10) {
        float center = projection[0][2];
        Color shadow_color = {0, 0, 0, 255};

        float extra_width = width - RADAR_GOAL_WIDTH;
        float time = RS_max((radar->shown_part - 0.6f) * 4.0f, 0.0f); // of the flight: 0 to 1, then the shadow fades out
        unsigned char color_alpha = color.a;
        unsigned char alpha = 191;

        value = time;
        // First the shadow, a little to the side, then the mark.
        for (int i = 0; i < 2; i++) {
            double x;

            if (time > 0.0f) {
                alpha = 63;
                for (float trail_time = RS_max(time - 0.2f, 0.0f); trail_time < time && trail_time < 1.0f; trail_time += 0.05f) {
                    shadow_color.a = alpha / 2;
                    color.a = alpha;
                    float part = (1.0f - RS_cos(trail_time * 3.1415927f)) * 0.5f;
                    x = center * part;
                    if (i == 0)
                        x += 0.01;
                    projection[0][2] = x;
                    RS_mtxIdentity(matrix);
                    if (game_hud.RS_getPlayerCount() > 1)
                        fn_8003ED14(matrix, 0.75f);

                    float rest = 1.0f - part;
                    fn_8003ED14(matrix, rest * 0.5f + 1.0f);
                    RS_mtxRotX(matrix, 90.0f - part * (90.0f - RADAR_TILT));
                    fn_8003ED90(matrix, RADAR_PLACE_X, RADAR_PLACE_Y, RADAR_PLACE_Z);
                    RS_radarDrawGoalSector(radar, i == 0 ? &shadow_color : &color, extra_width * part + RADAR_GOAL_WIDTH, angle, rest, matrix, projection);
                    alpha += 32;
                }
            }

            float part = RS_min(value, 1.0f);
            part = (1.0f - RS_cos(part * 3.1415927f)) * 0.5f;
            color.a = color_alpha;
            if (time > 1.0f)
                // BUG: parentheses are missing, so the shadow doesn't fade out with alpha as a whole. This gives 1 at most,
                // and below 0 while it should still be seen.
                shadow_color.a = (unsigned char)(1.0f - RS_min((time - 1.0f) * 5.0f, 1.0f) * (float)alpha);
            else
                shadow_color.a = alpha;
            x = center * part;
            if (i == 0)
                x += 0.01;
            projection[0][2] = x;
            RS_mtxIdentity(matrix);
            if (game_hud.RS_getPlayerCount() > 1)
                fn_8003ED14(matrix, 0.75f);

            float rest = 1.0f - part;
            fn_8003ED14(matrix, rest * 0.5f + 1.0f);
            RS_mtxRotX(matrix, 90.0f - part * (90.0f - RADAR_TILT));
            fn_8003ED90(matrix, RADAR_PLACE_X, RADAR_PLACE_Y, RADAR_PLACE_Z);
            RS_radarDrawGoalSector(radar, i == 0 ? &shadow_color : &color, extra_width * part + RADAR_GOAL_WIDTH, angle, rest, matrix, projection);
        }
        return;
    }
    RS_radarDrawGoalSector(radar, &color, width, angle, 0.0f, matrix, projection);
}

// Draws the mark of a radar's goal: a sector around the direction of the goal, with the picture sRdObj from its one side to the other.
// width: the angle of the sector, in radians. angle: the direction of the goal. distance: how far the sector is moved back, away from the goal: its
// point lies in the middle of the radar at 0, and 0.45 times the distance behind the middle otherwise.
void RS_radarDrawGoalSector(Radar *radar, const Color *color, float width, float angle, float distance, Matrix34 matrix, float projection[4][4])
{
    Viewport *viewport;

    if (game_hud.RS_isOnPanels(radar->player))
        viewport = 0;
    else
        viewport = RS_screenGet()->viewport;
    if (viewport)
        RS_viewportPushProjection(viewport, projection, 0, 1);
    else
        angle = -angle;
    GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
    GXSetCurrentMtx(POSITION_MATRIX_0);

    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(HIDE_NO_SIDES);
    GXSetNumChans(0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
    setTevRegister(GX_TEVREG0, *color);
    fn_7F63A210(&radar_goal_image, 0);

    if (radar->marks_goal_with_arrow) // always 0
        width = RADAR_GOAL_WIDTH;

    int count = (int)RS_toDegrees(width); // of the points on its outer edge, an even number: about one for each degree

    if (count <= 0)
        count = 1;
    if (count & 1)
        count++;

    Vec3 point;
    Vec3 place;
    Matrix34 turn;

    point.RS_clear();

    float step = 1.0f / count;
    float angle_step = width / count;

    RS_mtxIdentity(turn);
    if (radar->marks_goal_with_arrow) {
        // An arrow: its point is on the side of the goal, and from there it opens towards the middle of the radar.
        angle = RS_remainder(angle + 3.1415927f, 6.2831855f);
        fn_8003ED90(turn, -RS_sin(angle) * 0.65f, 0.0f, -RS_cos(angle) * 0.65f);
    } else if (distance > 0.0f) {
        float x = -RS_sin(angle);
        float move = distance * 0.5f;

        fn_8003ED90(turn, x * move, 0.0f, -RS_cos(angle) * move);
    }
    fn_8003ED14(turn, 0.9f);
    RS_mtxRotX(turn, 0.0f); // does nothing

    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_TRIANGLE_FAN, 0, (unsigned short)(count + 1));

    PSMTXMultVec(&place, turn, &point);
    RS_writePosition(place.u.values[0], place.u.values[1], place.u.values[2]);
    RS_writeTexCoordFloat(0.5f, 1.0f);

    float point_angle = angle - width * 0.5f;
    float u = 0.0f;

    for (; count > 0; count--) {
        float length;

        if (radar->marks_goal_with_arrow)
            length = RS_abs(angle - point_angle) / (width * 0.5f) * 0.15f + 0.85f;
        else
            length = 1.0f - RS_abs(angle - point_angle) / (width * 0.5f) * 0.25f;
        point.RS_set(RS_sin(point_angle) * length, 0.0f, RS_cos(point_angle) * length);
        point_angle += angle_step;
        PSMTXMultVec(&place, turn, &point);
        RS_writePosition(place.u.values[0], place.u.values[1], place.u.values[2]);
        RS_writeTexCoordFloat(u, 0.0f);
        u += step;
    }
    if (viewport)
        RS_viewportPopProjection(viewport, 1);
}

// Sets what a radar is drawn around: the player, with or without his tilt, or the first player's camera without its tilt.
void RS_radarSetCenter(Radar *radar, const Transform *transform)
{
    switch (radar_center_kind) {
    case RADAR_AROUND_PLAYER_TILTED:
        radar->transform = *transform;
        radar->is_on = 1;
        break;
    case RADAR_AROUND_PLAYER:
        radar->transform = *transform;
        radar->transform.rotation[2].u.values[1] = 0.0f;
        RS_vec3Normalize(&radar->transform.rotation[2]);
        radar->transform.rotation[1].RS_set(0.0f, 1.0f, 0.0f);
        radar->transform.position.u.values[1] = radar_height;
        RS_transformStraightenClean(&radar->transform);
        radar->is_on = 1;
        break;
    case RADAR_AROUND_CAMERA: {
        PLAYER *player = player_manager->RS_getPlayer(0);

        if (!player)
            return;
        CAMERA *camera = player->RS_getCameraManager()->RS_getActiveCamera();

        if (!camera)
            return;
        radar->transform = camera->transform;
        if (!radar_uses_camera_place)
            radar->transform.position = player->RS_getTransform()->position;
        radar->transform.rotation[2].u.values[1] = 0.0f;
        if (RS_vec3Length(&radar->transform.rotation[2]) < 0.001f)
            radar->transform.rotation[2].RS_set(0.0f, 0.0f, 1.0f);
        RS_vec3Normalize(&radar->transform.rotation[2]);
        radar->transform.rotation[1].RS_set(0.0f, 1.0f, 0.0f);
        radar->transform.position.u.values[1] = radar_height;
        RS_transformStraightenClean(&radar->transform);
        radar->is_on = 1;
        break;
    }
    }
}

// Finds what a player's radar shows: the goal and the objects around the player. Works out where they are on the radar, how high their lines are
// and whether they are drawn in this frame.
void RS_radarFindBlips(Radar *radar)
{
    int hidden_count; // so many blips are left out before the next one is shown, at random: they flicker while noise disturbs the radar
    int left; // of them

    if (radar->fade != 0.0f) {
        float fade = RS_abs(radar->fade);

        if (fade == 1.0f) {
            left = ALWAYS_LEFT_OUT;
            hidden_count = ALWAYS_LEFT_OUT;
        } else {
            hidden_count = (int)(fade * 10.0f) + 1;
            left = RS_randIntMax(hidden_count + 1);
        }
    } else {
        left = 0;
        hidden_count = 0;
    }

    if ((radar->goal_object >= 0 || radar->has_goal) && hidden_count <= MOST_LEFT_OUT) {
        radar->kind_starts[0] = 1;
        radar->blip_places[0] = radar->shown_goal;
        radar->blip_order[0] = 0;
        radar->blip_flags[0] = radar->is_blink_on ? RADAR_BLIP_FLAT | RADAR_BLIP_KIND : RADAR_BLIP_FLAT | RADAR_BLIP_WHITE | RADAR_BLIP_KIND;
    } else {
        radar->kind_starts[0] = 0;
    }

    int count = radar->kind_starts[0];
    int i;
    Vec3 *place;

    for (i = 0; i < RADAR_BLIP_KIND_COUNT; i++) {
        int found;

        if (count >= RADAR_BLIP_COUNT)
            found = 0;
        else
            found = RS_objectFindInRange(&radar->blip_objects[count], RADAR_BLIP_COUNT - count, &radar->transform, radar_range, radar_blip_types[i]);
        count += found;
        radar->kind_starts[i + 1] = count;
    }
    if (count == 0)
        return;

    int list = 0;
    unsigned char kind = RADAR_BLIP_KIND_COUNT - 1;

    i = radar->kind_starts[0];
    place = &radar->blip_places[i];

    unsigned char *order = &radar->blip_order[i];
    unsigned char *flags = &radar->blip_flags[i];

    for (; i < count; i++, place++, order++, flags++) {
        while (i >= radar->kind_starts[list + 1] && list < RADAR_BLIP_KIND_COUNT - 1) {
            list++;
            kind--;
        }

        R3Object *object = RS_handleToObject(radar->blip_objects[i]);

        *place = object->transform.position;
        *order = i;

        unsigned char new_flags = (object->object_flags & OBJECT_FLAT_ON_RADAR) || radar_center_kind == RADAR_AROUND_CAMERA ? kind | RADAR_BLIP_FLAT : kind;

        if (left != 0 || RS_objOwnerPlayerIndex(object) == radar->player)
            new_flags |= RADAR_BLIP_HIDDEN;
        *flags = object->object_flags & OBJECT_WHITE_ON_RADAR ? new_flags | RADAR_BLIP_WHITE : new_flags;
        if (--left < 0)
            left = hidden_count;
    }

    // From the world to the radar, whose edge is 1 away from the middle
    Matrix34 matrix;

    Mtx43ToMtxScaled(&radar->transform, matrix);
    RS_mtxInverse(matrix, matrix);
    RS_mtxRotY(matrix, 180.0f);
    RS_mtxScaleAxes(matrix, 1.0f / radar_range, 0.025f, 1.0f / radar_range);
    fn_8003E7F4(radar->blip_places, matrix, radar->blip_places, count);

    float height_scale = !RS_hudGetPanel() ? 0.02f : -0.02f;
    float *height = radar->blip_heights;

    place = radar->blip_places;
    flags = radar->blip_flags;

    for (int i = 0; i < count; i++, place++, height++, flags++) {
        if (*flags & RADAR_BLIP_FLAT)
            place->u.values[1] = 0.0f;

        float size = place->u.values[1] * place->u.values[1]; // how high it is, squared

        if (size > 10.0f)
            size = 10.0f;
        if (place->u.values[1] >= 0.0f) {
            *flags |= RADAR_BLIP_ABOVE;
            *height = size * height_scale;
        } else {
            *height = size * -height_scale;
        }
        place->u.values[1] = 0.0f;

        size = RS_vec3Normalize(place); // how far it is from the middle
        if (size > 1.0f)
            size = 1.0f;

        // Those near the edge are closer together
        float distance = (1.0f - powf(1.0f - size, radar_lens_power)) * 0.8f;

        place->u.values[0] *= distance;
        place->u.values[2] *= distance;
        if (size < 0.4f) { // the lines get shorter with the distance: from a quarter of the way to the edge on there is none
            size = 1.0f / (size * 2.0f - 1.0f) + 2.0f;
            if (size < 0.0f)
                size = 0.0f;
        } else {
            size = 0.0f;
        }
        *height *= size;
    }

    RS_mtxFromRotX(matrix, !RS_hudGetPanel() ? RADAR_TILT : -90.0f);
    fn_8003E7F4(radar->blip_places, matrix, radar->blip_places, count);
}

// Finds the goal of a radar: the nearest one of the level that is shown now (RS_radarGoalIsShown), or only_goal. Then works out where it is from
// the player, and whether the radar shows with arrows that it is far above or below him.
void RS_radarUpdateNearestGoal(Radar *radar, const Vec3 *position, float seconds)
{
    float nearest_distance = 0.0f; // squared
    float value; // the square of a distance, later an angle

    if (!radar->is_on)
        return;
    if (radar->goal_count < 0) {
        radar->goal_count = 0;
        for (unsigned int handle = RS_l3dFindByClass(L3D_CLASS_RADAR_GOAL, 0); RS_getHandleKind(handle) == HANDLE_LEVEL_DATA;
             handle = RS_l3dFindByClass(L3D_CLASS_RADAR_GOAL, handle)) {
            radar->goals[radar->goal_count] = (L3DradarGoal *)RS_l3dFromHandle(handle);
            radar->goal_count++;
            if (radar->goal_count >= RADAR_MAX_GOALS)
                break;
        }
    }
    if (!position)
        position = &radar->transform.position;

    if (radar->has_goal) {
        radar->shown_goal = radar->goal;
    } else {
        int nearest = -1;

        for (int i = 0; i < radar->goal_count; i++) {
            L3DradarGoal *goal = radar->goals[i];

            if (RS_radarGoalIsShown(goal, radar->player)) {
                L3Dobject *l3d_obj = RS_l3dObjectFromHandle(goal->object_l3d_handle);

                if (l3d_obj) {
                    int handle = RS_recordObjectIterFirst(l3d_obj, 0);
                    R3Object *object;

                    if (handle != -1 && (object = RS_handleToObject(handle)))
                        goal->position = object->transform.position;
                    else
                        goal->position = l3d_obj->position;
                }

                Vec3 difference;

                difference.RS_setDifference(goal->position, *position);
                value = difference.RS_lengthSquared();

                if (radar->only_goal) {
                    if (goal == radar->only_goal) {
                        nearest_distance = value;
                        nearest = i;
                    }
                } else if (nearest < 0 || value < nearest_distance) {
                    nearest_distance = value;
                    nearest = i;
                }
            } else if (i == radar->goal_object) {
                radar->goal_object = -1;
            }
        }
        if (radar->goal_object >= 0 && nearest != radar->goal_object) {
            Vec3 difference;

            difference.RS_setDifference(radar->goals[radar->goal_object]->position, *position);
            // BUG: the distance of the old goal is made larger, not smaller. So this does not keep the old goal until another one is clearly
            // nearer: it changes as soon as any other one is nearer.
            value = difference.RS_lengthSquared() * (1.25f * 1.25f);

            if (radar->only_goal || (nearest >= 0 && value > nearest_distance)) {
                radar->goal_object = nearest;
                radar->shown_part = 0.0f;
            }
        } else if (radar->goal_object < 0) {
            radar->goal_object = nearest;
            radar->shown_part = 0.0f;
        }
        if (radar->goal_object < 0)
            return;
        radar->shown_goal = radar->goals[radar->goal_object]->position;
    }

    Matrix34 matrix;

    Mtx43ToMtxScaled(&radar->transform, matrix);
    RS_mtxInverse(matrix, matrix);
    PSMTXMultVec(&radar->goal_place, matrix, &radar->shown_goal);
    VecNormalize(&radar->goal_direction, &radar->goal_place);
    radar->has_no_goal_direction = 0;

    value = RS_toDegrees(RS_abs(RS_acos(radar->goal_direction.u.values[1]) - 1.5707964f)); // how far above or below him, in degrees
    if (radar_arrows_are_off)
        return;
    if ((radar->arrow_state == RADAR_ARROWS_OFF || radar->arrow_state == RADAR_ARROWS_FADING) && value > radar_arrows_on_angle)
        radar->arrow_state = RADAR_ARROWS_ON;
    else if (radar->arrow_state == RADAR_ARROWS_ON && value < radar_arrows_off_angle)
        radar->arrow_state = RADAR_ARROWS_FADING;
    if (radar->arrow_state == RADAR_ARROWS_ON) {
        radar->arrow_opacity += seconds * 4.0f;
        if (radar->arrow_opacity > 1.0f)
            radar->arrow_opacity = 1.0f;
    } else if (radar->arrow_state == RADAR_ARROWS_FADING) {
        radar->arrow_opacity -= seconds * 4.0f;
        if (radar->arrow_opacity <= 0.0f) {
            radar->arrow_opacity = 0.0f;
            radar->arrow_state = RADAR_ARROWS_OFF;
        }
    }
}

// Draws what is on a radar below the player's height or above it: each thing is a point, with a line down or up to the radar.
void RS_radarDrawBlips(Radar *radar, int is_above, float opacity)
{
    int is_on_panel = RS_hudGetPanel() != 0;
    Viewport *viewport;

    if (is_on_panel)
        viewport = 0;
    else
        viewport = RS_screenGet()->viewport;
    RS_shadingResetMaterial(shading_state);

    float projection[4][4];
    Matrix34 matrix;

    RS_radarGetMatrices(radar, projection, matrix, 0.0f, 1);
    if (!is_on_panel)
        RS_viewportPushProjection(viewport, projection, 0, 1);
    GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
    GXSetCurrentMtx(POSITION_MATRIX_0);

    fn_7F63749C();
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetZCompLoc(1);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_CLAMPED, FALLOFF_SPOT);
    GXSetNumChans(1);
    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A1, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    // In sixths of a pixel
    GXSetPointSize(18, LINE_TEXTURE_SAME);
    GXSetLineWidth(6, LINE_TEXTURE_SAME);
    radar_blip_opacity_color.a = (unsigned char)(opacity * 255.0f); // the opacity of all blips; the colors of lines and points follow below
    GXSetChanMatColor(CHANNEL_BOTH_0, radar_blip_opacity_color);
    setTevRegister(GX_TEVREG1, radar_blip_opacity_color);

    int side = 0;

    if (is_above)
        side = RADAR_BLIP_ABOVE;

    int count = radar->kind_starts[RADAR_BLIP_KIND_COUNT];

    if (count > 0) {
        const unsigned char *order = radar->blip_order;

        for (int i = count; i > 0; i--, order++) {
            int number = *order;
            int flags = radar->blip_flags[number];

            if ((flags & (RADAR_BLIP_HIDDEN | RADAR_BLIP_ABOVE)) == side) {
                float height = radar->blip_heights[number];
                const Vec3 *place = &radar->blip_places[number];

                if (height != 0.0f) {
                    GXSetChanMatColor(CHANNEL_BOTH_0, radar_line_colors[flags & RADAR_BLIP_KIND]);
                    GXSetClipMode(CLIPPING_ON);
                    GXBegin(PRIMITIVE_LINES, 0, 2);
                    RS_writePosition(place->u.values[0], place->u.values[1], place->u.values[2]);
                    RS_writePosition(place->u.values[0], place->u.values[1] + height, place->u.values[2]);
                }
                GXSetChanMatColor(CHANNEL_BOTH_0, radar_blip_colors[flags & (RADAR_BLIP_WHITE | RADAR_BLIP_KIND)]);
                GXSetClipMode(CLIPPING_ON);
                GXBegin(PRIMITIVE_POINTS, 0, 1);
                RS_writePosition(place->u.values[0], place->u.values[1] + height, place->u.values[2]);
            }
        }
    }
    if (!is_on_panel)
        RS_viewportPopProjection(viewport, 1);
}

// Updates the radar of one player for one frame: lets the mark of the goal appear, again every 30 seconds, lets the goal's blip blink, shows a
// warning while the player is outside of the level's area and does not fly back, and fades the noise in or out.
void RS_radarUpdate(Radar *radar, float seconds)
{
    RS_hudGlowUpdate(&radar->glow, seconds);
    radar->has_no_goal_direction = 1;

    if (!radar->is_on)
        return;

    if (radar->shown_part == 0.0f && player_manager->RS_getPlayer(radar->player)
        && player_manager->RS_getPlayer(radar->player)->RS_getCameraManager()
        && player_manager->RS_getPlayer(radar->player)->RS_getCameraManager()->RS_isStartActive())
        radar->delay = 1.0f;

    if (radar->shown_part < 1.0f) {
        if (radar->delay > 0.0f)
            radar->delay = RS_max(radar->delay - seconds, 0.0f);
        else
            radar->shown_part += seconds * 0.5f;
        radar->shown_time = 0.0f;
    }

    radar->shown_time += seconds;
    if (radar->shown_time > 30.0f) {
        // Not in the cockpit, and not while a hint is there: tried again after a second
        if (game_hud.RS_isOnPanels(radar->player) || RS_hintsIsAnyShown(&hints_switch, radar->player))
            radar->shown_time -= 1.0f;
        else
            radar->shown_part = 0.0f;
    }

    radar->blink_time -= seconds;
    if (radar->blink_time <= 0.0f) {
        radar->blink_time += 0.5f;
        radar->is_blink_on = !radar->is_blink_on;
    }

    radar->is_warning_on = RS_playerManagerMustTurnBack(player_manager, radar->player);
    if (radar->is_warning_on)
        radar->warning_opacity = RS_min(radar->warning_opacity + seconds, 1.0f);
    else
        radar->warning_opacity = RS_max(radar->warning_opacity - seconds, 0.0f);
    radar->warning_angle = RS_remainder(radar->warning_angle + seconds * 3.1415927f * 2.0f, 6.2831855f);

    if (radar->fade != 0.0f) {
        if (radar->fade > 0.0f && radar->fade < 1.0f) {
            radar->fade += seconds * 0.25f;
            if (radar->fade > 1.0f)
                radar->fade = 1.0f;
        }
        if (radar->fade < 0.0f) {
            radar->fade += seconds;
            if (radar->fade >= 0.0f)
                radar->fade = 0.0f;
        }
    }

    RS_radarUpdateArrows(radar, seconds);
}

// Makes the list of the goals that the radars show from the level data, and finds out which one follows which.
void RS_radarMarksInit()
{
    unsigned int count = 0;
    unsigned int i;
    L3Dobject *l3d_obj;
    unsigned int handle;

    for (i = 0; *(radar_mark_classes + i) != L3D_CLASS_COUNT; i++)
        for (handle = RS_l3dFindByClass(radar_mark_classes[i],
                                        0); RS_l3dFromHandle(handle); handle = RS_l3dFindByClass(radar_mark_classes[i], handle))
            count++;
    if (count == 0)
        return;

    radar_marks = new RadarMark[count];
    count = 0;
    for (i = 0; *(radar_mark_classes + i) != L3D_CLASS_COUNT; i++) {
        for (handle = RS_l3dFindByClass(radar_mark_classes[i],
                                        0); (l3d_obj = RS_l3dFromHandle(handle)) != 0; handle = RS_l3dFindByClass(radar_mark_classes[i], handle)) {
            radar_marks[count].object = l3d_obj;
            radar_marks[count].next = -1;
            radar_marks[count].previous = -1;
            radar_marks[count].unk_14 = 0;
            RS_areaGetCenter(&radar_marks[count].position, radar_marks[count].object);
            count++;
        }
    }
    radar_mark_count = count;

    for (i = 0; i < count; i++) {
        switch (radar_marks[i].object->object_class) {
        case L3D_CLASS_RADAR_AREA:
            handle = ((L3DradarArea *)radar_marks[i].object)->next_l3d_handle;
            break;
        case L3D_CLASS_RADAR_PLACE:
            handle = ((L3DradarPlace *)radar_marks[i].object)->next_l3d_handle;
            break;
        default:
            handle = 0;
        }
        l3d_obj = RS_l3dFromHandle(handle);
        for (unsigned int j = 0; j < count; j++) {
            if (radar_marks[j].object == l3d_obj) {
                radar_marks[i].next = j;
                radar_marks[j].previous = i;
                break;
            }
        }
    }
}

// Finds the goal of a radar in a level where the goals stand in rows: at first the nearest one, then the one after it when the player has
// reached it, or the one before it when he is back at the one before that. A goal can wait for a flag of the level; it has no mark until then.
int RS_radarUpdateGoalInRow(Radar *radar, const Vec3 *position, float seconds)
{
    if (!radar_marks || !radar->is_on || radar->has_goal)
        return 0;
    if (!position)
        position = &radar->transform.position;

    unsigned int number; // of a goal, later of a flag

    for (number = 0; number < radar_mark_count; number++)
        RS_areaGetCenter(&radar_marks[number].position, radar_marks[number].object);

    if (radar->goal_index < 0) {
        int nearest = 0;

        for (number = 1; number < radar_mark_count; number++) {
            if (RS_vec3DistanceSquared(&radar_marks[number].position, position) < RS_vec3DistanceSquared(&radar_marks[nearest].position, position))
                nearest = number;
        }
        radar->goal_index = nearest;
        radar->shown_part = 0.0f;
    }

    if (RS_areaContainsPoint(position, radar_marks[radar->goal_index].object, 1.0f)) {
        if (radar_marks[radar->goal_index].next >= 0) {
            radar->goal_index = radar_marks[radar->goal_index].next;
            radar->shown_part = 0.0f;
        }
    } else if (radar_marks[radar->goal_index].previous >= 0
        && radar_marks[radar_marks[radar->goal_index].previous].previous >= 0
        && RS_areaContainsPoint(position, radar_marks[radar_marks[radar_marks[radar->goal_index].previous].previous].object, 1.0f)) {
        radar->goal_index = radar_marks[radar->goal_index].previous;
        radar->shown_part = 0.0f;
    }

    if (radar->is_goal_waiting) {
        L3DhintPart *hint = radar_marks[radar->goal_index].object->RS_getHintPart();

        if (hint) {
            number = RS_getFlagNumber(hint->flag);

            if (number && RS_isFlagSet(number)) {
                radar->is_goal_waiting = 0;
                radar->shown_part = 0.0f;
            }
        }
    } else {
        L3DhintPart *hint = radar_marks[radar->goal_index].object->RS_getHintPart();

        if (hint) {
            number = RS_getFlagNumber(hint->flag);

            if (number && !RS_isFlagSet(number))
                radar->is_goal_waiting = 1;
        }
    }

    Matrix34 matrix;

    radar->shown_goal = radar_marks[radar->goal_index].position;
    Mtx43ToMtxScaled(&radar->transform, matrix);
    RS_mtxInverse(matrix, matrix);
    PSMTXMultVec(&radar->goal_place, matrix, &radar->shown_goal);
    VecNormalize(&radar->goal_direction, &radar->goal_place);
    radar->has_no_goal_direction = 0;
    return 1;
}

// Draws the arrows around a radar that show whether the goal is higher or lower than the player: at each of the four places three of them move
// up or down one after another. Returns whether it drew any.
int RS_radarDrawArrows(Radar *radar, float opacity, int is_up)
{
    if (game_hud.RS_isOnPanels(radar->player))
        return 0;
    opacity *= radar->arrow_opacity;
    if (opacity <= 0.0f || radar_arrows_are_off || radar->has_no_goal_direction)
        return 0;

    int direction;
    float distance; // that they move, in pixels

    if (is_up) {
        if (radar->goal_direction.u.values[1] < 0.0f)
            return 0;
        direction = 0;
        distance = 30.0f;
    } else {
        if (radar->goal_direction.u.values[1] > 0.0f)
            return 0;
        direction = 1;
        distance = -30.0f;
    }

    const HudPlace *place;

    if (game_hud.player_count == 1)
        place = &radar_places[0];
    else
        place = &radar_places[radar->player + 1];

    for (int i = 0; i < RADAR_ARROW_COUNT; i++) {
        HudPlace arrow_place;

        arrow_place.x = radar_arrow_places[i].x * place->scale_x + place->x;
        arrow_place.y = radar_arrow_places[i].y * place->scale_y + place->y;
        arrow_place.scale_x = place->scale_x * radar_arrow_places[i].scale_x;
        arrow_place.scale_y = place->scale_y * radar_arrow_places[i].scale_y;
        RS_hudSetPlace(&arrow_place);

        float time = radar->arrow_time;
        float step = 1.0f / 3.0f; // between two arrows of one place

        for (int count = 3; count > 0; count--, time = RS_remainder(time + step, 1.0f)) {
            Matrix34 matrix;
            float arrow_opacity;

            RS_mtxFromTranslation(matrix, 0.0f, time * distance, 0.0f);
            if (time < 0.1f)
                arrow_opacity = time * 10.0f;
            else if (time < 0.8f)
                arrow_opacity = 1.0f;
            else
                arrow_opacity = (1.0f - time) * 5.0f;
            RS_hudElementDraw(&radar_arrow_image, &radar_arrow_offsets[direction], &radar_arrow_color, arrow_opacity * opacity, &matrix);
        }
    }
    return 1;
}

// Makes the radars of all players, their pictures and the map.
void RS_radarsInit(Radars *radars)
{
    radar_frame_image.RS_init("sRadarFrame", 1);
    RS_imageSetAlphaTexture(&radar_frame_image, "sRadarFrameAlpha");
    radar_glow_image.RS_init("sRadarFrameGlow", 1);
    radar_arrow_image.RS_init("sRadarUp", 1);
    radar_flash_image.RS_init("sRadarFrameFlash", 1);
    radar_map.is_loaded = 0;
    radar_lens_strength = 0.1f;
    radar_alpha_image.RS_init("sRdAplha", 1);
    radar_goal_image.RS_init("sRdObj", 1);
    RS_imageCreateBlank(&radar_lens_image, RADAR_LENS_SIZE, RADAR_LENS_SIZE, TEXTURE_FILE_IA8, 0, 0);
    RS_imageCreateBlank(&radar_noise_image, RADAR_NOISE_SIZE, RADAR_NOISE_SIZE, TEXTURE_FILE_I4, 0, 0);
    radar_marks = 0;
    radar_mark_count = 0;
    RS_radarsMakeLens();
    if (!RS_radarMapLoad())
        RS_radarMapMake();
    RS_radarMarksInit();
    radars->player_count = game_hud.player_count == 1 ? 1 : 2;
    for (int i = 0; i < 2; i++) {
        if (i >= radars->player_count)
            player_radars[i] = 0;
        else
            player_radars[i] = new Radar(i);
    }
    radars->is_on = 1;
    radars->is_hidden = 0;
}

// Removes the radars of all players and their pictures.
void RS_radarsFree(Radars *radars)
{
    for (int i = 0; i < 2; i++) {
        if (player_radars[i]) {
            delete player_radars[i];
            player_radars[i] = 0;
        }
    }
    RS_imageFree(&radar_frame_image);
    RS_imageFree(&radar_glow_image);
    RS_imageFree(&radar_arrow_image);
    RS_imageFree(&radar_flash_image);
    RS_imageFree(&radar_alpha_image);
    RS_imageFree(&radar_goal_image);
    RS_imageFree(&radar_lens_image);
    RS_imageFree(&radar_noise_image);
    if (radar_map.is_loaded)
        RS_imageFree(&radar_map);
    if (radar_marks) {
        delete radar_marks;
        radar_marks = 0;
    }
    radars->is_on = 0;
}

// Draws the radars of all players that are not drawn in their cockpit.
void RS_radarsDraw(Radars *radars)
{
    if (!radars->is_on || radars->is_hidden)
        return;

    int first = radars->player_count == 1 ? 0 : 1; // in the list of places: the first one is for the whole screen

    // What is lower than the player lies under the map, what is higher over it.
    for (int i = 0; i < game_hud.player_count; i++) {
        float opacity = game_hud.RS_getOpacity(i);

        if (player_radars[i] && opacity > 0.0f && !game_hud.RS_isOnPanels(i)) {
            PLAYER *player = player_manager->RS_getPlayer(i);

            if (player)
                RS_radarSetCenter(player_radars[i], player->RS_getTransform());
            if (player_radars[i]->is_on) {
                RS_radarFindBlips(player_radars[i]);
                RS_hudSetPlace(&radar_places[first + i]);
                if (RS_hudGlowIsEmpty(&player_radars[i]->glow)) {
                    RS_hudGlowBegin(&player_radars[i]->glow, 1);
                    RS_hudElementDraw(&radar_glow_image, &radar_frame_offset, 0, opacity, 0);
                    RS_hudGlowEnd(&player_radars[i]->glow, 1);
                }
                if (RS_radarDrawArrows(player_radars[i], opacity, 0))
                    RS_hudSetPlace(&radar_places[first + i]);
                RS_hudGlowDraw(&player_radars[i]->glow);
                RS_radarDrawBlips(player_radars[i], 0, opacity);
                RS_radarDrawMap(player_radars[i], opacity);

                Radar *radar = player_radars[i];

                RS_hudElementDraw(&radar_frame_image, &radar_frame_offset, 0, opacity, 0);
                if (radar->warning_opacity > 0.0f) {
                    Color color = radar_blink_color;
                    float alpha = (fn_8003E108(radar->warning_angle) + 1.0f) * 96.0f;

                    color.a = (unsigned char)(radar->warning_opacity * alpha);
                    RS_hudElementDraw(&radar_flash_image, &radar_frame_offset, &color, opacity, 0);
                }
                RS_radarDrawGoal(player_radars[i], opacity);
                RS_radarDrawBlips(player_radars[i], 1, opacity);
                RS_radarDrawArrows(player_radars[i], opacity, 1);
            }
        }
    }
}

// Draws the radar of a player without its frame, its glow, its arrows and the warning. Only used for the panels in the cockpits.
void RS_radarsDrawPlayer(Radars *radars, int player, float opacity)
{
    int first = game_hud.RS_getFirstPlace();
    PLAYER *owner = player_manager->RS_getPlayer(player);

    if (owner)
        RS_radarSetCenter(player_radars[player], owner->RS_getTransform());
    if (player_radars[player]->is_on) {
        RS_radarFindBlips(player_radars[player]);
        RS_hudSetPlace(&radar_places[first + player]);
        RS_radarDrawBlips(player_radars[player], 0, opacity);
        RS_radarDrawMap(player_radars[player], opacity);
        RS_radarDrawGoal(player_radars[player], opacity);
        RS_radarDrawBlips(player_radars[player], 1, opacity);
    }
}

// Whether the radar of a player can point at a goal of the level now: that depends on a flag and a counter that turn it on, on two others that
// turn it off, and on whether it is for this player. The scripts ask the same without a player.
int RS_radarGoalIsShown(const L3DradarGoal *goal, int player)
{
    int is_shown = 1;
    int number = RS_getFlagNumber(goal->shown_flag);

    if (number && !RS_isFlagSet(number))
        is_shown = 0;
    if (goal->is_off)
        is_shown = 0;
    if (is_shown) {
        number = RS_getCounterNumber(goal->shown_counter);
        if (number) {
            int counter = RS_getCounter(number);

            switch (goal->shown_comparison) {
            case COMPARE_EQUAL:
                is_shown = counter == goal->shown_value;
                break;
            case COMPARE_NOT_EQUAL:
                is_shown = counter != goal->shown_value;
                break;
            case COMPARE_LESS:
                is_shown = counter < goal->shown_value;
                break;
            case COMPARE_NOT_MORE:
                is_shown = counter <= goal->shown_value;
                break;
            case COMPARE_MORE:
                is_shown = counter > goal->shown_value;
                break;
            case COMPARE_NOT_LESS:
                is_shown = counter >= goal->shown_value;
                break;
            }
        }
    }
    if (is_shown && player >= 0) {
        switch (player) {
        case 0:
            is_shown = goal->is_for_player[0] != 0;
            break;
        case 1:
            is_shown = goal->is_for_player[1] != 0;
            break;
        case 2:
            is_shown = goal->is_for_player[2] != 0;
            break;
        case 3:
            is_shown = goal->is_for_player[3] != 0;
            break;
        }
    }
    if (is_shown) {
        number = RS_getFlagNumber(goal->done_flag);
        if (number && RS_isFlagSet(number))
            is_shown = 0;
    }
    if (is_shown) {
        number = RS_getCounterNumber(goal->done_counter);
        if (number) {
            int counter = RS_getCounter(number);

            switch (goal->done_comparison) {
            case COMPARE_EQUAL:
                is_shown = !(counter == goal->done_value);
                break;
            case COMPARE_NOT_EQUAL:
                is_shown = !(counter != goal->done_value);
                break;
            case COMPARE_LESS:
                is_shown = !(counter < goal->done_value);
                break;
            case COMPARE_NOT_MORE:
                is_shown = !(counter <= goal->done_value);
                break;
            case COMPARE_MORE:
                is_shown = !(counter > goal->done_value);
                break;
            case COMPARE_NOT_LESS:
                is_shown = !(counter >= goal->done_value);
                break;
            }
        }
    }
    return is_shown;
}

// Turns the arrows of a radar back to their start, and turns them off for all radars if the level has a landscape.
void RS_radarResetArrows(Radar *radar)
{
    radar->arrow_time = 0.0f;
    if (!radar_arrows_are_off && !current_game->has_no_landscape)
        radar_arrows_are_off = 1;
}

// Moves the arrows of a radar on, once in a second.
void RS_radarUpdateArrows(Radar *radar, float seconds)
{
    radar->arrow_time = RS_remainder(radar->arrow_time + seconds, 1.0f);
}

// Updates the radars of all players.
void RS_radarsUpdate(Radars *radars, float seconds)
{
    for (int i = 0; i < 2; i++) {
        if (player_radars[i]) {
            PLAYER *player = player_manager->RS_getPlayer(i);

            if (player) {
                RS_radarUpdate(player_radars[i], seconds);
                if (!RS_radarUpdateGoalInRow(player_radars[i], &player->RS_getTransform()->position, seconds))
                    RS_radarUpdateNearestGoal(player_radars[i], 0, seconds);
            }
        }
    }
}

// Draws a player's radar on its panel in the cockpit.
void RS_radarsDrawOnPanel(Radars *radars, int player, Matrix34 panel)
{
    int first = game_hud.RS_getFirstPlace();

    RS_shadingResetMaterial(shading_state);
    RS_hudSetPanel(panel, &radar_places[first + player], radar_panel_size, &radar_panel_scale, &radar_panel_offset);
    RS_radarsDrawPlayer(radars, player, 1.0f);
    RS_hudSetPanel(0, 0, 1.0f, 0, 0);
}

// Sets the only goal that a player's radar points at; 0: none, it points at the usual ones.
void RS_radarsSetOnlyGoal(Radars *radars, int player, L3DradarGoal *goal)
{
    player_radars[player]->only_goal = goal;
}

// Sets the place that a player's radar shows as his goal. 0: none.
void RS_radarsSetGoalPlace(Radars *radars, int player, const Vec3 *place)
{
    Radar *radar = player_radars[player];

    if (!place) {
        if (radar->has_goal) {
            radar->has_goal = 0;
            radar->goal_object = -1;
        }
    } else {
        if (!radar->has_goal || RS_vec3Distance(place, &radar->goal) > 50.0f)
            radar->shown_part = 0.0f;
        radar->goal = *place;
        radar->shown_goal = *place;
        radar->has_goal = 1;
        radar->goal_object = -1;
    }
}

// Lets a player's radar appear without its delay.
void RS_radarsSkipDelay(Radars *radars, int player)
{
    player_radars[player]->delay = 0.0f;
}

// Disturbs a player's radar with noise, or ends that; both fade.
void RS_radarsSetNoisy(Radars *radars, int player, int is_on)
{
    Radar *radar = player_radars[player];

    if (is_on)
        radar->fade = radar->fade != 0.0f ? __builtin_fabsf(radar->fade) : 0.01f;
    else
        radar->fade = radar->fade != 0.0f ? -__builtin_fabsf(radar->fade) : 0.0f;
}

// Gives the settings of the radars their usual values, before a level sets its own.
void RS_radarsResetSettings(Radars *radars)
{
    radar_range = 1000.0f;
    radar_goal_fade_start = 0.05f;
    radar_goal_fade_end = 0.15f;
    radar_center_kind = RADAR_AROUND_CAMERA;
    radar_uses_camera_place = 0;
    radar_arrows_are_off = 0;
    radar_height = 0.0f;
}

// Sets how far the radars reach.
void RS_radarsSetRange(Radars *radars, float reach)
{
    radar_range = reach;
}

// Sets what the radars are drawn around, and their height for RADAR_AROUND_CAMERA and RADAR_AROUND_PLAYER; the first height that is set stays.
void RS_radarsSetCenterKind(Radars *radars, int center, float height)
{
    radar_center_kind = center;
    if (height != 0.0f) {
        if (radar_height == 0.0f)
            radar_height = height;
    }
}

// Sets between which distances the mark of the goal disappears; as parts of the radars' reach.
void RS_radarsSetGoalFade(Radars *radars, float start, float end)
{
    radar_goal_fade_start = start;
    radar_goal_fade_end = end;
}

// Turns off the arrows of the radars that show what is above or below.
void RS_radarsTurnOffArrows(Radars *radars)
{
    radar_arrows_are_off = 1;
}

// Works out the lens of the radars again, if they are used.
void RS_radarsRemakeLens(Radars *radars)
{
    if (radars->is_on)
        RS_radarsMakeLens();
}
