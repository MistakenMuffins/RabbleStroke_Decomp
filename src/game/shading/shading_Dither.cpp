#include "graphics/image.h"
#include "graphics/view.h"
#include "math/vector.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"

// Adds a stage that makes the colors a little brighter or darker by the pattern of the dither texture, if that is turned on: color + strength *
// (texture - 1/2). The alpha gets smaller by strength * texture, unless it is not one but says how much something glows.
void RS_ditherAddStage(StageCounters *counters)
{
    unsigned char strength = shading_state->dither_strength;

    if (strength) {
        fn_7F63A094(&dither_texture_object, RS_textureCacheGetKeptRegion(&dither_texture_object), counters->texture_map);
        int coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_4);
        fn_7F63B978(counters->tev_stage, coord, counters->texture_map, CHANNEL_NONE);
        fn_7F63B728(counters->tev_stage, COLOR_CONSTANT_K3_R);
        setTevColor(counters->tev_stage, GX_CC_HALF, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        if (!render_state->alpha_output) {
            fn_7F63B784(counters->tev_stage, ALPHA_CONSTANT_K3_R);
            RS_setHasConstantAlpha(counters->tev_stage, 1);
            setTevAlpha(counters->tev_stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV, BIAS_NONE, GX_TEV_SUB, 1, SCALE_BY_1, GX_TEVPREV);
        } else {
            setTevAlpha(counters->tev_stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(counters->tev_stage), 0, 0, 1, 0, GX_TEVPREV);
        }
        RS_stageCountersAdd(counters, 1, 0, 1, 0);
        RS_constantColorSetRed(3, strength);
    }
}

// Makes the dither texture.
void RS_ditherInit()
{
    TextureFile *file = RS_textureGetBuiltIn(0);

    RS_textureInitFromFile(&dither_texture_object, 0, file, 0, 1, 0.0f);
    RS_textureCacheAddKept(&dither_texture_object, "dither");
    dither_file = file;
}

// Loads the matrix for the dither texture, before a view is drawn: from a place in front of the camera to one in the texture.
void RS_ditherLoadMatrix(ViewCamera *camera)
{
    Matrix34 matrix;
    Matrix34 repeats;

    RS_mtxLightPerspective(matrix, camera->up_slope, camera->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    RS_mtxFromScaleFactors(repeats, dither_repeats, dither_repeats, 1.0f);
    PSMTXConcat(matrix, repeats, matrix);
    GXLoadTexMtxImm(matrix, SECOND_MATRIX_4, MATRIX_IS_3X4);
}
