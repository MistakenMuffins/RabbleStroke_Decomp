#include "effects/marks.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math/vector.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "portals/portals.h"
#include "shading/chip_lights.h"
#include "shading/layered_fog.h"
#include "shading/light_set.h"
#include "shading/material_draw.h"
#include "shading/model_picture.h"
#include "shading/projected_light.h"
#include "shading/scattering.h"
#include "shading/shadow.h"
#include "shading/tev.h"

extern "C" {

// Adds a stage for materials with MATERIAL_HAS_FACING_STAGE: a constant grey times a ramp by which way the surface faces. The texture coordinate is made from the
// surface's normal, not from its place. The matrix turns that into the world and adds up its x, y and z, each with a factor of its own; that of x comes from
// where the camera looks. The ramp goes up and down again along this sum.
// changes_alpha: other numbers are used, and the alpha is made from the ramp, that of the first color channel and a constant; else it is 0.
void RS_materialAddFacingStage(StageCounters *counters, const Material *material, int changes_alpha, int color_input)
{
    if (RS_isViewDrawn()) {
        float y_factor;
        float z_factor;
        unsigned char red;
        short alpha;

        if (changes_alpha) {
            y_factor = facing_alpha_y_factor;
            z_factor = facing_alpha_z_factor;
            red = facing_alpha_grey;
            alpha = facing_alpha_bias;
        } else {
            y_factor = facing_y_factor;
            z_factor = facing_z_factor;
            red = facing_grey;
            alpha = facing_bias;
        }

        ViewCamera *camera = current_view->camera;
        const Vec3 *forward = &camera->forward[0];
        float sum = forward->u.values[0] + forward->u.values[1] + forward->u.values[2];
        Matrix34 matrix;

        RS_memClear(matrix, sizeof(matrix));
        matrix[0][0] = sum;
        matrix[0][1] = y_factor;
        matrix[0][2] = z_factor;

        MatrixValue facing = *(MatrixValue *)&camera->facing_matrix[0];

        RS_setPosition(facing.matrix, zero_vector);
        PSMTXConcat(matrix, matrix, facing.matrix);
        matrix[2][0] = matrix[2][1] = matrix[2][2] = 0.0f;
        matrix[2][3] = 1.0f;
        GXLoadTexMtxImm(matrix, SECOND_MATRIX_18, MATRIX_IS_3X4);

        int stage = counters->tev_stage;
        int texture_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_18);
        int texture_map = counters->texture_map;

        RS_stageCountersAdd(counters, 1, 0, 1, 0);
        fn_7F63A210(&shadow_textures->mirrored_ramp, texture_map);
        fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
        RS_constantColorSetRed(3, red);
        fn_7F63B728(stage, COLOR_CONSTANT_K3_R);
        setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, color_input, 0, 0, 1, 0, GX_TEVPREV);
        if (changes_alpha) {
            setTevRegisterAlphaSigned(GX_TEVREG2, alpha);
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_A2, BIAS_NONE, GX_TEV_ADD, 0, SCALE_BY_2, GX_TEVPREV);
        } else {
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        }
    }
}

// Loads the texture matrix for the bright spot on a material, if the one that is there is for another size. is_bent: the bump map moves where the picture
// is read. scale: how much wider it does that; below 0: RenderState::shine_scale.
void RS_materialLoadShineMatrix(int is_bent, float size, float scale)
{
    RenderState *state = render_state;
    Matrix34 matrix;
    float limit; // a matrix for a size that differs by less than this is good enough

    if (is_bent) {
        limit = MIN(state->bent_shine_size, size) * 0.3f;
        if (RS_abs(size - state->bent_shine_size) >= limit) {
            RS_shineMakeTextureMatrix(matrix, &current_light_set->view_direction, size);

            float move = scale < 0.0f ? state->shine_scale : scale;

            matrix[0][0] += move * -0.5f;
            matrix[1][1] += move * 0.5f;
            matrix[0][3] += move * -0.5f;
            matrix[1][3] += move * -0.5f;
            GXLoadTexMtxImm(matrix, SECOND_MATRIX_3, MATRIX_IS_3X4);
            state->bent_shine_size = size;
        }
    } else {
        limit = MIN(state->shine_size, size) * 0.3f;
        if (RS_abs(size - state->shine_size) >= limit) {
            RS_shineMakeTextureMatrix(matrix, &current_light_set->view_direction, size);
            GXLoadTexMtxImm(matrix, SECOND_MATRIX_0, MATRIX_IS_3X4);
            state->shine_size = size;
        }
    }
}

// Makes the RenderState.
void RS_renderStateInit()
{
    RenderState *state = new (256) RenderState;

    state->black.r = 0;
    state->black.g = 0;
    state->black.b = 0;
    state->black.a = 0;
    state->white.r = 255;
    state->white.g = 255;
    state->white.b = 255;
    state->white.a = 255;
    state->bump_scale = 1.0f;
    RS_sphereMapMakeMatrix(state->normal_matrix, 0, 1.0f);
    RS_sphereMapMakeMatrix(state->bump_matrix, 1, 0.885f);
    RS_gfxSetSwapTables(15); // all four
    render_state = state;
}

// Has the picture of the surroundings drawn for every view, as if something with a reflection had been seen in all of them.
void RS_renderStateMarkAllViewsShining()
{
    render_state->shining_views = 255;
}

// Sets up what stays the same for all materials.
void RS_renderStateStartFrame()
{
    RenderState *state = render_state;

    RS_gfxSetSwapTables(15);
    GXLoadTexMtxImm(state->normal_matrix, SECOND_MATRIX_1, MATRIX_IS_3X4);
    GXLoadTexMtxImm(state->bump_matrix, SECOND_MATRIX_2, MATRIX_IS_3X4);
    if (shading_state->shine)
        state->shine_scale = (float)shading_state->light_map_size / (float)shading_state->shine->size;
    else
        state->shine_scale = 1.0f;
    state->camera = 0;
}

// Sets the camera that things are drawn with now.
void RS_renderStateSetCamera(ViewCamera *camera)
{
    render_state->camera = camera;
    RS_renderStateLoadLightMatrix(camera);
}

// Has everything set up again that the graphics chip gets from materials, as if nothing had been set.
void RS_renderStateReset()
{
    RenderState *state = render_state;

    state->blending = 255; // this and -1 are no value that anything can have
    state->stage_count = 16;
    state->material = 0;
    state->shade = 0;
    state->used_picture = 0;
    state->has_vertex_color = 0;
    state->has_vertex_alpha = 0;
    state->draw_flags = -1;
    state->cull_mode = -1;
    state->unlit_part = -1.0f;
    state->fog_layers = 0;
    state->depth_function = -1;
    state->writes_depth = 0;
    state->shine_size = -1.0f;
    state->bent_shine_size = -1.0f;
    state->setup_flags = -1;
    state->has_tint = 0;
    state->alpha_scale = -1;
    state->light_numbers = LIGHT_NUMBERS_NONE;
    state->used_picture_matrix = (float (*)[4])0xcdcd; // none
    state->used_bump_scale = -1.0f;
}

// Has a material set up again when it is drawn the next time, because it has changed. 0: whatever is set up now.
void RS_renderStateForgetMaterial(const Material *material)
{
    RenderState *state = render_state;

    if (state->material == material || !material)
        state->material = 0;
}

// Has everything set up again that depends on the light set or the camera.
void RS_renderStateForgetView()
{
    RenderState *state = render_state;

    if (state->camera)
        RS_renderStateLoadLightMatrix(state->camera);
    state->material = 0;
    state->bent_shine_size = -1.0f;
    state->shine_size = -1.0f;
}

// Has the lights that throw a picture set up again.
void RS_renderStateForgetLights()
{
    render_state->light_numbers = LIGHT_NUMBERS_NONE;
}

// Sets which sides of the triangles are not drawn, if it changes.
void RS_gfxSetCullMode(int mode)
{
    RS_setCullMode(mode);
}

// Sets what makes things glow from now on (GLOW_...). If nothing does, the viewport stops writing alpha.
void RS_renderStateSetAlphaOutput(int flags)
{
    RenderState *state = render_state;

    if (state->viewport && !(flags & (GLOW_ILLUM | GLOW_PHONG | GLOW_TARGET_COMPUTER))) {
        RS_viewportSetWritesAlpha(state->viewport, false);
        state->viewport = 0;
    }
    state->alpha_output = flags;
}

// Sets what the last stage of a material does with its alpha while things glow: the scale (SCALE_BY_...) and what is added (BIAS_...).
void RS_renderStateSetAlphaScale(int scale, int bias)
{
    render_state->output_alpha_scale = scale;
    render_state->output_alpha_bias = bias;
}

// Sets how what is drawn is mixed with the picture, if it changes.
void RS_gfxSetBlending(int blending)
{
    RS_setBlending(blending);
}

// Sets how the depth of what is drawn is compared and whether it is written, if that changes.
void RS_gfxSetDepth(int function, int writes_depth)
{
    RS_setDepth(function, writes_depth);
}

// Sets how strong the bump maps are for the materials that move the pictures of the light by them, if it changes.
void RS_gfxSetBumpScale(int always, float scale)
{
    RenderState *state = render_state;

    if (state->used_bump_scale != scale || always) {
        state->bump_scale = scale;
        RS_gfxLoadBumpMatrices(scale);
        state->used_bump_scale = scale;
    }
}

// Sets bits of RenderState::kept_states.
void RS_gfxKeepStates(int bits)
{
    render_state->kept_states |= bits;
}

// Clears bits of RenderState::kept_states.
void RS_gfxReleaseStates(int bits)
{
    render_state->kept_states &= ~bits;
}

// Adds the stages for the layered fog and the haze of the air to what an effect is drawn with. The bits of kinds: 1 the fog, 16 it also makes the effect more
// transparent; 4 the haze, 2 the haze, but it only makes things darker, 8 the haze, but weaker. uses_second_channel: whether the second color channel is used as well.
void RS_effectAddFogStages(StageCounters *counters, int kinds, int uses_second_channel)
{
    if (kinds & 1) {
        int layers = RS_layeredFogObjectMask(0, 0.0f, 100000.0f);

        if (layers) {
            RS_layeredFogLoadSecondColor();
            RS_layeredFogAddStages(counters, layers, kinds >> 4 & 1);
        }
    }
    if (kinds & (2 | 4 | 8)) {
        if (RS_scatteringIsOn()) {
            GXSetChanAmbColor(CHANNEL_COLOR_0, render_state->black);
            GXSetChanMatColor(CHANNEL_COLOR_0, render_state->white);
            fn_7F63965C(CHANNEL_COLOR_0, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, RS_scatteringGetLightMask(), DIFFUSE_NONE, FALLOFF_SPOT);
            u8 alpha = 255;
            if (kinds & 8)
                alpha = 190;
            RS_scatteringAddStages(counters, alpha, kinds >> 1 & 1);
        } else {
            fn_7F63965C(CHANNEL_COLOR_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
        }
        GXSetNumChans(uses_second_channel ? 2 : 1);
    }
}

// Turns the light of RS_shadowLightBegin off again.
void RS_shadowLightEnd()
{
    RS_keptLightRelease(shadow_light);
    fn_7F63965C(CHANNEL_ALPHA_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
}

// Sets up the picture of a model, for whatever it falls on.
void RS_modelReflectionSetupDraw(ModelPicture *picture)
{
    setTevRegister(GX_TEVREG0, picture->color);
    fn_7F63A210(&picture->texture, 0);
    GXLoadTexMtxImm(picture->matrix, SECOND_MATRIX_6, MATRIX_IS_3X4);
}

// Puts the color of a material's shine into a register, with how much it shines as alpha.
void RS_materialLoadShineColor(const Material *material, int tev_register)
{
    Color color;

    color.r = material->shine_color.r;
    color.g = material->shine_color.g;
    color.b = material->shine_color.b;
    color.a = material->shine;
    setTevRegister(tev_register, color);
}

// Sets up the texture matrix for the pictures of the light and the materials whose bump map has three axes.
void RS_renderStateLoadLightMatrix(ViewCamera *camera)
{
    RenderState *state = render_state;
    Matrix34 result;
    MatrixValue facing = *(MatrixValue *)&camera->facing_matrix[0];
    Matrix34 rotation;

    RS_setPosition(facing.matrix, zero_vector);
    PSMTXConcat(rotation, current_light_set->light_matrix, facing.matrix);
    PSMTXConcat(result, state->normal_matrix, rotation);
    GXLoadTexMtxImm(result, SECOND_MATRIX_10, MATRIX_IS_3X4);
}

// Sets the matrices of the indirect stages: how far a bump map moves the pictures of the light (INDIRECT_MATRIX_1) and of the bright spots (INDIRECT_MATRIX_0). They are for bump maps
// with 256 steps, so the size of the pictures counts.
void RS_gfxLoadBumpMatrices(float scale)
{
    float matrix[2][3];
    int size = shading_state->light_map_size;
    float part = size / 256.0f;
    float distance = part * scale;

    distance *= bump_light_distance;

    matrix[1][0] = 0.0f;
    matrix[0][0] = 0.0f;
    matrix[1][1] = distance;
    matrix[1][2] = distance;
    matrix[0][1] = distance;
    matrix[0][2] = distance;
    fn_7F63AEC0(INDIRECT_MATRIX_1, matrix, 0);
    size = shading_state->shine->size;
    part = size / 256.0f;

    float shine_distance = part * scale;

    shine_distance *= bump_shine_distance;
    matrix[1][1] = shine_distance;
    matrix[1][2] = shine_distance;
    matrix[0][1] = shine_distance;
    matrix[0][2] = shine_distance;
    fn_7F63AEC0(INDIRECT_MATRIX_0, matrix, 0);
}

// Whether a material has a texture for its alpha that is not the one for its color.
int RS_materialHasAlphaTexture(const Material *material)
{
    int texture = material->textures.uses[MATERIAL_USE_ALPHA].texture;

    if (texture != -1 && texture != material->textures.uses[MATERIAL_USE_COLOR].texture)
        return 1;
    return 0;
}

// Sets the constant alpha of a stage to how bright the color of a material's shine is, in steps of an eighth. The numbers for these constants go from 0 for 1 to
// ALPHA_CONSTANT_1_8. 0 is what each stage has anyway (RS_materialRestoreState).
void RS_materialSetShineAlpha(int stage, const Material *material)
{
    unsigned int constant = (material->shine_color.r + material->shine_color.g + material->shine_color.b) / 3;

    constant >>= 5;
    constant = 7 - constant;
    if (constant)
        RS_setConstantAlpha(stage, constant);
}

}
