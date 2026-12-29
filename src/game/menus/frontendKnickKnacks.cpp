#include "audio/events.h"
#include "globals.h"
#include "graphics/side_pictures.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics/viewport_effects.h"
#include "graphics_library.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "menus/frontend.h"
#include "menus/menu_drawing.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "shading/texts.h"
#include "shading/texture_priority.h"
#include "weapons/laser.h"

#define RADIANS(degrees) ((degrees) * 0.017453292f)

// For FrontendStrip, in radians: how fast it turns at most, how much faster it gets in a second, and the angle that each of its pictures takes of the wheel.
#define MOST_SPEED RADIANS(180.0f)
#define SPEED_STEP RADIANS(400.0)
#define PICTURE_ANGLE RADIANS(30.0f)
#define HALF_PICTURE_ANGLE RADIANS(15.0f)
#define STRIP_RADIUS 30.0f // of that wheel

// Main menu: gets ready to draw flat pictures of one texture. It only gives the shape: its alpha is multiplied with that of GX_TEVREG0, which also has the color.
void RS_frontendPrepareFlatPictures()
{
    RS_shadingResetMaterial(shading_state);
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXSetNumChans(0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    fn_7F63B978(0, 0, 0, CHANNEL_BOTH_0);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B464(0, GX_CC_ZERO, GX_CC_ONE, GX_CC_C0, GX_CC_ZERO);
    fn_7F63B4EC(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    fn_7F63B4A8(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
    fn_7F63B554(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(HIDE_NO_SIDES);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY); // a place on the screen
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY); // a place in the texture
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
}

// Main menu: draws the light that runs along a line when it is chosen, 300 pixels long.
void FrontendCoreImpl::FrontendStreak::RS_draw()
{
    if (is_on == 1) {
        RS_shadingResetMaterial(shading_state);
        GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
        GXSetNumChans(0);
        GXSetNumTevStages(1);
        GXSetNumTexGens(1);
        fn_7F63B978(0, 0, 0, CHANNEL_NONE);
        fn_7F63A210(&picture.texture, 0);
        GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
        fn_7F63B464(0, GX_CC_ZERO, GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO);
        fn_7F63B4EC(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
        fn_7F63B4A8(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
        fn_7F63B554(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
        GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, LOGIC_BLACK);
        GXSetZMode(0, PASSES_ALWAYS, 0);
        GXSetZCompLoc(1);
        GXSetCullMode(HIDE_NO_SIDES);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY); // a place on the screen
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY); // a place in the texture
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);

        float half_length = 150.0f;
        float half_height = 5.0f;
        float left;
        float right;

        if (!is_from_left) {
            left = x - half_length;
            right = x + half_length;
        } else {
            right = x - half_length;
            left = x + half_length;
        }

        float bottom = y - half_height;
        float top = y + half_height;

        GXSetClipMode(CLIPPING_ON);
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writeFlatPosition(left, bottom);
        RS_writeTexCoordFloat(0.0f, 0.0f);
        RS_writeFlatPosition(right, bottom);
        RS_writeTexCoordFloat(1.0f, 0.0f);
        RS_writeFlatPosition(right, top);
        RS_writeTexCoordFloat(1.0f, 1.0f);
        RS_writeFlatPosition(left, top);
        RS_writeTexCoordFloat(0.0f, 1.0f);
    }
}

// How much it is in a second if it is this much in each frame.
static inline float RS_perSecond(float amount)
{
    return game_frame_rate * amount;
}

// Main menu: turns the wheel with letters for one frame. It gets smaller while it appears and larger while it goes away. While left or right is held it turns,
// else it goes on to the next letter. directions: PAD_BUTTON_LEFT and PAD_BUTTON_RIGHT, which are WHEEL_BACK and WHEEL_ON.
void FrontendCoreImpl::FrontendOverlay::RS_update(unsigned char directions)
{
    if (!is_ready)
        directions = 0;

    float step = RADIANS(360.0f) / WHEEL_LETTER_COUNT;

    if (is_on == 1) {
        if (opacity < 255.0f) {
            opacity += frame_seconds * RS_perSecond(4.0f);
            if (opacity > 255.0f)
                opacity = 255.0f;
        }

        float last_radius = state == 2 ? 22.0f : 20.0f;

        if (radius > last_radius) {
            radius -= frame_seconds * RS_perSecond(3.0f);
            if (radius < last_radius)
                radius = last_radius;
        }
        if (directions & WHEEL_ON) {
            if (angle_speed > -RADIANS(120.0f)) {
                angle_speed -= frame_seconds * RADIANS(240.0f);
                if (angle_speed < -RADIANS(120.0f))
                    angle_speed = -RADIANS(120.0f);
            }
        } else if (directions & WHEEL_BACK) {
            if (angle_speed < RADIANS(120.0f)) {
                angle_speed += frame_seconds * RADIANS(240.0f);
                if (angle_speed > RADIANS(120.0f))
                    angle_speed = RADIANS(120.0f);
            }
        } else {
            float way = (int)(angle / step); // to the next letter, or the one before

            if (angle_speed > 0.0f)
                way += 1.0f;
            way = way * step - angle;

            float speed = way * (RADIANS(120.0f) / step);

            if (RS_abs(angle_speed) < 0.001f)
                speed = 0.0f;
            angle_speed = speed;
        }
    } else {
        if (opacity <= 0.0f)
            return;
        opacity -= frame_seconds * RS_perSecond(4.0f);
        if (opacity < 0.0f)
            opacity = 0.0f;
        if (angle_speed < RADIANS(120.0f)) {
            angle_speed += frame_seconds * RADIANS(240.0f);
            if (angle_speed > RADIANS(120.0f))
                angle_speed = RADIANS(120.0f);
        }
        radius += frame_seconds * RS_perSecond(3.0f);
    }

    this->directions = directions;
    angle += angle_speed * frame_seconds;
    if (angle >= RADIANS(360.0f))
        angle -= RADIANS(360.0f);
    else if (angle < 0.0f)
        angle += RADIANS(360.0f);
    // step * 0.5f is only about 0.11 letters, so it doesn't change halfway between two letters, but when one of them is nearly in front.
    letter = WHEEL_LETTER_COUNT - (int)(angle / step + step * 0.5f);
    if (letter > WHEEL_LETTER_COUNT - 1)
        letter -= WHEEL_LETTER_COUNT;
    if (last_letter != letter) {
        if (is_on == 1) {
            has_clicked = 1;
            RS_eventPlay("frontend_wheel");
        }
        last_letter = letter;
    }
    for (int i = 0; i < WHEEL_LETTER_COUNT; i++) {
        letters[i].angle += letters[i].angle_speed * frame_seconds;
        if (letters[i].angle >= RADIANS(360.0f))
            letters[i].angle -= RADIANS(360.0f);
        // The chosen letter turns around itself faster and faster; the others finish their turn, slower and slower.
        if (i == letter && !(directions & (WHEEL_BACK | WHEEL_ON)) && is_ready) {
            if (letters[i].angle_speed < RADIANS(360.0f)) {
                letters[i].angle_speed += frame_seconds * RADIANS(960.0f);
                if (letters[i].angle_speed > RADIANS(360.0f))
                    letters[i].angle_speed = RADIANS(360.0f);
            }
        } else {
            float way = RADIANS(360.0f) - letters[i].angle;

            if (way == RADIANS(360.0f))
                way = 0.0f;
            letters[i].angle_speed = way * 2.0f;
        }
    }
}

// Main menu: draws the wheel with letters: all of them around an axis, those behind it darker. The chosen one has the color of the first text. In the
// states 3 and 4 it is drawn through a small viewport, which is one for each player.
void FrontendCoreImpl::FrontendOverlay::RS_draw(int, TextImage *texts, Viewport **viewports)
{
    if (opacity == 0.0f)
        return;

    int player;

    if (state == 3)
        player = 0;
    else if (state == 4)
        player = 1;
    else
        player = -1;
    if (player != -1) {
        ViewCamera *camera = current_view->camera;
        Viewport *screen = current_view->viewport;

        if (!viewports[player]) {
            viewports[player] = new Viewport;
            RS_viewportCopy(viewports[player], screen);
            if (player == 0)
                RS_viewportSetRect(viewports[0], 0, 50, 160, 120, 0);
            else
                RS_viewportSetRect(viewports[player], 360, 360, 160, 120, 0);
        }
        RS_viewportPushProjection(viewports[player], camera->projection, 0, 1);
        if (!RS_viewportPush(viewports[player], screen->last_strip, 0)) {
            RS_viewportPop(viewports[player]);
            RS_viewportPopProjection(viewports[player], 1);
            return;
        }
    }

    RS_shadingResetMaterial(shading_state);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXSetNumChans(0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63A210(font->texture, 0);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B464(0, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO);
    fn_7F63B4EC(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    fn_7F63B4A8(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
    fn_7F63B554(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0); // the next line replaces it
    GXSetAlphaCompare(PASSES_IF_GREATER, 0, ALPHA_TESTS_BOTH, PASSES_IF_GREATER, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    GXSetZMode(1, PASSES_IF_LESS, 1);
    GXSetZCompLoc(0);
    GXSetCullMode(HIDE_NO_SIDES);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_U16, 10);

    float center_x;
    float center_y;
    float center_z;

    if (state == 2) {
        center_x = 16.0f;
        center_y = 0.0f;
        center_z = -139.0f;
    } else if (state == 0) {
        center_x = -19.3f;
        center_y = 0.0f;
        center_z = -139.0f;
    } else if (state == 1) {
        center_x = 19.3f;
        center_y = 0.0f;
        center_z = -139.0f;
    } else {
        center_x = 0.0f;
        center_y = 0.0f;
        center_z = -84.8f;
    }

    Color color;
    Color behind; // these two: the most light of a letter that shows its back and of one that shows its front
    Color before;

    color.a = (unsigned char)opacity;
    behind.r = 96;
    behind.g = 16;
    behind.b = 16;
    before.r = 122;
    before.g = 178;
    before.b = 255;
    fn_7F639E64(font->texture); // UNUSED: neither the width nor the height is read
    fn_7F639E74(font->texture);

    int number = letter + 7;

    if (number > WHEEL_LETTER_COUNT - 1)
        number = letter - (WHEEL_LETTER_COUNT - 7);
    for (int i = 0; i < WHEEL_LETTER_COUNT; i++) {
        float place_angle = number * (RADIANS(360.0f) / WHEEL_LETTER_COUNT) + angle;

        // A wheel that stands beside the middle of the screen is turned a little towards it.
        if (state == 2)
            place_angle += RADIANS(-5.0f);
        else if (state == 0)
            place_angle += RADIANS(13.0f);
        else if (state == 1)
            place_angle -= RADIANS(13.0f);

        Vec3 place;
        Matrix34 matrix;
        unsigned short corners[4][2]; // of the letter, in the texture

        float side = sinf(place_angle) * 0.8f;

        place.u.values[0] = radius * side + center_x;
        place.u.values[1] = center_y;

        float depth = radius * 2.0f;

        place.u.values[2] = depth * cosf(place_angle) + center_z;
        place_angle += letters[number].angle;
        RS_mtxFromScale(matrix, 1.4f);
        RS_mtxRotYRad(matrix, place_angle);
        RS_mtxTranslate(matrix, &place);
        RS_fontGetLetterCorners(font, RS_letterAt(number), corners[0]);

        float light = cosf(place_angle);

        if (number == letter && is_ready) {
            unsigned char alpha; // UNUSED: the wheel has an opacity of its own

            RS_textImageGetColor(texts, 0, &color.r, &color.g, &color.b, &alpha);
            if (light < 0.0f)
                light *= -0.5f;
            color.r = (unsigned char)(color.r * light);
            color.g = (unsigned char)(color.g * light);
            color.b = (unsigned char)(color.b * light);
        } else if (light < 0.0f) {
            light = -light;
            color.r = (unsigned char)(behind.r * light);
            color.g = (unsigned char)(behind.g * light);
            color.b = (unsigned char)(behind.b * light);
        } else {
            color.r = (unsigned char)(before.r * light);
            color.g = (unsigned char)(before.g * light);
            color.b = (unsigned char)(before.b * light);
        }

        float half_width = (corners[1][0] - corners[0][0]) * 0.04f;

        GXSetTevColor(GX_TEVREG0, color);
        GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writePosition(-half_width, 1.0f, 0.0f);
        RS_writeShortTexCoord(corners[0][0], corners[0][1]);
        RS_writePosition(half_width, 1.0f, 0.0f);
        RS_writeShortTexCoord(corners[1][0], corners[1][1]);
        RS_writePosition(half_width, -1.0f, 0.0f);
        RS_writeShortTexCoord(corners[2][0], corners[2][1]);
        RS_writePosition(-half_width, -1.0f, 0.0f);
        RS_writeShortTexCoord(corners[3][0], corners[3][1]);
        if (number++ == WHEEL_LETTER_COUNT - 1)
            number = 0;
    }
    GXSetZCompLoc(1);
    if (player != -1) {
        RS_viewportPop(viewports[player]);
        RS_viewportPopProjection(viewports[player], 1);
    }
}

// Main menu: a new blueprint for the background, without pictures.
FrontendCoreImpl::FrontendArcs::FrontendArcs()
{
    for (int page = 0; page < 2; page++) {
        for (int i = 0; i < ARCS_PER_PAGE; i++) {
            arcs[page][i].picture = ARC_PICTURE_NONE;
            arcs[page][i].u = 0.0f;
            arcs[page][i].v = 0.0f;
            arcs[page][i].u_speed = 0.0f;
            arcs[page][i].v_speed = 0.0f;
            arcs[page][i].part = BACKGROUND_PART_NONE;
            arcs[page][i].opacity = 255.0f;
            arcs[page][i].model = 0;
        }
        page_masks[page] = 0;
        tile_colors[page] = 0;
    }
}

// Main menu: loads the pictures with the lines of the background.
void FrontendCoreImpl::FrontendArcs::RS_load()
{
    const char *names[] = {
        "blueprintTile1",
        "blueprintTile2",
        "blueprintTile3",
        "blueprintTile4",
        "lineworksVersusCraftSelectGoldLeader",
        "lineworksVersusCraftSelectRedLeader",
        "lineworksTitle1",
        "lineworksTitle2",
        "lineworksVersusLevelSelect",
        "lineworksVersusGameSelect",
        "lineworksLanguageSettings",
        "lineworksOptionsMain",
        "lineworksPassCodes1",
        "lineworksPassCodes2",
        "lineworksGameSettings",
        "lineworksVideoSettings1",
        "lineworksVideoSettings2",
        "lineworksSoundSettings",
        "lineworksSpecialFeatures",
        "lineworksRogueLeaders",
        "vsCraftSelectUpArrow",
        "vsCraftSelectDownArrow",
    };
    const char *mask_names[1][2] = {{"blueprintAlphaMaskTitle", "blueprintAlphaMaskTitle2"}};
    int i;

    for (i = 0; i < ARC_PICTURE_COUNT; i++) {
        // Only the tiles are repeated.
        RS_textureInit(&pictures[i], RS_textureFind(names[i], 0), i > ARC_TILE_COUNT - 1);

        float width = RS_textureGetWidth(&pictures[i]);
        float height = RS_textureGetHeight(&pictures[i]);

        picture_scales[i].values[0] = 640.0f / width;
        picture_scales[i].values[1] = 480.0f / height;
    }
    for (i = 0; i < 1; i++) {
        for (int j = 0; j < 2; j++)
            RS_textureInit(&masks[i][j], RS_textureFind(mask_names[i][j], 0), 1);
    }
}

// Main menu: moves the pictures with the lines of the background for one frame: by themselves, or with a part of the background.
void FrontendCoreImpl::FrontendArcs::RS_update()
{
    for (int page = 0; page < 2; page++) {
        for (int i = 0; i < ARCS_PER_PAGE; i++) {
            if (arcs[page][i].part == BACKGROUND_PART_NONE) {
                // BUG: ARC_PICTURE_NONE is behind the end of picture_scales, so without a picture any number is taken.
                arcs[page][i].u += arcs[page][i].u_speed * picture_scales[arcs[page][i].picture].values[0] * frame_seconds;
                if (arcs[page][i].u < 0.0f)
                    arcs[page][i].u += 1.0f;
                else if (arcs[page][i].u >= 1.0f)
                    arcs[page][i].u -= 1.0f;
                arcs[page][i].v += arcs[page][i].v_speed * picture_scales[arcs[page][i].picture].values[1] * frame_seconds;
                if (arcs[page][i].v < 0.0f)
                    arcs[page][i].v += 1.0f;
                else if (arcs[page][i].v >= 1.0f)
                    arcs[page][i].v -= 1.0f;
            } else {
                // From pixels, counted from the upper left corner, to places counted from the middle, with y upwards.
                RS_frontendAnimGetPartMatrix(arcs[page][i].model, arcs[page][i].part, arcs[page][i].matrix);
                arcs[page][i].matrix[0][3] -= 320.0f;
                arcs[page][i].matrix[1][3] = 240.0f - arcs[page][i].matrix[1][3];
            }
        }
    }
}

// Main menu: draws the blueprint of one of the two pages: two tiles that move all over the screen, each through a mask, and up to six drawings.
// The second pass draws it in other colors.
void FrontendCoreImpl::FrontendArcs::RS_drawPass(unsigned char set, int is_second)
{
    if (arcs[set][0].picture != ARC_PICTURE_NONE || arcs[set][2].picture != ARC_PICTURE_NONE) {
        RS_shadingResetMaterial(shading_state);
        GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
        GXSetNumChans(0);
        fn_7F63B978(0, 0, 0, CHANNEL_NONE);
        GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
        GXSetZMode(0, PASSES_ALWAYS, 0);
        GXSetZCompLoc(1);
        GXSetCullMode(HIDE_NO_SIDES);
        GXSetClipMode(CLIPPING_ON);
    }

    if (arcs[set][0].picture != ARC_PICTURE_NONE) {
        Matrix34 matrix;
        Vec3 distance;

        GXSetNumTevStages(2);
        GXSetNumTexGens(2);
        fn_7F63B978(1, 1, 1, CHANNEL_NONE);
        RS_useTexture(pictures[arcs[set][0].picture], 0);
        RS_useTexture(masks[page_masks[set]][0], 1);
        GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);
        GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_1, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
        distance.u.values[0] = arcs[set][0].u;
        distance.u.values[1] = arcs[set][0].v;
        RS_mtxFromPosition(matrix, &distance);
        GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);
        fn_7F63B464(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
        fn_7F63B4EC(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
        fn_7F63B4A8(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
        fn_7F63B554(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
        fn_7F63B464(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        fn_7F63B4EC(1, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
        fn_7F63B4A8(1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
        fn_7F63B554(1, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
        // BUG: this tests the address of the array, not tile_colors[set] as below, so the first tile always has the same colors.
        if (!tile_colors)
            GXSetTevColor(GX_TEVREG0, is_second ? blueprint_bright_tile_glow_color : blueprint_bright_tile_color);
        else
            GXSetTevColor(GX_TEVREG0, is_second ? blueprint_dark_tile_glow_color : blueprint_dark_tile_color);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY); // a place on the screen
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY); // places in the textures
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_1, STORED_DIRECTLY);
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_1, TEXTURE_ST, NUMBER_F32, 0);
        RS_drawTile(set, 0);

        distance.u.values[0] = arcs[set][1].u;
        distance.u.values[1] = arcs[set][1].v;
        RS_mtxFromPosition(matrix, &distance);
        GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);
        RS_useTexture(pictures[arcs[set][1].picture], 0);
        RS_useTexture(masks[page_masks[set]][1], 1);
        if (tile_colors[set] == 1)
            GXSetTevColor(GX_TEVREG0, is_second ? blueprint_bright_tile_glow_color : blueprint_bright_tile_color);
        else
            GXSetTevColor(GX_TEVREG0, is_second ? blueprint_dark_tile_glow_color : blueprint_dark_tile_color);
        RS_drawTile(set, 1);
    }

    Color color;

    if (arcs[set][2].picture != ARC_PICTURE_NONE) {
        if (is_second)
            color = blueprint_picture_glow_color;
        else
            color = blueprint_picture_color;
        GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY); // a place on the screen
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY); // a place in the texture
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
        GXSetNumTevStages(1);
        GXSetNumTexGens(1);
        fn_7F63B464(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        fn_7F63B4EC(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
        fn_7F63B4A8(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
        fn_7F63B554(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
    }
    for (int i = 2; i < ARCS_PER_PAGE; i++) {
        if (arcs[set][i].picture == ARC_PICTURE_NONE)
            continue;
        if (arcs[set][i].part == BACKGROUND_PART_NONE) {
            GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
        } else {
            GXSetCurrentMtx(POSITION_MATRIX_0);
            GXLoadPosMtxImm(arcs[set][i].matrix, POSITION_MATRIX_0);
        }
        GXSetTevColor(GX_TEVREG0, color);
        RS_useTexture(pictures[arcs[set][i].picture], 0);

        float x = 0.0f; // of the middle
        float y = 0.0f;
        float half_width = RS_textureGetWidth(&pictures[arcs[set][i].picture]) * 0.5f;
        float left = x - half_width;
        float half_height = RS_textureGetHeight(&pictures[arcs[set][i].picture]) * 0.5f;
        float right = x + half_width;
        float top = y + half_height;
        float bottom = y - half_height;

        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writeFlatPosition(left, top);
        RS_writeTexCoordFloat(0.0f, 0.0f);
        RS_writeFlatPosition(right, top);
        RS_writeTexCoordFloat(1.0f, 0.0f);
        RS_writeFlatPosition(right, bottom);
        RS_writeTexCoordFloat(1.0f, 1.0f);
        RS_writeFlatPosition(left, bottom);
        RS_writeTexCoordFloat(0.0f, 1.0f);
    }
}

// Main menu: draws a tile of the blueprint over the whole screen. Its texture is repeated in its own size; the mask, which has the second texture
// coordinates, fills the screen.
void FrontendCoreImpl::FrontendArcs::RS_drawTile(unsigned char set, int arc)
{
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writeFlatPosition(-320.0f, 240.0f);
    RS_writeTexCoordFloat(0.0f, 0.0f);
    RS_writeTexCoordFloat(0.0f, 0.0f);
    RS_writeFlatPosition(320.0f, 240.0f);
    RS_writeTexCoordFloat(picture_scales[arcs[set][arc].picture].values[0], 0.0f);
    RS_writeTexCoordFloat(1.0f, 0.0f);
    RS_writeFlatPosition(320.0f, -240.0f);
    RS_writeTexCoordFloat(picture_scales[arcs[set][arc].picture].values[0], picture_scales[arcs[set][arc].picture].values[1]);
    RS_writeTexCoordFloat(1.0f, 1.0f);
    RS_writeFlatPosition(-320.0f, -240.0f);
    RS_writeTexCoordFloat(0.0f, picture_scales[arcs[set][arc].picture].values[1]);
    RS_writeTexCoordFloat(0.0f, 1.0f);
}

// Main menu: the two tiles of the blueprint get a direction at random. The second one is half as fast and goes another way.
void FrontendCoreImpl::FrontendArcs::RS_startMoving()
{
    unsigned char set = frontend_level->RS_getSet();
    float angle = RS_randFloatMax(6.28318530718f); // 360 degrees
    float speed = 0.01f;

    arcs[set][0].u_speed = RS_sin(angle) * speed;
    arcs[set][0].v_speed = RS_cos(angle) * speed;

    float turn = RS_randRange(1.22173048f, 1.91986218f); // 70 to 110 degrees

    if (RS_randInt() & 128) {
        angle -= turn;
        if (angle < 0.0f)
            angle += 6.28318530718f;
    } else {
        angle += turn;
        if (angle >= 6.28318530718f)
            angle -= 6.28318530718f;
    }
    speed *= 0.5f;
    arcs[set][1].u_speed = RS_sin(angle) * speed;
    arcs[set][1].v_speed = RS_cos(angle) * speed;
}

// Makes the textures of a viewport: with colors in memory of their own, else in the memory that others use as well, one after the other.
void TextureViewport::RS_setSize(unsigned short width, unsigned short height, unsigned char has_colors)
{
    RS_viewportReset(this);
    RS_viewportSetRect(this, 0, 0, width, height, 0);
    this->has_colors = has_colors;
    if (this->width && this->height) {
        RS_textureCacheRemoveTexture(&textures[0]);
        RS_textureCacheRemoveTexture(&textures[1]);
        if (pixels)
            RS_memFree(pixels);
        pixels = 0;
    }
    if (this->has_colors) {
        pixels = RS_memAlloc(GXGetTexBufferSize(width, height, GX_TF_RGB565, 0, 0), 6);
        fn_7F63999C(&textures[0], pixels, width, height, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);
        fn_7F63999C(&textures[1], pixels, width, height, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);
    } else {
        unsigned char *buffer = post_fx->pixels;

        pixels = 0;
        fn_7F63999C(&textures[0], buffer, width, height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
        fn_7F63999C(&textures[1], buffer + width * height, width, height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
    }
    this->width = width;
    this->height = height;
}

// Copies the picture of a viewport into one of its textures, blurs it, and goes back to the viewport before.
void RS_textureViewportStorePicture(TextureViewport *viewport, int texture)
{
    if (viewport->has_colors) {
        RS_viewportCopyToTexture(viewport, &viewport->textures[texture], 0, GX_TF_RGB565, 0);
        RS_viewportBlurTexture(viewport, &viewport->textures[texture], viewport->blur, viewport->blur_count);
        RS_viewportCopyToTexture(viewport, &viewport->textures[texture], COPY_CLEARS_COLOR | COPY_CLEARS_ALPHA, GX_TF_RGB565, 0);
    } else {
        RS_viewportCopyToTexture(viewport, &viewport->textures[texture], 0, GX_CTF_R8, 0);
        RS_viewportBlurTexture(viewport, &viewport->textures[texture], viewport->blur, viewport->blur_count);
        RS_viewportCopyToTexture(viewport, &viewport->textures[texture], COPY_CLEARS_COLOR | COPY_CLEARS_ALPHA, GX_CTF_R8, 0);
    }
    RS_viewportPop(viewport);
}

// Draws one of the textures of a viewport over another viewport, added to what is there: a glow.
void RS_textureViewportDrawGlow(TextureViewport *viewport, Viewport *target, int texture)
{
    if (viewport->width && viewport->height) {
        RS_viewportUseFlatProjection(target);
        RS_shadingResetMaterial(shading_state);
        const float left = -1.0f;
        const float top = 1.0f;
        const float right = 1.0f;
        const float bottom = -1.0f;
        fn_7F63A210(&viewport->textures[texture], 0);
        setTevRegister(GX_TEVREG0, viewport->color);
        GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
        GXSetNumTexGens(1);
        fn_7F63B978(0, 0, 0, CHANNEL_NONE);
        setTevColor(0, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        GXSetNumTevStages(1);
        GXSetNumChans(0);
        fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
        fn_7F63965C(CHANNEL_BOTH_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
        GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, LOGIC_BLACK);
        GXSetZMode(0, PASSES_ALWAYS, 0);
        GXSetZCompLoc(1);
        GXSetCullMode(HIDE_NO_SIDES);
        GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writeFlatPosition(left, top);
        RS_writeTexCoord(0, 0);
        RS_writeFlatPosition(right, top);
        RS_writeTexCoord(1, 0);
        RS_writeFlatPosition(right, bottom);
        RS_writeTexCoord(1, 1);
        RS_writeFlatPosition(left, bottom);
        RS_writeTexCoord(0, 1);
        RS_viewportSetProjection(target);
    }
}

// Main menu: updates the bar behind the line that is chosen for one frame. It is only there while its model has come to the end of its animation, and moves
// to its text half of the way in each frame.
void FrontendCoreImpl::FrontendBar::RS_update()
{
    switch (state) {
    case BAR_OFF:
        if (model && model->RS_getTime() == RS_frontendAnimGetLastFrame(model)) {
            state = BAR_COMES;
            RS_place();
            shown_y = y;
        }
        break;
    case BAR_COMES:
        state = BAR_ON;
        break;
    case BAR_ON:
        if (model && model->RS_getTime() != RS_frontendAnimGetLastFrame(model)) {
            state = BAR_GOES;
            break;
        }
        RS_place();
        if (shown_y != y)
            shown_y += (y - shown_y) * 0.5f;
        break;
    case BAR_GOES:
        state = BAR_OFF;
        break;
    }
}

// Main menu: draws the bar behind the line that is chosen, in two parts: the first one with the light, which is its texture, and the second one, which fades
// out. Both can also go from right to left.
void FrontendCoreImpl::FrontendBar::RS_draw()
{
    if (state && text) {
        RS_shadingResetMaterial(shading_state);
        GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
        GXSetNumChans(0);
        GXSetNumTevStages(1);
        GXSetNumTexGens(1);
        fn_7F63B978(0, 0, 0, CHANNEL_NONE);
        fn_7F63A210(&picture.texture, 0);
        GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
        fn_7F63B464(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0); // the next line replaces it
        fn_7F63B464(0, GX_CC_ZERO, GX_CC_TEXA, GX_CC_C0, GX_CC_ZERO);
        fn_7F63B4EC(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
        fn_7F63B4A8(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
        fn_7F63B554(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
        GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, LOGIC_BLACK);
        GXSetZMode(0, PASSES_ALWAYS, 0);
        GXSetZCompLoc(1);
        GXSetCullMode(HIDE_NO_SIDES);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY); // a place on the screen
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY); // a place in the texture
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
        GXSetTevColor(GX_TEVREG0, color);
        GXSetClipMode(CLIPPING_ON);

        float x_0 = left;
        float x_1 = middle;
        float x_2 = right;
        float bottom = shown_y;
        float top = shown_y + height * 37.0f;
        float width = RS_abs(x_1 - x_0);
        float u_0;

        if (x_1 > x_0)
            u_0 = -20.0f;
        else
            u_0 = 20.0f;

        // For a text of size 1 the bar is 37 pixels high, and its light 40 pixels wide.
        float light_width = height * 40.0f;
        float u_1;

        u_0 = (highlight_x + u_0) * (-1.0f / light_width);
        if (height != 0.0f)
            u_1 = u_0 + width / light_width;
        else
            u_1 = 1000.0f;
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writeFlatPosition(x_0, top);
        RS_writeTexCoordFloat(u_0, 0.0f);
        RS_writeFlatPosition(x_1, top);
        RS_writeTexCoordFloat(u_1, 0.0f);
        RS_writeFlatPosition(x_1, bottom);
        RS_writeTexCoordFloat(u_1, 1.0f);
        RS_writeFlatPosition(x_0, bottom);
        RS_writeTexCoordFloat(u_0, 1.0f);

        GXSetNumChans(1);
        GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_DIRECTLY); // with a color as well
        GXSetVtxAttrFmt(0, ATTRIBUTE_COLOR_0, COLOR_WITH_ALPHA, COLOR_AS_RGBA8, 0);
        fn_7F63B978(0, 0, 0, CHANNEL_BOTH_0);
        fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_VERTEX, COLOR_OF_VERTEX, 0, DIFFUSE_NONE, FALLOFF_NONE);
        fn_7F63B4A8(0, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_ZERO);
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writeFlatPosition(x_1, top);
        RS_writeColor(255, 255, 255, 255);
        RS_writeTexCoordFloat(0.0f, 0.0f);
        RS_writeFlatPosition(x_2, top);
        RS_writeColor(255, 255, 255, 0);
        RS_writeTexCoordFloat(0.0f, 0.0f);
        RS_writeFlatPosition(x_2, bottom);
        RS_writeColor(255, 255, 255, 0);
        RS_writeTexCoordFloat(0.0f, 1.0f);
        RS_writeFlatPosition(x_1, bottom);
        RS_writeColor(255, 255, 255, 255);
        RS_writeTexCoordFloat(0.0f, 1.0f);
    }
}

// Main menu: a new strip with pictures of crafts, not shown yet. Works out the edges between the pictures on the wheel that they lie on, from the top to the
// bottom. The pictures are square.
FrontendCoreImpl::FrontendStrip::FrontendStrip()
{
    float step = PICTURE_ANGLE;
    float radius = STRIP_RADIUS;
    float half_width = RS_sin(step * 0.5f) * radius;
    float edge_angle = step * 3.0f;

    for (int i = 0; i < STRIP_EDGE_COUNT; i++) {
        edges[i].left.u.values[0] = -half_width;
        edges[i].right.u.values[0] = half_width;
        edges[i].left.u.values[1] = edges[i].right.u.values[1] = radius * RS_sin(edge_angle);
        edges[i].left.u.values[2] = radius * RS_cos(edge_angle);
        edges[i].right.u.values[2] = edges[i].left.u.values[2];
        edge_angle -= step;
    }
    is_on = STRIP_OFF;
    can_turn = 0;
    set = 127;
}

// Main menu: turns the wheel with the pictures of the crafts for one frame. While up or down is held it turns faster and faster; else it goes on to the middle
// of a picture, and gets slower on the way.
void FrontendCoreImpl::FrontendStrip::RS_update(int direction)
{
    if (!can_turn)
        direction = 0;
    switch (is_on) {
    case STRIP_OFF:
        break;
    case STRIP_STARTS:
        is_on = STRIP_ON;
        break;
    case STRIP_ON:
        if (direction == 0) {
            if ((angle_speed < 0.0f && angle >= 0.0f) || (angle_speed >= 0.0f && angle <= 0.0f)) {
                angle_speed = -angle;
                angle_speed *= 7.0f;
                if (angle_speed > MOST_SPEED)
                    angle_speed = MOST_SPEED;
                else if (angle_speed < -MOST_SPEED)
                    angle_speed = -MOST_SPEED;
            } else if (angle_speed < 0.0f) {
                angle_speed = -MOST_SPEED;
            } else {
                angle_speed = MOST_SPEED;
            }
        } else if (direction == STRIP_UP) {
            if (angle_speed < MOST_SPEED) {
                angle_speed += frame_seconds * SPEED_STEP;
                if (angle_speed > MOST_SPEED)
                    angle_speed = MOST_SPEED;
            }
        } else {
            if (angle_speed > -MOST_SPEED) {
                angle_speed -= frame_seconds * SPEED_STEP;
                if (angle_speed < -MOST_SPEED)
                    angle_speed = -MOST_SPEED;
            }
        }
        angle += angle_speed * frame_seconds;
        if (angle > HALF_PICTURE_ANGLE) {
            angle -= PICTURE_ANGLE;
            if (selected)
                selected--;
            else
                selected = picture_count - 1;
        } else if (angle < -HALF_PICTURE_ANGLE) {
            angle += PICTURE_ANGLE;
            if (selected < picture_count - 1)
                selected++;
            else
                selected = 0;
        }
        break;
    }
}

// Main menu: draws the strip with the pictures of the crafts: five pieces of a wheel. The chosen one can be seen best, the others less the farther they are
// away from the middle.
void FrontendCoreImpl::FrontendStrip::RS_draw(unsigned char page)
{
    if (is_on && set == page) {
        RS_shadingResetMaterial(shading_state);
        GXSetCurrentMtx(POSITION_MATRIX_0);
        GXSetNumChans(1);
        GXSetNumTevStages(1);
        GXSetNumTexGens(1);
        fn_7F63B978(0, 0, 0, CHANNEL_BOTH_0);
        GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
        fn_7F63B464(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        fn_7F63B4EC(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
        fn_7F63B4A8(0, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
        fn_7F63B554(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
        GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
        GXSetZMode(1, PASSES_IF_LESS, 1);
        GXSetZCompLoc(0);
        GXSetCullMode(HIDE_NO_SIDES);
        GXClearVtxDesc();
        GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
        GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_DIRECTLY);
        GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
        GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_COLOR_0, COLOR_WITH_ALPHA, COLOR_AS_RGBA8, 0);
        GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
        if (frontend_level && frontend_level->RS_isDrawingPicture())
            GXSetTevColor(GX_TEVREG0, craft_strip_glow_color);
        else
            GXSetTevColor(GX_TEVREG0, craft_strip_color);
        GXSetZMode(0, PASSES_ALWAYS, 0);
        fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_VERTEX, COLOR_OF_VERTEX, 0, DIFFUSE_NONE, FALLOFF_NONE);

        MatrixValue place;
        MatrixValue rotation;

        RS_mtxFromRotXRad(place.matrix, angle);
        rotation = place;
        RS_mtxTranslate(place.matrix, &position);
        GXLoadPosMtxImm(place.matrix, POSITION_MATRIX_0);

        int picture = selected - pieces_above;

        while (picture < 0)
            picture += picture_count;

        int edge = first_edge;
        float cosine;

        fn_8003DD68(&cosine, angle); // UNUSED: neither the sine nor the cosine is read
        for (int i = 0; i < STRIP_PIECE_COUNT; i++) {
            Vec3 point;
            float distance; // of an edge from the middle, up to 1
            int alpha;
            float scale;

            PSMTXMultVec(&point, rotation.matrix, &edges[edge].left);
            distance = RS_abs(point.u.values[1]);
            scale = 1.0f / STRIP_RADIUS;
            distance *= scale;
            if (distance < 0.5f)
                alpha = 255;
            else
                alpha = 255 - (int)((distance - 0.5f) * 2.0f * 255.0f);
            alpha >>= 1;
            if (i == pieces_above)
                alpha = 255;
            RS_useTexture(pictures[picture], 0);
            GXBegin(PRIMITIVE_QUADS, 0, 4);
            RS_writePosition(edges[edge].left.u.values[0], edges[edge].left.u.values[1], edges[edge].left.u.values[2]);
            RS_writeColor(255, 255, 255, alpha);
            RS_writeTexCoordFloat(0.0f, 1.0f);
            RS_writePosition(edges[edge].right.u.values[0], edges[edge].right.u.values[1], edges[edge].right.u.values[2]);
            RS_writeColor(255, 255, 255, alpha);
            RS_writeTexCoordFloat(0.0f, 0.0f);

            PSMTXMultVec(&point, rotation.matrix, &edges[edge + 1].left);
            distance = RS_abs(point.u.values[1]);
            scale = 1.0f / STRIP_RADIUS;
            distance *= scale;
            if (distance < 0.5f)
                alpha = 255;
            else
                alpha = 255 - (int)((distance - 0.5f) * 2.0f * 255.0f);
            alpha >>= 1;
            if (i == pieces_above)
                alpha = 255;
            RS_writePosition(edges[edge + 1].right.u.values[0], edges[edge + 1].right.u.values[1], edges[edge + 1].right.u.values[2]);
            RS_writeColor(255, 255, 255, alpha);
            RS_writeTexCoordFloat(1.0f, 0.0f);
            RS_writePosition(edges[edge + 1].left.u.values[0], edges[edge + 1].left.u.values[1], edges[edge + 1].left.u.values[2]);
            RS_writeColor(255, 255, 255, alpha);
            RS_writeTexCoordFloat(1.0f, 1.0f);
            if (picture < picture_count - 1)
                picture++;
            else
                picture = 0;
            edge++;
        }
    }
}

// The crafts that can be chosen for a level for two players: all but those that are still locked. A bit for each PLAYER::PLAYER_TYPE.
int RS_frontendGetUnlockedCrafts()
{
    int prizes[] = {PRIZE_VERSUS_NSF, PRIZE_VERSUS_JSF, PRIZE_VERSUS_TIE_HUNTER, PRIZE_VERSUS_TIE_BOMBER, PRIZE_VERSUS_SLAVE, PRIZE_VERSUS_FALCON, PRIZE_VERSUS_SHUTTLE};
    int crafts[] = {
        1 << PLAYER::PLAYER_TYPE_NSF,
        1 << PLAYER::PLAYER_TYPE_JSF,
        1 << PLAYER::PLAYER_TYPE_TIE_HUNTER,
        1 << PLAYER::PLAYER_TYPE_TIE_BOMBER,
        1 << PLAYER::PLAYER_TYPE_SLAVE,
        1 << PLAYER::PLAYER_TYPE_FALCON,
        1 << PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE
    };
    int available = -1;

    for (int i = 0; i < 7; i++) {
        if (!RS_profileHasPrize(&current_saved_game, current_saved_game.profile, prizes[i]))
            available ^= crafts[i];
    }
    return available;
}

// Main menu: loads the small pictures next to the lines. There are no icons yet.
FrontendCoreImpl::FrontendIcons::FrontendIcons()
{
    const char *names[] = {
        "vsCraftSelectUpArrow",
        "vsCraftSelectDownArrow",
        "vsCraftSelectFrame",
        "arrow_left",
        "versusDOG_F_Asteroids",
        "versusDOG_F_Bespin",
        "versusDOG_F_DeathStar2",
        "versusDOG_F_EndorSpace",
        "versusDOG_F_Hoth",
        "versusDOG_F_Ison",
        "versusRAC_S_DeathStarTrench",
        "versusRAC_S_Endor",
        "versusRAC_S_Tatooine",
        "versusRAM_F_Asteroids",
        "versusRAM_F_DeathStar",
        "versusRAM_F_Gasplatform",
        "versusRAM_F_Hoth",
        "versusRAM_F_Kothlis",
        "versusRAM_S_Hoth",
        "versusRAM_W_Endor",
        "versusRAM_W_Tatooine",
        "versusTAG_F_Academy",
        "versusTAG_F_Asteroids",
        "versusTAG_F_Kothlis",
        "versusTAG_F_Maw",
        "versusTAG_F_Tatooine",
        "versusTAG_S_Hoth",
        "versusLevelMask",
    };
    int i;

    for (i = 0; i < ICON_PICTURE_GALLERY; i++)
        RS_textureInit(&pictures[i], RS_textureFind(names[i], 0), 1);
    for (int page = 0; page < 2; page++) {
        for (i = 0; i < ICONS_PER_PAGE; i++) {
            icons[page][i].picture = ICON_PICTURE_NONE;
            icons[page][i].part = BACKGROUND_PART_NONE;
            icons[page][i].opacity = 255.0f;
            icons[page][i].flags = 0;
        }
    }
    set = 0;
    loaded_picture = ICON_PICTURE_NONE;
    next_picture = ICON_PICTURE_NONE;
    loaded_file = 0;
    mask_state = 0;
    mask_file = 0;
}

// Main menu: sets the picture of an icon, in its own colors, without a mask, and not moving with the background. Those of the gallery are read from the disc: the
// icon gets one of them later, in RS_pictureLoaded.
void FrontendCoreImpl::FrontendIcons::RS_setPicture(int icon, unsigned char picture)
{
    if (picture >= ICON_PICTURE_GALLERY) {
        const char *names[] = {
            "frontendGal/4Q2Droid",
            "frontendGal/AerialShotRalteer02",
            "frontendGal/AerialShotRalteer",
            "frontendGal/ATAT_1",
            "frontendGal/ATAT_2",
            "frontendGal/ATAT_3",
            "frontendGal/ATST_1",
            "frontendGal/ATST_2",
            "frontendGal/awing_1",
            "frontendGal/awing_2",
            "frontendGal/awing_3",
            "frontendGal/BespinLeia2",
            "frontendGal/BespinLeia",
            "frontendGal/BespinLeia_2",
            "frontendGal/building2",
            "frontendGal/building3",
            "frontendGal/building4",
            "frontendGal/building",
            "frontendGal/bwing_1",
            "frontendGal/bwing_2",
            "frontendGal/bwing_3",
            "frontendGal/bwing_4",
            "frontendGal/bwing_cockpit",
            "frontendGal/CloseUpShotRalteer",
            "frontendGal/CloudCar_1",
            "frontendGal/CloudCar_2",
            "frontendGal/cover_1",
            "frontendGal/DagobahLuke",
            "frontendGal/DantooineLuke",
            "frontendGal/DS1Han",
            "frontendGal/DS1Leia",
            "frontendGal/EmpireHan_02",
            "frontendGal/EndorLuke",
            "frontendGal/FinalSpeederBileChaseRender",
            "frontendGal/GasWaterPlanets",
            "frontendGal/HothLuke",
            "frontendGal/HothLuke_02",
            "frontendGal/HothLuke_2",
            "frontendGal/ImpAPC",
            "frontendGal/ImperialCloudPlatform",
            "frontendGal/ImperialEscortCarrier",
            "frontendGal/ImperialFreighter",
            "frontendGal/ImperialScientist",
            "frontendGal/ImperialSub02",
            "frontendGal/ImperialSub",
            "frontendGal/ImperiaMidSizeCruiser",
            "frontendGal/ImperiaTieHunter",
            "frontendGal/JediLuke",
            "frontendGal/landingplatform",
            "frontendGal/Lando",
            "frontendGal/Landspeeder_3versions",
            "frontendGal/MissleDroid",
            "frontendGal/NewNewSpeederBike",
            "frontendGal/NewSpeederBikeRender",
            "frontendGal/RalltiirLuke",
            "frontendGal/RebelDantooine",
            "frontendGal/RebelStrikeLogo",
            "frontendGal/SlaveLeia",
            "frontendGal/SpecialOpsConcept",
            "frontendGal/speeder_1",
            "frontendGal/speeder_2",
            "frontendGal/speeder_3",
            "frontendGal/SpeederBikeChase01",
            "frontendGal/SpeederBikeSceneNew02",
            "frontendGal/SpeederBikeSceneNew03",
            "frontendGal/SpeederBikeSceneNew",
            "frontendGal/StormTrooperHan",
            "frontendGal/StormTrooperLuke",
            "frontendGal/StreetShotRalltiirConceptRender",
            "frontendGal/TatooineLuke02",
            "frontendGal/TatooineLuke",
            "frontendGal/tie_1",
            "frontendGal/tie_2",
            "frontendGal/tie_inter_1",
            "frontendGal/tie_inter_2",
            "frontendGal/xwing_1",
            "frontendGal/xwing_2",
            "frontendGal/xwing_3",
            "frontendGal/xwing_4",
            "frontendGal/xwing_5",
            "frontendGal/xwing_5_2",
            "frontendGal/xwing_cockpit",
            "frontendGal/XwingFinal",
            "frontendGal/XwingLuke",
            "frontendGal/ywing_1",
            "frontendGal/ywing_2",
            "frontendGal/ywing_3",
            "frontendGal/ywing_4", // UNUSED: its number is ICON_PICTURE_MASK, so the gallery ends before it
        };

        RS_loadMask();
        next_file = (TextureFile *)RS_dataManRead(names[picture - ICON_PICTURE_GALLERY], 0, 0, 1, 6, RS_frontendIconPictureLoaded, this);
        next_picture = picture;
        next_icon = icon;
    } else {
        icons[set][icon].picture = picture;
    }
    icons[set][icon].red = 255;
    icons[set][icon].green = 255;
    icons[set][icon].blue = 255;
    icons[set][icon].opacity = 255.0f;
    icons[set][icon].flags = 0;
    icons[set][icon].part = BACKGROUND_PART_NONE;
}

// Main menu: draws the icons of one of the two pages. They are drawn at their places on the screen, or move with a part of the background. The first one decides
// for all of them whether there is a mask, and which one.
void FrontendCoreImpl::FrontendIcons::RS_draw(OBJfrontendAnim *background, unsigned char set)
{
    int is_ready = 0;

    for (int i = 0; i < ICONS_PER_PAGE; i++) {
        if (icons[set][i].picture == ICON_PICTURE_NONE)
            continue;
        if (!is_ready) {
            is_ready = 1;
            RS_shadingResetMaterial(shading_state);
            GXSetNumChans(0);

            int mask;

            if (icons[set][i].picture >= ICON_PICTURE_GALLERY) {
                if (mask_state != 2)
                    return;
                mask = ICON_PICTURE_MASK;
            } else {
                mask = ICON_PICTURE_SMALL_MASK;
            }
            if (!(icons[set][i].flags & ICON_HAS_MASK)) {
                GXSetNumTevStages(1);
                GXSetNumTexGens(1);
                fn_7F63B978(0, 0, 0, CHANNEL_NONE);
                GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
                fn_7F63B464(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
                fn_7F63B4EC(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
                fn_7F63B4A8(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
                fn_7F63B554(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
            } else {
                GXSetNumTevStages(2);
                GXSetNumTexGens(2);
                fn_7F63B978(0, 0, 0, CHANNEL_NONE);
                fn_7F63B978(1, 0, 1, CHANNEL_NONE);
                GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
                fn_7F63B464(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
                fn_7F63B4EC(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
                fn_7F63B4A8(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
                fn_7F63B554(0, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
                fn_7F63B464(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV); // the mask only changes the opacity
                fn_7F63B4EC(1, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
                fn_7F63B4A8(1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
                fn_7F63B554(1, GX_TEV_ADD, BIAS_NONE, SCALE_BY_1, 1, GX_TEVPREV);
                RS_useTexture(pictures[mask], 1);
            }
            GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
            GXSetZMode(0, PASSES_ALWAYS, 0);
            GXSetZCompLoc(1);
            GXSetCullMode(HIDE_NO_SIDES);
            GXClearVtxDesc();
            GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY); // a place on the screen
            GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY); // a place in the texture
            GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
            GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_F32, 0);
            GXSetClipMode(CLIPPING_ON);
        }
        RS_useTexture(pictures[icons[set][i].picture], 0);
        if (icons[set][i].part != BACKGROUND_PART_NONE) {
            Matrix34 matrix;

            GXSetCurrentMtx(POSITION_MATRIX_0);
            // From pixels, counted from the upper left corner, to places counted from the middle, with y upwards.
            RS_frontendAnimGetPartMatrix(background, icons[set][i].part, matrix);
            matrix[0][3] -= 320.0f;
            matrix[1][3] = 240.0f - matrix[1][3];
            GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
        } else {
            GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
        }

        Color color;

        color.r = icons[set][i].red;
        color.g = icons[set][i].green;
        color.b = icons[set][i].blue;
        color.a = (unsigned char)icons[set][i].opacity;
        GXSetTevColor(GX_TEVREG0, color);

        float x = icons[set][i].x;
        float y = icons[set][i].y;
        float half_width;
        float half_height;

        if (icons[set][i].picture >= ICON_PICTURE_GALLERY) {
            half_width = 255.0f;
            half_height = 204.8f;
        } else {
            half_width = RS_textureGetWidth(&pictures[icons[set][i].picture]) * 0.5f;
            half_height = RS_textureGetHeight(&pictures[icons[set][i].picture]) * 0.5f;
        }

        float left = x - half_width;
        float right = x + half_width;
        float top = y + half_height;
        float bottom = y - half_height;
        float u_left;
        float u_right;

        if (icons[set][i].flags & ICON_MIRRORED) {
            u_left = 1.0f;
            u_right = 0.0f;
        } else {
            u_left = 0.0f;
            u_right = 1.0f;
        }
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writeFlatPosition(left, top);
        RS_writeTexCoordFloat(u_left, 0.0f);
        RS_writeFlatPosition(right, top);
        RS_writeTexCoordFloat(u_right, 0.0f);
        RS_writeFlatPosition(right, bottom);
        RS_writeTexCoordFloat(u_right, 1.0f);
        RS_writeFlatPosition(left, bottom);
        RS_writeTexCoordFloat(u_left, 1.0f);
    }
}

// Frees some pictures of the main menu if there are any. Nothing makes them.
void RS_frontendFreeSidePictures()
{
    if (frontend_side_pictures) {
        delete frontend_side_pictures;
        frontend_side_pictures = 0;
    }
}

// Main menu: a new light for the lines, which does not run yet.
FrontendCoreImpl::FrontendStreak::FrontendStreak()
{
    is_on = 0;
    y = x = 0.0f;
}

// Main menu: the streak of light is not needed any more. Its texture frees itself.
FrontendCoreImpl::FrontendStreak::~FrontendStreak()
{
}

// Main menu: loads the picture of the light that runs along a line.
void FrontendCoreImpl::FrontendStreak::RS_load()
{
    TextureFile *file = RS_textureFind("laser", 0);

    RS_textureInit(&picture, file, 1);
}

// Main menu: a light starts to run along the line that was chosen, from the left or the right.
void FrontendCoreImpl::FrontendStreak::RS_start(int unk_r4, float y, int unk_r5)
{
    unsigned char from_left = RS_randIntMax(1);

    unk_2 = unk_r5;

    float above = 10.0f;
    float width = 640.0f;
    float height = 480.0f;

    this->y = height * 0.5f - y + above;
    is_on = 1;
    is_from_left = from_left;
    if (from_left == 0)
        x = width * 0.5f + 150.0f;
    else
        x = width * -0.5f - 150.0f;
}

// Main menu: the light runs on along its line for one frame, until it is out of the screen.
void FrontendCoreImpl::FrontendStreak::RS_update()
{
    if (is_on != 1)
        return;

    float step = frame_seconds * 3000.0f;
    float width = 640.0f;

    if (!is_from_left) {
        x -= step;
        if (x < width * -0.5f - 150.0f)
            is_on = 0;
    } else {
        x += step;
        if (x > width * 0.5f + 150.0f)
            is_on = 0;
    }
}

// Main menu: a new wheel with letters, which is not shown yet.
FrontendCoreImpl::FrontendOverlay::FrontendOverlay()
{
    is_on = 0;
    opacity = 0.0f;
    letter = 0;
    unk_8 = 0.0f;
    unk_c = 0.0f;
    unk_10 = 0.0f;
    angle = 0.0f;
    radius = 20.0f;
    angle_speed = 0.0f;
    directions = 0;
    font = RS_fontLoadByFamily("FranklinGotCdITC", 24, 400, 0, 0, 0);
}

// Main menu: the wheel with letters is not needed any more.
FrontendCoreImpl::FrontendOverlay::~FrontendOverlay()
{
    RS_fontRelease(font);
}

// Main menu: shows the wheel with letters, with the A in front.
void FrontendCoreImpl::FrontendOverlay::RS_start(unsigned char new_set, int new_state)
{
    if (is_on)
        return;

    is_on = 1;
    letter = 0;
    radius = 150.0f;
    angle_speed = 0.0f;
    angle = 0.0f;
    for (int i = 0; i < WHEEL_LETTER_COUNT; i++) {
        letters[i].angle = 0.0f;
        letters[i].angle_speed = 0.0f;
    }
    set = new_set;
    is_ready = 0;
    state = new_state;
}

// Main menu: the wheel with letters is not shown any more.
void FrontendCoreImpl::FrontendOverlay::RS_stop()
{
    is_on = 0;
}

// Main menu: the character that is chosen on the wheel with letters.
char FrontendCoreImpl::FrontendOverlay::RS_getLetter()
{
    return RS_letterAt(letter);
}

// Main menu: a character of the wheel with letters: A to Z, then ! and ?
char FrontendCoreImpl::FrontendOverlay::RS_letterAt(int number)
{
    if (number <= 25)
        return number + 'A';
    return number != 26 ? '?' : '!';
}

// Main menu: the blueprint in the background is not needed any more. Its textures free themselves.
FrontendCoreImpl::FrontendArcs::~FrontendArcs()
{
}

// Main menu: draws the blueprint in the background on the screen, unless the page has none.
void FrontendCoreImpl::FrontendArcs::RS_draw(unsigned char set)
{
    if (arcs[set][0].picture == ARC_PICTURE_NONE && arcs[set][2].picture == ARC_PICTURE_NONE)
        return;
    RS_drawPass(set, 0);
}

// Main menu: draws the blueprint in the background into the texture for its glow, unless the page has none.
void FrontendCoreImpl::FrontendArcs::RS_drawGlow(unsigned char set)
{
    if (arcs[set][0].picture == ARC_PICTURE_NONE && arcs[set][2].picture == ARC_PICTURE_NONE)
        return;
    RS_drawPass(set, 1);
}

// Main menu: the page that is set up gets a blueprint with two tiles at random.
void FrontendCoreImpl::FrontendArcs::RS_start()
{
    unsigned char set = frontend_level->RS_getSet();

    RS_setTexture(set, 0, ARC_PICTURE_ANY);
    RS_setTexture(set, 1, ARC_PICTURE_ANY);
    RS_setMask(set, ARC_MASK_ANY);
    RS_startMoving();
    tile_colors[set] = RS_randInt() & 1;
}

// Main menu: takes the whole blueprint from the page that is set up.
void FrontendCoreImpl::FrontendArcs::RS_hide()
{
    unsigned char set = frontend_level->RS_getSet();

    for (int i = 0; i < ARCS_PER_PAGE; i++)
        RS_setTexture(set, i, ARC_PICTURE_NONE);
}

// Main menu: sets a picture of the blueprint; or one of the four tiles at random, but not the one that the picture next to it has.
void FrontendCoreImpl::FrontendArcs::RS_setTexture(unsigned char set, unsigned char arc, unsigned char texture)
{
    if (texture == ARC_PICTURE_ANY) {
        texture = RS_randIntMax(ARC_TILE_COUNT - 1);
        if (texture == arcs[set][arc ^ 1].picture) {
            texture++;
            if (texture > ARC_TILE_COUNT - 1)
                texture = 0;
        }
    }
    arcs[set][arc].picture = texture;
    arcs[set][arc].part = BACKGROUND_PART_NONE;
    arcs[set][arc].opacity = 255.0f;
    arcs[set][arc].model = 0;
}

// Main menu: sets which of the masks a page uses for the two tiles of its blueprint; or another one than before, at random. The game has only
// one, so it always ends up with that.
void FrontendCoreImpl::FrontendArcs::RS_setMask(unsigned char set, unsigned char mask)
{
    if (mask == ARC_MASK_ANY) {
        mask = RS_randIntMax(ARC_MASK_COUNT - 1);
        if (mask == page_masks[set])
            mask++;
        if (mask > ARC_MASK_COUNT - 1)
            mask = 0;
    }
    page_masks[set] = mask;
}

// A new viewport whose picture is copied into textures. It has none yet.
TextureViewport::TextureViewport()
{
    height = 0;
    width = 0;
    blur_count = 8;
    blur = 1.0f;
    color.r = color.g = color.b = color.a = 255;
    lowest_alpha = highest_alpha = 255;
}

// Frees the textures of a viewport.
TextureViewport::~TextureViewport()
{
    if (width && height) {
        RS_textureCacheRemoveTexture(&textures[0]);
        RS_textureCacheRemoveTexture(&textures[1]);
    }
    if (pixels)
        RS_memFree(pixels);
}

// Gives the viewport textures that are half as wide and high as the screen.
void TextureViewport::RS_setHalfSize(unsigned char has_colors)
{
    Viewport *screen = RS_screenGet()->viewport;
    int width = screen->RS_getWidth() / 2 & ~1;
    int height = screen->RS_getHeight() / 2 & ~1;

    RS_setSize(width, height, has_colors);
}

// Gives the viewport textures that are as wide and high as the screen: an even number of pixels.
void TextureViewport::RS_setFullSize(unsigned char has_colors)
{
    Viewport *screen = RS_screenGet()->viewport;
    unsigned short width = screen->RS_getWidth() & ~1;
    unsigned short height = screen->RS_getHeight() & ~1;

    RS_setSize(width, height, has_colors);
}

// The opacity of the viewport's picture changes at random for each frame.
void TextureViewport::RS_update(float seconds)
{
    if (lowest_alpha < highest_alpha)
        color.a = RS_randIntRange(lowest_alpha, highest_alpha);
}

// Between which values the opacity of the viewport's picture changes.
void TextureViewport::RS_setAlphas(unsigned char lowest, unsigned char highest)
{
    lowest_alpha = lowest;
    highest_alpha = highest;
}

// Main menu: a new bar for the line that is chosen, not shown yet.
FrontendCoreImpl::FrontendBar::FrontendBar()
{
    state = BAR_OFF;
    model = 0;
    shown_y = 0.0f;
    y = 0.0f;
    highlight_x = 0.0f;
    text = 0;
    left = 0.0f;
    middle = 1.0f;
    right = 2.0f;
    RS_textureInit(&picture, RS_textureFind("selectionBar", 0), 1);
}

// Main menu: sets the place of the bar behind the line that is chosen.
void FrontendCoreImpl::FrontendBar::RS_setEdges(float left, float middle, float right, float highlight_x)
{
    this->left = left;
    this->middle = middle;
    this->right = right;
    this->highlight_x = highlight_x;
}

// Main menu: sets the model that the bar behind the line that is chosen waits for.
void FrontendCoreImpl::FrontendBar::RS_setModel(OBJfrontendAnim *model)
{
    this->model = model;
}

// Main menu: the bar goes behind another line.
void FrontendCoreImpl::FrontendBar::RS_setText(const TextImage *text)
{
    this->text = text;
    if (state == BAR_COMES || state == BAR_ON)
        RS_place();
}

// Main menu: takes the bar behind the chosen line away.
void FrontendCoreImpl::FrontendBar::RS_hide()
{
    if (state == BAR_COMES || state == BAR_ON) {
        model = 0;
        state = BAR_GOES;
    }
}

// Main menu: shows the bar behind the chosen line.
void FrontendCoreImpl::FrontendBar::RS_show()
{
    if (state != BAR_ON)
        state = BAR_COMES;
    model = 0;
}

// Main menu: puts the bar behind its text, and makes it as high as that.
void FrontendCoreImpl::FrontendBar::RS_place()
{
    if (text) {
        float x;

        RS_textImageGetPosition((TextImage *)text, &x, &y);
        height = text->size;
        y = 240.0f - y * 480.0f - 4.0f; // from the middle of the screen, upwards
        if (text->font->file->unk_8 == 12)
            height *= 0.6f;
    }
}

// Main menu: shows the pictures of the crafts that can be chosen for a level for two players. The first player's strip shows one picture above the chosen one and
// three below it, the second one's the other way round.
void FrontendCoreImpl::FrontendStrip::RS_start(int player, int player_count, int allowed, int craft, unsigned char page)
{
    allowed &= RS_frontendGetUnlockedCrafts();
    picture_count = 0;
    selected = 0;

    int i;

    for (i = 0; i < 32; i++) {
        int bit = 1 << i;

        if (allowed & bit) {
            if (craft == i)
                selected = picture_count;
            crafts[picture_count++] = i;
        }
    }
    for (i = 0; i < picture_count; i++)
        RS_textureInit(&pictures[i], RS_textureFind(versus_craft_picture_names[crafts[i]], 0), 1);
    set = page;
    is_on = STRIP_STARTS;
    angle = 0.0f;
    angle_speed = 0.0f;
    if (player_count == 2) {
        position.u.values[1] = 20.0f;
        if (player == 0) {
            first_edge = 1;
            pieces_above = 1;
        } else {
            position.u.values[1] = -position.u.values[1];
            first_edge = 0;
            pieces_above = 3;
        }
        position.u.values[0] = 0.0f;
        position.u.values[2] = -200.0f;
    }
}

// Main menu: the strip of pictures stops, but can still be seen until RS_freeWhenStopped, when its page has gone.
void FrontendCoreImpl::FrontendStrip::RS_stop()
{
    if (is_on)
        is_on = STRIP_ENDS;
}

// Main menu: the pictures of a strip that has ended are not needed any more.
void FrontendCoreImpl::FrontendStrip::RS_freeWhenStopped()
{
    if (is_on == STRIP_ENDS) {
        is_on = STRIP_OFF;
        for (int i = 0; i < picture_count; i++)
            RS_textureFree(&pictures[i]);
        picture_count = 0;
    }
}

// Main menu: frees the small pictures next to the lines, and the files that were read for the gallery.
// BUG: each picture is freed twice, here and then by its own destructor. That does nothing the second time.
FrontendCoreImpl::FrontendIcons::~FrontendIcons()
{
    for (int i = 0; i < ICON_PICTURE_COUNT; i++)
        RS_textureFree(&pictures[i]);
    if (loaded_file)
        RS_memFree(loaded_file);
    if (mask_file)
        RS_memFree(mask_file);
}

// Main menu: the picture for an icon has been read.
void RS_frontendIconPictureLoaded(void *data, unsigned int size, void *icons)
{
    ((FrontendCoreImpl::FrontendIcons *)icons)->RS_pictureLoaded();
}

// Main menu: sets the part of the background that an icon moves with, and puts it to its usual place.
void FrontendCoreImpl::FrontendIcons::RS_setPart(int icon, unsigned char part)
{
    icons[set][icon].part = part;
    icons[set][icon].x = 0.0f;
    icons[set][icon].y = 0.0f;
}

// Main menu: moves an icon away from its usual place.
void FrontendCoreImpl::FrontendIcons::RS_setPlace(int icon, float x, float y)
{
    icons[set][icon].x = x;
    icons[set][icon].y = y;
}

// Main menu: sets whether the picture of an icon is drawn the other way round.
void FrontendCoreImpl::FrontendIcons::RS_setMirrored(int icon, int is_mirrored)
{
    if (is_mirrored)
        icons[set][icon].flags |= ICON_MIRRORED;
    else
        icons[set][icon].flags &= ~ICON_MIRRORED;
}

// Main menu: an icon gets the shape of the mask.
void FrontendCoreImpl::FrontendIcons::RS_setHasMask(int icon)
{
    icons[set][icon].flags |= ICON_HAS_MASK;
}

// Main menu: takes all icons from a page.
void FrontendCoreImpl::FrontendIcons::RS_clear()
{
    for (int i = 0; i < ICONS_PER_PAGE; i++)
        icons[set][i].picture = ICON_PICTURE_NONE;
}

// Main menu: sets the color of an icon.
void FrontendCoreImpl::FrontendIcons::RS_setColor(int icon, unsigned char red, unsigned char green, unsigned char blue)
{
    icons[set][icon].red = red;
    icons[set][icon].green = green;
    icons[set][icon].blue = blue;
}

// Main menu: a picture for an icon has been read from the disc: it takes the place of the one before, which is freed.
void FrontendCoreImpl::FrontendIcons::RS_pictureLoaded()
{
    icons[set][next_icon].picture = next_picture;
    RS_textureInit(&pictures[next_picture], next_file, 1);
    if (loaded_picture != ICON_PICTURE_NONE)
        RS_textureFree(&pictures[loaded_picture]);
    loaded_picture = next_picture;
    next_picture = ICON_PICTURE_NONE;
    if (loaded_file)
        RS_memFreeLater(loaded_file, 3);
    loaded_file = next_file;
}

// Main menu: reads the mask for the big icons, unless that has been done.
void FrontendCoreImpl::FrontendIcons::RS_loadMask()
{
    if (mask_state == 0) {
        mask_file = (TextureFile *)RS_dataManRead("frontendGal/galleryALPHAmask", 0, 0, 1, 6, RS_frontendIconMaskLoaded, this);
        mask_state++;
    }
}

// Main menu: the mask for the big icons has been read.
void RS_frontendIconMaskLoaded(void *data, unsigned int size, void *icons)
{
    ((FrontendCoreImpl::FrontendIcons *)icons)->RS_maskLoaded();
}

// Main menu: the mask for the big icons has been read.
void FrontendCoreImpl::FrontendIcons::RS_maskLoaded()
{
    RS_textureInit(&pictures[ICON_PICTURE_MASK], mask_file, 1);
    mask_state++;
}
