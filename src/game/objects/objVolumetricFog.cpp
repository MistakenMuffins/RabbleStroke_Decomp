
class type_info;
#pragma implementation "OBJvolFog"

#include "characters/character.h"
#include "data/registry.h"
#include "globals.h"
#include "graphics/view.h"
#include "landscape/ground_shading.h"
#include "level_data/level_data.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/fog_object.h"
#include "shading/light_set.h"
#include "shading/tev.h"
#include "sky/sky.h"

// Sets up fog in the shape of a model: the settings of its kind, those of the level, and what the level data says about this one.
int RS_volFogLoadParams(OBJvolFog *object, L3Dobject *l3d_obj)
{
    L3DvolFog *record = (L3DvolFog *)l3d_obj;
    Sphere sphere;
    VolumetricFogSettings settings;

    RS_memClear(&settings, sizeof(settings));
    fog_kind_inits[record->kind](&settings);

    RegistryKey *key = RS_regFind(level_registry, "VolumetricFog");
    if (key) {
        RS_regGetColor(key, "Ambient", &settings.ambient);
        RS_regGetColor(key, "Directional", &settings.directional);
        RS_regGetColor(key, "Fresnel", &settings.fresnel);
        RS_regGetBool(key, "bBlurColor", &settings.blurs_color);
        RS_regGetBool(key, "bNoDensity", &settings.no_density);
        RS_regGetU8(key, "Thin Factor", &settings.thin_factor);
        RS_regGetFloat(key, "Rotation Speed", &settings.rotation_speed);
        RS_regGetFloat(key, "Pos Rim Scale x", &settings.pos_rim_scale_x);
        RS_regGetFloat(key, "Pos Rim Scale y", &settings.pos_rim_scale_y);
        RS_regGetFloat(key, "Rim Scale x", &settings.rim_scale_x);
        RS_regGetFloat(key, "Rim Scale y", &settings.rim_scale_y);
        RS_regGetFloat(key, "Auto Rim Scale D", &settings.auto_rim_scale_d);
        RS_regGetFloat(key, "Auto Rim Scale Y", &settings.auto_rim_scale_y);
    }
    if (!fog_object_model)
        fog_object_model = (int)RS_miniInstanceCreate(record->model_name, 0);

    Sphere unused_sphere; // never read
    RS_modelInstanceGetLocalSphere(fog_object_model, &unused_sphere);
    object->RS_aiInit(record, AI_SETS_SIDE, 0);
    object->scale = (record->size.u.values[0] + record->size.u.values[1] + record->size.u.values[2]) * (1.0f / 3.0f);
    RS_modelInstanceGetLocalSphere(fog_object_model, &sphere);
    object->radius = object->scale * sphere.radius;
    Material *material = RS_modelInstanceGetMaterials(fog_object_model)->materials;
    material->flags |= MATERIAL_BLENDED | MATERIAL_USE_ALPHA;

    settings.rim = next_fog_rim_texture++;
    if (next_fog_rim_texture >= settings.rim_count)
        next_fog_rim_texture = 0;

    RS_objectAddType(object, GRP_PRE_RENDER);
    RS_objectRemoveType(object, GRP_DRAW_IN_TGT_COMP);
    object->wisp_wait = 0.0f;
    object->kind = record->kind;
    object->is_blown = 0;
    object->color.r = record->red;
    object->color.g = record->green;
    object->color.b = record->blue;
    object->color.a = 255;
    object->inside_strength = record->inside_strength;
    for (unsigned int i = 0; i < RS_viewGetCount(); i++)
        object->wisp_densities[i] = 0.0f;

    settings.inside_strength = object->inside_strength;
    object->fog = RS_volumetricFogCreate(RS_miniInstanceGet(fog_object_model), &settings, &object->fog_matrix, object->radius);
    return 1;
}

// Updates fog in the shape of a model for one frame: moves it with the wind or along its path. When a camera comes near and looks at it, wisps of the
// fog fly towards that camera, more often the nearer it is to the middle of the zone around the fog. Their color is that of the fog in the light.
void OBJvolFog::RS_update()
{
    Vec3 place;

    if (is_blown == 1) {
        GroundShader *ground = ground_shader;
        Vec3 wind;

        RS_mtxGetColumn(&place, 3, matrix);
        wind.RS_set(ground->textures->cloud_speed.values[0], 0.0f, ground->textures->cloud_speed.values[1]);
        place.RS_addScaled(wind, frame_seconds * -1000.0f);

        float width = blown_fog_area.maximum.u.values[0] - blown_fog_area.minimum.u.values[0];
        float depth = blown_fog_area.maximum.u.values[2] - blown_fog_area.minimum.u.values[2];
        if (place.u.values[0] < blown_fog_area.minimum.u.values[0])
            place.u.values[0] += width;
        if (place.u.values[2] < blown_fog_area.minimum.u.values[2])
            place.u.values[2] += depth;
        if (place.u.values[0] > blown_fog_area.maximum.u.values[0])
            place.u.values[0] -= width;
        if (place.u.values[2] > blown_fog_area.maximum.u.values[2])
            place.u.values[2] -= depth;
        RS_setPositionByRows(matrix, place);
    } else {
        RS_aiUpdate(frame_seconds);
    }

    RS_mtxFromScale(fog_matrix, scale);
    PSMTXConcat(fog_matrix, matrix, fog_matrix);

    for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
        ViewCamera *camera = RS_viewGet(i)->camera;

        if (!RS_sphereInView(&fog->position, radius, &camera->planes))
            continue;

        Vec3 way;
        way.RS_setDifference(fog->position, camera->draw_position);
        RS_vec3Normalize(&way);

        // 0: the fog is beside the camera or behind it. From 10 degrees less than that on: 1
        float cosine = way.RS_dot(camera->forward[0]);
        float ahead = cosine <= 0.0f ? 0.0f : cosine >= 0.17365f ? 1.0f : cosine * (1.0f / 0.17365f);

        if (ahead != 0.0f) {
            // How far away it is, as a multiple of its radius; then how far that is from both edges of the zone, 1 in the middle.
            float distance = RS_vec3Distance(&camera->draw_position, &fog->position) / radius;

            if (distance < 1.0f || distance > 1.35f)
                continue;
            distance = (distance - 1.0f) * (1.0f / (1.35f - 1.0f));
            float nearness = distance;
            if (distance > 0.5f)
                nearness = 1.0f - distance;
            distance = nearness * 2.0f;

            wisp_wait -= frame_seconds;
            if (wisp_wait <= 0.0f) {
                float brightness = camera->forward[0].RS_dot(current_light_set->direction);
                unsigned char light = (unsigned char)(RS_clamp(brightness, 0.0f, 1.0f) * 255.0f);
                const VolumetricFogSettings &settings = fog->settings;
                short red = settings.ambient.r + settings.directional.r * light / 255;
                short green = settings.ambient.g + settings.directional.g * light / 255;
                short blue = settings.ambient.b + settings.directional.b * light / 255;
                short shine = RS_randInt() % 80;

                red += fog->settings.fresnel.r * shine / 255;
                green += fog->settings.fresnel.g * shine / 255;
                blue += fog->settings.fresnel.b * shine / 255;
                if (red > 255)
                    red = 255;
                if (green > 255)
                    green = 255;
                if (blue > 255)
                    blue = 255;

                Color color;
                color.r = red;
                color.g = green;
                color.b = blue;
                color.a = 255;
                RS_fluffSpawn(i, &color, &wisp_densities[i]);
                if (distance != 0.0f)
                    wisp_wait = RS_clamp((1.0f - distance) * 0.2f, 0.01f, 0.2f);
                else
                    wisp_wait = 0.2f;
            }
            wisp_densities[i] = ahead * distance;
        } else {
            wisp_wait = 0.0f;
        }
    }
}

// Creates fog in the shape of a model. The first one clears what all of them share.
OBJvolFog *OBJvolFog::RS_create(int type)
{
    if (++fog_object_count == 1) {
        next_fog_rim_texture = 0;
        fog_object_model = 0;
    }
    return new OBJvolFog(type);
}

// Removes fog, and the model with the last one.
void OBJvolFog::RS_delete()
{
    RS_volumetricFogFree(fog);
    if (--fog_object_count == 0) {
        RS_modelInstanceRemove(fog_object_model);
        fog_object_model = 0;
    }
    delete this;
}

// Draws the pictures of the fog before the view itself, or frees them if the fog is not in view.
void OBJvolFog::RS_draw(int mode)
{
    RS_mtxFromScale(fog_matrix, scale);
    PSMTXConcat(fog_matrix, matrix, fog_matrix);
    if (mode == 0) {
        Vec3 center;

        RS_mtxGetColumn(&center, 3, fog_matrix);
        if (RS_sphereInView(&center, radius, &current_view->camera->planes))
            RS_volumetricFogDrawPictures(fog);
        else
            RS_volumetricFogFreeViewPictures(fog);
    }
}

// The first settings of fog of kind 0: small pictures, and one of four textures for the rim.
void RS_volFogInitSmall(VolumetricFogSettings *settings)
{
    settings->size = 128;
    settings->rim_count = 4;
}

// The first settings of fog of kind 1: large pictures.
void RS_volFogInitLarge(VolumetricFogSettings *settings)
{
    settings->size = 512;
}

// The first settings of fog of kind 4: small pictures, and one of four textures for the rim.
void RS_volFogInitOtherSmall(VolumetricFogSettings *settings)
{
    settings->size = 128;
    settings->rim_count = 4;
}
