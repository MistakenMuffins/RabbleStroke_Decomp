#ifndef MATERIAL_DRAW_H
#define MATERIAL_DRAW_H

// What RS_materialSetupDraw needs besides the stages of the materials themselves.

#include "shading/depth_state.h"
#include "graphics_library.h"
#include "shading/tev.h"
#include "math/vector.h"

typedef void (*MaterialStagesFunction)(Material *material, MaterialSetup *setup);

extern "C" {

// For each kind of material, the one that it is drawn as instead:
extern const int shining_material_kinds[MATERIAL_KIND_COUNT]; // it reflects what is around where it had a bright spot
extern const int kinds_without_shine_maps[MATERIAL_KIND_COUNT]; // DRAW_WITHOUT_SHINE_MAPS: it shines as much everywhere, not by its texture
extern const int kinds_without_light_bumps[MATERIAL_KIND_COUNT]; // DRAW_WITHOUT_LIGHT_BUMPS: without the bump map of MATERIAL_KIND_LIGHT_BUMPS... and MATERIAL_KIND_XYZ_BUMPS...
extern const int kinds_without_shine_and_reflection[MATERIAL_KIND_COUNT]; // DRAW_WITHOUT_SHINE_AND_REFLECTION: without a bright spot or a reflection
extern const int kinds_without_color_bumps[MATERIAL_KIND_COUNT]; // DRAW_WITHOUT_COLOR_BUMPS: without a bump map that is in the color texture
extern const int kinds_without_bumps[MATERIAL_KIND_COUNT]; // DRAW_WITHOUT_BUMPS: without that and without the one of MATERIAL_KIND_BUMPS...
extern const int kinds_without_glow_maps[MATERIAL_KIND_COUNT]; // DRAW_WITHOUT_GLOW_MAPS: it doesn't light up by itself
extern const signed char material_map_counts[MATERIAL_KIND_COUNT]; // how many texture maps each kind needs
extern const MaterialStagesFunction material_stage_functions[MATERIAL_KIND_COUNT];
extern const int light_channel_uses[16]; // StageCounters::channel_use for each combination of COUNTERS_...

void RS_materialAddPictureStage(StageCounters *counters, Matrix34 matrix, int picture);
void RS_materialAddTintStage(StageCounters *counters);
void RS_materialSetFullAlpha(StageCounters *counters, int flags);
void RS_materialSetAlphaTest(Material *material, unsigned int kind, StageCounters *counters, int has_vertex_alpha);

}

// Sets red, green and blue of a constant color.
inline void RS_setConstantColor(int constant, const Color &color)
{
    RS_constantColorSetRgb(constant, color.r, color.g, color.b);
}

// These three set a state of the graphics chip, if it changes and is not kept (RenderState::kept_states).
inline void RS_setBlending(int blending)
{
    RenderState *state = render_state;

    if (!(state->kept_states & KEEPS_BLENDING) && blending != state->blending) {
        switch (blending) {
        case BLENDING_NONE:
            GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, LOGIC_OLD);
            break;
        case BLENDING_ALPHA:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
            break;
        case BLENDING_ADD:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, LOGIC_OLD);
            break;
        case BLENDING_SUBTRACT:
            GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, LOGIC_OLD);
            break;
        case BLENDING_BEHIND:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_INVDSTALPHA, GX_BL_DSTALPHA, LOGIC_OLD);
            break;
        }
        state->blending = blending;
    }
}

inline void RS_setDepth(int function, int writes_depth)
{
    RenderState *state = render_state;

    if (!(state->kept_states & KEEPS_DEPTH) && (function != state->depth_function || writes_depth != (state->writes_depth != 0))) {
        GXSetZMode(1, function, (u8)writes_depth);
        state->depth_function = function;
        state->writes_depth = writes_depth;
    }
}

inline void RS_setCullMode(int mode)
{
    RenderState *state = render_state;

    if (!(state->kept_states & KEEPS_CULL_MODE) && mode != state->cull_mode) {
        GXSetCullMode(mode);
        state->cull_mode = mode;
    }
}

#endif
