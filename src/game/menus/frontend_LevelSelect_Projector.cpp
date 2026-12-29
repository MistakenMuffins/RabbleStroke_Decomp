// The classes FElevelSelectPrRing, FElevelSelectProjectorPanel, FElevelSelectProjector and FElevelSelectFade.

class type_info;
#pragma implementation "FElevelSelectPrRing"
#pragma implementation "FElevelSelectProjectorPanel"
#pragma implementation "FElevelSelectProjector"
#pragma implementation "FElevelSelectFade"

#include "globals.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "levels/level.h"
#include "console.h"
#include "main/saved_game.h"
#include "math/vector.h"
#include "math_asm.h"
#include "menus/level_select.h"
#include "menus/tween.h"
#include "movie/video.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "graphics_numbers.h"

// The points of a panel's grid.
enum {
    PANEL_COLUMNS = 16,
    PANEL_ROWS = 12,
    PANEL_POINT_COUNT = PANEL_ROWS * PANEL_COLUMNS
};

enum { PANEL_COMMANDS_SIZE = 4800 }; // the memory for the commands that draw the grid, in bytes

// What the locked cache holds while FElevelSelectProjectorPanel::RS_update makes the points.
struct PanelCache {
    Vec3 points[PANEL_POINT_COUNT];
    unsigned char unk_900[0x2000 - 0x900]; // not used
    Color colors[PANEL_POINT_COUNT];
};

#define PANEL_CACHE ((PanelCache *)LOCKED_CACHE)

// The noise on the picture of the projector.
ScreenImage screen_noise_image;

// Makes the panels of the projector that shows the levels, and sets it up without a map.
void FElevelSelectProjector::RS_init(int video)
{
    FElevelSelectProjectorPanel::RS_initShared();
    this->video = video;
    alpha_image.RS_init("PanelAlphaRect", 1);
    RS_tweenStart(&size, 0.0f, 1.0f, 0.5f, 0.0f);

    for (unsigned int row = 0; row < 3; row++) {
        for (unsigned int column = 0; column < 3; column++) {
            FElevelSelectProjectorPanel *panel = new FElevelSelectProjectorPanel(15);

            panel->RS_init(this->video, 0);
            panels[row][column] = panel->handle;
            panel->alpha_image = &alpha_image;
            panel->alpha_scale.values[0] = 0.625f;
            panel->alpha_scale.values[1] = 0.625f;
        }
    }

    cells = 0;
    row_count = 0;
    column_count = 0;
    shown_row = -1;
    shown_column = -1;
    this->column = 0.0f;
    this->row = 1.0f;
    from_column = 0;
    from_row = 1;
    next_count = 0;
    progress = 1.0f;
}

// Moves the projector of the level menu on to the next level, in a quarter of a second: the panels slide, and get other levels when the middle one changes.
void FElevelSelectProjector::RS_update(float seconds)
{
    RS_tweenUpdate(this, seconds);
    if (RS_tweenGetValue(this) > 0.0f)
        RS_tweenUpdate(&this->size, seconds);

    // Only two of the three numbers are used. Each reaches 1 early, falls back to about a third and grows again; the height does it in half the time.
    Vec3 size;
    int row;
    int column;
    FElevelSelectProjectorPanel *panel;

    size.u.values[0] = size.u.values[1] = RS_tweenGetValue(&this->size);
    size.u.values[0] += (1.0f - size.u.values[0]) * RS_sin(size.u.values[0] * 3.1415927f * 2.0f);
    size.u.values[1] = RS_min(size.u.values[1] * 2.0f, 1.0f);
    size.u.values[1] += (1.0f - size.u.values[1]) * RS_sin(size.u.values[1] * 3.1415927f * 2.0f);

    if (progress < 1.0f) {
        progress += seconds * 4.0f;
        if (progress >= 1.0f) {
            from_column = next_columns[0];
            from_row = next_rows[0];
            this->column = from_column;
            this->row = from_row;
            next_count--;
            if (next_count > 0) {
                for (column = next_count; column > 0; column--) {
                    next_columns[column - 1] = next_columns[column];
                    next_rows[column - 1] = next_rows[column];
                }
                progress = 0.0f;
            }
        } else {
            this->column = from_column + (next_columns[0] - from_column)
                * (1.0f - RS_cos(progress * 3.1415927f)) * 0.5f;
            this->row = from_row + (next_rows[0] - from_row)
                * (1.0f - RS_cos(progress * 3.1415927f)) * 0.5f;
        }
    } else {
        this->column = from_column;
        this->row = from_row;
    }

    float x = RS_remainder(this->column, 1.0f);
    if (x > 0.5f)
        x -= 1.0f;

    float y = RS_remainder(this->row, 1.0f);
    if (y > 0.5f)
        y -= 1.0f;

    for (row = 0; row < 3; row++) {
        for (column = 0; column < 3; column++) {
            panel = RS_getPanel(column, row);

            panel->RS_setPlace(column - 1 - x, row - 1 - y);
            panel->look.opacity = RS_tweenGetValue(this);
            panel->RS_setSize(size.u.values[0], size.u.values[1]);
        }
    }

    if (shown_column != (int)(this->column + 0.5f)
        || shown_row != (int)(this->row + 0.5f)) {
        shown_column = (int)(this->column + 0.5f);
        shown_row = (int)(this->row + 0.5f);
        for (row = 0; row < 3; row++) {
            for (column = 0; column < 3; column++) {
                panel = RS_getPanel(column, row);
                int cell_column = column + shown_column - 1;
                int cell_row = row + shown_row - 1;

                if (cell_column >= 0 && cell_column < column_count && cell_row >= 0
                    && cell_row < row_count
                    && cells[cell_column + cell_row * column_count].level != 255)
                    panel->picture = cells[cell_column + cell_row * column_count].picture;
                else
                    panel->picture = -1;
            }
        }
    }
}

// Where the projector can go from its place, or from the one that it will have: a flag for each way with a level that can be chosen.
int FElevelSelectProjector::RS_getWays(int at_next)
{
    int ways = 0;
    int column;
    int row;
    if (at_next) {
        RS_getLastPlace(&column, &row);
        column -= from_column;
        row -= from_row;
    } else {
        column = row = 0;
    }
    int level = RS_getLevelNear(column - 1, row);
    if (level >= 0 && RS_canGoToLevel(level))
        ways |= WAY_LEFT;
    level = RS_getLevelNear(column + 1, row);
    if (level >= 0 && RS_canGoToLevel(level))
        ways |= WAY_RIGHT;
    level = RS_getLevelNear(column, row - 1);
    if (level >= 0 && RS_canGoToLevel(level))
        ways |= WAY_UP;
    level = RS_getLevelNear(column, row + 1);
    if (level >= 0 && RS_canGoToLevel(level))
        ways |= WAY_DOWN;
    return ways;
}

// Sets up the projector for one player: its panels, the ring that it stands in, and the light for that.
void FElevelSelectPrRing::RS_init(int video)
{
    Transform &transform = RS_changeTransform();
    RS_projector().RS_init(video);
    for (unsigned int row = 0; row < 3; row++) {
        for (unsigned int column = 0; column < 3; column++) {
            ((FElevelSelectProjectorPanel *)RS_handleToObject(RS_projector().panels[row][column]))->is_flat = 1;
            FElevelSelectProjectorPanel *panel = (FElevelSelectProjectorPanel *)RS_handleToObject(RS_projector().panels[row][column]);
            panel->video_columns = 4;
            panel->video_rows = 5;
        }
    }
    RS_transformReset(&transform);
    RS_objectSetModelByName(this, "FrontEndCoopRingCenter", 0, 1);
    RS_objectAddType(this, GRP_HARMLESS);
    if (!projector_light_set) {
        LightSetOptions options;
        RS_memClear(&options, sizeof(options));
        options.flags = 0;
        options.ambient_color = *(const LightColor *)&current_game->ambient_color;
        projector_light_set = RS_lightSetCreate("fePanels", &options);
    }
    RS_setLightDirection(0.0f, 0.0f);
    RS_objectAddType(this, GRP_ADD_LIGHTS);
    RS_applyTransform();
}

// Updates the projector for one player for one frame: its panels go where the ring is.
void FElevelSelectPrRing::RS_update()
{
    RS_projector().RS_update(frame_seconds);
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++) {
            R3Object *panel = RS_handleToObject(RS_projector().panels[row][column]);
            panel->RS_changeTransform() = transform;
            panel->RS_applyTransform();
        }
    }
}

// Sets up a picture of the projector in the level selection, and takes memory for its points and their colors.
void FElevelSelectProjectorPanel::RS_init(int video, int is_flat)
{
    Transform &transform = RS_changeTransform();
    RS_objectAddType(this, GRP_HARMLESS);
    RS_transformReset(&transform);
    transform.position.u.values[1] += 1.5f;
    angles.values[1] = 0.0f;
    angles.values[0] = 0.0f;
    place.values[0] = 0.0f;
    place.values[1] = 0.0f;
    size.values[0] = 1.0f;
    size.values[1] = 1.0f;
    position.values[0] = 0.0f;
    position.values[1] = 0.0f;
    has_textures = false;
    this->is_flat = is_flat;
    picture = -1;
    this->video = video;
    is_closing = false;
    for (unsigned int i = 0; i < 4; i++) {
        point_buffers[i] = (Vec3 *)RS_memAlloc(PANEL_POINT_COUNT * sizeof(Vec3), 6);
        DCInvalidateRange(point_buffers[i], PANEL_POINT_COUNT * sizeof(Vec3));
        color_buffers[i] = (Color *)RS_memAlloc(PANEL_POINT_COUNT * sizeof(Color), 6);
        DCInvalidateRange(color_buffers[i], PANEL_POINT_COUNT * sizeof(Color));
    }
    buffer = 0;
    alpha_image = 0;
    strength = 0.8f;
    video_rows = 4;
    video_columns = 4;
    RS_applyTransform();
}

// Updates a picture of the projector in the level selection for one frame. Its noise, its brightness and its zoom change at random, and its grid of
// points trembles a little. The points and their colors are made in the locked cache.
void FElevelSelectProjectorPanel::RS_update()
{
    if (is_closing)
        look.opacity = RS_clamp(look.opacity - 2.0f * frame_seconds, 0.0f, 1.0f);

    look.brightness_time -= frame_seconds;
    if (look.brightness_time <= 0.0f) {
        look.brightness_time = RS_randByte() * (2.0f / 255.0f) + 0.1f;
        look.next_brightness = RS_randByte() * (0.25f / 255.0f);
    }
    if (look.brightness != look.next_brightness) {
        if (look.brightness < look.next_brightness) {
            look.brightness += frame_seconds * 0.8f;
            if (look.brightness > look.next_brightness)
                look.brightness = look.next_brightness;
        } else {
            look.brightness -= frame_seconds * 0.5f;
            if (look.brightness < look.next_brightness)
                look.brightness = look.next_brightness;
        }
    }

    look.frame = (look.frame + 1) & 3; // UNUSED: nothing reads it
    noise_color.r = (u8)(look.brightness * 150.0f) + (RS_randInt() & 15);
    noise_color.g = (u8)(look.brightness * 150.0f) + (RS_randInt() & 15);
    noise_color.b = (u8)(look.brightness * 150.0f) + (RS_randInt() & 15);
    noise_color.a = RS_randInt() & 31;
    RS_mtxFromTranslation(noise_matrix, -0.5f, -0.5f, -0.5f);
    // The part of the noise's texture that is shown: around its middle, at most 0.32 of it, another width and height for each frame.
    float width = RS_randByte() * (0.4f * 0.8f / 255.0f);
    RS_mtxScaleAxes(noise_matrix, width, RS_randByte() * (0.4f * 0.8f / 255.0f), 1.0f);
    fn_8003ED90(noise_matrix, 0.5f, 0.5f, 0.5f);
    light_color.r = 255;
    light_color.g = 255;
    light_color.b = 255;
    light_color.a = 255 - noise_color.a;

    // UNUSED: RS_draw does not use flash_color, so the flash can't be seen.
    if (look.flash == 0.0f) {
        if ((RS_randInt() & 0xfff) < 128)
            look.flash_speed = 2.0f;
    } else if (look.flash_speed != 0.0f) {
        if (look.flash_speed > 0.0f) {
            look.flash += frame_seconds * look.flash_speed;
            if (look.flash >= 1.0f) {
                look.flash = 1.0f;
                look.flash_speed = -0.5f;
            }
        } else {
            look.flash += frame_seconds * look.flash_speed;
            if (look.flash <= 0.0f) {
                look.flash = 0.0f;
                look.flash_speed = 0.0f;
            }
        }
    }
    flash_color.r = (u8)(look.flash * 200.0f);
    flash_color.g = (u8)(look.flash * 255.0f);
    flash_color.b = (u8)(look.flash * 200.0f);

    look.zoom_time -= frame_seconds;
    if (look.zoom_time <= 0.0f) {
        look.zoom_time = RS_randByte() * (0.25f / 255.0f) + 0.25f;
        if ((RS_randInt() & 0xff) < 160) {
            look.next_zoom = 1.0f;
            look.zoom_time *= 1.6f;
        } else {
            look.next_zoom = 1.0f - RS_randByte() * (0.5f / 255.0f);
        }
    }
    if (look.zoom != look.next_zoom) {
        if (look.zoom < look.next_zoom) {
            look.zoom += frame_seconds * 0.5f;
            if (look.zoom > look.next_zoom)
                look.zoom = look.next_zoom;
        } else {
            look.zoom -= frame_seconds * 0.5f;
            if (look.zoom < look.next_zoom)
                look.zoom = look.next_zoom;
        }
    }

    this->points = point_buffers[buffer];
    this->colors = color_buffers[buffer];
    float opacity = look.opacity * strength;
    u8 alpha = (u8)(opacity * 255.0f);
    Vec3 *points = PANEL_CACHE->points;
    Color *colors = PANEL_CACHE->colors;
    int i = 0;
    LCQueueWait(0);
    float y = 1.0f;
    for (int row = PANEL_ROWS; row; row--) {
        float x = 0.0f;
        for (int column = PANEL_COLUMNS; column; column--) {
            points[i].u.values[0] = (RS_randByte() * (0.015f / 255.0f) - 0.0125f) * 0.75f + x;
            points[i].u.values[1] = (RS_randByte() * (0.015f / 255.0f) - 0.0125f) * 0.75f + y;
            points[i].u.values[2] = 0.0f;
            // Only the alpha is drawn.
            colors[i].r = (u8)((float)noise_color.a * opacity);
            colors[i].a = alpha;
            colors[i].g = 255;
            colors[i].b = 255;
            x += 1.0f / (PANEL_COLUMNS - 1);
            i++;
        }
        y -= 1.0f / (PANEL_ROWS - 1);
    }
    LCStoreBlocks(this->points, PANEL_CACHE->points, sizeof(PANEL_CACHE->points) / CACHE_BLOCK_SIZE);
    LCStoreBlocks(this->colors, PANEL_CACHE->colors, sizeof(PANEL_CACHE->colors) / CACHE_BLOCK_SIZE);
    buffer = (buffer + 1) % 4;
}

// Draws a picture of the projector in the level selection: a part of a movie that has the pictures of all levels next to each other. The
// movie's three textures (brightness and two for the color) are put together, with noise over them. While the movie has no picture yet, all is noise.
void FElevelSelectProjectorPanel::RS_draw(int mode)
{
    ViewCamera *camera = current_view->camera;
    if (picture == -1 || video == -1 || mode != DRAW_SEE_THROUGH)
        return;

    Matrix34 view_matrix;
    Matrix34 matrix;
    Matrix34 object_matrix;
    Matrix34 color_matrix;
    Matrix34 brightness_matrix;
    int has_picture;
    if (!has_textures) {
        has_picture = has_textures = RS_vidManagerGetTextures(video, &textures[0], &textures[1], &textures[2]);
    } else {
        has_picture = RS_vidManagerUpdateTextures(video, &textures[0], &textures[1], &textures[2]);
    }
    if (has_picture) {
        fn_7F63A210(&textures[0], 0);
        fn_7F63A210(&textures[1], 1);
        fn_7F63A210(&textures[2], 2);
        Vec2 size;
        Vec2 shown;
        RS_vidManagerGetTextureSize(video, &size.values[0], &size.values[1]);
        RS_vidManagerGetShownSize(video, &shown.values[0], &shown.values[1]);
        shown.values[0] = shown.values[0] / size.values[0] / (float)video_columns;
        shown.values[1] = shown.values[1] / size.values[1] / (float)video_rows;
        RS_mtxFromScaleFactors(color_matrix, shown.values[0], shown.values[1], 1.0f);
        fn_8003ED90(color_matrix, (unsigned int)picture % video_columns * shown.values[0],
                    (unsigned int)picture / video_columns * shown.values[1], 0.0f);
        float x = (unsigned int)picture % video_columns * shown.values[0] + shown.values[0] * 0.5f;
        float y = (unsigned int)picture / video_columns * shown.values[1] + shown.values[1] * 0.5f;
        RS_mtxFromTranslation(brightness_matrix, -x, -y, 0.0f);
        RS_mtxScaleAxes(brightness_matrix, look.zoom, look.zoom, 1.0f);
        fn_8003ED90(brightness_matrix, x, y, 0.0f);
    } else {
        ScreenImage *noise = &screen_noise_image;
        fn_7F63A210(noise, 0);
        fn_7F63A210(noise, 1);
        fn_7F63A210(noise, 2);
        RS_mtxIdentity(color_matrix);
        RS_mtxIdentity(brightness_matrix);
    }

    // The panel is 1.6 wide and 1.2 high, and turns around a place that is 2.5 away from it.
    LCQueueWait(0);
    RS_shadingResetMaterial(shading_state);
    RS_mtxFromTranslation(matrix, -0.5f, -0.5f, 0.0f);
    RS_mtxScaleAxes(matrix, 1.6f, 1.2f, 1.0f);
    fn_8003ED90(matrix, 0.0f, 0.0f, 2.5f);
    RS_mtxRotY(matrix, angles.values[0]);
    RS_mtxRotX(matrix, angles.values[1]);
    fn_8003ED90(matrix, position.values[0], position.values[1], -2.4f);
    RS_mtxScaleAxes(matrix, this->size.values[0], this->size.values[1], 1.0f);
    if (!is_flat) {
        // It turns to the camera.
        Transform &transform = RS_changeTransform();
        Vec3 way;
        way.RS_setDifference(camera->draw_position, this->transform.position);
        way.u.values[1] = 0.0f;
        if (RS_vec3Normalize(&way) != 0.0f) {
            transform.rotation[2].RS_setNegative(way);
            RS_vec3Cross(&transform.rotation[0], &transform.rotation[2], &transform.rotation[1]);
            RS_vec3Normalize(&transform.rotation[0]);
        }
        RS_applyTransform();
    }
    Mtx43ToMtxScaled(&this->transform, object_matrix);
    PSMTXConcat(view_matrix, object_matrix, matrix);
    PSMTXConcat(view_matrix, camera->view_matrix[0], view_matrix);
    GXSetCurrentMtx(POSITION_MATRIX_0);

    // The colors of the movie: brightness and the two halves of the color become red, green and blue.
    fn_7F63B978(0, 1, 1, CHANNEL_NONE);
    fn_7F63B464(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_C0);
    fn_7F63B4EC(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 0, GX_TEVPREV);
    fn_7F63B4A8(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_A0);
    fn_7F63B554(0, GX_TEV_SUB, BIAS_NONE, SCALE_BY_1, 0, GX_TEVPREV);
    fn_7F63B728(0, COLOR_CONSTANT_K0);
    fn_7F63B784(0, ALPHA_CONSTANT_K0_A);
    fn_7F63B978(1, 2, 2, CHANNEL_NONE);
    fn_7F63B464(1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
    fn_7F63B4EC(1, GX_TEV_ADD, BIAS_NONE, SCALE_BY_2, 0, GX_TEVPREV);
    fn_7F63B4A8(1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV);
    fn_7F63B554(1, GX_TEV_SUB, BIAS_NONE, SCALE_BY_1, 0, GX_TEVPREV);
    fn_7F63B728(1, COLOR_CONSTANT_K1);
    fn_7F63B784(1, ALPHA_CONSTANT_K1_A);
    fn_7F63B978(2, 0, 0, CHANNEL_NONE);
    fn_7F63B464(2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_ONE, GX_CC_CPREV);
    fn_7F63B4EC(2, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    fn_7F63B4A8(2, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    fn_7F63B554(2, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    fn_7F63B978(3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    fn_7F63B464(3, GX_CC_APREV, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO);
    fn_7F63B4EC(3, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    fn_7F63B4A8(3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    fn_7F63B554(3, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    fn_7F63B728(3, COLOR_CONSTANT_K2);
    SignedColor bias = {-90, 0, -114, 135};
    fn_7F63B638(GX_TEVREG0, bias);
    RS_constantColorSetRgba(0, 0, 0, 226, 88);
    RS_constantColorSetRgba(1, 179, 0, 0, 182);
    RS_constantColorSetRgba(2, 255, 0, 255, 128);

    // Then the noise, and the alpha of the points.
    GXSetTevColor(GX_TEVREG1, noise_color);
    fn_7F63B464(4, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C1, GX_CC_CPREV);
    fn_7F63B4EC(4, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    fn_7F63B4A8(4, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    fn_7F63B554(4, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    fn_7F63B978(4, 3, 3, CHANNEL_BOTH_0);
    fn_7F63B464(5, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
    fn_7F63B4EC(5, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    fn_7F63B4A8(5, GX_CA_ZERO, GX_CA_A2, GX_CA_RASA, GX_CA_APREV);
    fn_7F63B554(5, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    fn_7F63B978(5, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    GXSetChanAmbColor(CHANNEL_BOTH_0, light_color);
    fn_7F63965C(CHANNEL_BOTH_0, 1, COLOR_OF_REGISTER, COLOR_OF_VERTEX, 0, DIFFUSE_CLAMPED, FALLOFF_SPOT);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    GXSetZMode(1, PASSES_IF_LESS_OR_EQUAL, 0);
    GXSetZCompLoc(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_2, 0, SECOND_MATRIX_NONE);
    GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_2, 0, SECOND_MATRIX_NONE);
    GXSetTexCoordGen2(2, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_2, 0, SECOND_MATRIX_18);
    GXLoadTexMtxImm(brightness_matrix, SECOND_MATRIX_18, MATRIX_IS_3X4);
    GXLoadTexMtxImm(color_matrix, TEXTURE_MATRIX_2, MATRIX_IS_2X4);
    GXSetTexCoordGen2(3, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);
    GXLoadTexMtxImm(noise_matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);
    GXSetNumChans(1);
    if (alpha_image) { // it lies over all nine panels together: this one gets its part of it
        Matrix34 alpha_matrix;
        RS_mtxFromTranslation(alpha_matrix, place.values[0] + -0.5f, place.values[1] + -0.5f, 0.0f);
        RS_mtxScaleAxes(alpha_matrix, alpha_scale.values[0], alpha_scale.values[1], 1.0f);
        fn_8003ED90(alpha_matrix, 0.5f, 0.5f, 0.0f);
        GXLoadTexMtxImm(alpha_matrix, TEXTURE_MATRIX_1, MATRIX_IS_2X4);
        fn_7F63B978(6, 4, 4, CHANNEL_NONE);
        GXSetTexCoordGen2(4, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_1, 0, SECOND_MATRIX_NONE);
        fn_7F63A210(alpha_image, 4);
        setTevColor(6, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        setTevAlpha(6, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        GXSetNumTevStages(7);
        GXSetNumTexGens(5);
    } else {
        GXSetNumTevStages(6);
        GXSetNumTexGens(4);
    }

    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_AS_INDEX_16);
    GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_AS_INDEX_16);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_COLOR_0, COLOR_WITH_ALPHA, COLOR_AS_RGBA8, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
    fn_7F637410(ATTRIBUTE_POSITION, points, sizeof(Vec3));
    fn_7F637410(ATTRIBUTE_COLOR_0, colors, sizeof(Color));
    fn_7F63749C();
    GXSetCullMode(HIDE_NO_SIDES);
    fn_7F63A210(&screen_noise_image, 3);
    GXLoadPosMtxImm(view_matrix, POSITION_MATRIX_0);
    Color color;
    color.a = 150;
    GXSetTevColor(GX_TEVREG2, color);
    GXSetClipMode(CLIPPING_ON);
    GXCallDisplayList(panel_draw_commands, panel_draw_commands_size);
    // Back to what everything else expects.
    fn_7F63B728(0, COLOR_CONSTANT_1);
    fn_7F63B784(0, ALPHA_CONSTANT_1);
    fn_7F63B728(1, COLOR_CONSTANT_1);
    fn_7F63B784(1, ALPHA_CONSTANT_1);
    fn_7F63B728(3, COLOR_CONSTANT_1);
}

// Makes what all pictures of the projector share, unless that has been done: the commands that draw a grid of 16 times 12 points, and the noise.
// The commands have the numbers of the points and their places in the textures; the points themselves are those that RS_draw sets.
void FElevelSelectProjectorPanel::RS_initShared()
{
    if (!panel_draw_commands) {
        panel_draw_commands = RS_memAlloc(PANEL_COMMANDS_SIZE, 6);
        DCInvalidateRange(panel_draw_commands, PANEL_COMMANDS_SIZE);
        fn_7F63C184(panel_draw_commands, PANEL_COMMANDS_SIZE);
        fn_7F637858();
        float y = 0.0f;
        for (unsigned int row = 0; row < PANEL_ROWS - 1; row++) {
            GXBegin(PRIMITIVE_TRIANGLE_STRIP, 0, PANEL_COLUMNS * 2);
            float x = 0.0f;
            for (unsigned int column = 0; column < PANEL_COLUMNS; column++) {
                RS_writeIndex(row * PANEL_COLUMNS + PANEL_COLUMNS + column); // the point and its color
                RS_writeIndex(row * PANEL_COLUMNS + PANEL_COLUMNS + column);
                RS_writeFlatPosition(x, y + 1.0f / (PANEL_ROWS - 1)); // the place in the textures
                RS_writeIndex(row * PANEL_COLUMNS + column);
                RS_writeIndex(row * PANEL_COLUMNS + column);
                RS_writeFlatPosition(x, y);
                x += 1.0f / (PANEL_COLUMNS - 1);
            }
            y += 1.0f / (PANEL_ROWS - 1);
        }
        panel_draw_commands_size = fn_7F63C24C();
        screen_noise_image.RS_init("ScreenNoise", 1);
    }
}

// Frees what the projector of the level selection has: what its panels share, and its map.
void FElevelSelectProjector__RS_free(FElevelSelectProjector *projector)
{
    projector->RS_free();
}

// The movie with the pictures of the levels is gone: the projector and its panels forget it.
void FElevelSelectProjector__RS_forgetVideo(FElevelSelectProjector *projector)
{
    projector->RS_forgetVideo();
}

// Makes an empty map of so many levels for the projector. The old one is freed.
void FElevelSelectProjector::RS_setMapSize(int column_count, int row_count)
{
    if (cells)
        RS_memFree(cells);
    cells = 0;
    this->column_count = column_count;
    if (column_count) {
        this->row_count = row_count;
        if (row_count) {
            cells = (ProjectorCell *)RS_memAlloc(column_count * row_count * sizeof(ProjectorCell), 0);
            for (int i = 0; i < this->column_count * this->row_count; i++) {
                cells[i].level = 255;
                cells[i].picture = 255;
            }
        }
    }
}

// The projector shows a place of its map at once.
void FElevelSelectProjector__RS_showAt(FElevelSelectProjector *projector, int column, int row)
{
    projector->next_count = 0;
    projector->progress = 1.0f;
    projector->from_column = column;
    projector->from_row = row;
    projector->column = column;
    projector->row = row;
}

// The projector shows the place of a level at once.
void FElevelSelectProjector::RS_showLevel(int level)
{
    for (int row = 0; row < row_count; row++) {
        for (int column = 0; column < column_count; column++) {
            if (cells[row * column_count + column].level == level) {
                RS_showAt((unsigned char)column, (unsigned char)row);
                return;
            }
        }
    }
}

// Puts a level on the projector's map.
void FElevelSelectProjector::RS_setMapLevel(int column, int row, int level, int picture)
{
    ProjectorCell *cell = &cells[column + row * column_count];
    cell->level = level;
    cell->picture = picture;
}

// The projector goes on to another place, so many columns and rows from the one where it will be. While it is on its way only one more can wait.
// Returns 0 if it can't.
int FElevelSelectProjector::RS_moveBy(int columns, int rows)
{
    if (next_count > 1)
        return false;
    int column;
    int row;
    RS_getLastPlace(&column, &row);
    column += columns;
    row += rows;
    if (column < 0 || column >= column_count)
        return false;
    if (row < 0 || row >= row_count)
        return false;
    if (cells[column + row * column_count].level == 255)
        return false;
    next_columns[next_count] = column;
    next_rows[next_count] = row;
    if (next_count == 0)
        progress = 0.0f;
    next_count++;
    return true;
}

// The projector goes to a place of its map; -1 stands for the column or row that it has. While it is on its way only one more can wait. Returns 0 if it
// can't.
int FElevelSelectProjector::RS_moveTo(int column, int row)
{
    if (next_count > 1)
        return false;
    int next_column;
    int next_row;
    RS_getLastPlace(&next_column, &next_row);
    if (column >= 0)
        next_column = column < column_count ? column : column_count - 1;
    if (row >= 0)
        next_row = row < row_count ? row : row_count - 1;
    next_columns[next_count] = next_column;
    next_rows[next_count] = next_row;
    if (next_count == 0)
        progress = 0.0f;
    next_count++;
    return true;
}

// The level that the projector shows, or with at_next the one that it will show; -1: none.
int FElevelSelectProjector::RS_getLevel(int at_next)
{
    int column;
    int row;
    if (at_next) {
        RS_getLastPlace(&column, &row);
        column -= from_column;
        row -= from_row;
    } else {
        column = row = 0;
    }
    return RS_getLevelNear(column, row);
}

// The place that the projector shows, or with at_next the one that it will show.
void FElevelSelectProjector::RS_getPlace(int *column, int *row, int at_next)
{
    if (at_next) {
        RS_getLastPlace(column, row);
    } else {
        *column = from_column;
        *row = from_row;
    }
}

// Where a level is on the projector's map. Returns 0 if it isn't there.
int FElevelSelectProjector::RS_findLevel(int level, int *column, int *row)
{
    for (int i = 0; i < row_count; i++) {
        for (int j = 0; j < column_count; j++) {
            if (cells[i * column_count + j].level == level) {
                *column = j;
                *row = i;
                return true;
            }
        }
    }
    return false;
}

// One of the nine pictures that the projector shows.
FElevelSelectProjectorPanel *FElevelSelectProjector::RS_getPanel(int column, int row)
{
    return (FElevelSelectProjectorPanel *)RS_handleToObject(panels[row][column]);
}

// Which level is so many columns and rows from the one that the projector shows.
int FElevelSelectProjector::RS_getLevelNear(int columns, int rows)
{
    int column = from_column + columns;
    int row = from_row + rows;
    if (column < 0 || column >= column_count || row < 0 || row >= row_count)
        return -1;
    int level = cells[column + row * column_count].level;
    if (level == 255)
        return -1;
    return level;
}

// Whether a level can be chosen: it is open, or a bonus level that can be bought.
int FElevelSelectProjector::RS_canGoToLevel(int level)
{
    if (level >= 0) {
        if (!RS_profileIsLevelLocked(&current_saved_game, current_saved_game.profile, level))
            return true;
        if (RS_profileCanSeeLevel(&current_saved_game, current_saved_game.profile, level) && RS_levelIsForSale(level))
            return true;
    }
    return false;
}

// Whether a level can be played: not if it is a bonus level that has to be bought first.
int FElevelSelectProjector::RS_canPlayLevel(int level)
{
    if (RS_levelIsForSale(level) && RS_profileIsLevelLocked(&current_saved_game, current_saved_game.profile, level))
        return false;
    return true;
}

// Draws the pictures of the projector.
void FElevelSelectProjector::RS_draw()
{
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++)
            RS_handleToObject(panels[row][column])->RS_draw(DRAW_SEE_THROUGH);
    }
}

// Where the projector will be when it has gone all its ways.
void FElevelSelectProjector::RS_getLastPlace(int *column, int *row)
{
    if (next_count <= 0) {
        *column = from_column;
        *row = from_row;
    } else {
        *column = next_columns[next_count - 1];
        *row = next_rows[next_count - 1];
    }
}

// The projector for one player is no longer needed: frees what it has and deletes it.
void FElevelSelectPrRing::RS_delete()
{
    RS_gameObjSetModel(this, 0);
    RS_free();
    delete this;
}

// Frees what the projector for one player has: the grid of its panels, its map and its light.
void FElevelSelectPrRing::RS_free()
{
    RS_projector().RS_free();
    if (projector_light_set) {
        RS_lightSetFree(projector_light_set);
        projector_light_set = 0;
    }
}

// Draws the ring of the projector for one player, in its own light, which is twice as bright as that of the level.
void FElevelSelectPrRing::RS_draw(int mode)
{
    switch (mode) {
    case DRAW_LIGHTS: {
        LightColor color;
        color.red = current_game->light_color.r * 2;
        color.green = current_game->light_color.g * 2;
        color.blue = current_game->light_color.b * 2;
        color.alpha = current_game->light_color.a * 2;
        RS_lightSetSetAmbientColor(projector_light_set, (const LightColor *)&current_game->ambient_color);
        RS_lightAddDirectional(projector_light_set, 1, &color, &light_direction, 255);
        break;
    }
    case DRAW_NORMAL:
        RS_lightSetUse(projector_light_set);
        RS_objectDrawModel(*this, 1, model_handle);
        RS_lightSetUse(1);
        break;
    default:
        RS_objectDrawModel(*this, mode, model_handle);
        break;
    }
}

// Sets where the light of the projector for one player comes from.
void FElevelSelectPrRing::RS_setLightDirection(float x, float y)
{
    LightAngles angles;
    angles.x = x;
    angles.y = y;
    RS_lightAnglesToDirection(&light_direction, &angles);
}

// The movie with the pictures of the levels is gone: the projector for one player and its panels forget it.
void FElevelSelectPrRing::RS_forgetVideo()
{
    RS_projector().RS_forgetVideo();
}

// The panel is no longer needed: frees its points and their colors and deletes it.
void FElevelSelectProjectorPanel::RS_delete()
{
    unsigned int i;
    if (has_textures) {
        for (i = 0; i < 3; i++)
            RS_textureCacheInvalidateTexture(&textures[i]);
    }
    LCQueueWait(0);
    for (i = 0; i < 4; i++) {
        RS_memFree(point_buffers[i]);
        RS_memFree(color_buffers[i]);
    }
    delete this;
}

// Sets the place of a panel of the projector, counted in panels from the middle: where it is if they lie flat, or its angles around the projector.
void FElevelSelectProjectorPanel::RS_setPlace(float x, float y)
{
    place.RS_set(x, y);
    if (!is_flat) {
        angles.values[0] = place.values[0] * 39.0f;
        angles.values[1] = place.values[1] * 27.0f;
    } else {
        position.values[0] = place.values[0] * 1.61f;
        position.values[1] = place.values[1] * -1.21f;
    }
}

// Frees what all pictures of the projector share.
void FElevelSelectProjectorPanel::RS_freeShared()
{
    if (panel_draw_commands) {
        RS_imageFree(&screen_noise_image);
        RS_memFree(panel_draw_commands);
        panel_draw_commands = 0;
    }
}

// A picture of the projector before its first frame.
PanelLook::PanelLook()
{
    opacity = 1.0f;
    next_brightness = 0.0f;
    brightness = 0.0f;
    brightness_time = 0.0f;
    frame = 0;
    flash = 0.0f;
    flash_speed = 0.0f;
    next_zoom = 0.0f;
    zoom = 0.0f;
    zoom_time = 0.0f;
}
