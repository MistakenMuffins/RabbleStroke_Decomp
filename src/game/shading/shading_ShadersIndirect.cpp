#include "globals.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "objects/object_table.h"
#include "shading/material_stages.h"
#include "shading/tev.h"
#include "shading/texture_projection.h"

extern "C" {

// Which function sets up the stages for a material: a place in material_stage_functions (MATERIAL_KIND_...). It is in Material::kind, or that has bits for what the
// material has (MATERIAL_HAS_...).
int RS_materialGetKind(const Material *material)
{
    int kind = material->kind;

    if (kind >= 0)
        return kind;
    kind ^= MATERIAL_KIND_BITS;
    if (!(kind & MATERIAL_HAS_TEXTURE))
        return kind & MATERIAL_HAS_SHINE ? MATERIAL_KIND_PLAIN_SHINE : MATERIAL_KIND_PLAIN;
    if (kind & MATERIAL_HAS_BUMPS) {
        if (material->flags & MATERIAL_COLOR_HAS_BUMPS) {
            if (kind & MATERIAL_HAS_SHINE)
                return MATERIAL_KIND_BUMPS_IN_COLOR_SHINE_MAP;
            return MATERIAL_KIND_BUMPS_IN_COLOR;
        }
        return kind & MATERIAL_HAS_GLOW ? MATERIAL_KIND_BUMPS_GLOW : MATERIAL_KIND_BUMPS;
    }
    if (!(kind & MATERIAL_HAS_SHINE)) {
        if (kind & MATERIAL_HAS_LIGHT_BUMPS) {
            if (material->flags & MATERIAL_XYZ_BUMPS)
                return kind & MATERIAL_HAS_GLOW ? MATERIAL_KIND_XYZ_BUMPS_GLOW : MATERIAL_KIND_XYZ_BUMPS;
            return kind & MATERIAL_HAS_GLOW ? MATERIAL_KIND_LIGHT_BUMPS_GLOW : MATERIAL_KIND_LIGHT_BUMPS;
        }
        return kind & MATERIAL_HAS_GLOW ? MATERIAL_KIND_GLOW : MATERIAL_KIND_TEXTURE;
    }

    // The three groups that shine have the same order: plain, with a shine map, with glow, with both.
    int offset = 0;
    int first = MATERIAL_KIND_SHINE;

    if (kind & MATERIAL_HAS_LIGHT_BUMPS)
        first = MATERIAL_KIND_LIGHT_BUMPS_SHINE;
    if (material->flags & MATERIAL_XYZ_BUMPS)
        first = MATERIAL_KIND_XYZ_BUMPS_SHINE;
    if (kind & MATERIAL_HAS_SHINE_ALPHA)
        offset = 1;
    if (kind & MATERIAL_HAS_GLOW)
        offset |= 2;
    return first + offset;
}

// Sets up the stages for a material that bends what is behind it, like hot air: it is the picture so far, read a little to the side of where it belongs. How
// far is in a texture that moves in one of several ways. Another texture can say how well it is seen at each place.
void RS_materialStagesBend(Material *material, MaterialSetup *setup)
{
    BendSettings *bend = material->bend;
    StageCounters *counters = setup->counters;
    float offset[2][3]; // the matrix that says how far to the side the numbers in the offset texture move it
    Matrix34 first;
    Matrix34 second;

    RS_mtxFromScale(first, bend->first_scale);
    RS_mtxFromScale(second, bend->second_scale);
    if (bend->flags & BEND_JUMPS) {
        float x = RS_randFloat() * 0.2f;

        fn_8003ED90(first, x, RS_randFloat() * 0.5f, 0.0f);
        x = RS_randFloat() * 0.1f;
        fn_8003ED90(second, x, RS_randFloat() * 0.8f, 0.0f);
    } else if (bend->flags & BEND_FLOATS) {
        float time = shading_state->time;

        fn_8003ED90(first, cosf(time * 0.13f) * 1.2f, cosf(time * 0.09f) * 0.9f, 0.0f);
        fn_8003ED90(second, sinf(time * 0.11f) * 1.2f, cosf(time * 0.08f) * 1.3f, 0.0f);
    }
    GXLoadTexMtxImm(first, TEXTURE_MATRIX_1, MATRIX_IS_2X4);
    GXLoadTexMtxImm(second, TEXTURE_MATRIX_2, MATRIX_IS_2X4);
    fn_7F63A210(&post_fx->picture_texture, 0);
    fn_7F63A210(bend->offsets, 1);
    GXSetTexCoordGen2(0, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_15);
    GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_1, 0, SECOND_MATRIX_NONE);
    GXSetTexCoordGen2(2, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_2, 0, SECOND_MATRIX_NONE);

    int indirect_stage = counters->indirect_stage;
    int indirect_stage_2 = indirect_stage + 1;
    int subtracts = (bend->flags & BEND_SUBTRACTS) != 0;

    if (bend->flags & BEND_GLINTS) {
        RS_materialAddGlintStages(indirect_stage, indirect_stage_2, counters, subtracts);
    } else if (!(bend->flags & BEND_TWICE)) {
        fn_7F63B978(0, 0, 0, CHANNEL_NONE);
        fn_7F63B17C(indirect_stage, 1, 1);
        RS_bendStage(0, indirect_stage, GX_ITB_ST, INDIRECT_MATRIX_0, GX_ITW_OFF, 0);
        fn_7F63B728(0, COLOR_CONSTANT_K0);
        setTevColorOperation(0, GX_CC_KONST, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, subtracts, 1, 0, GX_TEVPREV);
        fn_7F63B784(0, ALPHA_CONSTANT_K0_A);
        stage_has_constant_alpha[0] = 1;
        setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
        RS_stageCountersAdd(counters, 1, 2, 2, 1);
    } else {
        fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        fn_7F63B978(1, 0, 0, CHANNEL_NONE);
        fn_7F63B17C(indirect_stage, 1, 1);
        fn_7F63B17C(indirect_stage_2, 2, 1);
        RS_bendStage(0, indirect_stage, GX_ITB_ST, INDIRECT_MATRIX_0, GX_ITW_0, 0);
        RS_bendStage(1, indirect_stage_2, GX_ITB_NONE, INDIRECT_MATRIX_0, GX_ITW_OFF, 1);
        setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        fn_7F63B728(1, COLOR_CONSTANT_K0);
        setTevColorOperation(1, GX_CC_KONST, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, subtracts, 1, 0, GX_TEVPREV);
        setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        fn_7F63B784(1, ALPHA_CONSTANT_K0_A);
        stage_has_constant_alpha[1] = 1;
        setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
        RS_stageCountersAdd(counters, 2, 3, 2, 2);
    }

    RS_memClear(offset, sizeof(offset));
    if (bend->flags & (BEND_TURNS | BEND_SWINGS)) {
        float angle = shading_state->time * bend->speed + ((unsigned int)bend >> 5 & 15); // each one starts elsewhere

        if (bend->flags & BEND_SWINGS)
            angle = sinf(angle) * 70.0f;

        float radians = angle * 0.0174532924f; // pi / 180
        float sine = sinf(radians);
        float cosine = cosf(radians);

        offset[0][0] = cosine * bend->x;
        offset[0][1] = -sine * bend->x;
        offset[1][0] = sine * bend->y;
        offset[1][1] = cosine * bend->y;
    } else {
        offset[0][0] = bend->flags & BEND_NOT_X ? 0.0f : bend->x;
        offset[1][1] = bend->flags & BEND_NOT_Y ? 0.0f : bend->y;
    }
    fn_7F63AEC0(INDIRECT_MATRIX_0, offset, bend->exponent);

    if (bend->flags & (BEND_ALPHA | BEND_ALPHA_IS_GREEN)) {
        int texture_map = counters->texture_map;
        int stage = counters->tev_stage;

        RS_stageCountersAdd(counters, 1, 0, 1, 0);
        fn_7F63A210(bend->alpha, texture_map);

        int texture_coord = RS_textureProjectionAddCoord(texture_projections->items, counters);

        fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
        if (bend->flags & BEND_COLORS_PARTS) {
            // Parts of it get another color: where a texel of the texture is the number in the alpha of bend->color, or one or two less, that color is added. A bias of 3 has a stage compare
            // its first two inputs; here it adds the third one where they are the same (GX_TEV_SUB).
            RS_stageCountersAdd(counters, 2, 0, 0, 0);

            int stage_2 = stage + 1;
            int stage_3 = stage + 2;

            fn_7F63B978(stage_2, texture_coord, texture_map, CHANNEL_NONE);
            fn_7F63B978(stage_3, texture_coord, texture_map, CHANNEL_NONE);
            setTevRegister(GX_TEVREG2, bend->color);
            setTevRegisterAlpha(GX_TEVREG1, bend->color.a - 1);
            setTevRegisterAlpha(GX_TEVREG0, bend->color.a - 2);
            setTevColor(stage, GX_CC_A2, GX_CC_TEXC, GX_CC_C2, GX_CC_CPREV, 3, 1, 1, 0, GX_TEVPREV);
            setTevColor(stage_2, GX_CC_A1, GX_CC_TEXC, GX_CC_C2, GX_CC_CPREV, 3, 1, 1, 0, GX_TEVPREV);
            setTevColor(stage_3, GX_CC_A0, GX_CC_TEXC, GX_CC_C2, GX_CC_CPREV, 3, 1, 1, 0, GX_TEVPREV);
            setTevAlphaSwap(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV, (bend->flags & BEND_ALPHA_IS_GREEN) != 0);
            RS_setConstantAlpha(stage_2, ALPHA_CONSTANT_1_2);
            setTevAlphaSwap(stage_2, GX_CA_A2, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV, 3, 1, 1, 3, GX_TEVPREV, GX_TEV_SWAP1);
            RS_setConstantAlpha(stage_3, ALPHA_CONSTANT_1_4);
            setTevAlphaSwap(stage_3, GX_CA_A1, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV, 3, 1, 1, 3, GX_TEVPREV, GX_TEV_SWAP1);
        } else {
            // BUG: the number of an alpha is used for a color. It does no harm, as this is never the first stage.
            setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
            setTevAlphaSwap(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV, (bend->flags & BEND_ALPHA_IS_GREEN) != 0);
        }
    }
}

// The stages for a material with BEND_GLINTS (RS_materialStagesBend). Only stage 1 reads the picture, moved by both offsets added up as with BEND_TWICE, and keeps it
// in register 1. Stages 2 and 3 have no texture: instead of a color channel they get CHANNEL_BUMP_FULL, one part of an offset from 0 to 1. Stage 2 takes S of the
// first offset, and stage 3 multiplies it by T of the second one. Stage 4 adds glint_color times that to the picture: a glint where both are high.
void RS_materialAddGlintStages(int indirect_stage, int indirect_stage_2, StageCounters *counters, int subtracts)
{
    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    fn_7F63B978(1, 0, 0, CHANNEL_NONE);
    fn_7F63B978(2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BUMP_FULL);
    fn_7F63B978(3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BUMP_FULL);
    fn_7F63B978(4, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    fn_7F63B17C(indirect_stage, 1, 1);
    fn_7F63B17C(indirect_stage_2, 2, 1);
    fn_7F63AE54(0, indirect_stage, 0, GX_ITB_ST, INDIRECT_MATRIX_0, GX_ITW_0, GX_ITW_0, 0, 0, 0);
    render_state->indirect_stages |= 1 << 0;
    fn_7F63AE54(1, indirect_stage_2, 0, GX_ITB_NONE, INDIRECT_MATRIX_0, GX_ITW_OFF, GX_ITW_OFF, 1, 0, 0);
    render_state->indirect_stages |= 1 << 1;
    fn_7F63AE54(2, indirect_stage, 0, GX_ITB_NONE, INDIRECT_MATRIX_0, GX_ITW_OFF, GX_ITW_OFF, 1, 0, 1);
    render_state->indirect_stages |= 1 << 2;
    fn_7F63AE54(3, indirect_stage_2, 0, GX_ITB_NONE, INDIRECT_MATRIX_0, GX_ITW_OFF, GX_ITW_OFF, 1, 0, 2);
    render_state->indirect_stages |= 1 << 3;
    setTevRegister(GX_TEVREG0, glint_color);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B728(1, COLOR_CONSTANT_K0);
    setTevColorOperation(1, GX_CC_KONST, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, subtracts, 1, 0, GX_TEVREG1);
    setTevColor(2, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASA, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(3, GX_CC_ZERO, GX_CC_CPREV, GX_CC_RASA, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(4, GX_CC_ZERO, GX_CC_C0, GX_CC_CPREV, GX_CC_C1, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B784(1, ALPHA_CONSTANT_K0_A);
    stage_has_constant_alpha[1] = 1;
    setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(4, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    RS_stageCountersAdd(counters, 5, 3, 2, 2);
}

// Sets how a material bends what is seen through it.
void RS_materialSetBend(Material *material, BendSettings *bend)
{
    material->bend = bend;
}

}
