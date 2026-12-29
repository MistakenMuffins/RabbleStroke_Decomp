#include "audio/level_audio.h"
#include "cutscene/cutscene.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "levels/level.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "shading/layered_fog.h"
#include "shading/light_set.h"

// Prepares a camera set of a cutscene. Each but the first one gets a view and a picture of its own.
//
// index: which of the camera sets it is.
void RS_csCameraSetInit(CSCameraSet *set, const CSRTObjReference *actors, unsigned int actor_count, int index, const CSScene *scene)
{
    unsigned int count = 0;
    unsigned int i;

    set->cameras = scene->RS_getCameras();
    for (i = 0; i < actor_count; i++) {
        if (actors[i].handle != -1 && actors[i].info->camera_set == index)
            count++;
    }
    set->objects = new int[count + 1];
    count = 0;
    for (i = 0; i < actor_count; i++) {
        if (actors[i].handle != -1 && actors[i].info->camera_set == index)
            set->objects[count++] = actors[i].handle;
    }
    set->objects[count] = -1;
    set->camera = -1;

    if (index != 0) {
        set->view = RS_viewAllocSecondary(0);
        RS_viewportCopy(set->view->viewport, RS_viewGet(0)->viewport);
        RS_viewportSetPixelFormat(set->view->viewport, 0);
        RS_cameraSetAspectScale(set->view->camera, RS_viewGet(0)->camera->aspect_scale);

        unsigned short width = set->view->viewport->RS_getWidth();
        unsigned short height = set->view->viewport->RS_getHeight();
        int size = width * height * 2;

        set->image = RS_memAlloc(size, 6);
        DCZeroRange(set->image, size);
        DCFlushRange(set->image, size);
        fn_7F63999C(&set->texture, set->image, width, height, 4, 0, 0, 0);
        set->background.r = set->background.g = set->background.b = 32;
        set->uses_level_lights = 0;
        set->uses_cutscene_lights = 1;
    } else {
        set->view = 0;
        set->image = 0;
        set->uses_level_lights = 1;
        set->uses_cutscene_lights = 1;
    }

    unsigned int highest = 0;

    for (unsigned int number = 0; number < set->cameras->camera_count; number++) {
        int camera = set->cameras->cameras[number];

        if (camera != -1 && highest < (unsigned int)camera)
            highest = camera;
    }
    set->effects = new CSCameraEffects[highest + 1];
    set->lights = scene->RS_getLights(index);
}

// Destructor of a camera set of a cutscene: ends the effects that its view has, then removes its picture and its view.
CSCameraSet::~CSCameraSet()
{
    delete[] objects;
    if (effects) {
        ViewCamera *camera = view ? view->camera : RS_viewGet(0)->camera;

        if (has_motion_blur)
            RS_cameraSetMotionBlur(camera, 0, 0);
        if (has_depth_of_field)
            RS_cameraSetDepthOfField(camera, 255, 0.0f, 0.0f);
        if (has_ground_fog)
            RS_layeredFogSetFlags(0);
        if (has_overexposure) {
            Color none = {0, 0, 0, 0};

            RS_cameraSetOverexposure(camera, none);
        }
        if (has_color_correction)
            RS_cameraSetColorCorrection(camera, 0, 0, 0);
        delete[] effects;
    }
    delete projection;
    if (image) {
        RS_textureCacheRemoveTexture(&texture);
        RS_memFree(image);
    }
    if (view)
        RS_viewFreeSecondary(view);
}

static inline const MatrixValue &RS_getNodeMatrix(const ModelCamera &camera) { return *(const MatrixValue *)camera.matrix; }

// Puts the camera of a view where the camera of a cutscene's set is, with the effects that it has now.
//
// view: that of the first set, which has none of its own. uses_clip: with these two distances instead of the camera's own ones.
void RS_csCameraSetMoveCamera(CSCameraSet *set, int view, AnimState *model, int uses_clip, float near_distance, float far_distance)
{
    if (set->camera == -1)
        return;

    ModelCamera values;
    Matrix34 matrix;

    RS_animGetCamera(model, 0, &values, set->camera);
    if (values.matrix) {
        // The cameras of the models look the other way.
        for (int i = 0; i < 3; i++) {
            matrix[i][0] = -RS_getNodeMatrix(values).matrix[i][0];
            matrix[i][1] = RS_getNodeMatrix(values).matrix[i][1];
            matrix[i][2] = -RS_getNodeMatrix(values).matrix[i][2];
            matrix[i][3] = RS_getNodeMatrix(values).matrix[i][3];
        }
    } else {
        RS_mtxFromRotY(matrix, 180.0f);
    }

    ViewCamera *camera = set->view ? set->view->camera : RS_viewGet(view)->camera;

    RS_cameraSetMatrix(camera, matrix);
    if (uses_clip)
        RS_cameraSetClip(camera, near_distance, far_distance);
    else if (fn_8003E6EC(values.far_distance, 10000.0f, 0.001f))
        RS_cameraSetClip(camera, values.near_distance, -1.0f); // it has the usual distance
    else
        RS_cameraSetClip(camera, values.near_distance, values.far_distance);
    RS_cameraSetFov(camera, values.angle);

    if (!set->view) {
        if (set->effects[set->camera].has_depth_of_field) {
            RS_cameraSetDepthOfField(camera, (unsigned char)(int)(RS_clamp(set->effects[set->camera].depth_of_field.unk_4, 0.0f, 1.0f) * 255.0),
                                     values.focus_distance, set->effects[set->camera].depth_of_field.unk_0);
            set->has_depth_of_field = 1;
        } else {
            RS_cameraSetDepthOfField(camera, 255, 0.0f, 0.0f);
            set->has_depth_of_field = 0;
        }
    } else if (set->projection) {
        if (set->effects[set->camera].has_depth_of_field) {
            set->projection->RS_setFocus(values.focus_distance);
            set->projection->RS_setDepthOfField(set->effects[set->camera].depth_of_field.unk_0);
        } else {
            set->projection->RS_setDepthOfField(0.0f);
        }
    }

    if (set->effects[set->camera].has_motion_blur) {
        RS_cameraSetMotionBlur(camera, (unsigned char)set->effects[set->camera].motion_blur.unk_0,
                               (unsigned char)set->effects[set->camera].motion_blur.unk_4);
        set->has_motion_blur = 1;
    } else {
        RS_cameraSetMotionBlur(camera, 0, 0);
        set->has_motion_blur = 0;
    }

    if (set->effects[set->camera].has_ground_fog) {
        LayeredFogSettings settings;

        RS_memClear(&settings, sizeof(settings));

        const CSGroundFog &fog = set->effects[set->camera].ground_fog;

        settings.layers[0].color_up_near = fog.color;
        settings.layers[0].top_level = fog.top_level;
        settings.layers[0].bottom_level = fog.bottom_level;
        settings.near_distance = fog.near_distance;
        settings.far_distance = fog.far_distance;
        settings.max_intensity = fog.max_intensity;
        RS_layeredFogSetSettings(&settings, 0);
        RS_layeredFogSetFlags(1);
        set->has_ground_fog = 1;
    }

    Color color;

    if (set->effects[set->camera].has_overexposure) {
        color = set->effects[set->camera].overexposure;
        RS_cameraSetOverexposure(camera, color);
        set->has_overexposure = 1;
    } else {
        Color none = {0, 0, 0, 0};

        color = none;
        RS_cameraSetOverexposure(camera, color);
        set->has_overexposure = 0;
    }

    if (set->effects[set->camera].has_color_correction) {
        RS_cameraSetColorCorrection(camera, (signed char)set->effects[set->camera].color_correction.r,
                                    (signed char)set->effects[set->camera].color_correction.g, (signed char)set->effects[set->camera].color_correction.b);
        set->has_color_correction = 1;
    } else {
        RS_cameraSetColorCorrection(camera, 0, 0, 0);
        set->has_color_correction = 0;
    }
}

// Turns the lights of a camera set on: those of the level, those of the cutscene's model, or both.
void RS_csCameraSetUseLights(CSCameraSet *set, AnimState *model)
{
    int view = set->view ? set->view->index : 0;
    int is_first;
    Vec3 direction;
    CSLightValues light;
    Vec3 position;
    Color color;

    if (set->uses_level_lights) {
        RS_getGame()->RS_setLights();
        is_first = 0;
    } else {
        set->background.r = set->background.g = set->background.b = 32;
        set->background.a = 255;
        is_first = 1;
    }

    int has_ambient = 0;

    if (set->uses_cutscene_lights) {
        for (unsigned short i = 0; i < set->lights->count; i++) {
            RS_animGetLight(model, 0, &light, set->lights->nodes[i]);
            color.r = light.r;
            color.g = light.g;
            color.b = light.b;
            color.a = 255;
            if (!light.matrix) {
                position.RS_clear();
                direction = x_vector;
            } else {
                direction.u.values[0] = -light.matrix->matrix[0][2];
                direction.u.values[1] = -light.matrix->matrix[1][2];
                direction.u.values[2] = -light.matrix->matrix[2][2];
                RS_vec3Normalize(&direction);
                position.u.values[0] = light.matrix->matrix[0][3];
                position.u.values[1] = light.matrix->matrix[1][3];
                position.u.values[2] = light.matrix->matrix[2][3];
            }

            switch (light.type) {
            case CS_LIGHT_AMBIENT:
                if (set->view) {
                    set->background = color;
                } else {
                    RS_lightSetSetAmbientColor(1, (const LightColor *)&color);
                    has_ambient = 1;
                    RS_lightSetSetAmbientColor(global_light_set, (const LightColor *)&color);
                }
                break;
            case CS_LIGHT_DIRECTION: {
                int light_set = scene_light_sets;
                int flags = 0;

                if (is_first)
                    flags = 1;
                RS_lightAddDirectional(light_set, flags, (const LightColor *)&color, &direction, view);
                is_first = 0;
                break;
            }
            case CS_LIGHT_POINT:
                if (light.strength > 0.0f) {
                    float size = RS_sqrt(light.strength * 999.99994f);

                    if (size > 0.0f)
                        RS_lightAddPoint(1, 0, &color, &position, size, view);
                }
                break;
            }
        }
    }

    // Without any light from a direction it gets a gray one.
    if (is_first) {
        color.r = 128;
        color.g = 128;
        color.b = 128;
        color.a = 255;
        RS_lightAddDirectional(scene_light_sets, 1, (const LightColor *)&color, &x_vector, view);
    }
    if (!set->uses_level_lights && !has_ambient) {
        RS_lightSetSetAmbientColor(1, (const LightColor *)&set->background);
        RS_lightSetSetAmbientColor(global_light_set, (const LightColor *)&set->background);
    }
}

// Draws what the camera of a set of a cutscene sees into the set's texture. The first set has none: it is the view of the game.
void RS_csCameraSetDrawPicture(CSCameraSet *set)
{
    if (!set->view)
        return;

    LightColor old_color = *RS_lightSetGetAmbientColor(1);

    RS_lightSetSetAmbientColor(1, (const LightColor *)&set->background);
    RS_lightSetSetAmbientColor(global_light_set, (const LightColor *)&set->background);
    RS_cameraUpdate(set->view->camera, set->view->viewport);
    RS_viewSetCurrent(set->view->index);
    RS_modelsUseView();
    if (set->objects) {
        for (int i = 0; set->objects[i] != -1; i++) {
            R3Object *object = RS_handleToObject(set->objects[i]);

            if (object)
                object->RS_draw(0);
        }
    }
    RS_modelShadesDrawTextures();
    set->view->viewport->is_for_texture = 1;
    if (RS_viewportPush(set->view->viewport, 0, set->view->camera)) {
        RS_shadingBeginView(shading_state, set->view->index);
        RS_viewportPushProjection(set->view->viewport, set->view->camera->projection, 0, 1);
        if (set->objects) {
            for (int i = 0; set->objects[i] != -1; i++) {
                R3Object *object = RS_handleToObject(set->objects[i]);

                if (object)
                    object->RS_draw(1);
            }
        }
        RS_modelsDrawWaiting();
        RS_viewportPopProjection(set->view->viewport, 1);
        if (set->projection)
            set->projection->RS_apply();
    }
    RS_viewportCopyToTexture(set->view->viewport, &set->texture, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    RS_viewportPop(set->view->viewport);
    RS_viewClearCurrent();
    RS_modelShadesStartFrame();
    RS_lightSetSetAmbientColor(1, &old_color);
    RS_lightSetSetAmbientColor(global_light_set, &old_color);
}

// Constructor of a camera set of a cutscene: no camera and no picture of its own yet. The last two of its five
// has_... stay as they are.
CSCameraSet::CSCameraSet()
{
    camera = -1;
    objects = 0;
    view = 0;
    image = 0;
    uses_level_lights = 0;
    uses_cutscene_lights = 1;
    projection = 0;
    effects = 0;
    has_motion_blur = 0;
    has_depth_of_field = 0;
    has_ground_fog = 0;
}

// Updates the projection of a cutscene's camera set for one frame, if it has one.
void RS_csPlayerUpdateSceneLight(CSCameraSet *set, float seconds)
{
    if (set->projection)
        set->projection->RS_update(seconds);
}

// Draws the projection of a cutscene's camera set, if it has one.
void RS_csCameraSetDrawProjection(CSCameraSet *set)
{
    if (set->projection)
        set->projection->RS_draw();
}

// Each of these sets an effect of those cameras of a cutscene's camera set that are one of the given nodes.
void RS_csCameraSetSetDepthOfField(CSCameraSet *set, AnimState *model, const unsigned short *nodes, unsigned int count, int is_on, float width,
                                   float blurriness)
{
    if (set->effects) {
        for (unsigned int i = 0; i < set->cameras->camera_count; i++) {
            if (set->cameras->cameras[i] != -1) {
                int node = RS_animGetCameraNode(model, set->cameras->cameras[i]);

                for (unsigned int j = 0; j < count; j++) {
                    if (node == nodes[j]) {
                        set->effects[set->cameras->cameras[i]].has_depth_of_field = is_on;
                        set->effects[set->cameras->cameras[i]].depth_of_field.unk_0 = width;
                        set->effects[set->cameras->cameras[i]].depth_of_field.unk_4 = blurriness;
                    }
                }
            }
        }
    }
}

void RS_csCameraSetSetMotionBlur(CSCameraSet *set, AnimState *model, const unsigned short *nodes, unsigned int count, int is_on, float amount,
                                 float bias)
{
    if (set->effects) {
        for (unsigned int i = 0; i < set->cameras->camera_count; i++) {
            if (set->cameras->cameras[i] != -1) {
                int node = RS_animGetCameraNode(model, set->cameras->cameras[i]);

                for (unsigned int j = 0; j < count; j++) {
                    if (node == nodes[j]) {
                        set->effects[set->cameras->cameras[i]].has_motion_blur = is_on;
                        set->effects[set->cameras->cameras[i]].motion_blur.unk_0 = amount;
                        set->effects[set->cameras->cameras[i]].motion_blur.unk_4 = bias;
                    }
                }
            }
        }
    }
}

void RS_csCameraSetSetGroundFog(CSCameraSet *set, AnimState *model, const unsigned short *nodes, unsigned int count, int is_on,
                                const CSGroundFog *fog)
{
    if (set->effects) {
        for (unsigned int i = 0; i < set->cameras->camera_count; i++) {
            if (set->cameras->cameras[i] != -1) {
                int node = RS_animGetCameraNode(model, set->cameras->cameras[i]);

                for (unsigned int j = 0; j < count; j++) {
                    if (node == nodes[j]) {
                        set->effects[set->cameras->cameras[i]].has_ground_fog = is_on;
                        set->effects[set->cameras->cameras[i]].ground_fog = *fog;
                    }
                }
            }
        }
    }
}

void RS_csCameraSetSetOverExposure(CSCameraSet *set, AnimState *model, const unsigned short *nodes, unsigned int count, int is_on, Color color)
{
    if (set->effects) {
        for (unsigned int i = 0; i < set->cameras->camera_count; i++) {
            if (set->cameras->cameras[i] != -1) {
                int node = RS_animGetCameraNode(model, set->cameras->cameras[i]);

                for (unsigned int j = 0; j < count; j++) {
                    if (node == nodes[j]) {
                        set->effects[set->cameras->cameras[i]].has_overexposure = is_on;
                        set->effects[set->cameras->cameras[i]].overexposure = color;
                    }
                }
            }
        }
    }
}

void RS_csCameraSetSetColorCorrection(CSCameraSet *set, AnimState *model, const unsigned short *nodes, unsigned int count, int is_on, Color color)
{
    if (set->effects) {
        for (unsigned int i = 0; i < set->cameras->camera_count; i++) {
            if (set->cameras->cameras[i] != -1) {
                int node = RS_animGetCameraNode(model, set->cameras->cameras[i]);

                for (unsigned int j = 0; j < count; j++) {
                    if (node == nodes[j]) {
                        set->effects[set->cameras->cameras[i]].has_color_correction = is_on;
                        set->effects[set->cameras->cameras[i]].color_correction = color;
                    }
                }
            }
        }
    }
}

// Draws a projection over the picture of a cutscene's camera set, if one of its cameras is one of the given nodes; without a
// projection it ends that. Returns whether there is such a camera.
int RS_csCameraSetSetProjection(CSCameraSet *set, AnimState *model, const unsigned short *nodes, unsigned int count, CSVFXprojection *projection)
{
    if (set->view) {
        for (unsigned int i = 0; i < set->cameras->camera_count; i++) {
            if (set->cameras->cameras[i] != -1) {
                int node = RS_animGetCameraNode(model, set->cameras->cameras[i]);

                for (unsigned int j = 0; j < count; j++) {
                    if (node == nodes[j]) {
                        set->projection = projection;
                        if (projection)
                            projection->RS_start(&set->texture, set->image, set->view);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}
