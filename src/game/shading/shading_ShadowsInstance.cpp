#include "effects/marks.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics/viewport_effects.h"
#include "graphics_library.h"
#include "math_asm.h"
#include "models/mesh_draw.h"
#include "objects/object_table.h"
#include "shading/scattering.h"
#include "shading/shadow.h"
#include "shading/tev.h"

static const float light_distance = 2000.0f;

// Makes the pictures for the shadow of a model. size: of the first one, the others are half as large. The first one has how far each place is from the light, the
// second one is white where the model is, and what the third one has is in RS_modelShadeDrawTextures.
ModelShade *RS_modelShadeCreate(unsigned short size, AnimState *animation, int falls_behind_middle)
{
    ModelShade *shade = (ModelShade *)RS_memAlloc(sizeof(ModelShade), 256);
    unsigned short half_size = size / 2;

    shade->pixels[0] = RS_memAlloc(GXGetTexBufferSize(size, size, GX_TF_I8, 0, 0), 14);
    fn_7F63999C(&shade->textures[0], shade->pixels[0], size, size, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F639C30(&shade->textures[0], FILTER_LINEAR, FILTER_LINEAR, 0.0f, 0.0f, 0.0f, 0, 0, ANISOTROPY_1);
    shade->pixels[1] = RS_memAlloc(GXGetTexBufferSize(half_size, half_size, GX_TF_I4, 0, 0), 14);
    fn_7F63999C(&shade->textures[1], shade->pixels[1], half_size, half_size, GX_TF_I4, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F639C30(&shade->textures[1], FILTER_LINEAR, FILTER_LINEAR, 0.0f, 0.0f, 0.0f, 0, 0, ANISOTROPY_1);
    shade->pixels[2] = RS_memAlloc(GXGetTexBufferSize(half_size, half_size, GX_TF_I4, 0, 0), 14);
    fn_7F63999C(&shade->textures[2], shade->pixels[2], half_size, half_size, GX_TF_I4, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F639C30(&shade->textures[2], FILTER_LINEAR, FILTER_LINEAR, 0.0f, 0.0f, 0.0f, 0, 0, ANISOTROPY_1);
    shade->size = size;
    shade->animation = animation;
    shade->falls_behind_middle = falls_behind_middle;
    return shade;
}

// Draws the pictures of a model's shadow: how it looks from a place far away in the direction of the light. They stay as they are if neither the model
// nor the light has moved (RS_modelShadeNeedsRedraw). Only the matrix for them is worked out each time.
void RS_modelShadeDrawTextures(ModelShade *shade, Matrix34 matrix, const Vec3 *center, float radius, int interval, int detail, int is_never_flat,
                               int is_on_objects)
{
    AnimState *animation = shade->animation;
    const Vec3 *direction = RS_shadowsGetLightDirection();
    Vec3 z;
    Vec3 x;
    Vec3 side;
    Vec3 place;
    Vec3 y;
    Matrix34 model_view;
    Matrix34 turn; // the matrix without its scale
    float projection[4][4];

    RS_mtxGetAxes(matrix, &x, &y, &z);
    RS_vec3Normalize(&z);
    RS_vec3Cross(&side, &y, &z);
    RS_vec3CrossNormalized(&y, &z, &side);
    RS_vec3Cross(&x, &y, &z);
    RS_mtxFromAxes(turn, &x, &y, &z);
    turn[0][3] = matrix[0][3];
    turn[1][3] = matrix[1][3];
    turn[2][3] = matrix[2][3];
    shade->is_never_flat = is_never_flat;
    shade->is_on_objects = is_on_objects;
    shade->radius = radius * 1.01f;
    RS_vec3Perpendicular(&y, direction);
    place.RS_setBehind(*center, *direction, light_distance);
    RS_mtxLookAt(shade->light_matrix, &place, &y, center, 0);
    if (RS_modelShadeNeedsRedraw(shade, turn, direction, interval)) {
        shade->direction = *direction;

        ShadowTextures *shadows = shadow_textures;
        Viewport *viewport = shadows->viewport;
        int flags = INSTANCE_FLAG_AT_ONCE | INSTANCE_FLAG_IN_VIEW | MESH_NO_LIGHTS | MESH_NO_MATERIAL | MESH_ONLY_TANGENTS;

        RS_mtx44Ortho(projection, shade->radius, -shade->radius, -shade->radius, shade->radius, light_distance - shade->radius,
            shade->radius + light_distance);
        RS_viewportSetRect(viewport, 0, 0, shade->size, shade->size, 0);
        RS_viewportPushProjection(viewport, projection, PROJECTION_ORTHOGRAPHIC, 0);
        RS_viewportPush(viewport, 0, 0);
        RS_materialPrepareDraw(0);
        RS_materialSetupDraw(&shadows->model_material, &shadows->model_material.color, 0, 0, DRAW_PLAIN, 1, 0.0f, 0);
        // Which of the versions of the model for different distances is drawn: the one for far away, the one for close to the camera, or the one for the distance in
        // AnimState::detail_bias.
        switch (detail) {
        case 1:
            flags |= MESH_FARTHEST_DETAIL;
            break;
        case 2:
            flags |= MESH_NEAREST_DETAIL;
            break;
        case 3:
            flags |= MESH_DETAIL_BY_BIAS;
            break;
        }
        PSMTXConcat(model_view, shade->light_matrix, turn);
        RS_animDraw(animation, model_view, 0, 0.0f, flags, 0, 0, 0.0f, shadow_textures->anim_view, 0, 0);
        // So far only the sides that face away from the light are there. The first picture gets their depth, the second one their red, which is white
        // where the model is.
        RS_viewportCopyToTexture(viewport, &shade->textures[0], 0, TEXTURE_DEPTH_8, 0);
        RS_viewportCopyToTexture(viewport, &shade->textures[1], !shade->views_with_back ? COPY_CLEARS_ALL | COPY_FILTERS : COPY_CLEARS_COLOR | COPY_CLEARS_ALPHA | COPY_FILTERS, GX_CTF_R4, 0);
        // The third picture gets the sides that face the light, but only what is behind the depth that was left there: white where one part of the model stands behind
        // another.
        if (shade->views_with_back) {
            RS_materialPrepareDraw(0);
            RS_materialSetupDraw(&shadows->model_material, &shadows->model_material.color, 0, 0, DRAW_PLAIN, 0, 0.0f, 0);
            RS_gfxSetDepth(PASSES_IF_GREATER, 1);
            RS_animDraw(animation, model_view, 0, 0.0f, flags, 0, 0, 0.0f, shadow_textures->anim_view, 0, 0);
            RS_viewportCopyToTexture(viewport, &shade->textures[2], COPY_CLEARS_ALL | COPY_FILTERS, GX_CTF_R4, 0);
        }
        RS_viewportPop(viewport);
        RS_viewportPopProjection(viewport, 0);
        if (shade->views_with_blur) {
            RS_viewportSetRect(viewport, 0, 0, shade->size / 2, shade->size / 2, 0);
            RS_viewportPush(viewport, 0, 0);
            RS_viewportBlurTexture(viewport, &shade->textures[2], 1.4f, 0);
            RS_viewportCopyToTexture(viewport, &shade->textures[2], COPY_CLEARS_ALL, GX_CTF_R4, 0);
            RS_viewportDrawTextureBrightParts(viewport, &shade->textures[2]);
            RS_viewportCopyToTexture(viewport, &shade->textures[2], COPY_CLEARS_ALL, GX_CTF_R4, 0);
            RS_viewportPop(viewport);
        }
    }
}

// Whether the pictures of a model's shadow have to be drawn again: if the model has moved or is turned another way, or if the light comes from
// elsewhere. Small ones are only drawn again in one of 16 frames, each in another one.
int RS_modelShadeNeedsRedraw(ModelShade *shade, Matrix34 matrix, const Vec3 *direction, int interval)
{
    int change_bit = shadow_textures->change_bit;
    int draws = 1;
    unsigned int number = (unsigned int)shade >> 6 & 15; // as good as any for spreading them over the frames

    if (!shade->has_other_model) {
        AnimState *animation = shade->animation;

        if (animation->changes >> change_bit & 1) {
            animation->changes &= ~(1 << change_bit);
            if (shade->size <= 64)
                if ((shading_state->frame_count & 15) != number)
                    draws = 0;
        } else {
            draws = 0;
        }
        for (int i = 0; i < 3; i++) {
            Vec3 axis;

            RS_mtxGetColumn(&axis, i, matrix);
            // The bracket is in the wrong place, but a distance is never below 0 anyway.
            if (!draws && RS_abs(RS_vec3Distance(&axis, &shade->axes[i]) > 0.0001f))
                draws = 1;
            shade->axes[i] = axis;
        }
        if (!draws && shade->direction.RS_dot(*direction) < 0.999999f)
            draws = 1;
        if (interval > 1 && (shading_state->frame_count + number) % interval != 0)
            draws = 0;
    } else {
        shade->has_other_model = 0;
    }
    return draws;
}

// Sets up the texture matrices for a model's shadow, if they are not already: for the place in its pictures and, if that is needed, for the distance
// from the light: 0 where the model can begin, 1 where it can end.
void RS_shadowMatricesLoad(ModelShade *shade, Matrix34 from_camera, int needs_distance)
{
    if (shade != loaded_shade || needs_distance != (loaded_shade_has_distance ? true : false)) {
        Matrix34 projection;
        Matrix34 depth_projection;
        Matrix34 to_light;
        Matrix34 result;
        Matrix34 depth_result;

        loaded_shade = shade;
        loaded_shade_has_distance = needs_distance;
        PSMTXConcat(to_light, shade->light_matrix, from_camera);
        RS_mtxLightOrtho(projection, -shade->radius, shade->radius, -shade->radius, shade->radius, 0.5f, 0.5f, 0.5f, 0.5f);
        PSMTXConcat(result, projection, to_light);
        GXLoadTexMtxImm(result, SECOND_MATRIX_6, MATRIX_IS_3X4);
        if (needs_distance) {
            PSMTXConcat(to_light, shade->light_matrix, from_camera);

            float nearest = light_distance - shade->radius;
            float depth = shade->radius + light_distance - nearest;

            RS_memClear(depth_projection, sizeof(depth_projection));
            depth_projection[0][2] = -1.0f / depth;
            depth_projection[0][3] = -nearest / depth;
            depth_projection[2][3] = 1.0f;
            PSMTXConcat(depth_result, depth_projection, to_light);
            GXLoadTexMtxImm(depth_result, SECOND_MATRIX_5, MATRIX_IS_3X4);
        }
    }
}

// Adds the stages for the shadow that falls on something. The first one keeps the light so far, and in its alpha how far this place is from the light. If
// StageCounters::channel_setup is 4, the light is multiplied by constant color 1: with light scattering, that has the sun's color, and the second color channel's
// alpha can have how bright it is. The next stage takes that light where the first picture of the shadow is not nearer to the light than the place. A third
// stage mixes both by the constant for how dark the shadow is, or by the third picture. In the second stage a bias of 3 compares its first two inputs: the third one is
// only taken where the first is greater. color_input: the light so far; GX_CC_ONE if there is none.
void RS_modelShadeAddStages(ModelShade *shade, StageCounters *counters, int color_input)
{
    int stage = counters->tev_stage;
    int texture_map = counters->texture_map;
    int view = current_view_number;
    int stage_2 = stage + 1;
    int texture_map_2;

    RS_stageCountersAdd(counters, 2, 0, 2, 0);
    texture_map_2 = texture_map + 1;

    TextureObject *ramp;

    if (RS_scatteringIsOn()) { // its first texture has the same ramp
        ramp = RS_scatteringGetTextures();
        counters->scattering_map = texture_map;
    } else {
        ramp = &shadow_textures->ramp;
    }
    fn_7F63A210(ramp, texture_map);
    fn_7F63A210(&shade->textures[0], texture_map_2);

    int distance_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_5);
    int texture_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_6);

    RS_shadowMatricesLoad(shade, current_view->camera->facing_matrix[0], 1);

    unsigned char alpha = shade->alpha[view];
    int added = shade_added_inputs[counters->light_kinds];

    if (color_input == GX_CC_ONE)
        added = GX_CC_ZERO;

    int constant = COLOR_CONSTANT_1;
    int channel;

    if (counters->channel_setup == 4) {
        channel = CHANNEL_BOTH_1;
        constant = COLOR_CONSTANT_K1;
        if (color_input == GX_CC_RASC)
            color_input = GX_CC_RASA;
        if (color_input == GX_CC_ONE)
            constant = COLOR_CONSTANT_1;
    } else {
        channel = CHANNEL_BOTH_0;
    }

    if (shade->views_with_back >> view & 1 && alpha > 253) {
        int texture_map_3 = texture_map + 2;
        int texture_coord_3 = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_6);
        int stage_3 = stage + 2;

        fn_7F63A210(&shade->textures[2], texture_map_3);
        fn_7F63B978(stage, distance_coord, texture_map, channel);
        fn_7F63B978(stage_2, texture_coord, texture_map_2, CHANNEL_NONE);
        fn_7F63B978(stage_3, texture_coord_3, texture_map_3, CHANNEL_BOTH_1);
        fn_7F63B728(stage, constant);
        setTevColor(stage, GX_CC_ZERO, color_input, GX_CC_KONST, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevColor(stage_2, GX_CC_TEXC, GX_CC_APREV, GX_CC_CPREV, GX_CC_ZERO, 3, 0, 1, 0, GX_TEVREG2);
        fn_7F63B728(stage_3, COLOR_CONSTANT_K1);
        setTevColor(stage_3, GX_CC_CPREV, GX_CC_C2, GX_CC_TEXA, added, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        RS_stageCountersAdd(counters, 1, 0, 1, 0);
    } else if (alpha > 253) {
        fn_7F63B978(stage, distance_coord, texture_map, channel);
        fn_7F63B978(stage_2, texture_coord, texture_map_2, CHANNEL_BOTH_1);
        fn_7F63B728(stage, constant);
        setTevColor(stage, GX_CC_ZERO, color_input, GX_CC_KONST, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        fn_7F63B728(stage_2, COLOR_CONSTANT_K1);
        setTevColor(stage_2, GX_CC_TEXC, GX_CC_APREV, GX_CC_CPREV, added, 3, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        int stage_3 = stage + 2;

        fn_7F63B978(stage, distance_coord, texture_map, channel);
        fn_7F63B978(stage_2, texture_coord, texture_map_2, CHANNEL_NONE);
        fn_7F63B978(stage_3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_1);
        fn_7F63B728(stage, constant);
        setTevColor(stage, GX_CC_ZERO, color_input, GX_CC_KONST, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevColor(stage_2, GX_CC_TEXC, GX_CC_APREV, GX_CC_CPREV, GX_CC_ZERO, 3, 0, 1, 0, GX_TEVREG2);
        fn_7F63B728(stage_3, COLOR_CONSTANT_K1);
        setTevColor(stage_3, GX_CC_CPREV, GX_CC_C2, GX_CC_APREV, added, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVPREV);
        RS_setConstantAlpha(stage_2, ALPHA_CONSTANT_K2_A);
        setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        RS_constantColorSetAlpha(2, alpha);
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
    }
}

// Frees the pictures for the shadow of a model.
void RS_modelShadeFree(ModelShade *shade)
{
    if (!shade)
        return;
    RS_textureCacheRemoveTexture(&shade->textures[0]);
    RS_textureCacheRemoveTexture(&shade->textures[1]);
    RS_textureCacheRemoveTexture(&shade->textures[2]);
    RS_memFree(shade->pixels[0]);
    RS_memFree(shade->pixels[1]);
    RS_memFree(shade->pixels[2]);
    RS_memFree(shade);
}

// Sets which model the pictures for a shadow are of. For another one they are drawn again.
void RS_modelShadeSetModel(ModelShade *shade, AnimState *animation)
{
    if (animation != shade->animation) {
        shade->animation = animation;
        shade->has_other_model = 1;
    }
}

// Forgets which shade's matrices are loaded.
void RS_shadowMatricesForget()
{
    loaded_shade = 0;
    loaded_shade_has_distance = 0;
}
