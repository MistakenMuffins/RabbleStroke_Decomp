#include "audio/atmosphere.h"
#include "effects/effect.h"
#include "effects/marks.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "landscape/ground_shading.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "shading/chip_lights.h"
#include "shading/layered_fog.h"
#include "shading/light_set.h"

// The texture matrices of the ground, two rows each. ground_material_matrices has those of the materials, and TEXTURE_MATRIX_4 lays a mask on a cell.
enum {
    RELIEF_MATRIX = TEXTURE_MATRIX_0, // emboss or bumps
    FAR_DETAIL_MATRIX = 32,
    CLOUD_MATRIX = 34,
    LIGHT_PICTURE_MATRIX = 44 // GroundShader::turn_matrix: three rows
};

// GroundShader::relief_place: on which of the materials the relief is seen, or the holes. The first material is where the color of the mask is, the second one
// where its alpha is, and the third one on what is left. With only two materials the second one is what the first one leaves.
enum {
    RELIEF_NOWHERE = 0,
    RELIEF_EVERYWHERE = 1,
    RELIEF_ON_FIRST = 2,
    RELIEF_NOT_ON_FIRST = 3,
    RELIEF_ON_SECOND = 4,
    RELIEF_NOT_ON_SECOND = 5,
    RELIEF_NOT_ON_THIRD = 6,
    RELIEF_ON_THIRD = 7
};

// For GroundShader::used_... and the like: nothing yet.
#define NONE_USED 0xffff
#define NO_BLEND_USED 255

// Sets up everything that is the same for the whole ground, before a view draws it.
// has_bumps: a material that the view sees has some; low, high: the height of its lowest and of its highest place, for the layered fog.
void RS_groundShaderBegin(GroundShader *shader, int has_bumps, float low, float high)
{
    RS_materialPrepareDraw(has_bumps ? 64 : 0); // the last one of MATERIALS_ANY_BUMPS: a picture of the light
    RS_materialRestoreState(0);
    RS_gfxSetDepth(PASSES_IF_LESS_OR_EQUAL, 1);
    RS_lightsUseGlobal();
    Viewport *viewport = current_view->viewport;
    RS_viewportSetWritesAlpha(viewport, 1);
    RS_viewportSetFixedAlpha(viewport, 1, 0);
    shader->fog_layers = RS_layeredFogObjectMask(0, (low + high) * 0.5f, (high - low) * 0.5f);
    shader->color_scale = RS_lightSetGetColorScale(current_light_set_bit);
    shader->flags = RS_scatteringIsOn() ? GROUND_DRAW_HAZE : 0;
    RS_groundShaderSetupChannels(shader, RS_scatteringIsOn());
    RS_groundShaderLoadMatrices(shader);

    // The graphics chip has nothing of what it needs yet.
    shader->unk_7b = 0;
    shader->tests_alpha = 0;
    shader->used_blend = NO_BLEND_USED;
    shader->used_matrices[0] = shader->used_matrices[1] = shader->used_matrices[2] = NONE_USED;
    shader->used_flags = shader->used_blending = NONE_USED;
    shader->used_materials[0] = shader->used_materials[1] = shader->used_materials[2] = NONE_USED;

    // How much the textures of the ground are needed: the higher the camera is above it, the less, and from 30 on not at all.
    ViewCamera *camera = current_view->camera;
    float height;
    RS_landscapeSampleHeight(camera->draw_position.u.values[0], camera->draw_position.u.values[2], &height, 0);
    height = camera->draw_position.u.values[1] - height;
    height = 1.0f - RS_clamp(height, 0.0f, 30.0f) / 30.0f;
    float weight = shader->textures->texture_weight * 0.8f;
    shader->texture_weight = height * weight;
}

// Sets up the graphics chip for the next strip of the ground: which materials it has, and what is drawn with them.
// key: GROUND_KEY_...; is_needed: the textures of the materials get a higher priority for the streaming.
void RS_groundShaderSetupDraw(GroundShader *shader, unsigned int key, unsigned short flags, int is_needed)
{
    StageCounters counters;
    GroundTextures *textures = shader->textures;
    flags = RS_groundShaderAddCommonFlags(shader, flags, key >> 23 & 1);
    shader->key = key;
    shader->materials[0] = key >> 2 & GROUND_KEY_MATERIAL;
    shader->materials[1] = key >> 9 & GROUND_KEY_MATERIAL;
    shader->materials[2] = key >> 16 & GROUND_KEY_MATERIAL;
    unsigned short material = shader->materials[0];
    unsigned short material_2 = shader->materials[1];
    unsigned short material_3 = shader->materials[2];
    unsigned short count = key & GROUND_KEY_COUNT;
    if (is_needed) {
        for (unsigned int i = 0; i < count; i++)
            RS_texturePrioritiesRaise(texture_priorities, shader->RS_getTexture(shader->materials[i]), shader->texture_weight * 0.75f);
    }
    if (shader->textures->has_material_relief || shader->textures->has_holes)
        flags = RS_groundShaderFindRelief(shader, flags, count);
    else
        shader->relief_materials = 0;

    RS_materialRestoreState(0);
    RS_stageCountersClear(&counters);
    shader->shares_far_detail = shader->textures->clouds_are_in_alpha
        && (flags & (GROUND_DRAW_CLOUDS | GROUND_DRAW_FAR_DETAIL)) == (GROUND_DRAW_CLOUDS | GROUND_DRAW_FAR_DETAIL);
    if (textures->replaces_far_detail && (flags & (GROUND_DRAW_FAR_DETAIL | GROUND_DRAW_FAR_DETAIL_FADES)) == GROUND_DRAW_FAR_DETAIL) {
        // So far away that only the far detail is seen.
        if (count > 1)
            RS_stageCountersAdd(&counters, 0, 0, 1, 0); // the first texture map stays that of the mask
        shader->relief_place = RELIEF_EVERYWHERE;
        RS_groundShaderAddReplacingFarDetail(shader, &counters, flags, 0);
    } else {
        switch (count) {
        case 1:
            RS_groundShaderAddOneMaterial(shader, &counters, material, flags);
            break;
        case 2:
            RS_groundShaderAddTwoMaterials(shader, &counters, material, material_2, flags);
            break;
        case 3:
            RS_groundShaderAddThreeMaterials(shader, &counters, material, material_2, material_3, flags);
            break;
        }
    }
    RS_groundShaderAddLight(shader, &counters, flags);
    if (flags & GROUND_DRAW_FOG)
        RS_layeredFogAddStages(&counters, shader->fog_layers, 0);
    if (flags & GROUND_DRAW_HAZE)
        RS_scatteringAddStages(&counters, 255, 0);
    int is_blended = flags & GROUND_DRAW_BLENDED;
    RS_stageCountersApply(&counters);

    if (is_blended != shader->used_blending) {
        RS_gfxSetBlending(is_blended ? BLENDING_ALPHA : BLENDING_NONE);
        shader->used_blending = is_blended;
    }
    int has_holes = flags & GROUND_DRAW_HOLES;
    if (has_holes) {
        if (!shader->tests_alpha) {
            GXSetAlphaCompare(PASSES_IF_GREATER_OR_EQUAL, 128, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
            GXSetZCompLoc(0); // the depth is only tested and written after the alpha is known
            shader->tests_alpha = 1;
        }
    } else if (shader->tests_alpha) {
        GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
        GXSetZCompLoc(1);
        shader->tests_alpha = 0;
    }
    if (count > 1) {
        int blend = count - 2;
        if (blend != shader->used_blend) {
            fn_7F63A210(&textures->blends[blend], 0); // its pixels are chosen for each cell: LandscapeData::masks
            shader->used_blend = blend;
        }
    } else {
        shader->used_blend = NO_BLEND_USED;
    }
    shader->used_materials[0] = material;
    shader->used_materials[1] = material_2;
    shader->used_materials[2] = material_3;
    shader->used_flags = flags;
}

// Adds the stages for ground of one material: its texture, and before that the far detail.
void RS_groundShaderAddOneMaterial(GroundShader *shader, StageCounters *counters, unsigned short material, unsigned short flags)
{
    int has_far_detail = (flags & GROUND_DRAW_FAR_DETAIL) != 0;

    if (has_far_detail)
        RS_groundShaderAddFarDetail(shader, counters, flags, 0);

    int stage = counters->tev_stage;
    int coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, RS_groundShaderLoadMaterialMatrix(shader, material, 0), 0, SECOND_MATRIX_NONE);
    int map = counters->texture_map;
    RS_stageCountersAdd(counters, 1, 0, 1, 0);
    fn_7F63A210(shader->RS_getTexture(material), map);
    fn_7F63B978(stage, coord, map, CHANNEL_BOTH_0);
    if (has_far_detail && shader->textures->replaces_far_detail)
        setTevColor(stage, GX_CC_C0, GX_CC_TEXC, GX_CC_RASA, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    else
        setTevColor(stage, GX_CC_ZERO, has_far_detail ? GX_CC_C0 : GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    shader->relief_place = ground_relief_places[0][shader->relief_materials];
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, shader->relief_place == RELIEF_EVERYWHERE ? GX_CA_KONST : GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
}

// Adds the stages for ground where two materials meet: their textures, mixed by the mask. The far detail comes after them.
void RS_groundShaderAddTwoMaterials(GroundShader *shader, StageCounters *counters, unsigned short material, unsigned short material_2,
                                    unsigned short flags)
{
    int blend_stage = counters->tev_stage;
    int stage = blend_stage + 1;
    int stage_2 = blend_stage + 2;
    int coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, RS_groundShaderLoadMaterialMatrix(shader, material, 0), 0, SECOND_MATRIX_NONE);
    int blend_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, TEXTURE_MATRIX_4, 0, SECOND_MATRIX_NONE);
    int blend_map = counters->texture_map;
    int map = blend_map + 1;
    int map_2;
    int coord_2;

    // One texture or one matrix is enough if both materials have the same.
    RS_stageCountersAdd(counters, 3, 0, 2, 0);
    fn_7F63A210(shader->RS_getTexture(material), map);
    map_2 = map;
    if (shader->textures->materials[material].texture != shader->textures->materials[material_2].texture) {
        map_2 = counters->texture_map;
        RS_stageCountersAdd(counters, 0, 0, 1, 0);
        fn_7F63A210(shader->RS_getTexture(material_2), map_2);
    }
    if (shader->textures->materials[material].texture_matrix_number == shader->textures->materials[material_2].texture_matrix_number)
        coord_2 = coord;
    else
        coord_2 = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, RS_groundShaderLoadMaterialMatrix(shader, material_2, 1), 0, SECOND_MATRIX_NONE);

    fn_7F63B978(blend_stage, blend_coord, blend_map, CHANNEL_NONE);
    fn_7F63B978(stage, coord, map, CHANNEL_NONE);
    fn_7F63B978(stage_2, coord_2, map_2, CHANNEL_NONE);
    setTevColor(blend_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVREG0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_2, GX_CC_TEXC, GX_CC_ZERO, GX_CC_A0, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVREG2);
    setTevAlpha(blend_stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVREG0);

    // How much of the relief is seen here goes into the alpha.
    int d = GX_CA_ZERO;
    int c = GX_CA_ZERO;
    int a = GX_CA_ZERO;
    shader->relief_place = ground_relief_places[1][shader->relief_materials];
    switch (shader->relief_place) {
    case RELIEF_ON_FIRST:
        d = GX_CA_A0;
        break;
    case RELIEF_NOT_ON_FIRST:
        a = GX_CA_KONST;
        c = GX_CA_A0;
        break;
    case RELIEF_EVERYWHERE:
        d = GX_CA_KONST;
        break;
    }
    setTevAlpha(stage, a, GX_CA_ZERO, c, d, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage_2), 0, 0, 1, 0, GX_TEVPREV);
    if (flags & GROUND_DRAW_FAR_DETAIL)
        RS_groundShaderAddFarDetail(shader, counters, flags, 1);
}

// Adds the stages for ground where three materials meet: their textures, mixed by the color and the alpha of the mask. The far detail comes after them.
void RS_groundShaderAddThreeMaterials(GroundShader *shader, StageCounters *counters, unsigned short material, unsigned short material_2,
                                      unsigned short material_3, unsigned short flags)
{
    int coords[GROUND_MATERIAL_COUNT];
    int maps[GROUND_MATERIAL_COUNT];
    int blend_stage = counters->tev_stage;
    int blend_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, TEXTURE_MATRIX_4, 0, SECOND_MATRIX_NONE);
    int stage = blend_stage + 1;
    int blend_map = counters->texture_map;
    int stage_2 = blend_stage + 2;
    int alpha_stage = blend_stage + 3;
    int stage_3 = blend_stage + 4;

    RS_stageCountersAdd(counters, 5, 0, 1, 0);

    // Each texture and each matrix is only loaded once, if some of the materials have the same.
    if (shader->key & GROUND_KEY_SHARES_TEXTURES) {
        unsigned short used[GROUND_MATERIAL_COUNT];
        unsigned short count = 0;

        used[0] = used[1] = used[2] = NONE_USED;
        for (unsigned short i = 0; i < GROUND_MATERIAL_COUNT; i++) {
            unsigned short number = shader->materials[i];
            unsigned short j;

            for (j = 0; j < count; j++) {
                if (used[j] == shader->textures->materials[number].texture) {
                    maps[i] = maps[j];
                    break;
                }
            }
            if (j == count) {
                maps[i] = counters->texture_map;
                RS_stageCountersAdd(counters, 0, 0, 1, 0);
                fn_7F63A210(shader->RS_getTexture(number), maps[i]);
                used[count] = shader->textures->materials[number].texture;
                count++;
            }
        }
    } else {
        maps[0] = counters->texture_map;
        maps[1] = counters->texture_map + 1;
        maps[2] = counters->texture_map + 2;
        RS_stageCountersAdd(counters, 0, 0, 3, 0);
        fn_7F63A210(shader->RS_getTexture(material), maps[0]);
        fn_7F63A210(shader->RS_getTexture(material_2), maps[1]);
        fn_7F63A210(shader->RS_getTexture(material_3), maps[2]);
    }
    if (shader->key & GROUND_KEY_SHARES_MATRICES) {
        unsigned short used[GROUND_MATERIAL_COUNT];
        unsigned short count = 0;

        used[0] = used[1] = used[2] = NONE_USED;
        for (unsigned short i = 0; i < GROUND_MATERIAL_COUNT; i++) {
            unsigned short number = shader->materials[i];
            unsigned short j;

            for (j = 0; j < count; j++) {
                if (used[j] == shader->textures->materials[number].texture_matrix_number) {
                    coords[i] = coords[j];
                    break;
                }
            }
            if (j == count) {
                coords[i] = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, RS_groundShaderLoadMaterialMatrix(shader, number, count), 0,
                                                        SECOND_MATRIX_NONE);
                used[count] = shader->textures->materials[number].texture_matrix_number;
                count++;
            }
        }
    } else {
        coords[0] = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, RS_groundShaderLoadMaterialMatrix(shader, material, 0), 0, SECOND_MATRIX_NONE);
        coords[1] = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, RS_groundShaderLoadMaterialMatrix(shader, material_2, 1), 0, SECOND_MATRIX_NONE);
        coords[2] = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, RS_groundShaderLoadMaterialMatrix(shader, material_3, 2), 0, SECOND_MATRIX_NONE);
    }

    fn_7F63B978(blend_stage, blend_coord, blend_map, CHANNEL_NONE);
    fn_7F63B978(stage, coords[0], maps[0], CHANNEL_NONE);
    fn_7F63B978(stage_2, coords[1], maps[1], CHANNEL_NONE);
    fn_7F63B978(alpha_stage, blend_coord, blend_map, CHANNEL_NONE);
    fn_7F63B978(stage_3, coords[2], maps[2], CHANNEL_NONE);
    setTevColor(blend_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVREG0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_A0, GX_CC_TEXC, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(alpha_stage, GX_CC_C0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_A0, 0, 0, 1, 0, GX_TEVREG1);
    setTevColor(stage_3, GX_CC_TEXC, GX_CC_ZERO, GX_CC_C1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVREG2);
    setTevAlpha(blend_stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVREG0);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    // How much of the relief is seen here goes into the alpha.
    shader->relief_place = ground_relief_places[2][shader->relief_materials];
    int c_3 = GX_CA_ZERO;
    int a_3 = GX_CA_ZERO;
    int c = GX_CA_ZERO;
    int a = GX_CA_ZERO;
    int c_2 = GX_CA_ZERO;
    int d_3 = GX_CA_APREV;
    int d = GX_CA_APREV;
    int d_2 = GX_CA_ZERO;
    int a_2 = GX_CA_ZERO;
    switch (shader->relief_place) {
    case RELIEF_ON_FIRST:
        d = GX_CA_TEXA; // the color of the mask: this stage has GX_TEV_SWAP1
        break;
    case RELIEF_ON_SECOND:
        d_2 = GX_CA_A0;
        break;
    case RELIEF_NOT_ON_THIRD:
        d_2 = GX_CA_A0;
        a = GX_CA_TEXA;
        break;
    case RELIEF_ON_THIRD:
        d_2 = GX_CA_A0;
        a = GX_CA_TEXA;
        a_3 = GX_CA_KONST;
        c_3 = GX_CA_APREV;
        d_3 = GX_CA_ZERO;
        break;
    case RELIEF_NOT_ON_SECOND:
        a_2 = GX_CA_KONST;
        c_2 = GX_CA_A0;
        break;
    case RELIEF_NOT_ON_FIRST:
        a = GX_CA_KONST;
        c = GX_CA_TEXA;
        break;
    case RELIEF_EVERYWHERE:
        d_2 = GX_CA_KONST;
        break;
    }
    setTevAlpha(stage_2, a_2, GX_CA_ZERO, c_2, d_2, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlphaSwap(alpha_stage, a, GX_CA_ZERO, c, d, 0, 0, 1, 0, GX_TEVPREV, GX_TEV_SWAP1);
    setTevAlpha(stage_3, a_3, GX_CA_ZERO, c_3, d_3, 0, 0, 1, 0, GX_TEVPREV);
    if (flags & GROUND_DRAW_FAR_DETAIL)
        RS_groundShaderAddFarDetail(shader, counters, flags, 1);
}

// Adds the stages for the far detail of the ground, which makes the other textures brighter or darker. With GROUND_DRAW_FAR_DETAIL_FADES it gets weaker nearby:
// the larger the alpha of the first color of the vertices is (LandscapeVertex::blend), the less it does. is_after: the materials are in register 2 already.
// Else they come next.
void RS_groundShaderAddMultipliedFarDetail(GroundShader *shader, StageCounters *counters, unsigned short flags, int is_after)
{
    int stage = counters->tev_stage;
    int coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, FAR_DETAIL_MATRIX, 0, SECOND_MATRIX_NONE);
    int map = counters->texture_map;

    RS_stageCountersAdd(counters, 1, 0, 1, 0);
    fn_7F63A210(shader->textures->far_detail, map);
    shader->far_detail_map = map;
    if (flags & GROUND_DRAW_FAR_DETAIL_FADES) {
        fn_7F63B978(stage, coord, map, CHANNEL_BOTH_0);
        setTevColor(stage, GX_CC_TEXC, GX_CC_ONE, GX_CC_RASA, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG0);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
        if (is_after) {
            RS_stageCountersAdd(counters, 1, 0, 0, 0);
            stage++;
            fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
            setTevColor(stage, GX_CC_ZERO, GX_CC_C2, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG2);
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
        }
    } else {
        fn_7F63B978(stage, coord, map, CHANNEL_NONE);
        setTevColor(stage, GX_CC_ZERO, is_after ? GX_CC_C2 : GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, is_after ? GX_TEVREG2 : GX_TEVREG0);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
    }
}

// Adds a stage for the far detail of the ground, which takes the place of the other textures far away. is_after: the materials are in register 2 already, and
// the alpha of the first color of the vertices says how much of them is left. Else the materials come next, or with neither them nor
// GROUND_DRAW_FAR_DETAIL_FADES the far detail is all that is seen.
void RS_groundShaderAddReplacingFarDetail(GroundShader *shader, StageCounters *counters, unsigned short flags, int is_after)
{
    int stage = counters->tev_stage;
    int coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, FAR_DETAIL_MATRIX, 0, SECOND_MATRIX_NONE);
    int map = counters->texture_map;

    RS_stageCountersAdd(counters, 1, 0, 1, 0);
    fn_7F63A210(shader->textures->far_detail, map);
    shader->far_detail_map = map;
    fn_7F63B978(stage, coord, map, CHANNEL_BOTH_0);
    int fades = (flags & GROUND_DRAW_FAR_DETAIL_FADES) != 0;
    if (is_after)
        setTevColor(stage, GX_CC_TEXC, GX_CC_C2, GX_CC_RASA, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    else
        setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, fades ? GX_TEVREG0 : GX_TEVREG2);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
}

// Adds the stages that all of the ground has: the light with the shadows of the clouds, the relief, and at the end the colors of the materials,
// which are in register 2, times the light.
void RS_groundShaderAddLight(GroundShader *shader, StageCounters *counters, unsigned short flags)
{
    int stage;
    int has_clouds = (flags & GROUND_DRAW_CLOUDS) != 0;

    if (flags & GROUND_DRAW_HAZE) {
        if (has_clouds)
            RS_groundShaderAddClouds(shader, counters, 1);
        stage = counters->tev_stage;
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_1);
        fn_7F63B728(stage, COLOR_CONSTANT_K0);
        int light = GX_CC_RASA;
        if (has_clouds)
            light = GX_CC_CPREV; // that of the stage before has the shadows of the clouds
        setTevColor(stage, GX_CC_ZERO, light, GX_CC_KONST, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
    } else {
        if (!has_clouds) {
            stage = counters->tev_stage;
            RS_stageCountersAdd(counters, 1, 0, 0, 0);
            fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
            setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
        } else {
            RS_groundShaderAddClouds(shader, counters, 0);
        }
        stage = counters->tev_stage;
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_1);
        setTevColor(stage, GX_CC_ZERO, GX_CC_RASA, GX_CC_CPREV, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
    }

    if (flags & GROUND_DRAW_RELIEF) {
        if (shader->textures->emboss || flags & GROUND_DRAW_EMBOSS)
            RS_groundShaderAddEmboss(shader, counters, flags);
        else if (shader->textures->bumps || flags & GROUND_DRAW_BUMPS)
            RS_groundShaderAddBumps(shader, counters, flags);
    }

    stage = counters->tev_stage;
    RS_stageCountersAdd(counters, 1, 0, 0, 0);
    fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_C2, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, shader->color_scale, GX_TEVPREV);
    if (flags & GROUND_DRAW_BLENDED)
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA, 0, 0, 1, 0, GX_TEVPREV);
    else if (flags & GROUND_DRAW_HOLES)
        setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    else
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
}

// Adds a stage that makes the light on the ground darker where the shadow of a cloud is. uses_alpha: the light is in the alpha of the second color, else it is
// the first color. The texture of the clouds is bright where there is shadow; the picture of a projected light is bright where there is light.
void RS_groundShaderAddClouds(GroundShader *shader, StageCounters *counters, int uses_alpha)
{
    int stage = counters->tev_stage;
    int map;
    int coord;

    RS_stageCountersAdd(counters, 1, 0, 0, 0);
    if (!shader->shares_far_detail) {
        map = counters->texture_map;
        RS_stageCountersAdd(counters, 0, 0, 1, 0);
    } else {
        map = shader->far_detail_map;
    }
    if (!shader->textures->cloud_light)
        coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, CLOUD_MATRIX, 0, SECOND_MATRIX_NONE);
    else
        coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_11);
    fn_7F63A210(shader->textures->clouds, map);
    fn_7F63B978(stage, coord, map, uses_alpha ? CHANNEL_BOTH_1 : CHANNEL_BOTH_0);

    int shadow = shader->textures->clouds_are_in_alpha ? GX_CC_TEXA : GX_CC_TEXC;
    int light = uses_alpha ? GX_CC_RASA : GX_CC_RASC;
    if (!shader->textures->cloud_light)
        setTevColor(stage, light, GX_CC_ZERO, shadow, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    else
        setTevColor(stage, GX_CC_ZERO, light, shadow, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
}

// Adds three stages for the relief of the ground by embossing: the texture is read twice, the second time a little towards the main light. The
// difference makes the light brighter or darker.
void RS_groundShaderAddEmboss(GroundShader *shader, StageCounters *counters, unsigned short flags)
{
    int function = main_light_number + COORDS_BY_BUMP_0; // moves the coordinates towards that light
    int stage = counters->tev_stage;
    int map = counters->texture_map;
    int next_stage = stage + 1;
    int coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, RELIEF_MATRIX, 0, SECOND_MATRIX_NONE);
    int last_stage = stage + 2;
    // coord + 12: they are made from the coordinates that there are already.
    int moved_coord = RS_stageCountersReserveBumpCoord(counters, function, coord + 12, next_stage, map, 255);
    TextureObject *texture;

    RS_stageCountersAdd(counters, 3, 0, 1, 0);
    if (flags & GROUND_DRAW_EMBOSS)
        texture = shader->RS_getRelief(shader->relief_material);
    else
        texture = shader->textures->emboss;
    fn_7F63A210(texture, map);
    RS_texturePrioritiesRaise(texture_priorities, texture, shader->texture_weight);
    fn_7F63B978(stage, coord, map, CHANNEL_BOTH_0);
    fn_7F63B978(next_stage, moved_coord, map, CHANNEL_NONE);
    fn_7F63B978(last_stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_CPREV, 0, 0, 0, 0, GX_TEVREG0);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_C0, 0, 1, 1, 0, GX_TEVREG0);
    setTevColor(last_stage, GX_CC_CPREV, GX_CC_C0, GX_CC_A0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, flags & GROUND_DRAW_EMBOSS ? GX_CA_APREV : GX_CA_KONST, GX_CA_RASA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG0);
    setTevAlpha(next_stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(next_stage), 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(last_stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(last_stage), 0, 0, 1, 0, GX_TEVPREV);
}

// Adds the stages for the relief of the ground with a bump map: an indirect stage, in which the map moves where the picture of the light is read.
void RS_groundShaderAddBumps(GroundShader *shader, StageCounters *counters, unsigned short flags)
{
    int bump_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, RELIEF_MATRIX, 0, SECOND_MATRIX_NONE);
    int light_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_NORMAL, LIGHT_PICTURE_MATRIX, 1, SECOND_MATRIX_1);
    int bump_map = counters->texture_map;
    int indirect_stage = counters->indirect_stage;
    int stage;

    RS_stageCountersAdd(counters, 0, 0, 2, 1);
    int light_map = bump_map + 1;
    if (flags & GROUND_DRAW_BUMPS)
        fn_7F63A210(shader->RS_getRelief(shader->relief_material), bump_map);
    else
        fn_7F63A210(shader->textures->bumps, bump_map);
    RS_lightSetLoadMap(0, light_map);

    int strength = flags & GROUND_DRAW_BUMPS ? GX_CA_APREV : GX_CA_KONST;
    int where = GX_CC_A0;
    int before;
    if (flags & GROUND_DRAW_HAZE) {
        before = GX_CC_C0;
        stage = counters->tev_stage;
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
        fn_7F63B978(stage, light_coord, light_map, CHANNEL_BOTH_0);
        setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVREG0);
        setTevAlpha(stage, GX_CA_ZERO, strength, GX_CA_RASA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG0);
    } else {
        before = GX_CC_RASC;
        if (strength == GX_CA_APREV && shader->relief_place != RELIEF_NOWHERE && shader->relief_place != RELIEF_EVERYWHERE) {
            stage = counters->tev_stage;
            RS_stageCountersAdd(counters, 1, 0, 0, 0);
            fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
            setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_APREV, GX_CA_RASA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG0);
        } else {
            where = shader->relief_place == RELIEF_EVERYWHERE ? GX_CC_RASA : GX_CC_ZERO;
        }
    }

    stage = counters->tev_stage;
    RS_stageCountersAdd(counters, 2, 0, 0, 0);
    int next_stage = stage + 1;
    fn_7F63B17C(indirect_stage, bump_coord, bump_map);
    fn_7F63AE54(stage, indirect_stage, 0, GX_ITB_STU, INDIRECT_MATRIX_0, GX_ITW_OFF, GX_ITW_OFF, 0, 0, 0);
    render_state->indirect_stages |= 1 << stage;
    fn_7F63B978(stage, light_coord, light_map, CHANNEL_BOTH_0);
    fn_7F63B978(next_stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, before, GX_CC_TEXC, where, before, 0, 1, 0, 0, GX_TEVREG0);
    setTevColor(next_stage, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(next_stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(next_stage), 0, 0, 1, 0, GX_TEVPREV);
}

// Finds out which of the materials that are drawn next have a relief of their own, or holes, and adds that to the flags. If none has a relief,
// GROUND_DRAW_RELIEF is taken away. There is only room for one relief: that of the last material which has one.
unsigned short RS_groundShaderFindRelief(GroundShader *shader, unsigned short flags, unsigned int count)
{
    unsigned int i;

    shader->relief_materials = 0;
    int has_emboss = 0;
    if (shader->textures->has_material_relief && flags & GROUND_DRAW_RELIEF) {
        for (i = 0; i < count; i++) {
            if (shader->textures->materials[shader->materials[i]].flags & (LANDSCAPE_MATERIAL_EMBOSS | LANDSCAPE_MATERIAL_BUMPS)) {
                shader->relief_material = shader->materials[i];
                has_emboss = shader->textures->materials[shader->materials[i]].flags >> 1 & 1; // LANDSCAPE_MATERIAL_EMBOSS
                shader->relief_materials |= 1 << i;
            }
        }
        if (shader->relief_materials)
            flags |= has_emboss ? GROUND_DRAW_EMBOSS : GROUND_DRAW_BUMPS;
        else
            flags &= ~GROUND_DRAW_RELIEF;
    } else if (shader->textures->has_holes && !(flags & GROUND_DRAW_BLENDED)) {
        for (i = 0; i < count; i++) {
            if (shader->textures->materials[shader->materials[i]].flags & LANDSCAPE_MATERIAL_HOLES)
                shader->relief_materials |= 1 << i;
        }
        if (shader->relief_materials)
            flags |= GROUND_DRAW_HOLES;
    }
    return flags;
}

// Sets up the two color channels of the graphics chip for the ground. The light that comes from everywhere goes into the first one, whose light the shadows of
// the clouds make darker, only if there is no haze and a projected light that is meant to do that makes them; else into the second one.
void RS_groundShaderSetupChannels(GroundShader *shader, int has_haze)
{
    ProjectedLight *cloud_light = shader->textures->cloud_light;

    if (has_haze) {
        RS_shadingSetChanCtrl(CHANNELS_HAZE_LIGHTS_AND_POINTS, COLOR_OF_VERTEX, COLOR_OF_VERTEX, 1, 1);
        Color *color = RS_scatteringGetLightColor();
        RS_constantColorSetRgb(0, color->r, color->g, color->b);
    } else {
        RS_shadingSetChanCtrl(CHANNELS_LIGHTS_AND_POINTS, COLOR_OF_REGISTER, COLOR_OF_VERTEX, 1, 0);
        fn_7F63965C(CHANNEL_ALPHA_1, 0, COLOR_OF_REGISTER, COLOR_OF_VERTEX, 0, DIFFUSE_NONE, FALLOFF_NONE);
    }
    if (cloud_light && cloud_light->flags & PROJECTED_LIGHT_MODULATES_AMBIENT && !has_haze) {
        GXSetChanAmbColor(CHANNEL_BOTH_0, (const Color &)current_light_set->ambient_color);
        GXSetChanAmbColor(CHANNEL_BOTH_1, render_state->black);
    } else {
        GXSetChanAmbColor(CHANNEL_BOTH_0, render_state->black);
        GXSetChanAmbColor(CHANNEL_BOTH_1, (const Color &)current_light_set->ambient_color);
    }
    GXSetChanMatColor(CHANNEL_BOTH_0, render_state->white);
    GXSetChanMatColor(CHANNEL_BOTH_1, render_state->white);
}

// Keeps the materials and textures of the ground of a level. The other textures come later.
GroundTextures::GroundTextures(LandscapeMaterial *materials, LandscapeTexture *textures, TextureObject *blends, unsigned short flags)
{
    RS_memClear(this, sizeof(GroundTextures));
    this->materials = materials;
    this->textures = textures;
    this->blends = blends;
    has_fog_by_strip = flags & GROUND_FOG_BY_STRIP;
    has_material_emboss = flags & GROUND_HAS_EMBOSS;
    has_material_bumps = flags & GROUND_HAS_BUMPS;
    has_holes = flags & GROUND_HAS_HOLES;
    has_relief = has_material_relief = has_material_bumps || has_material_emboss;
    clouds_are_in_alpha = flags & GROUND_CLOUDS_IN_ALPHA;
    RS_groundTexturesMakeBumpMatrix(this, 1.0f, 1);
}

// Sets the texture for embossing the whole ground.
void RS_groundTexturesSetEmboss(GroundTextures *textures, TextureObject *emboss)
{
    textures->emboss = emboss;
    textures->has_relief = 1;
}

// Sets the bump map of the whole ground.
void RS_groundTexturesSetBumps(GroundTextures *textures, TextureObject *bumps)
{
    textures->bumps = bumps;
    textures->has_relief = 1;
}

// Sets how often the texture for the relief repeats, and how deep it looks. repeats, here and for the next two: how often in 128 units of the vertices.
void RS_groundTexturesSetEmbossDetails(GroundTextures *textures, float repeats, float depth)
{
    textures->emboss_depth = depth;
    RS_groundTexturesMakeBumpMatrix(textures, textures->bump_scale, 1);
    textures->emboss_matrix[0][0] = repeats / 128.0f;
    textures->emboss_matrix[1][2] = -repeats / 128.0f;
}

// Sets the far detail of the ground: its texture, and how often it repeats.
void RS_groundTexturesSetFarDetail(GroundTextures *textures, TextureObject *far_detail, int replaces_far_detail, float repeats)
{
    textures->far_detail = far_detail;
    textures->replaces_far_detail = replaces_far_detail;
    textures->far_detail_matrix[0][0] = repeats / 128.0f;
    textures->far_detail_matrix[1][2] = -repeats / 128.0f;
}

// Sets the texture of the clouds whose shadows move over the ground, and how often it repeats. aspect: how many times as often it does that along z as along x.
void RS_groundTexturesSetClouds(GroundTextures *textures, TextureObject *clouds, float repeats, float aspect)
{
    textures->clouds = clouds;
    textures->cloud_light = 0;
    textures->cloud_matrix.rows[0][0] = repeats / 128.0f;
    textures->cloud_matrix.rows[1][2] = -(repeats / 128.0f) * aspect;
}

// Sets how fast the shadows of the clouds move over the ground.
void RS_groundTexturesSetCloudSpeed(GroundTextures *textures, const Vec2 *speed)
{
    textures->cloud_speed = *speed;
}

// Has a light that throws a picture take the place of the shadows of the clouds.
void RS_groundTexturesSetCloudLight(GroundTextures *textures, ProjectedLight *light)
{
    textures->cloud_light = light;
    TextureObject *texture = &light->texture;
    if (light->flags & PROJECTED_LIGHT_HAS_TEXTURE_2)
        texture = &light->texture_2;
    textures->clouds = texture;
}

// Makes the matrix of the indirect stage for the bump map of the ground: how far it moves the picture of the light. always: also if the scale is
// the same as before.
void RS_groundTexturesMakeBumpMatrix(GroundTextures *textures, float scale, int always)
{
    if (scale != textures->bump_scale || always) {
        float depth = textures->emboss_depth * 20.0f - 1.0f;
        if (depth < 0.0f)
            depth *= 0.5f;
        depth += 0.5f;

        Matrix34 matrix;
        Matrix34 turn;
        RS_mtxFromRotX(turn, 90.0f);
        RS_mtxFromScaleFactors(matrix, depth, -depth, 0.0f);
        PSMTXConcat(matrix, matrix, turn);
        // The larger the picture of the light is, the further the bumps move the place in it.
        float size = shading_state->light_map_size * (1.0f / 256.0f);
        textures->bump_scale = scale;
        textures->bump_matrix[0][2] = size * matrix[0][0];
        textures->bump_matrix[0][1] = size * matrix[0][2];
        textures->bump_matrix[1][2] = size * matrix[1][0];
        textures->bump_matrix[1][1] = size * matrix[1][2];
    }
}

// Sets how much the textures of the ground are needed, see TexturePriorities.
void RS_groundTexturesSetTextureWeight(GroundTextures *textures, float weight)
{
    textures->texture_weight = weight;
}

// Sets up the shader of the ground of a level.
GroundShader::GroundShader(GroundTextures *textures)
{
    RS_memClear(this, sizeof(GroundShader));
    this->textures = textures;
    RS_mtxFromRotX(turn_matrix, 90.0f);
    unk_76 = 1;
    unk_78 = 1;
    unk_75 = 1;
    unk_7a = 1;
    unk_79 = 1;
    unk_77 = 1;
    ground_shader = this;
}

// The ground has no shader any more.
GroundShader::~GroundShader()
{
    ground_shader = 0;
}

// Moves the shadows of the clouds over the ground. The texture repeats, so their place always stays between 0 and 1.
void RS_groundShaderMoveClouds(GroundShader *shader, float seconds)
{
    shader->cloud_x += seconds * shader->textures->cloud_speed.values[0];
    shader->cloud_z += seconds * shader->textures->cloud_speed.values[1];
    shader->cloud_x = RS_remainder(shader->cloud_x, 1.0f);
    shader->cloud_z = RS_remainder(shader->cloud_z, 1.0f);
    if (shader->cloud_x < 0.0f)
        shader->cloud_x += 1.0f;
    if (shader->cloud_z < 0.0f)
        shader->cloud_z += 1.0f;
}

// Returns the texture of the shadows of the clouds, or 0, and says how it is used, for other things that these fall on. is_darkness: it says how dark the shadow
// is, not how bright the light; is_in_alpha: this is in its alpha; has_light: it is the picture of a projected light.
TextureObject *RS_groundShaderGetClouds(GroundShader *shader, TextureMatrix *matrix, int *is_darkness, int *is_in_alpha, int *has_light)
{
    if (shader->textures->clouds || shader->textures->cloud_light) {
        *matrix = shader->textures->cloud_matrix;
        *is_in_alpha = shader->textures->clouds_are_in_alpha ? 1 : 0;
        *has_light = shader->textures->cloud_light ? 1 : 0;
        *is_darkness = shader->textures->cloud_light == 0;
        return shader->textures->clouds;
    }
    return 0;
}

// Sets the graphics chip back to the usual settings after the ground was drawn.
void RS_groundShaderEnd(GroundShader *shader)
{
    Viewport *viewport = current_view->viewport;

    RS_viewportSetWritesAlpha(viewport, 0);
    RS_viewportSetFixedAlpha(viewport, 0, 0);
    if (shader->tests_alpha) {
        GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
        GXSetZCompLoc(1);
    }
    if (!shader->unk_76)
        RS_shadingResetChanCtrl(1);
    RS_materialRestoreState(0);
    RS_renderStateForgetMaterial(0);
    RS_gfxSetBumpScale(1, render_state->bump_scale);
}

// Adds the stages for the far detail of the ground, in one of its two ways.
void RS_groundShaderAddFarDetail(GroundShader *shader, StageCounters *counters, unsigned short flags, int is_after)
{
    if (shader->textures->replaces_far_detail)
        RS_groundShaderAddReplacingFarDetail(shader, counters, flags, is_after);
    else
        RS_groundShaderAddMultipliedFarDetail(shader, counters, flags, is_after);
}

// Loads the matrices of the textures that the whole ground has. They turn a place on the ground into one in the texture.
void RS_groundShaderLoadMatrices(GroundShader *shader)
{
    GroundTextures *textures = shader->textures;

    if (textures->has_relief)
        GXLoadTexMtxImm(textures->emboss_matrix, RELIEF_MATRIX, MATRIX_IS_2X4);
    if (textures->far_detail)
        GXLoadTexMtxImm(textures->far_detail_matrix, FAR_DETAIL_MATRIX, MATRIX_IS_2X4);
    if (textures->clouds) {
        textures->cloud_matrix.rows[0][3] = shader->cloud_x;
        textures->cloud_matrix.rows[1][3] = shader->cloud_z;
        GXLoadTexMtxImm(textures->cloud_matrix.rows, CLOUD_MATRIX, MATRIX_IS_2X4);
    }
    if (textures->cloud_light)
        RS_projectedLightLoadMatrix(textures->cloud_light, 0);
    if (textures->bumps || textures->has_material_bumps) {
        fn_7F63AEC0(INDIRECT_MATRIX_0, textures->bump_matrix, 1);
        GXLoadTexMtxImm(shader->turn_matrix, LIGHT_PICTURE_MATRIX, MATRIX_IS_3X4);
    }
}

// Loads the texture matrix of a material, if it is not the one that the graphics chip has already. place: 0 to 2, one matrix for each.
int RS_groundShaderLoadMaterialMatrix(GroundShader *shader, unsigned short material, int place)
{
    int matrix = ground_material_matrices[place];

    if (shader->used_matrices[place] != material) {
        GXLoadTexMtxImm(shader->textures->materials[material].texture_matrix, matrix, MATRIX_IS_2X4);
        shader->used_matrices[place] = material;
    }
    return matrix;
}

// Adds what is the same for the whole ground to the flags for a strip of it, and the layered fog if the ground lies in it. has_fog: the strip has the bit for
// that, which only counts for ground that says it by strip.
unsigned short RS_groundShaderAddCommonFlags(GroundShader *shader, unsigned short flags, int has_fog)
{
    flags |= shader->flags;
    if (shader->fog_layers && (!shader->textures->has_fog_by_strip || has_fog))
        flags |= GROUND_DRAW_FOG;
    return flags;
}
