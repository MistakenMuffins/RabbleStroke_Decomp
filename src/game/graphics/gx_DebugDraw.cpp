#include "graphics/view.h"
#include "graphics_library.h"
#include "shading/tev.h"
#include "graphics_numbers.h"

// Sets up the graphics chip for drawing lines in one color. Only RS_lineDraw uses it.
void RS_lineSetupDraw()
{
    RS_shadingResetMaterial(shading_state);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXSetLineWidth(6, LINE_TEXTURE_SAME); // in sixths of a pixel
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_CLAMPED, FALLOFF_NONE);
    GXSetNumChans(1);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ONE, LOGIC_BLACK);
    GXSetZMode(1, PASSES_IF_LESS_OR_EQUAL, 1);
    GXSetCullMode(HIDE_NO_SIDES);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_NORMAL, STORED_NOT);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_NOT);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    setTevColor(0, GX_CC_ZERO, GX_CC_C0, GX_CC_ONE, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
}

// Draws a line in the world, in one color and one pixel wide: the cable of a character's harpoon, and a laser that is an object of its own.
void RS_lineDraw(const Vec3 *from, const Vec3 *to, u8 r, u8 g, u8 b)
{
    Color color = {r, g, b, 255};

    RS_shadingResetMaterial(shading_state);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], POSITION_MATRIX_0);
    GXLoadNrmMtxImm(current_view->camera->view_matrix[0], POSITION_MATRIX_0);
    RS_lineSetupDraw();
    GXSetTevColor(GX_TEVREG0, color);
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_LINES, 0, 2);
    RS_writePosition(from->u.values[0], from->u.values[1], from->u.values[2]);
    RS_writePosition(to->u.values[0], to->u.values[1], to->u.values[2]);
}
