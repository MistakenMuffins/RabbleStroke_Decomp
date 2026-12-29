#include "graphics/view.h"
#include "graphics_library.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "shading/depth_state.h"
#include "graphics_numbers.h"

extern "C" {

// Gives everything that is drawn from now on, until RS_depthStateReset, the same depth, whatever its own is: the sky lies behind all things that way. The triangle here is
// larger than the picture and is never drawn itself, as both of its sides are left out; the graphics chip only takes the plane of depths from it.
void RS_depthStateSetPlane(float depth)
{
    DepthState *state = depth_state;

    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    RS_materialPrepareDraw(0);
    RS_materialSetupDraw(&depth_plane_material, &depth_plane_material.color, 0, 0, DRAW_PLAIN, 0, 0.0f, 0);
    RS_gfxSetCullMode(HIDE_ALL_SIDES);
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_TRIANGLES, 0, 3);
    RS_writePosition(100.0f, 100.0f, -depth);
    RS_writePosition(-100.0f, 100.0f, -depth);
    RS_writePosition(50.0f, -100.0f, -depth);
    fn_7F638424(1);
    state->plane_depth = depth;
}

// Allocates the state of the depth, and sets up the material of RS_depthStateSetPlane: white and plain, and it does not write its depth.
void RS_depthStateInit()
{
    DepthState *state = (DepthState *)RS_memAlloc(sizeof(DepthState), 256);
    depth_plane_material.kind = MATERIAL_KIND_PLAIN;
    depth_plane_material.flags = MATERIAL_KEEPS_DEPTH;
    depth_plane_material.color.r = 255;
    depth_plane_material.color.g = 255;
    depth_plane_material.color.b = 255;
    depth_plane_material.color.a = 255;
    depth_state = state;
    RS_depthStateReset();
}

// The depth is as usual again: things have their own, and are drawn where nothing nearer is.
void RS_depthStateReset()
{
    DepthState *state = depth_state;

    if (state->plane_depth != 0.0f) {
        fn_7F638424(0);
        state->plane_depth = 0.0f;
    }
    state->compare = PASSES_IF_LESS_OR_EQUAL;
}

// Sets how the depth is compared with what is there already, for all materials: PASSES_IF_LESS_OR_EQUAL ...
void RS_depthStateSetCompare(int compare)
{
    depth_state->compare = compare;
}

// Sets whether materials that are mixed with what is behind them write their depth as well. Those with MATERIAL_KEEPS_DEPTH never do.
void RS_depthStateSetBlendedWritesDepth(int writes_depth)
{
    depth_state->blended_writes_depth = writes_depth;
}

}
