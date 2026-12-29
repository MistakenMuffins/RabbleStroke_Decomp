#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "landscape/water.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "shading/model_picture.h"
#include "shading/shadow.h"
#include "shading/tev.h"

static const float eye_distance = 1000.0f;

// Works out where the reflection of a model is on the water below it. place: the point where the camera sees it. direction: from there to the model.
// is_partly_under: whether a part of the model is under the water. mirrored_camera: where the camera would be under the water. Returns how well the
// reflection can be seen: less if the model or the camera is high above the water or near it; 0 if not at all.
float RS_modelReflectionFindOnWater(const Sphere *sphere, Vec3 *place, float *place_radius, Vec3 *direction, int *is_partly_under,
                                    Vec3 *mirrored_camera, float radius)
{
    float water_height = RS_landscapeGetWaterHeight();
    ViewCamera *camera = current_view->camera;

    if (sphere->center.u.values[1] + radius >= water_height) {
        *is_partly_under = sphere->center.u.values[1] - radius < water_height;

        float part;
        Vec3 position = camera->draw_position;
        float height = sphere->center.u.values[1] - water_height;
        float camera_height = position.u.values[1] - water_height;
        mirrored_camera->RS_set(position.u.values[0], position.u.values[1] - 2.0f * camera_height, position.u.values[2]);
        position.u.values[1] = water_height;
        part = camera_height / (camera_height + height);
        *place = sphere->center;
        place->u.values[1] = water_height;

        Vec3 way;

        way.RS_setDifference(*place, position);
        place->RS_setAlong(position, way, part);

        float size = radius * 4.0f;
        float farthest = radius + 40.0f;

        *place_radius = size;
        if (height < farthest && RS_sphereInView(place, *place_radius, &camera->planes)) {
            direction->RS_setDifference(sphere->center, *place);
            RS_vec3Normalize(direction);
            if (RS_vec3Length(direction) < 0.5f)
                *direction = y_vector;
            if (sphere->center.u.values[1] < place->u.values[1])
                direction->RS_setNegative(*direction);
            part = height / farthest - 0.9f;
            part = 1.0f - RS_clamp(part * 10.0f, 0.0f, 1.0f);

            float distance = RS_abs(camera_height);

            if (distance < 7.2f)
                part *= distance / 7.2f;
            return part;
        }
    }
    return 0.0f;
}

// Draws the picture of a model for its reflection, as it looks from under the water. If is_partly_under, what is above the water ends evenly there.
void RS_modelReflectionDrawPicture(ModelPicture *picture, Matrix34 matrix, Sphere *sphere, float radius, const Vec3 *direction, int is_partly_under,
    const Vec3 *mirrored_camera, int view)
{
    AnimState *animation = picture->animation;
    Vec3 eye;
    Vec3 up;
    Matrix34 model_view;
    MatrixValue view_matrix;

    picture->radius = radius * 1.01f;
    RS_vec3Perpendicular(&up, direction);
    eye.RS_setBehind(sphere->center, *direction, eye_distance);
    RS_mtxLookAt(view_matrix.matrix, &eye, &up, &sphere->center, 0);
    PSMTXConcat(model_view, view_matrix.matrix, matrix);

    MatrixValue mirrored_view = view_matrix; // turned like the real camera, but standing where the mirror shows it

    mirrored_view.matrix[0][3] = -((const Vec3 *)view_matrix.matrix[0])->RS_dot(*mirrored_camera);
    mirrored_view.matrix[1][3] = -((const Vec3 *)view_matrix.matrix[1])->RS_dot(*mirrored_camera);
    mirrored_view.matrix[2][3] = -((const Vec3 *)view_matrix.matrix[2])->RS_dot(*mirrored_camera);

    float projection[4][4];
    float distance = RS_vec3Distance(&sphere->center, mirrored_camera);

    RS_modelReflectionSetMatrices(picture, view_matrix.matrix, mirrored_view.matrix, RS_viewGet(view)->camera->facing_matrix[0], distance);
    RS_mtx44Ortho(projection, picture->radius, -picture->radius, -picture->radius, picture->radius, eye_distance - picture->radius,
        eye_distance + picture->radius);

    Viewport *viewport = new Viewport;

    RS_viewportSetRect(viewport, 0, 0, picture->size, picture->size, 0);
    viewport->has_border = 1;
    RS_viewportSetPixelFormat(viewport, PIXELS_RGBA6_DEPTH_24);
    RS_viewportSetWritesAlpha(viewport, true);
    RS_viewportPushProjection(viewport, projection, 1, 0);
    RS_viewportPush(viewport, 0, 0);
    RS_lightsUseGlobalForMatrix(view_matrix.matrix, view);
    if (is_partly_under)
        render_state->picture = picture;
    // 1: with the lights that were just chosen, 8: with the least detail.
    RS_animDraw(animation, model_view, 0, 0.0f, 1 | 8 | INSTANCE_FLAG_IN_VIEW | INSTANCE_FLAG_AT_ONCE, 0,
        DRAW_WITHOUT_LIGHT_MAPS | DRAW_WITHOUT_HAZE | DRAW_WITHOUT_NORMAL_LIGHTS | DRAW_WITHOUT_LIGHTS | DRAW_WITHOUT_FOG_LAYERS | DRAW_WITHOUT_LIGHT_BUMPS | DRAW_WITHOUT_REFLECTION,
        0.0f, RS_viewGet(view)->anim_views[1], 0, 0);
    render_state->picture = 0;
    RS_viewportCopyToTexture(viewport, &picture->texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    RS_viewportPop(viewport);
    delete viewport;
}

// Adds the stage for a reflection's end at the water's surface: what is under it does not show. The ramp's alpha is used.
void RS_modelReflectionAddWaterlineStage(ModelPicture *picture, StageCounters *counters)
{
    int stage = counters->tev_stage;
    int texture_map = counters->texture_map;

    RS_stageCountersAdd(counters, 1, 0, 1, 0);
    fn_7F63A210(&shadow_textures->ramp, texture_map);

    int texture_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_18);

    GXLoadTexMtxImm(picture->height_matrix, SECOND_MATRIX_18, MATRIX_IS_3X4);
    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    // BUG: the number of an alpha is used for a color. It only matters in the first stage, which gets the alpha of register 2.
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
}

// Makes a picture for a model.
ModelPicture *RS_modelReflectionCreate(unsigned short size, AnimState *animation)
{
    ModelPicture *picture = (ModelPicture *)RS_memAlloc(sizeof(ModelPicture), 256);
    unsigned int pixels_size = GXGetTexBufferSize(size, size, GX_TF_RGB5A3, 0, 0);

    picture->size = size;
    picture->pixels = RS_memAlloc(pixels_size, 270);
    fn_7F63999C(&picture->texture, picture->pixels, size, size, GX_TF_RGB5A3, WRAP_CLAMP, WRAP_CLAMP, 0);
    picture->animation = animation;
    return picture;
}

// Frees a model's picture.
void RS_modelReflectionFree(ModelPicture *picture)
{
    RS_textureCacheRemoveTexture(&picture->texture);
    RS_memFree(picture->pixels);
    RS_memFree(picture);
}

// Has the reflection of a model drawn on the water. opacity: how well it can be seen, times alpha.
void RS_modelReflectionAdd(ModelPicture *picture, const Vec3 *place, float radius, float opacity, int alpha, int view)
{
    picture->color.a = (unsigned char)(opacity * alpha);
    if (picture->color.a) {
        WaterShader *settings = water_shader;

        picture->color.r = (RS_waterShaderGetSpecularColor(settings)->r + 255) >> 1;
        picture->color.g = (RS_waterShaderGetSpecularColor(settings)->g + 255) >> 1;
        picture->color.b = (RS_waterShaderGetSpecularColor(settings)->b + 255) >> 1;
        picture->view = view;
        RS_shadingCallReflectionCallbacks(shading_state, place, radius, picture);
    }
}

// Sets what a model's picture is of.
void RS_modelReflectionSetAnimState(ModelPicture *picture, AnimState *animation)
{
    picture->animation = animation;
}

// Works out the matrices for a reflection: where the picture has each place of what the camera sees, and how high above the water it is.
void RS_modelReflectionSetMatrices(ModelPicture *picture, Matrix34 view, Matrix34 mirrored_view, Matrix34 camera_matrix, float distance)
{
    Matrix34 projection;
    Matrix34 from_camera;
    Matrix34 inverse;
    Matrix34 ramp;

    PSMTXConcat(from_camera, mirrored_view, camera_matrix);
    RS_mtxLightFrustum(projection, picture->radius, -picture->radius, -picture->radius, picture->radius, -distance, -0.5f, 0.5f, 0.5f, 0.5f);
    PSMTXConcat(picture->matrix, projection, from_camera);

    float low = RS_landscapeGetWaterHeight();
    float high = low + 0.1f;
    float range = high - low;

    RS_memClear(ramp, sizeof(ramp));
    ramp[0][1] = 1.0f / range;
    ramp[0][3] = -low / range;
    ramp[2][3] = 1.0f;
    RS_mtxInverse(inverse, view);
    PSMTXConcat(picture->height_matrix, ramp, inverse);
}
