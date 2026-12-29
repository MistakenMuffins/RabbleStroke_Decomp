#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "objects/object_table.h"
#include "shading/chip_lights.h"
#include "shading/light_set.h"
#include "shading/scattering.h"
#include "shading/tev.h"
#include "graphics_numbers.h"

// Numbers in a vertex of the ball: how many of their bits are behind the point.
enum { BALL_PLACE_BITS = 14, BALL_NORMAL_BITS = 6 };
enum { BALL_COMMANDS_SIZE = 11008 }; // room for the display list of a ball with 24 steps: a strip of 50 points with 9 bytes for each

// A point of the ball, 1 in size. It lies flat, only its normal is that of a ball; outside of it, z is 0.
inline void RS_writeBallPoint(float x, float y, float place_scale, float normal_scale)
{
    float distance = x * x + y * y;
    float z = distance < 1.0f ? RS_sqrt(1.0f - distance) : 0.0f;

    RS_writePosition((short)(x * place_scale), (short)(y * place_scale), 0);
    RS_writeNormal((signed char)(x * normal_scale), (signed char)(y * normal_scale), (signed char)(z * normal_scale));
}

// Makes what the pictures of the light sets are drawn with: a viewport, and half a ball as a display list. Each point of it stands for a direction that a surface can face,
// so its picture says how bright such a surface is.
void RS_lightSetMapsInit(int size, unsigned int step_count)
{
    LightMapCamera *camera = (LightMapCamera *)RS_memAlloc(sizeof(LightMapCamera), 256);

    camera->viewport = new Viewport;
    RS_viewportSetRect(camera->viewport, 512, 0, size, size, 0);
    RS_viewportSetPixelFormat(camera->viewport, PIXELS_RGB8_DEPTH_24);
    camera->viewport->is_for_texture = 1;
    RS_viewportSetWritesAlpha(camera->viewport, 1);

    camera->ball = RS_memAlloc(BALL_COMMANDS_SIZE, 6);
    DCInvalidateRange(camera->ball, BALL_COMMANDS_SIZE);
    fn_7F63C184(camera->ball, BALL_COMMANDS_SIZE);
    fn_7F637858();

    float place_scale = 1 << BALL_PLACE_BITS;
    float normal_scale = 1 << BALL_NORMAL_BITS;
    for (unsigned int i = 0; i < step_count; i++) {
        GXBegin(PRIMITIVE_TRIANGLE_STRIP, 0, (unsigned short)(step_count * 2 + 2));
        for (unsigned int j = 0; j <= step_count; j++) {
            float x = (float)i * 2.0f / (float)step_count - 1.0f;
            float y = (float)j * 2.0f / (float)step_count - 1.0f;

            RS_writeBallPoint(x, y, place_scale, normal_scale);
            x = (float)(i + 1) * 2.0f / (float)step_count - 1.0f;
            RS_writeBallPoint(x, y, place_scale, normal_scale);
        }
    }
    camera->ball_size = fn_7F63C24C();

    camera->size = size;
    camera->place.RS_set(0.0f, 0.0f, 10.0f);
    camera->ball_place.RS_set(0.0f, 0.0f, -10.0f);
    RS_mtxFromRotX(camera->matrix, 90.0f);
    light_map_camera = camera;
}

// Draws the pictures of a light set again that are not right any more for the view that is drawn next. Returns whether there were any.
bool RS_lightSetMapsUpdate(LightMaps *maps)
{
    LightMapView *lights = &maps->lights;
    LightMapCamera *camera = light_map_camera;
    int view_bit = 1 << lights->view;
    bool result = false;
    Vec3 directions[LIGHT_MAP_LIGHT_COUNT];
    unsigned int i;

    // The pictures as the view sees the lights: 0 to 2.
    int pictures = 0;
    for (i = 0; i < 3; i++) {
        if (maps->changes[i] & view_bit)
            pictures |= 1 << i;
    }
    if (pictures) {
        for (i = 0; i < lights->light_count; i++)
            fn_8003E8E0(&directions[i], *lights->view_matrix, &lights->directions[i]);
        RS_lightSetMapsDraw(maps, directions, 0, pictures, 0);
        for (i = 0; i < 3; i++) {
            if (maps->changes[i] & view_bit) {
                maps->changes[i] &= ~view_bit;
                maps->valid_pictures |= 1 << i;
            }
        }
        result = true;
    }

    // Those in the direction of the light: 3 to 5. With one light, the plain light (bit 8) and the rim (32) stay right as long as its color and the settings do.
    pictures = 0;
    for (i = 3; i < 6; i++) {
        if (maps->changes[i] & view_bit)
            pictures |= 1 << i;
    }
    if (pictures & 8 && lights->light_count == 1 && lights->light_count == maps->history.diffuse_light_count
        && lights->colors[0].r == maps->history.diffuse_color.r && lights->colors[0].g == maps->history.diffuse_color.g
        && lights->colors[0].b == maps->history.diffuse_color.b) {
        pictures &= ~8;
        maps->valid_pictures |= 8;
    }
    if (pictures & 32 && lights->light_count == 1 && lights->light_count == maps->history.shiny_light_count
        && lights->colors[0].r == maps->history.shiny_color.r && lights->colors[0].g == maps->history.shiny_color.g
        && lights->colors[0].b == maps->history.shiny_color.b && maps->settings.rim_angle == maps->history.rim_angle
        && maps->settings.rim_diffuse_atten == maps->history.rim_diffuse_atten && maps->settings.rim_intensity == maps->history.rim_intensity) {
        pictures &= ~32;
        maps->valid_pictures |= 32;
    }
    if (pictures) {
        Vec3 light_directions[LIGHT_MAP_LIGHT_COUNT];

        for (i = 0; i < lights->light_count; i++) {
            fn_8003E8E0(&light_directions[i], *lights->light_matrix, &lights->directions[i]);
            fn_8003E8E0(&directions[i], *lights->view_matrix, &lights->directions[i]);
        }
        RS_lightSetMapsDraw(maps, light_directions, directions, pictures, 2);
        maps->history.diffuse_light_count = maps->history.shiny_light_count = lights->light_count;
        maps->history.diffuse_color = maps->history.shiny_color = lights->colors[0];
        maps->history.rim_angle = maps->settings.rim_angle;
        maps->history.rim_diffuse_atten = maps->settings.rim_diffuse_atten;
        maps->history.rim_intensity = maps->settings.rim_intensity;
        for (i = 3; i < 6; i++) {
            if (maps->changes[i] & view_bit) {
                maps->changes[i] &= ~view_bit;
                maps->valid_pictures |= 1 << i;
            }
        }
        result = true;
    }

    // The last one, 6, with a camera of its own.
    pictures = 0;
    if (maps->changes[6] & view_bit)
        pictures = 1 << 6;
    if (pictures) {
        for (i = 0; i < lights->light_count; i++)
            fn_8003E8E0(&directions[i], camera->matrix, &lights->directions[i]);
        RS_lightSetMapsDraw(maps, directions, 0, pictures, 1);
        maps->changes[6] &= ~view_bit;
        maps->valid_pictures |= 1 << 6;
        result = true;
    }
    return result;
}

// Draws pictures of a light set, one bit of pictures for each: a ball with the lights on it, as the texture of a thing that is lit by them.
// directions: those of the lights as the picture sees them. view_directions: for kind 2, those as the view sees them. The color is the light, the alpha how bright it is
// without its color.
void RS_lightSetMapsDraw(LightMaps *maps, const Vec3 *directions, const Vec3 *view_directions, int pictures, int kind)
{
    LightMapCamera *camera = light_map_camera;
    LightMapView *lights = &maps->lights;
    Matrix34 ball_matrix;
    Matrix34 view_matrix;
    Matrix34 matrix;

    RS_shadingResetMaterial(shading_state);
    unsigned int light_count = lights->light_count > LIGHT_MAP_LIGHT_COUNT ? LIGHT_MAP_LIGHT_COUNT : lights->light_count;
    RS_mtxLookAt(view_matrix, &camera->place, &y_vector, &camera->ball_place, 0);
    int rim_light = RS_keptLightObtain();

    for (unsigned int i = 0; i < light_count; i++) {
        LightObject object;
        Vec3 direction;

        // The plain light: so far away that it comes from the same direction everywhere.
        fn_8003E8E0(&direction, view_matrix, &directions[i]);
        direction.RS_scale(-1e12f);
        fn_7F639344(&object, direction.u.values[0], direction.u.values[1], direction.u.values[2]);
        fn_7F639370(&object, lights->colors[i]);
        fn_7F639274(&object, 0.0f, 0.0f, DISTANCE_OFF);
        fn_7F6390E4(&object, 0.0f, SPOT_OFF);
        fn_7F63937C(&object, 1 << i);

        // The ring: a spot light in front of the ball that points in the direction of the light. The angle moves it nearer or farther away.
        if (pictures & ANISOTROPIC_PICTURES) {
            fn_8003E8E0(&direction, view_matrix, kind == 2 ? &view_directions[i] : &directions[i]);
            fn_7F639370(&object, lights->colors[i]);
            RS_lightObjectSetRing(&object, 38.05f, maps->settings.anisotropic_width);
            fn_7F639274(&object, 0.0f, 0.0f, DISTANCE_OFF);
            fn_7F639354(&object, -direction.u.values[0], -direction.u.values[1], direction.u.values[2]);
            fn_7F639344(&object, 0.0f, 0.0f, -(maps->settings.anisotropic_angle * 0.016f + 18.2f));
            fn_7F63937C(&object, 1 << (i + LIGHT_MAP_LIGHT_COUNT));
        }
        // The light for the rim: white, straight from the front, and it is used the other way round.
        if (pictures & RIM_PICTURES && i == 0) {
            fn_7F639370(&object, render_state->white);
            fn_7F639274(&object, 0.0f, 0.0f, DISTANCE_OFF);
            fn_7F6390C4(&object, -10.0f, -138.0f, 150.0f);
            fn_7F639354(&object, 0.0f, 0.0f, -1.0f);
            fn_7F639344(&object, 0.0f, 0.0f, -(maps->settings.rim_angle * 0.16f - 2.0f));
            RS_chipLightSet(rim_light, &object, 1);
        }
    }

    int diffuse_lights = (1 << light_count) - 1;
    int anisotropic_lights = diffuse_lights << LIGHT_MAP_LIGHT_COUNT;

    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, LOGIC_OLD);
    GXSetCullMode(HIDE_NO_SIDES);
    GXSetChanAmbColor(CHANNEL_BOTH_0, render_state->black);
    GXSetChanMatColor(CHANNEL_BOTH_0, render_state->white);
    GXSetChanAmbColor(CHANNEL_BOTH_1, render_state->black);
    GXSetChanMatColor(CHANNEL_BOTH_1, render_state->white);
    GXSetNumTexGens(0);
    GXSetNumChans(1);
    fn_7F63965C(CHANNEL_COLOR_0, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, diffuse_lights, DIFFUSE_CLAMPED, FALLOFF_SPOT);
    fn_7F63965C(CHANNEL_COLOR_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, anisotropic_lights, DIFFUSE_CLAMPED, FALLOFF_SPOT);
    fn_7F63965C(CHANNEL_ALPHA_0, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, diffuse_lights, DIFFUSE_CLAMPED, FALLOFF_SPOT);
    fn_7F63965C(CHANNEL_ALPHA_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);

    // The plain light. Where it is brighter than 255 - edge_boost, the difference is added to its color.
    GXSetNumTevStages(2);
    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    fn_7F63B978(1, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    setTevRegisterAlpha(GX_TEVREG2, 255 - maps->settings.edge_boost);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(1, GX_CC_APREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_A2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA, 0, 1, 1, 1, GX_TEVPREV);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    Color color;
    color.r = lights->colors[0].r;
    color.g = lights->colors[0].g;
    color.b = lights->colors[0].b;
    color.a = maps->settings.anisotropic_diffuse_atten;
    setTevRegister(GX_TEVREG0, color);

    RS_viewportPush(camera->viewport, 0, 0);
    RS_mtxFromPosition(ball_matrix, &camera->ball_place);
    PSMTXConcat(matrix, view_matrix, ball_matrix);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_NORMAL, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_S16, BALL_PLACE_BITS);
    GXSetVtxAttrFmt(0, ATTRIBUTE_NORMAL, NORMAL_ALONE, NUMBER_S8, BALL_NORMAL_BITS);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
    GXLoadNrmMtxImm(matrix, POSITION_MATRIX_0);

    if (pictures & DIFFUSE_PICTURES) {
        GXCallDisplayList(camera->ball, camera->ball_size);
        RS_viewportCopyToTexture(camera->viewport, &maps->textures[diffuse_picture_numbers[kind]], COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    }

    // The ring, four times as bright, and some of the plain light (anisotropic_diffuse_atten). In kind 2 the ring is only in the alpha.
    fn_7F63965C(CHANNEL_ALPHA_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    if (pictures & ANISOTROPIC_PICTURES) {
        GXSetNumChans(2);
        GXSetNumTevStages(2);
        setTevColor(1, GX_CC_ZERO, GX_CC_RASC, GX_CC_A0, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
        fn_7F63965C(CHANNEL_COLOR_1, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, anisotropic_lights, DIFFUSE_CLAMPED, FALLOFF_SPOT);
        fn_7F63965C(CHANNEL_ALPHA_1, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, anisotropic_lights, DIFFUSE_CLAMPED, FALLOFF_SPOT);
        fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_1);
        setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, kind == 2 ? GX_CC_ZERO : GX_CC_RASC, 0, 0, 1, 2, GX_TEVPREV);
        setTevColor(1, GX_CC_ZERO, GX_CC_RASC, GX_CC_A0, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA, 0, 0, 1, 2, GX_TEVPREV);
        setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
        GXCallDisplayList(camera->ball, camera->ball_size);
        RS_viewportCopyToTexture(camera->viewport, &maps->textures[anisotropic_picture_numbers[kind]], COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    }

    // The rim: where the light from the front is weak. Its color is that of the first light, four times as bright, and some of the plain light (rim_diffuse_atten) is added.
    // In kind 2 it is only in the alpha.
    if (pictures & RIM_PICTURES) {
        color.r = lights->colors[0].r * maps->settings.rim_intensity >> 8;
        color.g = lights->colors[0].g * maps->settings.rim_intensity >> 8;
        color.b = lights->colors[0].b * maps->settings.rim_intensity >> 8;
        color.a = maps->settings.rim_diffuse_atten;
        setTevRegister(GX_TEVREG0, color);
        setTevRegisterAlpha(GX_TEVREG1, (color.r + color.g + color.b) / 3);
        GXSetNumChans(2);
        GXSetNumTevStages(2);
        fn_7F63965C(CHANNEL_COLOR_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_CLAMPED, FALLOFF_SPOT);
        fn_7F63965C(CHANNEL_ALPHA_1, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, rim_light, DIFFUSE_CLAMPED, FALLOFF_SPOT);
        fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_1);
        setTevColor(0, kind == 2 ? GX_CC_ZERO : GX_CC_C0, GX_CC_ZERO, GX_CC_RASA, GX_CC_ZERO, 0, 0, 1, 2, GX_TEVPREV);
        setTevColor(1, GX_CC_ZERO, GX_CC_RASC, GX_CC_A0, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(0, GX_CA_A1, GX_CA_ZERO, GX_CA_RASA, GX_CA_ZERO, 0, 0, 1, 2, GX_TEVPREV);
        setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
        if (kind == 2)
            RS_viewportSetPixelFormat(camera->viewport, PIXELS_RGBA6_DEPTH_24); // it has an alpha
        GXCallDisplayList(camera->ball, camera->ball_size);
        RS_viewportCopyToTexture(camera->viewport, &maps->textures[rim_picture_numbers[kind]], COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
        if (kind == 2)
            RS_viewportSetPixelFormat(camera->viewport, PIXELS_RGB8_DEPTH_24);
    }

    RS_viewportPop(camera->viewport);
    RS_keptLightRelease(rim_light);
    RS_chipLightsForgetFrameLights();
    RS_shadingResetChanCtrl(0);
    if (pictures & ANISOTROPIC_PICTURES && light_count > 1 && RS_scatteringIsOn())
        RS_scatteringSetupLights();
}

// Allocates what a light set needs whose light comes from pictures. The pictures are made later (RS_lightSetMapsRequest).
LightMaps *RS_lightSetMapsCreate(float anisotropic_angle, float anisotropic_width, unsigned char anisotropic_diffuse_atten, float rim_angle,
        unsigned char rim_diffuse_atten, unsigned char rim_intensity)
{
    LightMaps *maps = (LightMaps *)RS_memAlloc(sizeof(LightMaps), 256);

    maps->settings.anisotropic_angle = anisotropic_angle;
    maps->settings.anisotropic_width = anisotropic_width;
    maps->settings.anisotropic_diffuse_atten = anisotropic_diffuse_atten;
    maps->settings.rim_angle = rim_angle;
    maps->settings.rim_diffuse_atten = rim_diffuse_atten;
    maps->settings.rim_intensity = rim_intensity;
    return maps;
}

// Frees the pictures of a light set and, if it is not kept, what holds them.
void RS_lightSetMapsFree(LightMaps *maps, int keeps_object)
{
    for (unsigned int i = 0; i < LIGHT_MAP_COUNT; i++) {
        if (maps->pictures[i]) {
            RS_memFree(maps->pictures[i]);
            maps->pictures[i] = 0;
        }
        maps->changes[i] = 0;
    }
    maps->made_pictures = 0;
    if (!keeps_object)
        RS_memFree(maps);
}

// Has all pictures of a light set done again, for every view.
void RS_lightSetMapsMarkAll(LightMaps *maps)
{
    for (int i = 0; i < LIGHT_MAP_COUNT; i++) {
        if (maps->pictures[i])
            maps->changes[i] = 255;
    }
}

// Takes the lights that the pictures of a light set are drawn with from now on. None of the pictures counts as right until RS_lightSetMapsUpdate.
void RS_lightSetMapsSetLights(LightMaps *maps, unsigned char view, Matrix34 *view_matrix, Matrix34 *light_matrix, unsigned char light_count,
        const Color *colors, const Vec3 *directions)
{
    LightMapView *lights = &maps->lights;

    lights->light_matrix = light_matrix;
    lights->view_matrix = view_matrix;
    lights->light_count = light_count;
    lights->view = view;
    for (unsigned int i = 0; i < light_count; i++) {
        lights->colors[i] = colors[i];
        lights->colors[i].a = (lights->colors[i].r + lights->colors[i].g + lights->colors[i].b) / 3;
        lights->directions[i] = directions[i];
    }
    maps->valid_pictures = 0;
}

// Allocates pictures of a light set, one for each bit of pictures, and draws them. Returns whether any was drawn.
bool RS_lightSetMapsRequest(LightMaps *maps, int pictures, const char *)
{
    LightMapCamera *camera = light_map_camera;
    bool result = false;

    for (unsigned int i = 0; i < LIGHT_MAP_COUNT; i++) {
        if (pictures >> i & 1) {
            unsigned int size = GXGetTexBufferSize(camera->size, camera->size, GX_TF_RGBA8, 0, 0);
            maps->changes[i] = 255;
            maps->pictures[i] = RS_memAlloc(size, 14);
            fn_7F63999C(&maps->textures[i], maps->pictures[i], camera->size, camera->size, GX_TF_RGBA8, WRAP_CLAMP, WRAP_CLAMP, 0);
            maps->made_pictures |= 1 << i;
            maps->changes[i] = 255;
            RS_memClear(&maps->history, sizeof(maps->history));
            result = RS_lightSetMapsUpdate(maps);
        }
    }
    return result;
}

// Draws some pictures of a light set again for the view that they were drawn for last, one bit for each. Returns whether any was drawn.
bool RS_lightSetMapsRedraw(LightMaps *maps, int pictures, const char *)
{
    for (int i = 0; i < LIGHT_MAP_COUNT; i++) {
        if (pictures >> i & 1)
            maps->changes[i] |= 1 << maps->lights.view;
    }
    return RS_lightSetMapsUpdate(maps);
}
