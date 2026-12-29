// Impostors, the pictures that small models are drawn as: see impostors.h.

#include "cutscene/cutscene.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/display_list.h"
#include "graphics/image.h"
#include "graphics/impostors.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "math/matrix.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "portals/portals.h"
#include "shading/layered_fog.h"
#include "shading/projected_light.h"
#include "shading/shadow.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "graphics_numbers.h"

enum { PICTURE_X = 512 }; // where the pictures are drawn: to the right of the game's own picture, which is that wide

// What the models are drawn without in their pictures.
enum {
    DRAW_FLAGS = DRAW_WITHOUT_LIGHT_MAPS | DRAW_WITHOUT_GLOW | DRAW_WITHOUT_HAZE | DRAW_WITHOUT_LIGHTS | DRAW_WITHOUT_FOG_LAYERS | DRAW_WITHOUT_LIGHT_BUMPS
};

// The numbers of the graphics chip's registers for the first texture.
enum {
    BP_TEXTURE_SIZE_REGISTER = 0x88,
    BP_TEXTURE_PIXELS_REGISTER = BP_TEXTURE_PIXELS >> 24
};

// Starts the impostors when the game begins: the viewport that their pictures are drawn in, and the material that the pictures are drawn with.
void RS_impostorsInit()
{
    Viewport *viewport = new Viewport;

    RS_viewportSetRect(viewport, PICTURE_X, 0, IMPOSTOR_LARGEST_SIZE, IMPOSTOR_LARGEST_SIZE, 0);
    RS_viewportSetPixelFormat(viewport, PIXELS_RGBA6_DEPTH_24);
    viewport->RS_setDither(0);
    RS_viewportSetWritesAlpha(viewport, 1);
    lbl_800A0D54 = 0;
    is_adding_impostors = 0;
    next_impostor_number = 0;
    lbl_800A0D68 = 0;
    lbl_800A0D64 = 0;
    impostor_viewport = viewport;
    impostor_screen_pixels = 640 * 480;
    are_impostors_flat = 0;
    for (unsigned int i = 0; i < VIEW_COUNT; i++)
        impostor_change_bits[i] = RS_animDirtyIdAllocate("impostor render");
    fn_7F63999C(&impostor_texture, 0, IMPOSTOR_LARGEST_SIZE, IMPOSTOR_LARGEST_SIZE, GX_TF_RGB5A3, WRAP_CLAMP, WRAP_CLAMP, 0);
    RS_memClear(&impostor_material, sizeof(Material));
    RS_gsysStrcpy(impostor_material.name, "Impostor");
    impostor_material.kind = MATERIAL_KIND_TEXTURE;
    impostor_material.flags = MATERIAL_UNLIT | MATERIAL_ALPHA_TESTED | MATERIAL_KEEPS_LIGHTS;
    impostor_material.lowest_alpha = 170;
    impostor_material.color.r = 255;
    impostor_material.color.g = 255;
    impostor_material.color.b = 255;
    impostor_material.color.a = 255;
    RS_materialSetTexture(&impostor_material, 0, 0, &impostor_texture);
    RS_materialSetTextureCount(&impostor_material, 1);
}

// Lets the impostor of a model be drawn, if the model is small enough on the screen for that. Its picture is made again first if the camera or the model has
// turned, or something else has changed; but the smaller the model is, the longer that may wait. Returns 1 if the model itself has to be drawn, 0 if not: either its
// picture is, or it is so small that nothing is. unlit_part: from 0 to 1, how much the model looks as if it was fully lit.
int RS_impostorAdd(ModelExtra *extra, ModelShade *shade, Matrix34 matrix, Sphere *sphere, float radius, float unlit_part, unsigned char alpha)
{
    int view_index = current_view_number;
    ViewCamera *camera = current_view->camera;
    ModelExtraView *view = &extra->views[view_index];
    short size[2];
    float pixel_count = fn_8003F178(size, &sphere->center, camera->view_matrix[1], &camera->pixels_side, radius);
    int level = RS_impostorChooseLevel(size[0], size[1]);

    Vec3 direction;
    Vec3 up;
    Vec3 side;
    Vec3 side_end;
    Vec3 axes[3];
    AnimState *animation;
    float distance;
    float side_turn;
    float depth_turn;
    float up_turn;
    float model_turn;
    int is_old;
    int max_wait; // in frames
    ImpostorRecord *record;

    if (level < 0) {
no_impostor:
        view->pixel_count = 0xffff;
        if (view->texture)
            RS_preImpostorPoolReleaseTexture(view);
        return 1;
    }
    view->pixel_count = (unsigned short)pixel_count;
    if (view->pixel_count <= IMPOSTOR_LEAST_PIXELS) {
        if (view->texture)
            RS_preImpostorPoolReleaseTexture(view);
        return 0;
    }

    animation = 0;
    const Vec3 &eye = camera->position;
    direction.RS_setDifference(eye, sphere->center);
    distance = RS_vec3Normalize(&direction);
    up = y_vector;
    RS_vec3Cross(&side, &up, &direction);
    RS_vec3Normalize(&side);
    RS_vec3Cross(&up, &direction, &side);
    RS_vec3Cross(&side, &up, &direction);
    if (!extra->is_mini)
        animation = extra->model.animation;
    side_end.RS_setAlong(sphere->center, side, radius);

    side_turn = RS_vec3CornerCosine(&side_end, &view->eye, &eye);
    depth_turn = RS_vec3CornerCosine(&eye, &view->back, &view->front);
    up_turn = up.RS_dot(view->up);
    model_turn = 1000000000.0f;

    RS_mtxGetAxes(matrix, &axes[0], &axes[1], &axes[2]);
    for (unsigned int i = 0; i < 3; i++) {
        RS_vec3Normalize(&axes[i]);
        float turn = axes[i].RS_dot(view->axes[i]);
        if (turn < model_turn)
            model_turn = turn;
    }

    is_old = 0;
    max_wait = 32; // the more one sees of a change, the shorter is the longest wait

    if (depth_turn < 0.999f || up_turn < 0.999f || side_turn < 0.99925f) {
        is_old = 1;
    } else if (animation && animation->changes >> impostor_change_bits[view_index] & 1) {
        max_wait = 16;
        is_old = 1;
    } else if (model_turn < 0.9999f) {
        max_wait = 12;
        is_old = 1;
    } else if (RS_abs(unlit_part - view->unlit_part) > 0.02f || (shade && RS_abs((float)(shade->alpha[view_index] - view->shadow_alpha)) > 4.0f)
        || alpha != view->alpha) {
        max_wait = 8;
        is_old = 1;
    }
    if (is_old && !view->is_new && max_wait != 1) {
        int wait = (int)(1.0f / (view->pixel_count / impostor_screen_pixels * 95.0f));

        if (wait <= 1) // it covers more than a 190th of the screen: a new picture in each frame is no use
            goto no_impostor;
        if (wait > max_wait)
            wait = max_wait;
        // By their numbers, so that not all of them have to be made again in the same frame.
        if ((shading_state->frame_count + extra->number) % (unsigned int)wait != 0)
            is_old = 0;
    }

    if (!view->texture) {
        if (!RS_preImpostorPoolObtainTexture(view, level))
            return 1;
        is_old = 1;
    } else if (fn_7F639E64(view->texture) != IMPOSTOR_LARGEST_SIZE >> level && RS_preImpostorPoolHasTexture(level)) {
        is_old = 1;
        RS_preImpostorPoolReleaseTexture(view);
        RS_preImpostorPoolObtainTexture(view, level);
    }
    if (is_old) {
        if (are_impostors_flat)
            goto no_impostor;
        RS_impostorUpdatePicture(view, extra, shade, matrix, radius, animation, unlit_part, distance, &sphere->center,
                                 &direction, &eye, axes, &up, alpha);
    }

    record = &impostor_records[impostor_record_count++];

    record->view = view;
    record->sphere.center = sphere->center;
    record->sphere.radius = radius;
    record->lights = RS_lightListPack(RS_worldLightsGetList());
    record->glow = current_bloom->target_mode;
    record->alpha = alpha;
    return 0;
}

// Lets the graphics chip read another texture of the same kind. image_0 and image_3: the numbers of the chip's registers for the size of the texture and for where it is.
inline void RS_replaceTexture(int texture_map, int image_0, int image_3, const ImpostorRecord *record)
{
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = (record->view->texture->address & 0xffffff) | image_3 << 24;
    if ((gx_state->image_0[texture_map] & 0x3ff) != (record->view->texture->size & 0x3ff)) { // another width
        GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
        GXWGFifo[0].as_u32 = (record->view->texture->size & 0xffffff) | image_0 << 24;
        gx_state->image_0[texture_map] = record->view->texture->size;
        gx_state->dirty_state |= 1;
    }
}

// Draws the impostors that wait, one after the other: squares that are turned to the camera. Only what is not the same as for the one before is given to the
// graphics chip.
void RS_impostorsDraw()
{
    ViewCamera *camera = current_view->camera;
    Viewport *viewport = current_view->viewport;
    LightList *lights = RS_worldLightsGetList();
    unsigned int old_lights = RS_lightListPack(lights);
    unsigned int used_lights = old_lights;

    if (!are_impostors_flat) {
        RS_materialPrepareDraw(0);
        RS_materialRestoreState(0);
        RS_renderStateForgetMaterial(0);
    }
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXLoadPosMtxImm(camera->view_matrix[0], POSITION_MATRIX_0);

    int sets_glow = 0;
    const Vec3 *eye = &camera->position;
    int used_fog_mask = 4;
    int texture_map = 0;
    int image_0 = 0; // for RS_replaceTexture
    int image_3 = 0;
    int used_glow = 255;
    int used_alpha = 255;
    int flags = render_state->alpha_output; // GLOW_...

    Material *material = &impostor_material;
    ImpostorRecord *record = impostor_records;

    for (unsigned int i = 0; i < impostor_record_count; i++, record++) {
        const Vec3 *center = &record->sphere.center;
        float radius = record->sphere.radius;
        int fog_mask = RS_layeredFogObjectMask(0, center->u.values[1], radius);

        if (fog_mask != used_fog_mask || record->lights != used_lights) {
            if (!are_impostors_flat) {
                used_glow = 255;
                RS_lightListUnpack(lights, record->lights);
                RS_materialSetupDraw(material, &material->color, 0, 0, DRAW_WITHOUT_NORMAL_LIGHTS, 0, 0.0f, fog_mask);
                texture_map = render_state->texture_map;
            } else {
                texture_map = 1;
                GXSetNumTevStages(2);
                GXSetAlphaCompare(PASSES_IF_GREATER, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
                fn_7F63A210(record->view->texture, 1);
            }
            used_lights = record->lights;
            used_fog_mask = fog_mask;
            image_0 = texture_map + BP_TEXTURE_SIZE_REGISTER;
            image_3 = texture_map + BP_TEXTURE_PIXELS_REGISTER;
        }
        if (!are_impostors_flat) {
            if (flags & GLOW_TARGET_COMPUTER && record->glow != used_glow) { // the model has a color on a targeting display
                sets_glow = 1;
                RS_viewportSetFixedAlpha(viewport, 1, record->glow << 5);
                RS_viewportSetWritesAlpha(viewport, 1);
                used_glow = record->glow;
            }
            if (record->alpha != used_alpha) {
                RS_constantColorSetAlpha(0, record->alpha);
                used_alpha = record->alpha;
            }
        }
        RS_replaceTexture(texture_map, image_0, image_3, record);

        Vec3 direction;

        direction.RS_setDifference(*eye, *center);
        if (gx_state->dirty_state)
            fn_7F638140();
        fn_8003F244(&direction, center, radius);
    }
    if (!are_impostors_flat) {
        if (sets_glow) {
            RS_viewportSetFixedAlpha(viewport, 0, 0);
            RS_viewportSetWritesAlpha(viewport, 0);
        }
        if (used_lights != old_lights)
            RS_lightListUnpack(lights, old_lights);
    }
}

// Draws a model into the texture of its impostor, as the camera sees it, and keeps what was true for that.
void RS_impostorUpdatePicture(ModelExtraView *view, ModelExtra *extra, ModelShade *shade, Matrix34 matrix, float radius, AnimState *animation,
                              float unlit_part, float distance, const Vec3 *center, const Vec3 *direction, const Vec3 *eye, const Vec3 *axes, const Vec3 *up, unsigned char alpha)
{
    ViewCamera *camera = current_view->camera;
    Viewport *viewport = impostor_viewport;
    int view_index = current_view_number;

    view->back.RS_setAlong(*center, *direction, -radius);
    view->front.RS_setAlong(*center, *direction, radius);
    view->eye = *eye;
    view->up = *up;
    view->unlit_part = unlit_part;
    view->shadow_alpha = shade ? shade->alpha[view_index] : 0;
    view->is_new = 0;
    view->alpha = alpha;
    for (int i = 0; i < 3; i++)
        view->axes[i] = axes[i];
    if (animation)
        animation->changes &= ~(1 << impostor_change_bits[view_index]);

    Matrix34 look;
    Matrix34 model_matrix;
    float projection[4][4];
    int level = RS_countHalvings(fn_7F639E64(view->texture)); // the opposite of the next line
    int size = IMPOSTOR_LARGEST_SIZE >> level;

    RS_mtx44SquarePerspective(projection, distance / radius, camera->near_distance, camera->far_distance * 1.5f);

    RS_viewportSetRect(viewport, PICTURE_X, 0, size, size, 0);
    RS_viewportPush(viewport, 0, 0);
    RS_viewportSetFixedAlpha(viewport, 1, 0);
    RS_viewportDrawColor(viewport, &RS_screenGet()->impostor_background, 0);
    RS_viewportSetFixedAlpha(viewport, 1, 255);
    RS_viewportPushProjection(viewport, projection, PROJECTION_PERSPECTIVE, 1);
    RS_mtxLookAt(look, eye, up, center, 0);
    PSMTXConcat(model_matrix, look, matrix);
    RS_lightsUseGlobalForMatrix(look, (unsigned char)view_index);
    if (shade && shade->alpha[view_index]) {
        Matrix34 from_camera;

        RS_mtxInverseNoScale(from_camera, look);
        RS_shadowMatricesLoad(shade, from_camera, 1);
    }

    int old_alpha_output = render_state->alpha_output;

    if (old_alpha_output)
        RS_renderStateSetAlphaOutput(0);
    if (animation)
        RS_animDraw(animation, model_matrix, 0, 0.0f, IMPOSTOR_MODEL_FLAGS, (int)shade, DRAW_FLAGS, unlit_part, current_view->anim_views[ANIM_VIEW_MODEL], 0, 0);
    else
        RS_miniInstanceDraw(extra->model.instance, model_matrix, 0, IMPOSTOR_MODEL_FLAGS, DRAW_FLAGS, 0);
    if (shade && shade->alpha[view_index])
        RS_shadowMatricesForget();
    RS_viewportCopyToTexture(viewport, view->texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    RS_viewportPop(viewport);
    RS_viewportPopProjection(viewport, 0);
    RS_renderStateSetAlphaOutput(old_alpha_output);
}

// Sets the memory for the impostors that wait to be drawn.
void RS_impostorsSetRecords(ImpostorRecord *records, unsigned int max_count)
{
    impostor_records = records;
    max_impostor_records = max_count;
}

// Before a view is drawn: works out how many pixels its impostors are measured by.
void RS_impostorsCalcScreenPixels(int view)
{
    ScreenMode *mode = RS_screenGet();
    ViewCamera *camera = RS_viewGet(view)->camera;

    impostor_screen_pixels = (unsigned int)(mode->width * (mode->height + mode->border_bottom + mode->border_top)) * camera->aspect_scale;
}

// Makes the impostor of a model instance. It does not use the model.
ModelExtra *RS_impostorCreate(AnimState *animation, Model *)
{
    ModelExtra *extra = RS_impostorInit(0);

    extra->model.animation = animation;
    return extra;
}

// Makes the impostor of a mini instance, in memory that exists already. It does not use the name.
void RS_impostorInitMini(ModelExtra *extra, MiniInstance *instance, const char *)
{
    RS_impostorInit(extra);
    extra->model.instance = instance;
    extra->is_mini = 1;
}

// Returns how many bytes an impostor has with all its views.
int RS_impostorGetSize()
{
    return sizeof(ModelExtra) + (current_game->player_count - 1) * sizeof(ModelExtraView);
}

// Frees an impostor and gives its textures back.
void RS_impostorFree(ModelExtra *extra)
{
    for (unsigned int i = 0; i < current_game->player_count; i++) {
        if (extra->views[i].texture)
            RS_preImpostorPoolReleaseTexture(&extra->views[i]);
    }
    RS_memFree(extra);
}

// Starts or ends a part of the scene for the impostors: IMPOSTORS_FLUSH and IMPOSTORS_END draw all that wait, and none waits after any of the commands. The second
// parameter is not used.
void RS_impostorsRunCommand(int command, int)
{
    switch (command) {
    case IMPOSTORS_BEGIN:
        is_adding_impostors = 1;
        break;
    case IMPOSTORS_FLUSH:
        if (impostor_record_count)
            RS_impostorsDraw();
        break;
    case IMPOSTORS_END:
        is_adding_impostors = 0;
        if (impostor_record_count)
            RS_impostorsDraw();
        break;
    case IMPOSTORS_BEGIN_FLAT:
        are_impostors_flat = 1;
        break;
    case IMPOSTORS_END_FLAT:
        are_impostors_flat = 0;
        break;
    }
    impostor_record_count = 0;
}
