#include "effects/effect.h"
#include "graphics/impostors.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "levels/level.h"
#include "math/vector.h"
#include "models/mesh_draw.h"
#include "objects/object_table.h"
#include "portals/portals.h"
#include "shading/chip_lights.h"
#include "shading/feedback_texture.h"
#include "shading/layered_fog.h"
#include "shading/light_set.h"
#include "shading/movie_screen.h"
#include "shading/renderer_init.h"
#include "shading/scattering.h"
#include "shading/shadow.h"
#include "shading/tev.h"
#include "shading/text_images.h"
#include "shading/texts.h"
#include "shading/texture_bank.h"
#include "shading/texture_cache.h"
#include "shading/texture_priority.h"
#include "shading/texture_projection.h"

inline void RS_restartClock(ShadingState *renderer)
{
    renderer->time = 0.0f;
    renderer->frame_count = 1;
}

// Sets up drawing without a material, unless it still is from the last time.
inline void RS_leaveMaterial(ShadingState *renderer)
{
    if (!renderer->is_material_reset) {
        RS_materialRestoreState(0);
        RS_shadingResetChanCtrl(0);
        renderer->is_material_reset = true;
    }
}

// Starts the renderer: the graphics chip, and everything that the parts of shading/ and prerender/ keep all the time. unk_r4 is 3: the matrices of mixed
// points are kept for three frames, else for two (RS_meshDrawInit).
void ShadingState::RS_init(int unk_r4, int size)
{
    LightSetOptions options;
    RS_memClear(this, sizeof(*this));

    Color black;
    black.r = 0;
    black.g = 0;
    black.b = 0;
    black.a = 0;
    RS_gfxFifoInit();
    fn_7F637768(1, 0);
    fn_7F637768(2, 0);
    fn_7F638D68(0);
    fn_7F638AE8(black, 0xffffff);
    fn_7F63C10C(0, 0);
    fn_7F63C0D4(1, 1);
    fn_7F637D10(2);
    lbl_800A0DB0 = &unk_68[0];
    lbl_800A0DB4 = &unk_68[1];
    RS_screenClear(RS_screenGet(), 0);
    RS_meshDrawInit(unk_r4 == 3);

    is_material_reset = 1;
    is_drawing = 1;
    light_map_size = size;
    unk_58 = unk_r4;
    bump_scale = 1.0f;
    shine = 0;
    environment = 0;
    dither_strength = 25;
    RS_restartClock(this);
    RS_lodBiasesClear();
    RS_textureCacheInit();
    RS_renderStateInit();
    RS_depthStateInit();
    RS_textureBanksInit();
    RS_lightSetsInit();
    RS_shadowTexturesCreate();
    RS_fontsInit();
    RS_textImagesInit();
    RS_screenColorsInit();
    RS_layeredFogCreate();
    RS_wireframesInit();
    RS_ditherInit();
    RS_constantColorsClear();
    RS_postFxInit();
    RS_lightSetMapsInit(light_map_size, 24);
    RS_projectedLightsInit();
    RS_worldLightsInit();
    RS_postInstancesInit();
    RS_movieShadersInit();
    RS_feedbackTexturesInit();
    RS_textureProjectionsInit();

    RS_memClear(&options, sizeof(options));
    options.flags = LIGHT_SET_HAS_MAPS | LIGHT_SET_SCALE_2;
    options.anisotropic_angle = 70.0f;
    options.anisotropic_diffuse_atten = 48;
    options.anisotropic_width = 0.2f;
    options.rim_angle = 30.0f;
    options.rim_diffuse_atten = 255;
    options.rim_intensity = 128;
    light_set = RS_lightSetCreate("default", &options);
    RS_lightSetUse(LIGHT_SET_FIRST);
    RS_renderStateReset();
    RS_renderStateForgetView();
    RS_shadingResetChanCtrl(1);
    RS_materialRestoreState(1);
    RS_renderStateSetAlphaOutput(0);
    RS_renderStateSetAlphaScale(0, 0);
    RS_viewportInitMaterials();
    RS_depthPicturesInit();
    RS_impostorsInit();
    DCFlushRange(shadow_textures->ramp_pixels, 1024);
    DCFlushRange(shadow_textures->edge_mask_pixels, 512);
    DCFlushRange(shadow_textures->tent_ramp_pixels, 1024);
    fn_7F63A610();
    fn_7F63749C();
}

// Makes everything ready for drawing a view: the lights, the fog, and the pictures that depend on where the camera is.
void RS_shadingBeginView(ShadingState *renderer, int view)
{
    ViewCamera *camera = RS_viewGet(view)->camera;
    RenderState *state = render_state;

    RS_leaveMaterial(renderer);

    // Turns a place that the camera sees into its place in the finished picture, from 0 to 1: for what is drawn with the picture behind it.
    Matrix34 matrix;
    RS_mtxLightPerspective(matrix, camera->up_slope, camera->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    GXLoadTexMtxImm(matrix, SECOND_MATRIX_15, MATRIX_IS_3X4);
    RS_ditherLoadMatrix(camera);
    RS_keptLightsForgetObjects();
    RS_scatteringBeginDraw();
    RS_lightsLoadForView(view);
    RS_layeredFogUpdate(view);
    RS_shadowMatricesForget();
    // Something that reflects was drawn in this view the last time.
    if (state->shining_views >> view & 1) {
        Color color;
        color.r = color.g = color.b = current_light_set->full_brightness;
        RS_environmentMapDraw(renderer->environment, camera->facing_matrix[0], &color);
    }
    state->shining_views &= ~(1 << view);
    RS_lightSetsUpdateDirections(camera->view_matrix[0], view);
    RS_lightSetsCollectLights(view);
    RS_shadowsUpdateLight();
    RS_renderStateSetCamera(camera);
    RS_impostorsCalcScreenPixels(view);
}

// Sets how the light of the standard light set is made from the registry of the level. light_scale_4: LIGHT_SET_OVERBRIGHT instead of LIGHT_SET_SCALE_2.
void RS_shadingSetLightSettings(ShadingState *, const LightMapSettings *settings, int light_scale_4, float normal_bending)
{
    LightSet *light_set = RS_lightSetGet(LIGHT_SET_FIRST);

    light_set->flags &= ~(LIGHT_SET_SCALE_2 | LIGHT_SET_OVERBRIGHT | LIGHT_SET_BENDS_NORMALS);
    light_set->flags |= light_scale_4 ? LIGHT_SET_OVERBRIGHT : LIGHT_SET_SCALE_2;
    if (normal_bending != 1.0f)
        light_set->flags |= LIGHT_SET_BENDS_NORMALS;
    light_set->normal_bending = normal_bending;
    light_set->maps->settings = *settings;
}

// Sets up drawing without a material: before anything that sets up the graphics chip by itself.
void RS_shadingResetMaterial(ShadingState *renderer)
{
    RS_leaveMaterial(renderer);
}

// Takes all textures out of the graphics chip's memory, before what a part of a level had is freed.
void RS_shadingEmptyTextureCache(ShadingState *)
{
    RS_textureCacheRemoveAllTextures();
}

// Lets the clocks and the animations of the renderer go on by a frame. If the game stands still (moves is 0), only movies go on.
void RS_shadingAdvanceTime(ShadingState *renderer, int moves, float frame_time)
{
    renderer->frame_time = frame_time;
    float seconds = moves ? frame_time : 0.0f;

    renderer->time += seconds;
    renderer->frame_count++;
    // No frame has the number 0.
    if (renderer->frame_count == 0)
        renderer->frame_count = 1;
    RS_lightsClear();
    RS_textImagesUpdateAnimations(seconds);
    RS_layeredFogAdvanceTime(seconds);
    RS_screenTintsUpdate(seconds);
    RS_worldLightsUpdate(seconds);
    RS_movieShadersHandle(frame_time);
    RS_preImpostorPoolUpdate();
}

// What the parts of the renderer do once before a frame is drawn, for all of its views.
void RS_shadingStartFrame(ShadingState *)
{
    RS_renderStateStartFrame();
    RS_lightsNextBuffer();
    RS_volumetricFogsStartFrame();
    RS_layeredFogUpdateSwirls();
    RS_movieShadersUpdateTextures();
}

// After a view was drawn: ends what RS_shadingBeginView has set up for the haze.
void RS_shadingEndView(ShadingState *, int)
{
    RS_scatteringEndDraw();
}

// Makes the environment of shiny things, with a ball of 32 steps.
void RS_shadingCreateEnvironmentMap(ShadingState *renderer)
{
    renderer->environment = RS_environmentMapCreate(renderer->light_map_size, 32, GX_TF_RGB565);
}

// Frees the environment of shiny things.
void RS_shadingFreeEnvironmentMap(ShadingState *renderer)
{
    if (renderer->environment) {
        RS_environmentMapFree(renderer->environment);
        renderer->environment = 0;
    }
}

// Loads the pictures of the bright spots.
void RS_shadingLoadShineTextures(ShadingState *renderer)
{
    renderer->shine = RS_shineTexturesLoad();
    RS_textureCacheAddKept(&renderer->shine->textures[0], "phong");
    RS_textureCacheAddKept(&renderer->shine->textures[1], "blinn");
}

// Frees the pictures of the bright spots.
void RS_shadingFreeShineTextures(ShadingState *renderer)
{
    if (renderer->shine) {
        RS_textureCacheRemoveKept(&renderer->shine->textures[0]);
        RS_textureCacheRemoveKept(&renderer->shine->textures[1]);
        RS_shineTexturesFree(renderer->shine);
        renderer->shine = 0;
    }
}

// These three: the functions that are called for something that gives light, to draw its light on the ground around it. At most 4.
void RS_shadingRegisterLightCallback(ShadingState *renderer, LightCallback function)
{
    renderer->light_callbacks[renderer->light_callback_count++] = function;
}

void RS_shadingUnRegisterLightCallback(ShadingState *renderer, LightCallback function)
{
    for (unsigned int i = 0; i < renderer->light_callback_count; i++) {
        if (renderer->light_callbacks[i] == function) {
            for (unsigned int next = i + 1; next < renderer->light_callback_count; next++, i++)
                renderer->light_callbacks[i] = renderer->light_callbacks[next];
            renderer->light_callback_count--;
            return;
        }
    }
}

void RS_shadingCallLightCallbacks(ShadingState *renderer, const Vec3 *center, float radius)
{
    for (unsigned int i = 0; i < renderer->light_callback_count; i++)
        renderer->light_callbacks[i](center, radius);
}

// The same for something that throws a shadow.
void RS_shadingRegisterShadowCallback(ShadingState *renderer, ShadowCallback function)
{
    renderer->shadow_callbacks[renderer->shadow_callback_count++] = function;
}

void RS_shadingUnRegisterShadowCallback(ShadingState *renderer, ShadowCallback function)
{
    for (unsigned int i = 0; i < renderer->shadow_callback_count; i++) {
        if (renderer->shadow_callbacks[i] == function) {
            for (unsigned int next = i + 1; next < renderer->shadow_callback_count; next++, i++)
                renderer->shadow_callbacks[i] = renderer->shadow_callbacks[next];
            renderer->shadow_callback_count--;
            return;
        }
    }
}

void RS_shadingCallShadowCallbacks(ShadingState *renderer, const Vec3 *center, float radius, ModelShade *shade)
{
    for (unsigned int i = 0; i < renderer->shadow_callback_count; i++)
        renderer->shadow_callbacks[i](center, radius, shade);
}

// And for something that is reflected by the ground.
void RS_shadingRegisterReflectionCallback(ShadingState *renderer, ReflectionCallback function)
{
    renderer->reflection_callbacks[renderer->reflection_callback_count++] = function;
}

void RS_shadingUnRegisterReflectionCallback(ShadingState *renderer, ReflectionCallback function)
{
    for (unsigned int i = 0; i < renderer->reflection_callback_count; i++) {
        if (renderer->reflection_callbacks[i] == function) {
            for (unsigned int next = i + 1; next < renderer->reflection_callback_count; next++, i++)
                renderer->reflection_callbacks[i] = renderer->reflection_callbacks[next];
            renderer->reflection_callback_count--;
            return;
        }
    }
}

void RS_shadingCallReflectionCallbacks(ShadingState *renderer, const Vec3 *place, float radius, ModelPicture *picture)
{
    for (unsigned int i = 0; i < renderer->reflection_callback_count; i++)
        renderer->reflection_callbacks[i](place, radius, picture);
}
