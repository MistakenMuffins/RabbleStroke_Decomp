#ifndef TARGET_DISPLAY_H
#define TARGET_DISPLAY_H

// What the functions share that draw the pictures of the targeting displays.
#include "graphics_library.h"
#include "hud/hud.h"
#include "shading/tev.h"
#include "graphics_numbers.h"

extern "C" {
extern float target_picture_shift_x; // how far the two copies of a picture lie apart, half of it; as part of its size
extern float target_picture_shift_y; // the same for the height
extern u8 target_picture_top_alpha; // how strongly the same picture with the second palette covers those two; it is not moved
extern u8 target_picture_copies_alpha; // the alpha of the two copies, which use the first palette
extern Color target_picture_color; // of TARGET_DISPLAY_COMPUTER, orange
extern Color target_picture_green_color; // green
extern Color bomb_picture_plain_color; // of TARGET_DISPLAY_BOMBS without its palettes
extern Color bomb_picture_color; // with them, orange
extern Color bomb_picture_green_color; // green
}

// Whether a player's targeting display shows a picture now, either any or that for bombs.
inline int RS_targetDisplayHasPicture(int player, int is_bombs)
{
    int result = 1;

    if (!target_displays.displays[player].is_on)
        result = 0;
    if (result) {
        if (!target_displays.pictures->pixels)
            result = 0;
        if (!RS_bloomHasTargetComputer())
            result = 0;
        if (is_bombs) {
            if (target_displays.pictures->modes[player] != target_displays.displays[player].mode)
                result = 0;
            if (target_displays.displays[player].mode != TARGET_DISPLAY_BOMBS)
                result = 0;
        }
    }
    return result;
}

// Drawn over all that is there. format: how the places and texture coordinates are stored, NUMBER_...
inline void RS_targetDisplaySetupState(int format)
{
    GXSetNumChans(0);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    fn_7F63965C(CHANNEL_BOTH_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(HIDE_NO_SIDES);
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, format, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, format, 0);
}

#endif
