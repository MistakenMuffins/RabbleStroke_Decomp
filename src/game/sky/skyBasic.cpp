// The classes SKYobject, SKYanimatedObject, SKYbasic, SKYstars and SKYrotatingStars.

class type_info;
#pragma implementation "SKYobject"
#pragma implementation "SKYanimatedObject"
#pragma implementation "SKYbasic"
#pragma implementation "SKYstars"
#pragma implementation "SKYrotatingStars"

#include "animation/curve.h"
#include "cutscene/cutscene.h"
#include "data/registry.h"
#include "effects/marks.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "hud/pause.h"
#include "hud/target_computer.h"
#include "landscape/landscape.h"
#include "level_data/point_lights.h"
#include "levels/level.h"
#include "math_asm.h"
#include "movie/video.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "shading/layered_fog.h"
#include "shading/chip_lights.h"
#include "shading/light_set.h"
#include "shading/scattering.h"
#include "shading/shadow.h"
#include "shading/tev.h"
#include "shading/simple_shape.h"
#include "sky/lightning.h"
#include "sky/sky.h"
#include "sky/sky_setup.h"
#include "stdlib.h"
#include "weapons/laser.h"
#include "graphics_numbers.h"

// Constructor of the base class of all skies.
SKYbasic::SKYbasic(int type) : R3Object(type)
{
    RS_memClear(layers, sizeof(layers));
    RS_memClear(zones, sizeof(zones));
    RS_memClear(lightnings, sizeof(lightnings));
    RS_memClear(lights, sizeof(lights));
    RS_memClear(rays, sizeof(rays));
    RS_memClear(objects, sizeof(objects));
    RS_memClear(suns, sizeof(suns));
    heat_alpha = 0;
    heat_distance = 1.0f;
    heat = 0;
    fog_enable = 0;
    has_horizon_band = 0;
    layered_fog_enable = 0;
    layers_at_far_z = 0;
    fluff = 0;
    RS_gsysStrcpy(sky_registry_folder, "Sky");
}

// Frees everything that the parts of a sky have.
void RS_skyFree(SKYbasic *sky)
{
    int i;

    for (i = 0; i < MAX_SKY_OBJECTS && sky->objects[i]; i++) {
        sky->objects[i]->RS_release();
        sky->objects[i] = 0;
    }
    for (i = 0; i < MAX_SKY_LAYERS && sky->layers[i]; i++) {
        RS_skyLayerFree(sky->layers[i]);
        sky->layers[i] = 0;
    }
    for (i = 0; i < MAX_SKY_ZONES && sky->zones[i]; i++) {
        RS_skyZoneFree(sky->zones[i]);
        sky->zones[i] = 0;
    }
    for (i = 0; i < MAX_SKY_LIGHTNING && sky->lightnings[i]; i++) {
        RS_lightningFree(sky->lightnings[i]);
        sky->lightnings[i] = 0;
    }
    for (i = 0; i < MAX_SKY_LGRP && sky->lights[i]; i++) {
        RS_skyLightFree(sky->lights[i]);
        sky->lights[i] = 0;
    }
    for (i = 0; i < MAX_SKY_SUNS && sky->suns[i]; i++) {
        RS_skySunFree(sky->suns[i]);
        sky->suns[i] = 0;
    }
    for (i = 0; i < MAX_SKY_RAYS && sky->rays[i]; i++) {
        RS_raysOfGodFree(sky->rays[i]);
        sky->rays[i] = 0;
    }

    sky->main_dome.RS_release();
    RS_fluffFree(sky->fluff);
    delete sky->fluff;
    sky->fluff = 0;
    if (sky->heat)
        RS_postInstanceFree(sky->heat);
}

// Takes the settings of a sky from the registry, if the level's data has any.
void RS_skyLoadParams(SKYbasic *sky)
{
    RegistryKey *key = RS_regFind(level_registry, sky_registry_folder);

    if (key) {
        RS_regGetBool(key, "Fog Enable", &sky->fog_enable);
        RS_regGetBool(key, "Layers at far Z", &sky->layers_at_far_z);
        RS_regGetBool(key, "Layered Fog Enable", &sky->layered_fog_enable);
        RS_regGetU8(key, "Parallax/Parallax", &sky->parallax);
        RS_regGetFloat(key, "Parallax/yOffset 0", &sky->y_offset[0]);
        RS_regGetFloat(key, "Parallax/yOffset 1", &sky->y_offset[1]);
        RS_regGetFloat(key, "Parallax/yCamPos 0", &sky->y_cam_pos[0]);
        RS_regGetFloat(key, "Parallax/yCamPos 1", &sky->y_cam_pos[1]);
        RS_regGetFloat(key, "HorizonBand/Scale", &sky->horizon_band_scale);
        RS_regGetFloat(key, "HorizonBand/Bias", &sky->horizon_band_bias);
        RS_regGetU8(key, "Heat Alpha", &sky->heat_alpha);
        RS_regGetFloat(key, "Heat Distance", &sky->heat_distance);
        sky->main_dome.RS_loadParams();
    }
}

// Updates what all skies share for one frame.
void RS_skyUpdate(SKYbasic *sky)
{
    unsigned int i;

    for (i = 0; i < MAX_SKY_ZONES && sky->zones[i]; i++)
        RS_skyZoneUpdate(sky->zones[i], frame_seconds);
    for (i = 0; i < MAX_SKY_LAYERS && sky->layers[i]; i++)
        RS_skyLayerMakeFluff(sky->layers[i], frame_seconds);
    for (i = 0; i < MAX_SKY_LIGHTNING && sky->lightnings[i]; i++)
        RS_lightningUpdate(sky->lightnings[i], frame_seconds);
    for (i = 0; i < MAX_SKY_SUNS && sky->suns[i]; i++)
        RS_skySunUpdate(sky->suns[i], frame_seconds);
    for (i = 0; i < MAX_SKY_OBJECTS && sky->objects[i]; i++)
        sky->objects[i]->RS_update(frame_seconds);
    for (i = 0; i < MAX_SKY_RAYS && sky->rays[i]; i++)
        RS_raysOfGodUpdate(sky->rays[i], frame_seconds);

    sky->main_dome.RS_update(frame_seconds);
    RS_fluffUpdate(sky->fluff, frame_seconds);
}

// Draws a sky. In the mode SKY_DRAW_BEHIND everything goes behind the level: main_dome, with the band around the horizon, and then the other parts from
// back to front. The two other modes are for the lights and the lightning, and for what is drawn over the level: layers of clouds, the discs of the suns,
// beams of sunlight and wisps of cloud.
void SKYbasic::RS_draw(int mode)
{
    int i;

    if (heat_alpha && !heat)
        RS_skyInitHeat(this, heat_alpha);

    if (mode == SKY_DRAW_LIGHTS) {
        for (i = 0; i < MAX_SKY_LGRP && lights[i]; i++)
            RS_skyLightApply(lights[i], mode);
        for (i = 0; i < MAX_SKY_LIGHTNING && lightnings[i]; i++)
            RS_lightningDraw(lightnings[i], mode);
        return;
    }

    Vec3 layer_position;
    Vec3 camera_position = current_view->camera->draw_position;
    float y_offset = RS_skyGetParallaxYOffset(this);
    layer_position.RS_set(camera_position.u.values[0], camera_position.u.values[1] + y_offset, camera_position.u.values[2]);

    if (mode == SKY_DRAW_IN_FRONT) {
        RS_skyDrawLayers(this, mode, &layer_position);
        for (i = 0; i < MAX_SKY_SUNS && suns[i]; i++)
            RS_skySunDraw(suns[i], 0);
        for (i = 0; i < MAX_SKY_RAYS && rays[i]; i++)
            RS_raysOfGodDraw(rays[i], mode);
        RS_fluffDraw(fluff, current_view_number);
    } else if (mode == SKY_DRAW_BEHIND) {
        int old_fog = 0;

        if (!(current_game->flags & GAME_DRAWS_SKY_FIRST))
            RS_bloomPause(current_view->viewport);

        Matrix34 matrix; // UNUSED: nothing takes it
        RS_mtxIdentity(matrix);
        RS_mtxTranslate(matrix, &layer_position);

        // No projected lights fall on the sky.
        LightList *old_lights = projected_lights->lights;
        projected_lights->lights = 0;

        // The sky has no fog unless its settings say so.
        if (!fog_enable)
            RS_viewportPushFog(current_view->viewport, 0, 0.0f, 0.0f, 0);
        int is_outside_fog = 1; // the layered fog, that is
        if (!layered_fog_enable) {
            int view = current_view_number;
            is_outside_fog = current_layered_fog->inside[view] == 0.0f;
            if (is_outside_fog)
                old_fog = RS_layeredFogSetFlags(0);
        }

        // Everything is drawn as if it were almost as far away as the camera sees.
        RS_depthStateSetPlane(current_view->camera->far_distance * 0.99f);

        if (has_horizon_band) {
            // The height on the dome gives the place in the texture.
            Matrix34 band_matrix;

            RS_memClear(band_matrix, sizeof(band_matrix));
            band_matrix[1][1] = horizon_band_scale * -0.5f / dome_radius;
            band_matrix[1][3] = dome_center_height - horizon_band_bias + 0.5f;
            GXLoadTexMtxImm(band_matrix, TEXTURE_MATRIX_1, MATRIX_IS_2X4);
        }
        RS_scatteringSetFlags(SHADING_LSM_SKYDOME);
        main_dome.RS_draw(mode, &camera_position, y_offset);
        RS_scatteringClearFlags(SHADING_LSM_SKYDOME);

        if (current_game->sky_draw_mode) {
            RS_depthStateReset();
        } else {
            for (i = 0; i < MAX_SKY_SUNS && suns[i]; i++)
                RS_skySunDraw(suns[i], 1);
            for (i = 0; i < MAX_SKY_OBJECTS && objects[i]; i++) {
                if (objects[i]->RS_isBehindLayers())
                    objects[i]->RS_draw(mode, &camera_position, y_offset);
            }
            for (i = 0; i < MAX_SKY_ZONES && zones[i]; i++) {
                if (zones[i]->draw_behind_layers)
                    RS_skyZoneDraw(zones[i], mode, &layer_position);
            }
            if (!layers_at_far_z)
                RS_depthStateReset();
            RS_skyDrawLayers(this, mode, &layer_position);

            RS_depthStateSetPlane(current_view->camera->far_distance * 0.99f);
            for (i = 0; i < MAX_SKY_ZONES && zones[i]; i++) {
                if (!zones[i]->draw_behind_layers)
                    RS_skyZoneDraw(zones[i], mode, &layer_position);
            }
            for (i = 0; i < MAX_SKY_OBJECTS && objects[i]; i++) {
                if (!objects[i]->RS_isBehindLayers())
                    objects[i]->RS_draw(mode, &camera_position, y_offset);
            }
            RS_depthStateReset();

            if (!(current_game->flags & GAME_DRAWS_SKY_FIRST))
                RS_bloomBegin(current_view->viewport, 0, 1);
            for (i = 0; i < MAX_SKY_LIGHTNING && lightnings[i]; i++)
                RS_lightningDraw(lightnings[i], mode);
            if (heat) {
                RS_postInstanceSetRadiusScale(heat, heat_distance);
                RS_postInstanceAdd(heat, heat_alpha, 0, 0, 0);
            }
        }

        if (!layered_fog_enable && is_outside_fog)
            RS_layeredFogSetFlags(old_fog);
        if (!fog_enable)
            RS_viewportPopFog(current_view->viewport);
        projected_lights->lights = old_lights;
    }
}

// Puts a texture with a gradient over main_dome, around the horizon, or takes none. The scale and the bias say where it begins and ends; the registry
// may have others.
void RS_skySetHorizonBand(SKYbasic *sky, int has_horizon_band, const char *texture_name, float scale, float bias)
{
    sky->has_horizon_band = has_horizon_band;
    if (sky->has_horizon_band) {
        sky->horizon_band_scale = scale;
        sky->horizon_band_bias = bias;

        TextureFile *file = RS_textureFind(texture_name, 0);
        if (!file) {
            RS_memCopy(&sky->horizon_band_texture, RS_materialGetTexture(&RS_modelGetMaterials(texture_name)->materials[0], 0),
                        sizeof(TextureObject));
            fn_7F639DA4(&sky->horizon_band_texture, WRAP_CLAMP, WRAP_CLAMP);
        } else {
            RS_textureInitFromFile(&sky->horizon_band_texture, 0, file, 0, 0, 0.0f);
        }

        int model = sky->main_dome.model;
        Sphere sphere;
        RS_modelInstanceGetLocalSphere(model, &sphere);
        sky->dome_radius = sphere.radius;
        sky->dome_center_height = sphere.center.u.values[1] / (sphere.radius * 2.0f);

        MaterialList *materials = RS_modelInstanceGetMaterials(model);
        for (unsigned int i = 0; i < materials->count; i++) {
            Material *material = &materials->materials[i];

            RS_materialGetKind(material);
            RS_materialSetCoordSource(material, 0, COORD_SOURCE_PLACE);
            RS_materialSetCoordUses2x4(material, 0, 1);
            RS_materialSetCoordMatrix(material, 0, TEXTURE_MATRIX_1);
            material->kind = MATERIAL_KIND_TEXTURE;
            RS_materialSetTexture(material, 0, 0, &sky->horizon_band_texture);
            RS_materialSetTextureCount(material, 1);
        }

        RegistryKey *key = RS_regFind(level_registry, sky_registry_folder);
        if (key) {
            RS_regGetFloat(key, "HorizonBand/Scale", &sky->horizon_band_scale);
            RS_regGetFloat(key, "HorizonBand/Bias", &sky->horizon_band_bias);
        }
    }
}

// Loads the model of a part of the sky and gives the part the usual settings: it moves along with the camera and is not turned.
void SKYobject::RS_init(const char *name, unsigned char is_behind_layers, unsigned char type)
{
    model = RS_modelInstanceCreate(name, 0, INSTANCE_NO_EXTRA, model_names);
    RS_modelInstanceChangeFlags(model, INSTANCE_FLAG_IN_VIEW | INSTANCE_FLAG_AT_ONCE, 0);

    RS_setOffset(0.0f, 0.0f, 0.0f);
    RS_setRotation(0.0f, 0.0f, 0.0f);
    RS_setRotation2(0.0f, 0.0f, 0.0f);
    RS_setScale(1.0f, 1.0f, 1.0f);
    RS_setPositionScale(1.0f, 1.0f, 1.0f);
    y_offset_scale = 1.0f;
    disable = 0;
    use_extra_light = 0;
    auto_rotate = 0.0f;
    light_set = LIGHT_SET_FIRST;
    this->is_behind_layers = is_behind_layers;
    has_own_matrix = 0;
    this->type = type;
    RS_makeIdentity(matrix);
    tint.r = tint.g = tint.b = tint.a = 255;
}

// Takes the settings of a part of the sky from the registry, from the folder with the name of its model.
void SKYobject::RS_loadParams()
{
    char path[256];

    sprintf(path, "%s/%s", sky_registry_folder, RS_modelInstanceGetName(model));
    RegistryKey *key = RS_regFind(level_registry, path);

    if (key) {
        RS_regGetBool(key, "Use extra light", &use_extra_light);
        RS_regGetU8(key, "Extra light index", &extra_light_index);
        RS_regGetBool(key, "disable", &disable);
        RS_regGetVector(key, "offset", &offset);
        RS_regGetVector(key, "scale", &scale);
        RS_regGetVector(key, "position scale", &position_scale);
        RS_regGetVector(key, "rotation 1", &rotation_1);
        RS_regGetVector(key, "rotation 2", &rotation_2);
        RS_regGetFloat(key, "yOffsetScale", &y_offset_scale);
        RS_regGetFloat(key, "autoRotate", &auto_rotate);
        RS_regGetColor(key, "tint", &tint);
        RS_regGetU8(key, "type", &type);
    }
}

// Draws a part of the sky. It moves along with the camera, all or part of the way, so that it looks far away.
void SKYobject::RS_draw(int, const Vec3 *camera_position, float y_offset)
{
    if (disable || tint.a == 0)
        return;

    if (transform_changed && !has_own_matrix) {
        RS_makeScaleMatrix(matrix, scale);
        RS_mtxRotX(matrix, rotation_1.u.values[0]);
        RS_mtxRotY(matrix, rotation_1.u.values[1]);
        RS_mtxRotZ(matrix, rotation_1.u.values[2]);
        RS_mtxRotX(matrix, rotation_2.u.values[0]);
        RS_mtxRotY(matrix, rotation_2.u.values[1]);
        RS_mtxRotZ(matrix, rotation_2.u.values[2]);
        transform_changed = 0;
    }

    matrix[0][3] = camera_position->u.values[0] * position_scale.u.values[0] + offset.u.values[0];
    matrix[1][3] = camera_position->u.values[1] * position_scale.u.values[1] + offset.u.values[1] + y_offset * y_offset_scale;
    matrix[2][3] = camera_position->u.values[2] * position_scale.u.values[2] + offset.u.values[2];

    RS_modelInstanceForgetSphere(model);
    RS_modelInstanceSetColor(model, tint.r, tint.g, tint.b, tint.a);

    if (type == SKY_OBJECT_CLOUD)
        RS_scatteringSetFlags(SHADING_LSM_CLOUDS);
    if (light_set != LIGHT_SET_FIRST && use_extra_light) {
        RS_lightSetUse(light_set);
        RS_modelInstanceDraw(model, 0, 0, matrix, 0, 0.0f, 0);
        RS_modelInstanceDraw(model, 1, 0, matrix, 0, 0.0f, 0);
        RS_lightSetUse(LIGHT_SET_FIRST);
    } else {
        RS_modelInstanceDraw(model, 0, 0, matrix, 0, 0.0f, 0);
        RS_modelInstanceDraw(model, 1, 0, matrix, 0, 0.0f, 0);
    }
    if (type == SKY_OBJECT_CLOUD)
        RS_scatteringClearFlags(SHADING_LSM_CLOUDS);
}

// Takes the settings of a layer of clouds from the registry, from the folder with the name of its texture (and its number, if it has one).
void RS_skyLayerLoadParams(SkyLayer *layer)
{
    char path[256];

    if (layer->number)
        sprintf(path, "%s/%s%d", sky_registry_folder, layer->name, layer->number);
    else
        sprintf(path, "%s/%s", sky_registry_folder, layer->name);
    RegistryKey *key = RS_regFind(level_registry, path);

    if (key) {
        RS_regGetU8(key, "bias", &layer->bias);
        RS_regGetColor(key, "tint", &layer->tint);
        RS_regGetFloat(key, "farRatio", &layer->far_ratio);
        RS_regGetFloat(key, "nearRatio", &layer->near_ratio);
        RS_regGetFloat(key, "height", &layer->height);
        RS_regGetFloat(key, "far", &layer->far_distance);
        RS_regGetFloat(key, "repeats", &layer->repeats);
        RS_regGetFloat(key, "speedscale", &layer->speed_scale);
        RS_regGetFloat(key, "parallax", &layer->parallax);
        RS_regGetBool(key, "cloud scatter", &layer->cloud_scatter);
        RS_regGetBool(key, "alpha6", &layer->alpha6);
        RS_regGetBool(key, "makefluff", &layer->make_fluff);
        RS_regGetBool(key, "inalphadraw", &layer->in_alpha_draw);
    }
}

// Makes wisps of cloud around a view that is near a layer of clouds, the more the deeper it is in the layered fog there. In the middle of the fog there are
// fewer again.
void RS_skyLayerMakeFluff(SkyLayer *layer, float seconds)
{
    if (!layer->make_fluff)
        return;

    for (unsigned int view = 0; view < RS_viewGetCount(); view++) {
        if (RS_abs(RS_viewGet(view)->camera->draw_position.u.values[1] - layer->height) > 1500.0f)
            continue;

        float inside = RS_clamp(current_layered_fog->inside[view], 0.0f, 1.0f);
        layer->fluff_density[view] = inside > 0.5f ? (1.0f - inside) * 2.0f : inside * 2.0f;
        if (inside > 0.0f && inside < 1.0f && RS_randFloat() < inside * 1.5f) {
            Color color;
            if (current_layered_fog->flags & LAYERED_FOG_SECOND_LAYER) {
                if (RS_viewGet(view)->camera->draw_position.u.values[1] >= 0.0f)
                    color = current_layered_fog->current.layers[1].colors[0];
                else
                    color = current_layered_fog->current.layers[0].colors[0];
            } else {
                color = current_layered_fog->current.layers[0].colors[0];
            }

            int brighter = RS_randInt() & 31;
            int r = color.r + brighter;
            int g = color.g + brighter;
            int b = color.b + brighter;
            if (r > 255)
                r = 255;
            if (g > 255)
                g = 255;
            if (b > 255)
                b = 255;
            color.r = r;
            color.g = g;
            color.b = b;
            color.a = 255;
            RS_fluffSpawn(view, &color, &layer->fluff_density[view]);
        }
    }
}

// Draws one layer of clouds: a flat square around the camera whose texture moves with the wind and with the camera. It fades out where it is far away.
void RS_skyLayerDraw(SkyLayer *layer, int mode, const Vec3 *camera_position)
{
    if (!layer->tint.a || !layer->is_visible)
        return;
    if (mode == SKY_DRAW_BEHIND && layer->in_alpha_draw)
        return;
    if (mode == SKY_DRAW_IN_FRONT && !layer->in_alpha_draw)
        return;

    // It is not in the picture if the camera looks away from it.
    ViewCamera *camera = current_view->camera;
    float angle = RS_toDegrees(RS_acos(camera->forward[1].RS_dot(y_vector))) - 90.0f;
    if (camera->position.u.values[1] >= layer->height)
        angle = -angle;
    if (angle >= camera->view_angle * 0.55f)
        return;

    float wind_x;
    float wind_z;
    LandscapeSettings *landscape = current_game->landscape;
    if (landscape) {
        wind_x = landscape->cloud_speed_x;
        wind_z = -landscape->cloud_speed_z;
    } else {
        wind_x = wind_z = 0.0f;
    }
    if (layer->speed_scale != 0.0f && wind_x == 0.0f && wind_z == 0.0f)
        wind_x = wind_z = 0.008f;

    float camera_range = camera->far_distance;
    float range;
    if (layer->far_distance > 0.0f)
        range = layer->far_distance;
    else
        range = camera_range * 1.2f;

    RS_shadingResetMaterial(shading_state);
    GXSetZMode(1, PASSES_IF_LESS_OR_EQUAL, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);

    Matrix34 matrix;
    Matrix34 fade_matrix;
    Matrix34 half_matrix; // from -1 to 1 becomes from 0 to 1
    RS_mtxFromScale(half_matrix, 0.0f);
    half_matrix[0][0] = half_matrix[0][3] = half_matrix[1][1] = half_matrix[1][3] = 0.5f;

    RS_mtxFromScale(matrix, layer->repeats);
    fn_8003ED90(matrix, layer->parallax * camera_position->u.values[0] / range, layer->parallax * camera_position->u.values[2] / range, 0.0f);
    fn_8003ED90(matrix, shading_state->time * layer->speed_scale * wind_x, shading_state->time * layer->speed_scale * wind_z, 0.0f);
    PSMTXConcat(matrix, matrix, half_matrix);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0, MATRIX_IS_2X4);
    if (layer->is_doubled) {
        RS_mtxFromScale(matrix, layer->repeats);
        fn_8003ED90(matrix, layer->double_speed * layer->parallax * camera_position->u.values[0] / range,
            layer->double_speed * layer->parallax * camera_position->u.values[2] / range, 0.0f);
        fn_8003ED90(matrix, shading_state->time * layer->double_speed * layer->speed_scale * wind_x,
            shading_state->time * layer->double_speed * layer->speed_scale * wind_z, 0.0f);
        PSMTXConcat(matrix, matrix, half_matrix);
        GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_1, MATRIX_IS_2X4);
    }

    // The distance from the camera gives the place in the ramp of shadow_textures: 0 at near_distance, 1 at far_distance.
    float far_distance = camera_range * layer->far_ratio;
    float near_distance = camera_range * layer->near_ratio;
    RS_mtxFromScale(fade_matrix, 0.0f);
    float fade_length = near_distance - far_distance;
    fade_matrix[0][3] = near_distance / fade_length;
    fade_matrix[0][2] = 1.0f / fade_length;
    GXLoadTexMtxImm(fade_matrix, SECOND_MATRIX_18, MATRIX_IS_3X4);

    fn_7F63A210(layer->texture, 0);
    fn_7F63A210(&shadow_textures->ramp, 1);

    // Color constant 3 is the tint, and the alpha of color constant 2 the bias. The stage with the ramp takes the alpha away where the layer fades out.
    StageCounters counters;
    RS_stageCountersClear(&counters);
    if (layer->is_doubled) {
        // The second texture shows where the first one is thin. The swap tables take the texture's green or its red (2) as its alpha.
        GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_POSITION, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);
        GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_POSITION, TEXTURE_MATRIX_1, 0, SECOND_MATRIX_NONE);
        GXSetTexCoordGen2(2, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_18);
        fn_7F63B978(0, 0, 0, CHANNEL_NONE);
        fn_7F63B978(1, 1, 0, CHANNEL_NONE);
        fn_7F63B978(2, 2, 1, CHANNEL_NONE);
        RS_stageCountersAdd(&counters, 3, 3, 2, 0);
        setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        setTevColor(1, GX_CC_TEXC, GX_CC_CPREV, GX_CC_APREV, GX_CC_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        fn_7F63B728(2, COLOR_CONSTANT_K3);
        setTevColor(2, GX_CC_TEXC, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        fn_7F63B784(0, ALPHA_CONSTANT_K2_A);
        setTevAlphaSwap(0, GX_CA_KONST, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, BIAS_NONE, GX_TEV_SUB, 1, SCALE_BY_4, GX_TEVPREV,
            layer->alpha_is_red ? 2 : GX_TEV_SWAP1);
        setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        fn_7F63B784(2, ALPHA_CONSTANT_K3_A);
        setTevAlpha(2, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    } else {
        GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_POSITION, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);
        GXSetTexCoordGen2(1, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_18);
        fn_7F63B978(0, 0, 0, CHANNEL_NONE);
        fn_7F63B978(1, 1, 1, CHANNEL_NONE);
        RS_stageCountersAdd(&counters, 2, 2, 2, 0);
        fn_7F63B728(0, COLOR_CONSTANT_K3);
        setTevRegister(GX_TEVREG0, layer->add_color);
        setTevColor(0, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXC, layer->cloud_scatter ? GX_CC_ZERO : GX_CC_C0, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        if (layer->alpha6) {
            fn_7F63B784(0, ALPHA_CONSTANT_K3_A);
            setTevAlphaSwap(0, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV, GX_TEV_SWAP1);
            setTevAlpha(1, GX_CA_APREV, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
        } else {
            fn_7F63B784(0, ALPHA_CONSTANT_K2_A);
            setTevAlphaSwap(0, GX_CA_KONST, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, BIAS_NONE, GX_TEV_SUB, 1, SCALE_BY_4, GX_TEVPREV, GX_TEV_SWAP1);
            setTevAlpha(1, GX_CA_APREV, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
            if (layer->tint.a < 254) {
                RS_stageCountersAdd(&counters, 1, 0, 0, 0);
                fn_7F63B978(2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
                setTevColor(2, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
                fn_7F63B784(2, ALPHA_CONSTANT_K3_A);
                setTevAlpha(2, GX_CA_ZERO, GX_CA_APREV, GX_CA_KONST, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
            }
        }
    }
    RS_constantColorSetAlpha(2, layer->bias);
    RS_constantColorSet(3, &layer->tint);

    if (RS_scatteringIsOn()) {
        counters.light_kinds = COUNTERS_UNLIT;
        RS_shadingSetChanCtrl(CHANNELS_WITHOUT_LIGHTS, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 1, 1);
        GXSetChanAmbColor(CHANNEL_COLOR_0, render_state->black);
        GXSetChanMatColor(CHANNEL_COLOR_0, render_state->white);
        if (layer->cloud_scatter)
            RS_skyLayerAddScatterStages(&counters);
        else
            RS_scatteringAddStages(&counters, 255, 0);
    }
    RS_stageCountersApply(&counters);

    RS_mtxFromScaleFactors(matrix, range, 1.0f, range);
    fn_8003ED90(matrix, camera_position->u.values[0], layer->height, camera_position->u.values[2]);
    // The square is drawn in x and y; this makes it lie flat.
    Matrix34 flat_matrix;
    RS_memClear(flat_matrix, sizeof(flat_matrix));
    flat_matrix[0][0] = flat_matrix[1][2] = flat_matrix[2][1] = 1.0f;
    PSMTXConcat(matrix, matrix, flat_matrix);
    PSMTXConcat(matrix, camera->view_matrix[0], matrix);
    GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_S16, 14);
    GXSetCullMode(HIDE_NO_SIDES);

    // Towards the sun it is made of smaller squares, because the haze changes faster there.
    float size;
    if (RS_scatteringIsOn() && layer->cloud_scatter)
        size = 0.1f - RS_clamp((-camera->forward[1].RS_dot(current_light_set->direction) - 0.7f) * 3.333f, 0.0f, 1.0f) * 0.065f;
    else
        size = 0.1f;

    // In the positions 0x4000 is 1.
    int half = (int)(size * 8192.0f);
    int step = half << 1;
    int count = 0x8000 / step + 1;
    int end = count * step - 0x4000;
    count *= count;
    GXBegin(PRIMITIVE_QUADS, 0, (unsigned short)(count * 4));
    for (int x = -0x4000; x < end; x += step) {
        for (int y = -0x4000; y < end; y += step) {
            RS_writePosition(-half + x, -half + y);
            RS_writePosition(half + x, -half + y);
            RS_writePosition(half + x, half + y);
            RS_writePosition(-half + x, half + y);
        }
    }
    fn_7F63B784(0, ALPHA_CONSTANT_1);
    fn_7F63B784(2, ALPHA_CONSTANT_1);
}

// Moves the drifting clouds. One that has gone too far starts again on the other side, with a new height, speed and size.
void RS_skyZoneUpdate(SKYzone *zone, float seconds)
{
    for (unsigned int i = 0; i < zone->count; i++) {
        int is_moved = 0;

        zone->positions[i].u.values[0] += zone->speeds[i] * seconds * zone->speed;

        if (zone->positions[i].u.values[0] >= zone->range) {
            zone->positions[i].u.values[0] -= zone->range * 2.0f;
            is_moved = 1;
        } else if (zone->positions[i].u.values[0] <= -zone->range) {
            zone->positions[i].u.values[0] += zone->range * 2.0f;
            is_moved = 1;
        }

        if (zone->positions[i].u.values[2] >= zone->range) {
            zone->positions[i].u.values[2] -= zone->range * 2.0f;
            is_moved = 1;
        } else if (zone->positions[i].u.values[2] <= -zone->range) {
            zone->positions[i].u.values[2] += zone->range * 2.0f;
            is_moved = 1;
        }

        if (is_moved)
            RS_skyZoneResetCloud(zone, i, 0);
    }
}

// Draws flat clouds that drift around the camera. They fade out where they are far away.
void RS_skyZoneDraw(SKYzone *zone, int mode, const Vec3 *camera_position)
{
    StageCounters counters;

    RS_shadingResetMaterial(shading_state);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], POSITION_MATRIX_0);

    RS_stageCountersClear(&counters);
    RS_stageCountersAdd(&counters, 2, 1, 2, 0);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63A210(&zone->color_texture, 0);
    fn_7F63A210(&zone->alpha_texture, 1);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    fn_7F63B978(1, 0, 1, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    fn_7F63B784(1, ALPHA_CONSTANT_K0_A);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
    GXSetZMode(1, PASSES_IF_LESS_OR_EQUAL, 0);

    if (RS_scatteringIsOn()) {
        counters.light_kinds = COUNTERS_UNLIT;
        RS_shadingSetChanCtrl(CHANNELS_WITHOUT_LIGHTS, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 1, 1);
        GXSetChanAmbColor(CHANNEL_COLOR_0, render_state->black);
        GXSetChanMatColor(CHANNEL_COLOR_0, render_state->white);
        RS_skyLayerAddScatterStages(&counters);
    }
    RS_stageCountersApply(&counters);
    GXSetCullMode(HIDE_NO_SIDES);

    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_U8, 0);

    for (unsigned int i = 0; i < zone->count; i++) {
        Vec3 position;

        position.RS_setSum(zone->positions[i], *camera_position);
        position.u.values[0] -= zone->sizes[i].width * 0.5f;
        position.u.values[2] -= zone->sizes[i].length * 0.5f;

        float left = RS_abs(position.u.values[0]);
        float right = RS_abs(position.u.values[0] + zone->sizes[i].width);
        float range = zone->range;
        float distance;
        u8 alpha;

        if (left > right)
            distance = left / range;
        else
            distance = right / range;

        if (distance > 0.9f)
            alpha = (u8)((1.0f - RS_min(distance - 0.9f, 0.1f) * 10.0f) * 255.0f);
        else
            alpha = 255;
        RS_constantColorSetAlpha(0, alpha);

        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writePosition(position.u.values[0], position.u.values[1], position.u.values[2]);
        RS_writeTexCoord(0, 0);
        RS_writePosition(position.u.values[0] + zone->sizes[i].width, position.u.values[1], position.u.values[2]);
        RS_writeTexCoord(1, 0);
        RS_writePosition(position.u.values[0] + zone->sizes[i].width, position.u.values[1],
                         position.u.values[2] + zone->sizes[i].length);
        RS_writeTexCoord(1, 1);
        RS_writePosition(position.u.values[0], position.u.values[1], position.u.values[2] + zone->sizes[i].length);
        RS_writeTexCoord(0, 1);
        fn_7F63B784(1, ALPHA_CONSTANT_1);
    }
}

// Takes the settings of a light of the sky from the registry, from the folder with its name, and sets its light set and its directions accordingly.
void RS_skyLightLoadParams(SkyLight *light)
{
    char path[256];

    sprintf(path, "%s/%s", sky_registry_folder, light->name);
    RegistryKey *key = RS_regFind(level_registry, path);

    if (key) {
        RS_regGetColor(key, "ambient color", &light->ambient_color);
        RS_regGetColor(key, "directional color", &light->directional_color);
        RS_regGetFloat(key, "directional pitch", &light->directional_angles.x);
        RS_regGetFloat(key, "directional yaw", &light->directional_angles.y);
        RS_regGetColor(key, "directional2 color", &light->directional2_color);
        RS_regGetFloat(key, "directional2 pitch", &light->directional2_angles.x);
        RS_regGetFloat(key, "directional2 yaw", &light->directional2_angles.y);
        RS_regGetBool(key, "Overbright", &light->overbright);
    }

    LightSet *light_set = RS_lightSetGet(light->light_set);
    if (light->overbright)
        light_set->flags |= LIGHT_SET_OVERBRIGHT;
    else
        light_set->flags &= ~LIGHT_SET_OVERBRIGHT;

    RS_lightSetSetAmbientColor(light->light_set, (const LightColor *)&light->ambient_color);
    RS_skyLightSetAngles(light, light->directional_angles.x, light->directional_angles.y);
    RS_skyLightSetSecondAngles(light, light->directional2_angles.x, light->directional2_angles.y);
}

// Sets up the beams of sunlight: loads their textures and gives them the usual settings, or those of the registry.
void RS_raysOfGodInit(RaysOfGod *rays, const char *)
{
    for (unsigned int i = 0; i < RAY_OF_GOD_TEXTURES; i++) {
        TextureFile *file = RS_textureFind(ray_of_god_texture_names[i], 0);

        RS_textureInit(&rays->textures[i], file, 1);
    }
    RS_raysOfGodRestart(rays);

    rays->wind.RS_set(0.0f, 0.0f, 0.0f);
    rays->center.RS_set(3800.0f, 0.0f, 4700.0f);
    rays->min_alpha = 0.9f;
    rays->max_alpha = 1.0f;
    rays->min_lifetime = 3.0f;
    rays->max_lifetime = 8.0f;
    rays->min_distance = 6000.0f;
    rays->max_distance = 6500.0f;
    rays->upper_y_pos = 900.0f;
    rays->ground_y_pos = 137.0f;
    rays->min_lower_y_pos = 140.0f;
    rays->max_lower_y_pos = 350.0f;
    rays->upper_width = 90.0f;
    rays->min_lower_width = 90.0f;
    rays->max_lower_width = 160.0f;
    rays->min_lower_offset = 0.0f;
    rays->max_lower_offset = 500.0f;
    rays->min_radian = 0.0f;
    rays->max_radian = 6.2831855f; // a full turn
    rays->fade_in_time = 1.0f;
    rays->fade_out_time = 1.0f;
    rays->tint.r = rays->tint.g = rays->tint.b = rays->tint.a = 255;
    rays->blur_tint.r = rays->blur_tint.g = rays->blur_tint.b = rays->blur_tint.a = 255;
    rays->spot_tint.r = rays->spot_tint.g = rays->spot_tint.b = rays->spot_tint.a = 255;
    rays->blur_x_scale = 1.0f;
    rays->blur_z_scale = 0.5f;
    rays->spot_x_scale = 1.0f;
    rays->spot_z_scale = 0.5f;
    RS_raysOfGodLoadParams(rays);
}

// Takes the settings of the beams of sunlight from the registry.
void RS_raysOfGodLoadParams(RaysOfGod *rays)
{
    char path[256];

    sprintf(path, "%s/RaysOfGod", sky_registry_folder);
    RegistryKey *key = RS_regFind(level_registry, path);

    if (key) {
        RS_regGetVector(key, "wind", &rays->wind);
        RS_regGetVector(key, "center", &rays->center);
        RS_regGetFloat(key, "minDistance", &rays->min_distance);
        RS_regGetFloat(key, "maxDistance", &rays->max_distance);
        RS_regGetFloat(key, "minRadian", &rays->min_radian);
        RS_regGetFloat(key, "maxRadian", &rays->max_radian);
        RS_regGetFloat(key, "minAlpha", &rays->min_alpha);
        RS_regGetFloat(key, "maxAlpha", &rays->max_alpha);
        RS_regGetFloat(key, "minLifetime", &rays->min_lifetime);
        RS_regGetFloat(key, "maxLifetime", &rays->max_lifetime);
        RS_regGetFloat(key, "upperWidth", &rays->upper_width);
        RS_regGetFloat(key, "minLowerWidth", &rays->min_lower_width);
        RS_regGetFloat(key, "maxLowerWidth", &rays->max_lower_width);
        RS_regGetFloat(key, "groundYPos", &rays->ground_y_pos);
        RS_regGetFloat(key, "upperYPos", &rays->upper_y_pos);
        RS_regGetFloat(key, "minLowerYPos", &rays->min_lower_y_pos);
        RS_regGetFloat(key, "maxLowerYPos", &rays->max_lower_y_pos);
        RS_regGetFloat(key, "minLowerOffset", &rays->min_lower_offset);
        RS_regGetFloat(key, "maxLowerOffset", &rays->max_lower_offset);
        RS_regGetFloat(key, "fadeInTime", &rays->fade_in_time);
        RS_regGetFloat(key, "fadeOutTime", &rays->fade_out_time);
        RS_regGetColor(key, "tint", &rays->tint);
        RS_regGetColor(key, "blurTint", &rays->blur_tint);
        RS_regGetColor(key, "spotTint", &rays->spot_tint);
        RS_regGetFloat(key, "blurXScale", &rays->blur_x_scale);
        RS_regGetFloat(key, "blurZScale", &rays->blur_z_scale);
        RS_regGetFloat(key, "spotXScale", &rays->spot_x_scale);
        RS_regGetFloat(key, "spotZScale", &rays->spot_z_scale);
    }
}

// Updates the beams of sunlight for one frame. The wind moves them; each fades in, shines for a while, fades out and starts again at another place.
void RS_raysOfGodUpdate(RaysOfGod *rays, float seconds)
{
    for (unsigned int i = 0; i < RAYS_OF_GOD_COUNT; i++) {
        RayOfGod *ray = &rays->rays[i];

        ray->time_left -= seconds;
        ray->drift.RS_addScaled(rays->wind, seconds);
        if (ray->time_left <= 0.0f) {
            switch (ray->state) {
            case RAY_OF_GOD_NEW:
                ray->alpha = RS_randRange(rays->min_alpha, rays->max_alpha);
                ray->life_time = RS_randRange(rays->min_lifetime, rays->max_lifetime);
                ray->distance = RS_randRange(rays->min_distance, rays->max_distance);
                ray->angle = RS_randRange(rays->min_radian, rays->max_radian);
                ray->drift.RS_clear();
                ray->upper_y = rays->upper_y_pos;
                ray->lower_y = RS_randRange(rays->min_lower_y_pos, rays->max_lower_y_pos);
                ray->upper_width = rays->upper_width;
                ray->lower_width = RS_randRange(rays->min_lower_width, rays->max_lower_width);
                ray->lower_offset = RS_randRange(rays->min_lower_offset, rays->max_lower_offset);
                ray->state = RAY_OF_GOD_FADES_IN;
                ray->time_left = rays->fade_in_time;
                break;
            case RAY_OF_GOD_FADES_IN:
                ray->state = RAY_OF_GOD_SHINES;
                ray->time_left = ray->life_time;
                ray->fade = 1.0f;
                break;
            case RAY_OF_GOD_SHINES:
                ray->state = RAY_OF_GOD_FADES_OUT;
                ray->time_left = rays->fade_out_time;
                break;
            case RAY_OF_GOD_FADES_OUT:
                ray->state = RAY_OF_GOD_NEW;
                ray->fade = 0.0f;
                break;
            }
        } else {
            switch (ray->state) {
            case RAY_OF_GOD_FADES_IN:
                ray->fade = 1.0f - ray->time_left / rays->fade_in_time;
                break;
            case RAY_OF_GOD_FADES_OUT:
                ray->fade = ray->time_left / rays->fade_out_time;
                break;
            }
        }
    }
}

// Sets up the graphics chip for drawing rays of sunlight. They are added to what is there.
void RS_raysOfGodSetupDraw(const Color *tint)
{
    RS_shadingResetMaterial(shading_state);
    setTevColor(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    fn_7F63B978(0, 0, 0, CHANNEL_BOTH_0);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, LOGIC_BLACK);
    GXSetZMode(1, PASSES_IF_LESS_OR_EQUAL, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(HIDE_NO_SIDES);
    GXSetChanMatColor(CHANNEL_COLOR_0, render_state->white);
    fn_7F63965C(CHANNEL_COLOR_0, 1, COLOR_OF_VERTEX, COLOR_OF_REGISTER, 0, DIFFUSE_CLAMPED, FALLOFF_SPOT);
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_COLOR_0, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_COLOR_0, COLOR_WITHOUT_ALPHA, COLOR_AS_RGB565, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
}

// Draws the rays of sunlight. Each one is a strip that is turned towards the camera, with a round picture where it comes out of the clouds and another
// one where it falls on the ground.
void RS_raysOfGodDraw(RaysOfGod *rays, int mode)
{
    RS_raysOfGodSetupDraw(&rays->tint);

    ViewCamera *camera = current_view->camera;
    GXLoadPosMtxImm(camera->view_matrix[0], POSITION_MATRIX_0);
    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXSetClipMode(CLIPPING_ON);

    // They fade out in the last tenth of what the camera sees.
    float far_distance = camera->far_distance;
    float near_distance = far_distance * 0.9f;
    for (unsigned int i = 0; i < RAYS_OF_GOD_COUNT; i++) {
        if (rays->rays[i].state == RAY_OF_GOD_NEW)
            continue;

        RayOfGod *ray = &rays->rays[i];
        Vec3 position;
        Vec3 way; // to the camera
        Vec3 side;
        Vec3 upper_side;
        Vec3 lower_side;
        Vec3 offset; // of its lower end
        Vec3 light_direction;
        Vec3 corner;
        Color light_color;

        position.u.values[0] = fn_8003DD68(&position.u.values[2], ray->angle);
        position.u.values[1] = 0.0f;
        position.RS_setAlong(rays->center, position, ray->distance);
        position.RS_add(ray->drift);
        way.RS_setDifference(camera->draw_position, position);
        way.u.values[1] = 0.0f;
        fn_8003EEF8(&way);
        RS_vec3Cross(&side, &way, &y_vector);

        RS_lightsFindDirectional(LIGHT_SET_FIRST, 0, 1, &light_direction, &light_color, 0);
        offset.RS_setScaled(light_direction, ray->lower_offset);
        upper_side.RS_setScaled(side, ray->upper_width);
        lower_side.RS_setScaled(side, ray->lower_width);

        float strength = ray->fade * ray->alpha;
        float distance = RS_vec3Distance(&camera->draw_position, &position) * camera->distance_factor;
        if (distance > near_distance) {
            if (distance > far_distance)
                continue;
            strength *= RS_clamp(1.0f - (distance - near_distance) / (far_distance - near_distance), 0.0f, 1.0f);
        }

        u16 color = RS_packColor((u8)((float)rays->tint.r * strength), (u8)((float)rays->tint.g * strength), (u8)((float)rays->tint.b * strength));
        u16 blur_color = RS_packColor((u8)((float)rays->blur_tint.r * strength), (u8)((float)rays->blur_tint.g * strength),
                                      (u8)((float)rays->blur_tint.b * strength));
        u16 spot_color = RS_packColor((u8)((float)rays->spot_tint.r * strength), (u8)((float)rays->spot_tint.g * strength),
                                      (u8)((float)rays->spot_tint.b * strength));

        fn_7F63A210(&rays->textures[RAY_OF_GOD_TOP], 0);
        float x = ray->upper_width * rays->blur_x_scale;
        float z = ray->upper_width * rays->blur_z_scale;
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        corner.RS_setBehind(position, side, x);
        corner.RS_subtractScaled(way, z);
        RS_writePosition(corner.u.values[0], ray->upper_y, corner.u.values[2]);
        RS_writePackedColor(blur_color);
        RS_writeTexCoord(0, 0);
        corner.RS_setAlong(position, side, x);
        corner.RS_subtractScaled(way, z);
        RS_writePosition(corner.u.values[0], ray->upper_y, corner.u.values[2]);
        RS_writePackedColor(blur_color);
        RS_writeTexCoord(1, 0);
        corner.RS_setAlong(position, side, x);
        corner.RS_setAlong(corner, way, z);
        RS_writePosition(corner.u.values[0], ray->upper_y, corner.u.values[2]);
        RS_writePackedColor(blur_color);
        RS_writeTexCoord(1, 1);
        corner.RS_setBehind(position, side, x);
        corner.RS_setAlong(corner, way, z);
        RS_writePosition(corner.u.values[0], ray->upper_y, corner.u.values[2]);
        RS_writePackedColor(blur_color);
        RS_writeTexCoord(0, 1);

        fn_7F63A210(&rays->textures[RAY_OF_GOD_SPOT], 0);
        x = ray->lower_width * rays->spot_x_scale;
        z = ray->lower_width * rays->spot_z_scale;
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        corner.RS_setSum(position, offset);
        corner.RS_subtractScaled(side, x);
        corner.RS_subtractScaled(way, z);
        RS_writePosition(corner.u.values[0], rays->ground_y_pos, corner.u.values[2]);
        RS_writePackedColor(spot_color);
        RS_writeTexCoord(0, 0);
        corner.RS_setSum(position, offset);
        corner.RS_setAlong(corner, side, x);
        corner.RS_subtractScaled(way, z);
        RS_writePosition(corner.u.values[0], rays->ground_y_pos, corner.u.values[2]);
        RS_writePackedColor(spot_color);
        RS_writeTexCoord(1, 0);
        corner.RS_setSum(position, offset);
        corner.RS_setAlong(corner, side, x);
        corner.RS_setAlong(corner, way, z);
        RS_writePosition(corner.u.values[0], rays->ground_y_pos, corner.u.values[2]);
        RS_writePackedColor(spot_color);
        RS_writeTexCoord(1, 1);
        corner.RS_setSum(position, offset);
        corner.RS_subtractScaled(side, x);
        corner.RS_setAlong(corner, way, z);
        RS_writePosition(corner.u.values[0], rays->ground_y_pos, corner.u.values[2]);
        RS_writePackedColor(spot_color);
        RS_writeTexCoord(0, 1);

        fn_7F63A210(&rays->textures[RAY_OF_GOD_BOTTOM], 0);
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writePosition(position.u.values[0] - upper_side.u.values[0], ray->upper_y - upper_side.u.values[1],
            position.u.values[2] - upper_side.u.values[2]);
        RS_writePackedColor(color);
        RS_writeTexCoord(0, 0);
        RS_writePosition(position.u.values[0] + upper_side.u.values[0], ray->upper_y + upper_side.u.values[1],
            position.u.values[2] + upper_side.u.values[2]);
        RS_writePackedColor(color);
        RS_writeTexCoord(1, 0);
        RS_writePosition(position.u.values[0] + lower_side.u.values[0] + offset.u.values[0],
            ray->lower_y + lower_side.u.values[1] + offset.u.values[1], position.u.values[2] + lower_side.u.values[2] + offset.u.values[2]);
        RS_writePackedColor(color);
        RS_writeTexCoord(1, 1);
        RS_writePosition(position.u.values[0] - lower_side.u.values[0] + offset.u.values[0],
            ray->lower_y - lower_side.u.values[1] + offset.u.values[1], position.u.values[2] - lower_side.u.values[2] + offset.u.values[2]);
        RS_writePackedColor(color);
        RS_writeTexCoord(0, 1);
    }
}

// Sets up the lightning of a sky: its textures ("lightning0", "lightningTop0" and so on, and "lightningHalo"), its material, the usual settings and all
// its bolts.
void RS_lightningInit(Lightning *lightning, const char *name, SkyLayer *layer)
{
    char texture_name[64];
    unsigned int i;

    RS_gsysStrcpy(lightning->name, name);
    for (i = 0; i < MAX_LIGHTNING_TEXTURES; i++) {
        sprintf(texture_name, "%s%ld", name, i);
        TextureFile *file = RS_textureFind(texture_name, 0);
        if (file) {
            RS_textureInitFromFile(&lightning->textures[i], 0, file, 0, 0, 0.0f);
            sprintf(texture_name, "%sTop%ld", name, i);
            RS_textureInitFromFile(&lightning->top_textures[i], 0, RS_textureFind(texture_name, 0), 0, 0, 0.0f);
        } else {
            break;
        }
    }
    sprintf(texture_name, "%sHalo", name);
    TextureFile *halo_file = RS_textureFind(texture_name, 0);
    RS_textureInitFromFile(&lightning->halo_texture, 0, halo_file, 0, 0, 0.0f);
    lightning->texture_count = i;
    lightning->layer = layer;

    RS_memClear(&lightning->material, sizeof(Material));
    lightning->material.color.r = 255;
    lightning->material.color.g = 255;
    lightning->material.color.b = 255;
    lightning->material.color.a = 255;
    lightning->material.kind = MATERIAL_KIND_TEXTURE;
    lightning->material.flags = MATERIAL_TWO_SIDED | MATERIAL_UNLIT | MATERIAL_ADDED | MATERIAL_UNK_40010000;
    RS_materialAddTexture(&lightning->material, MATERIAL_USE_COLOR, 0, lightning->textures);
    RS_materialAddTexture(&lightning->material, MATERIAL_USE_ALPHA, 1, lightning->textures);

    lightning->num_bolts = 24;
    lightning->bolt_height = 800.0f;
    lightning->height_variance = 200.0f;
    lightning->height_above_cam = 1;
    lightning->pos_variance = 6000.0f;
    lightning->respawn_time = 1.5f;
    lightning->life_time = 0.9f;
    lightning->width = 60.0f;
    lightning->length = 500.0f;
    lightning->halo_rate = 0.45f;
    lightning->light_size = 800.0f;
    lightning->min_cam_dist = 0.15f;
    lightning->halo_color.r = 255;
    lightning->halo_color.g = 215;
    lightning->halo_color.b = 255;
    lightning->halo_color.a = 120;
    lightning->light_color.r = 255;
    lightning->light_color.g = 189;
    lightning->light_color.b = 255;
    lightning->light_color.a = 255;
    lightning->layer_add_color.r = 255;
    lightning->layer_add_color.g = 145;
    lightning->layer_add_color.b = 225;
    lightning->layer_add_color.a = 255;

    for (i = 0; i < MAX_LIGHTNING_BOLTS; i++)
        RS_lightningSpawnBolt(lightning, &lightning->bolts[i]);
    is_lightning_on = 1;
}

// Gives a bolt of lightning a new place around the camera, a new size and a time to wait.
void RS_lightningSpawnBolt(Lightning *lightning, LightningBolt *bolt)
{
    bolt->time_left = RS_randFloat() * -lightning->respawn_time;
    bolt->duration = RS_randFloat() * lightning->life_time + 0.05f;
    bolt->flicker_time = RS_randFloat() * 0.02f;
    bolt->texture = RS_randInt() % lightning->texture_count;
    bolt->width = (short)(lightning->width * (RS_randFloat() * 0.3f + 1.0f));
    bolt->height = (short)(lightning->length * (RS_randFloat() * 0.6f + 1.0f));
    bolt->top_texture = RS_randInt() % lightning->texture_count;
    bolt->top_width = (RS_randInt() & 127) + 60;

    ViewCamera *camera = RS_viewGet(0)->camera;
    Vec3 *camera_position = &camera->position;
    Vec3 direction;
    Matrix34 turn_matrix;
    RS_mtxFromRotY(turn_matrix, RS_randFloat() * 360.0f);
    PSMTXMultVec(&direction, turn_matrix, &x_vector);
    direction.RS_scale(RS_randFloat() * (1.0f - lightning->min_cam_dist) + lightning->min_cam_dist);
    bolt->position.RS_setAlong(*camera_position, direction, lightning->pos_variance * 0.5f);

    bolt->position.u.values[1] = (RS_randFloat() - 0.5f) * lightning->height_variance + lightning->bolt_height;
    if (lightning->height_above_cam)
        bolt->position.u.values[1] += camera_position->u.values[1];

    if (RS_randFloat() <= lightning->halo_rate) {
        bolt->halo_size = (RS_randFloat() * 0.5f + 0.5f) * camera->far_distance;
        bolt->halo_brightness = RS_randInt() % lightning->halo_color.a;
        bolt->halo_angle = RS_randInt() & 511;
    } else {
        bolt->halo_brightness = 0;
    }
}

// Takes the settings of the lightning from the registry and gives every bolt its first place and time.
void RS_lightningLoadParams(Lightning *lightning)
{
    char path[256];

    sprintf(path, "%s/%s", sky_registry_folder, lightning->name);
    RegistryKey *key = RS_regFind(level_registry, path);

    if (key) {
        RS_regGetU8(key, "Num Bolts", &lightning->num_bolts);
        RS_regGetFloat(key, "Height", &lightning->bolt_height);
        RS_regGetFloat(key, "Height Variance", &lightning->height_variance);
        RS_regGetBool(key, "Height above Cam", &lightning->height_above_cam);
        RS_regGetFloat(key, "Pos Variance", &lightning->pos_variance);
        RS_regGetFloat(key, "Min Cam Dist", &lightning->min_cam_dist);
        RS_regGetFloat(key, "Life Time", &lightning->life_time);
        RS_regGetFloat(key, "Respawn Time", &lightning->respawn_time);
        RS_regGetFloat(key, "Width", &lightning->width);
        RS_regGetFloat(key, "Length", &lightning->length);
        RS_regGetFloat(key, "Light Size", &lightning->light_size);
        RS_regGetColor(key, "Light Color", &lightning->light_color);
        RS_regGetColor(key, "Halo Color", &lightning->halo_color);
        RS_regGetFloat(key, "Halo Rate", &lightning->halo_rate);
        RS_regGetColor(key, "Layer Add Color", &lightning->layer_add_color);
    }

    for (unsigned int i = 0; i < MAX_LIGHTNING_BOLTS; i++)
        RS_lightningSpawnBolt(lightning, &lightning->bolts[i]);
}

// How bright a bolt is: it fades out in the second half of its time.
inline float RS_boltBrightness(const LightningBolt *bolt)
{
    return RS_min(bolt->time_left * 2.0f / bolt->duration, 1.0f);
}

// Updates the lightning of a sky for one frame. Each bolt flickers: now and then it changes its picture and its size. When its
// time is over it gets a new place, and it thunders there. The first bolt also lights up a layer of clouds.
void RS_lightningUpdate(Lightning *lightning, float seconds)
{
    LightningBolt *bolt = lightning->bolts;

    for (unsigned int i = 0; i < lightning->num_bolts; i++, bolt++) {
        if (bolt->time_left > 0.0f) {
            if (i == 0 && lightning->layer) {
                float brightness = RS_boltBrightness(bolt);
                Color color;

                color.r = (unsigned char)(lightning->layer_add_color.r * brightness);
                color.g = (unsigned char)(lightning->layer_add_color.g * brightness);
                color.b = (unsigned char)(lightning->layer_add_color.b * brightness);
                lightning->layer->add_color = color;
            }

            bolt->flicker_time -= seconds;
            if (bolt->flicker_time <= 0.0f) {
                bolt->flicker_time = RS_randFloat() * 0.03f + 0.015f;
                if ((RS_randInt() & 7) == 0)
                    bolt->flicker_time += 0.2f;

                bolt->texture++;
                if (bolt->texture >= lightning->texture_count)
                    bolt->texture = 0;

                if ((RS_randInt() & 3) == 0) {
                    bolt->width = (short)(lightning->width * (RS_randFloat() * 0.3f + 1.0f));
                    bolt->height = (short)(lightning->length * (RS_randFloat() * 0.6f + 1.0f));
                }
            }

            bolt->time_left -= seconds;
            if (bolt->time_left <= 0.0f) {
                RS_lightningSpawnBolt(lightning, bolt);

                Vec3 position;
                position.RS_setAlong(bolt->position, minus_y_vector, bolt->height * 0.5f);
                RS_thunderPlay(position, 0);
            }
        } else {
            bolt->time_left += seconds;
            if (bolt->time_left > 0.0f)
                bolt->time_left = bolt->duration;
        }
    }
}

// Draws the lightning of a sky. With SKY_DRAW_LIGHTS every bolt only adds a light halfway down, which brightens the ground. With SKY_DRAW_BEHIND the
// bolts are drawn as flat pictures that turn to the camera, with one more picture at the top, and then the halos in the clouds.
void RS_lightningDraw(Lightning *lightning, int pass)
{
    Vec3 direction;
    Vec3 right;
    Matrix34 matrix;
    Vec3 middle;
    Color color;
    LightningBolt *bolt;
    unsigned int i;
    int has_halo;

    if (!is_lightning_on)
        return;

    if (pass == SKY_DRAW_LIGHTS) {
        bolt = lightning->bolts;
        for (i = 0; i < lightning->num_bolts; i++, bolt++) {
            if (bolt->time_left > 0.0f) {
                float brightness = RS_boltBrightness(bolt) * 0.5f;

                if (brightness > 0.0f) {
                    color.r = (unsigned char)(lightning->light_color.r * brightness);
                    color.g = (unsigned char)(lightning->light_color.g * brightness);
                    color.b = (unsigned char)(lightning->light_color.b * brightness);
                    middle.RS_setAlong(bolt->position, minus_y_vector, bolt->height * 0.5f);
                    RS_lightAddPoint(level_light_sets, FRAME_LIGHT_IMPORTANT, &color, &middle, lightning->light_size, ALL_VIEWS);
                }
            }
        }
    }

    if (pass != SKY_DRAW_BEHIND)
        return;

    ViewCamera *camera = current_view->camera;
    bolt = lightning->bolts;
    int last_alpha = -1;

    RS_materialPrepareDraw(0);
    RS_lightsUseNone();
    RS_materialSetupDraw(&lightning->material, &render_state->white, 0, 0, DRAW_PLAIN & ~DRAW_WITHOUT_GLOW, 0, 0.0f, 0);

    has_halo = 0;
    int texture_map = render_state->texture_map;
    int alpha_texture_map = texture_map + 1;

    GXSetCurrentMtx(POSITION_MATRIX_0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_S16, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);

    for (i = 0; i < lightning->num_bolts; i++, bolt++) {
        if (bolt->time_left <= 0.0f)
            continue;

        if (bolt->halo_brightness)
            has_halo = 1;

        middle.RS_setAlong(bolt->position, minus_y_vector, bolt->height * 0.5f);
        if (!RS_sphereInView(&middle, (bolt->height + 30.0f) * 0.5f, &camera->planes))
            continue;

        direction.RS_setDifference(camera->position, bolt->position);
        direction.u.values[1] = 0.0f;
        if (RS_vec3Length(&direction) < 0.000001f)
            continue;

        unsigned char alpha = (unsigned char)(RS_boltBrightness(bolt) * 255.0f);

        if (last_alpha != alpha) {
            RS_constantColorSetAlpha(0, alpha);
            last_alpha = alpha;
        }

        fn_8003EEF8(&direction);
        RS_vec3Cross(&right, &y_vector, &direction);
        RS_setColumn(matrix, 0, right);
        RS_setColumn(matrix, 1, y_vector);
        RS_setColumn(matrix, 2, direction);
        RS_setColumn(matrix, 3, bolt->position);
        PSMTXConcat(matrix, camera->view_matrix[0], matrix);
        GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);

        fn_7F63A210(&lightning->textures[bolt->texture], texture_map);
        fn_7F63A210(&lightning->textures[bolt->texture], alpha_texture_map);
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writePosition((short)-bolt->width, 0);
        RS_writeTexCoord(0, 0);
        RS_writePosition(bolt->width, 0);
        RS_writeTexCoord(1, 0);
        RS_writePosition(bolt->width, (short)-bolt->height);
        RS_writeTexCoord(1, 1);
        RS_writePosition((short)-bolt->width, (short)-bolt->height);
        RS_writeTexCoord(0, 1);

        fn_7F63A210(&lightning->top_textures[bolt->top_texture], texture_map);
        fn_7F63A210(&lightning->top_textures[bolt->top_texture], alpha_texture_map);
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writePosition((short)-bolt->top_width, 30);
        RS_writeTexCoord(0, 0);
        RS_writePosition(bolt->top_width, 30);
        RS_writeTexCoord(1, 0);
        RS_writePosition(bolt->top_width, -30);
        RS_writeTexCoord(1, 1);
        RS_writePosition((short)-bolt->top_width, -30);
        RS_writeTexCoord(0, 1);
    }

    if (!has_halo)
        return;

    Viewport *viewport = current_view->viewport;

    bolt = lightning->bolts;
    last_alpha = -1;
    RS_viewportPushFog(viewport, 4, camera->far_distance * 0.75f, camera->far_distance * 0.99f, &render_state->black);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_S8, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
    RS_materialSetupDraw(&lightning->material, &lightning->halo_color, 0, 0, DRAW_PLAIN, 0, 0.0f, 0);
    fn_7F63A210(&lightning->halo_texture, texture_map);
    fn_7F63A210(&lightning->halo_texture, alpha_texture_map);

    for (i = 0; i < lightning->num_bolts; i++, bolt++) {
        if (!bolt->halo_brightness || bolt->time_left <= 0.0f)
            continue;

        float brightness = RS_clamp(bolt->time_left * 2.0f / bolt->duration, 0.0f, 1.0f);
        unsigned char alpha = (unsigned char)(bolt->halo_brightness * brightness);

        if (!alpha)
            continue;

        if (last_alpha != alpha) {
            RS_constantColorSetAlpha(0, alpha);
            last_alpha = alpha;
        }

        RS_mtxFromScale(matrix, bolt->halo_size);
        RS_mtxRotX(matrix, 90.0f);
        RS_mtxRotY(matrix, bolt->halo_angle);
        RS_mtxTranslate(matrix, &bolt->position);
        PSMTXConcat(matrix, camera->view_matrix[0], matrix);
        GXLoadPosMtxImm(matrix, POSITION_MATRIX_0);
        GXBegin(PRIMITIVE_QUADS, 0, 4);
        RS_writeBytePosition(-1, 1);
        RS_writeTexCoord(0, 0);
        RS_writeBytePosition(1, 1);
        RS_writeTexCoord(1, 0);
        RS_writeBytePosition(1, -1);
        RS_writeTexCoord(1, 1);
        RS_writeBytePosition(-1, -1);
        RS_writeTexCoord(0, 1);
    }

    RS_viewportPopFog(viewport);
}

// Draws the wisps of cloud around a view. If the player is in his craft and it is drawn as well, only what is more than 3 metres away.
void RS_fluffDraw(SkyFluff *fluff, int view)
{
    if (!fluff->places)
        return;

    int keeps_near_free = 0;
    if (player_manager) {
        PLAYER *player = player_manager->RS_getPlayer(view);
        if (player) {
            keeps_near_free = player->RS_isInCockpitView();
            if (keeps_near_free)
                RS_depthStateSetPlane(3.0f);
        }
    }

    // The texture gives the opacity, a color register the color.
    RS_shadingResetMaterial(shading_state);
    fn_7F63A210(&fluff->texture, 0);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_BLACK);
    GXSetZMode(1, PASSES_IF_LESS_OR_EQUAL, 0);
    GXSetCullMode(HIDE_NO_SIDES);
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_U8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);

    StageCounters counters;
    RS_stageCountersClear(&counters);
    counters.tev_stage = 1;
    counters.tex_coord = 1;
    counters.texture_map = 1;
    RS_effectAddFogStages(&counters, 4, 0);
    RS_stageCountersApply(&counters);

    for (int place = RS_placeListFirst(fluff->places); place != NO_INDEX; place = RS_placeListNext(fluff->places, place)) {
        if (fluff->particles[place].RS_isIn(view))
            RS_fluffDrawParticle(&fluff->particles[place]);
    }

    if (keeps_near_free)
        RS_depthStateReset();
}

// Starts a wisp of cloud in front of a view. It flies towards the camera and to the side, out of the picture.
void RS_fluffInitParticle(SkyFluffParticle *particle, unsigned char view, const Color *color, const float *density)
{
    float cosine;
    float direction = (RS_randInt() & 4095) * (6.2831855f / 4095.0f);
    float sine = fn_8003DD68(&cosine, direction);
    float distance = (RS_randInt() & 4095) * (2.0f / 4095.0f) + 5.0f;
    particle->position.u.values[0] = cosine * distance;
    particle->position.u.values[1] = sine * distance;
    particle->position.u.values[2] = -200.0f;

    distance = (RS_randInt() & 4095) * (20.0f / 4095.0f) + 50.0f;
    particle->direction.u.values[0] = cosine * distance;
    particle->direction.u.values[1] = sine * distance;
    particle->direction.u.values[2] = 5.0f;
    particle->direction.RS_setDifference(particle->direction, particle->position);
    particle->whole_distance = RS_vec3Normalize(&particle->direction);

    particle->angle = (RS_randInt() & 4095) * (6.2831855f / 4095.0f);
    particle->width = (RS_randInt() & 255) * (10.0f / 255.0f) + 5.0f;
    particle->height = particle->width * ((RS_randInt() & 255) * (0.25f / 255.0f) - 0.125f + 1.0f);
    particle->color = *color;
    particle->view = view;
    particle->density = density;
    particle->fade = 0.0f;
    particle->distance = 0.0f;
}

// Moves a wisp of cloud and works out how much of it shows. Returns 0 when it has come all the way.
int RS_fluffUpdateParticle(SkyFluffParticle *particle, float seconds)
{
    float step = seconds * 300.0f;

    particle->position.RS_addScaled(particle->direction, step);
    particle->distance += step;
    if (particle->distance >= particle->whole_distance)
        return 0;

    float progress = particle->distance / particle->whole_distance;
    particle->width *= 1.08f;
    particle->height *= 1.08f;

    if (progress >= 0.1f) {
        // BUG: near the end it should fade out, but it starts again at 0 and fades in: "1 -" is missing.
        if (progress > 0.75f)
            particle->fade = (progress - 0.75f) * 4.0f;
        else
            particle->fade = 1.0f;
    } else {
        particle->fade = progress * 10.0f;
    }
    float alpha = *particle->density * 255.0f;
    particle->color.a = (unsigned char)(particle->fade * alpha);
    return 1;
}

// One corner; x and y are -1 or 1 times the size, before it is turned.
inline void RS_fluffCorner(const SkyFluffParticle *particle, float x, float y, float cosine, float sine, int u, int v)
{
    RS_writePosition(x * cosine + particle->position.u.values[0] - y * sine, x * sine + particle->position.u.values[1] + y * cosine,
            particle->position.u.values[2]);
    RS_writeTexCoord(u, v);
}

// Draws one wisp of cloud.
void RS_fluffDrawParticle(SkyFluffParticle *particle)
{
    float cosine;
    float sine = fn_8003DD68(&cosine, particle->angle);

    setTevRegister(GX_TEVREG0, particle->color);
    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_fluffCorner(particle, -particle->width, -particle->height, cosine, sine, 0, 1);
    RS_fluffCorner(particle, particle->width, -particle->height, cosine, sine, 1, 1);
    RS_fluffCorner(particle, particle->width, particle->height, cosine, sine, 1, 0);
    RS_fluffCorner(particle, -particle->width, particle->height, cosine, sine, 0, 0);
}

// Sets up the stars that turn.
void RS_skyRotatingStarsInit(SKYrotatingStars *sky)
{
    RS_skySetUp(sky, "gfxSkyStars");
    sky->is_rotating = 0;
    RS_curveStart(&sky->speed, 0.0f, 0.0f, 0.0f, CURVE_LINEAR, 0);
    RS_curveStart(&sky->direction_x, 0.0f, 0.0f, 0.0f, CURVE_LINEAR, 0);
    RS_curveStart(&sky->direction_y, 0.0f, 0.0f, 0.0f, CURVE_LINEAR, 0);
    sky->time_left = 5.0f;
    sky->main_dome.RS_setRotation(12.0f, 32.0f, 0.0f);
    sky->is_rotating = 1;
    RS_skyRotatingStarsTurnTowards(sky, 0.0f, 1.0f, 0.0f, 0.0f);
}

// Turns the stars for one frame. Every few seconds they get another direction and speed at random, and take a while to get there. With a speed other
// than 0 they stop now and then.
void RS_skyRotatingStarsTurn(SKYrotatingStars *sky)
{
    if (!sky->is_rotating || RS_gamehubIsStopped())
        return;

    sky->time_left -= frame_seconds;
    if (sky->time_left <= 0.0f) {
        float direction_x = RS_randRange(-1.0f, 1.0f);
        float direction_y = RS_randRange(-1.0f, 1.0f);
        float speed = RS_randRange(10.0f, 60.0f);
        float time = RS_randRange(2.0f, 5.0f);

        if (sky->current_speed != 0.0f && RS_randFloat() < 0.6f)
            speed = 0.0f;
        RS_starsTurnTowards(sky, direction_x, direction_y, speed, time);
        sky->time_left = time + RS_randFloatMax(2.0f);
    }

    Curve *direction_x = &sky->direction_x;
    Curve *direction_y = &sky->direction_y;
    Curve *speed = &sky->speed;
    SKYobject *dome = &sky->main_dome;
    const float *rotation = dome->rotation_1.u.values;

    RS_curveStep(direction_x, frame_seconds);
    RS_curveStep(direction_y, frame_seconds);
    RS_curveStep(speed, frame_seconds);
    sky->current_speed = speed->value;
    sky->rotation.x = rotation[0] + direction_x->value * sky->current_speed * frame_seconds;
    sky->rotation.x = RS_remainder(sky->rotation.x, 360.0f);
    sky->rotation.y = rotation[1] + direction_y->value * sky->current_speed * frame_seconds;
    sky->rotation.y = RS_remainder(sky->rotation.y, 360.0f);
    dome->RS_setRotation(sky->rotation.x, sky->rotation.y, 0.0f);
    current_game->light_angles = sky->rotation;
}

// Sets the folder of the sky's settings in the registry, for the skies that are made from now on.
void RS_skySetRegistryFolder(SKYbasic *, const char *name)
{
    RS_gsysStrcpy(sky_registry_folder, name);
}

// Sets up what all skies share, with the model of the dome around the camera.
void RS_skyInitMainDome(SKYbasic *sky, const char *name)
{
    RS_skySetUp(sky, name);
}

// Draws the layers of clouds, the one that is farthest from the camera in height first.
void RS_skyDrawLayers(SKYbasic *sky, int mode, const Vec3 *camera_position)
{
    SkyLayer *layers[MAX_SKY_LAYERS];
    int count = 0;
    int i;

    for (i = 0; i < MAX_SKY_LAYERS && sky->layers[i]; i++)
        layers[count++] = sky->layers[i];

    if (count) {
        for (i = 0; i < count; i++) {
            for (int j = i + 1; j < count; j++) {
                if (RS_skyLayerGetCameraDistance(layers[i]) < RS_skyLayerGetCameraDistance(layers[j])) {
                    SkyLayer *layer = layers[i];

                    layers[i] = layers[j];
                    layers[j] = layer;
                }
            }
        }
        for (i = 0; i < count; i++)
            RS_skyLayerDraw(layers[i], mode, camera_position);
    }
}

// Loads the model of a part of the sky, adds the part to those that are drawn and takes its settings from the registry.
void RS_skyAddDomeObject(SKYbasic *sky, SKYobject *object, const char *name, unsigned char type, unsigned char is_behind_layers)
{
    int i;

    for (i = 0; i < MAX_SKY_OBJECTS && sky->objects[i]; i++)
        ;
    sky->objects[i++] = object;
    object->RS_init(name, is_behind_layers, type);
    if (i < MAX_SKY_OBJECTS)
        sky->objects[i] = 0;
    object->RS_loadParams();
}

// Sets up a layer of clouds, adds it to those of the sky and takes its settings from the registry.
void RS_skyAddLayer(SKYbasic *sky, SkyLayer *layer, const char *name, float height, float repeats, float parallax, float speed_scale,
    float far_distance, int bias, int alpha_is_red, const Color *tint, int number)
{
    int i;

    for (i = 0; i < MAX_SKY_LAYERS && sky->layers[i]; i++)
        ;
    sky->layers[i] = layer;
    RS_skyLayerInit(layer, name, height, repeats, parallax, speed_scale, far_distance, bias, alpha_is_red, tint, number);
    RS_skyLayerLoadParams(layer);
}

// Makes a zone of drifting clouds, adds it to those of the sky and takes its settings from the registry.
void RS_skyAddZone(SKYbasic *sky, SKYzone *zone, const char *name, float height, float height_variance, float speed, int count,
    int draw_behind_layers)
{
    int i;

    for (i = 0; i < MAX_SKY_ZONES && sky->zones[i]; i++)
        ;
    sky->zones[i] = zone;
    RS_skyZoneInit(zone, name, height, height_variance, speed, count, draw_behind_layers);
    RS_skyZoneLoadParams(zone);
}

// Sets up lightning, adds it to the sky and takes its settings from the registry. The sky also gets the type of the objects that light other things.
void RS_skyAddLightning(SKYbasic *sky, Lightning *lightning, const char *name, SkyLayer *layer)
{
    int i;

    for (i = 0; i < MAX_SKY_LIGHTNING && sky->lightnings[i]; i++)
        ;
    sky->lightnings[i] = lightning;
    RS_lightningInit(lightning, name, layer);
    RS_lightningLoadParams(lightning);

    if (!RS_objectHasType(sky, GRP_ADD_LIGHTS))
        RS_objectAddType(sky, GRP_ADD_LIGHTS);
}

// Sets up beams of sunlight, adds them to the sky and takes their settings from the registry.
void RS_skyAddRaysOfGod(SKYbasic *sky, RaysOfGod *rays, const char *name)
{
    unsigned int i;

    for (i = 0; i < MAX_SKY_RAYS && sky->rays[i]; i++)
        ;
    sky->rays[i] = rays;
    RS_raysOfGodInit(rays, name);
    RS_raysOfGodLoadParams(rays);
}

// Makes a light for parts of the sky, adds it to the sky and takes its settings from the registry. The sky also gets the type of the objects that light
// other things.
void RS_skyAddLight(SKYbasic *sky, SkyLight *light, const Color *ambient_color, const Color *directional_color, const char *name, float pitch,
                    float yaw, int overbright, const Color *directional2_color, float pitch2, float yaw2)
{
    int i;

    for (i = 0; i < MAX_SKY_LGRP && sky->lights[i]; i++)
        ;
    sky->lights[i] = light;
    RS_skyLightInit(light, ambient_color, directional_color, name, pitch, yaw, overbright, directional2_color, pitch2, yaw2);
    RS_skyLightLoadParams(light);

    if (!RS_objectHasType(sky, GRP_ADD_LIGHTS))
        RS_objectAddType(sky, GRP_ADD_LIGHTS);
}

// Makes what is drawn for air that flickers from the heat.
void RS_skyInitHeat(SKYbasic *sky, unsigned char heat_alpha)
{
    sky->heat = RS_postInstanceCreate(0, SIMPLE_SHAPE_AROUND_CAMERA, 1, 0, 0, 0, 0);
    sky->heat_alpha = heat_alpha;
}

// Sets how the parts of the sky move up and down with the camera; see SKYbasic.
void RS_skySetParallax(SKYbasic *sky, int parallax, float y_offset_0, float y_offset_1, float y_cam_pos_0, float y_cam_pos_1)
{
    sky->parallax = parallax;
    sky->y_offset[0] = y_offset_0;
    sky->y_offset[1] = y_offset_1;
    sky->y_cam_pos[0] = y_cam_pos_0;
    sky->y_cam_pos[1] = y_cam_pos_1;
}

// Works out how far the parts of the sky are moved up for the height of the camera.
float RS_skyGetParallaxYOffset(const SKYbasic *sky)
{
    if (sky->parallax && sky->y_cam_pos[1] != sky->y_cam_pos[0]) {
        float t = (sky->y_cam_pos[1] - current_view->camera->draw_position.u.values[1]) / (sky->y_cam_pos[1] - sky->y_cam_pos[0]);

        return t * sky->y_offset[0] + (1.0f - t) * sky->y_offset[1];
    }
    return sky->y_offset[0];
}

// Sets flags of the model instance of a part of the sky.
void RS_skyObjectSetModelFlags(SKYobject *object, int flags)
{
    RS_modelInstanceChangeFlags(object->model, flags, 0);
}

// Removes the model of a part of the sky. SKYanimatedObject has its own copy.
void SKYobject::RS_release()
{
    RS_modelInstanceRemove(model);
}

// Turns a part of the sky that turns by itself around the y axis.
void SKYobject::RS_update(float seconds)
{
    if (auto_rotate != 0.0f)
        RS_setRotation(0.0f, RS_remainder(rotation_1.u.values[1] + seconds * auto_rotate, 360.0f), 0.0f);
}

// Loads the model and the animation of a part of the sky, which is a file with the model's name and "_an" behind it.
void SKYanimatedObject::RS_init(const char *name, unsigned char is_behind_layers, unsigned char type)
{
    char animation_name[256];
    AnimRange range;
    unsigned int size;

    SKYobject::RS_init(name, is_behind_layers, type);
    animation_time = 0.0f;
    is_new = 1;

    RS_gsysStrcpy(animation_name, name);
    RS_gsysStrcat(animation_name, "_an");
    animation = (AnimClip *)RS_textureFind(animation_name, &size);
    RS_modelInstancePrepareClip(model, animation, &range);
    RS_modelInstanceStartClip(model, &range, 0);
}

// Removes the model of a part of the sky.
void SKYanimatedObject::RS_release()
{
    RS_modelInstanceRemove(model);
}

// Draws a part of the sky with an animation. Its pose is worked out first if it has changed.
void SKYanimatedObject::RS_draw(int mode, const Vec3 *camera_position, float y_offset)
{
    if (is_new) {
        is_new = 0;
        RS_modelInstanceSetTrackFrame(model, 0, animation_time);
        RS_modelInstanceUpdatePose(model);
    }
    SKYobject::RS_draw(mode, camera_position, y_offset);
}

// Sets the value of one part of the model of an animated part of the sky.
void RS_skyAnimatedObjectSetPart(SKYanimatedObject *object, int part, float value)
{
    if (RS_modelInstanceHasPart(object->model, part) && RS_modelInstanceGetPartValue(object->model, part, 0) != value) {
        RS_modelInstanceSetPartValue(object->model, part, value, 0);
        object->is_new = 1;
    }
}

// Sets up a layer of clouds. Its picture is a texture, or the one of the model with that name.
void RS_skyLayerInit(SkyLayer *layer, const char *name, float height, float repeats, float parallax, float speed_scale, float far_distance,
    int bias, int alpha_is_red, const Color *tint, int number)
{
    TextureFile *file = RS_textureFind(name, 0);

    if (!file) {
        layer->texture = RS_materialGetTexture(&RS_modelGetMaterials(name)->materials[0], 0);
    } else {
        RS_textureInitFromFile(&layer->own_texture, 0, file, 0, 1, 1.0f);
        layer->texture = &layer->own_texture;
    }

    layer->height = height;
    layer->far_distance = far_distance;
    layer->repeats = repeats;
    layer->parallax = parallax;
    layer->speed_scale = speed_scale;
    layer->bias = bias;
    layer->tint = *(tint ? tint : &render_state->white);
    layer->near_ratio = 0.75f;
    layer->far_ratio = 0.9f;
    layer->alpha_is_red = alpha_is_red;
    layer->number = number;
    layer->is_doubled = 0;
    layer->double_speed = 1.0f;
    layer->is_visible = 1;
    layer->cloud_scatter = 1;
    layer->alpha6 = 0;
    layer->add_color.r = layer->add_color.g = layer->add_color.b = 0;
    layer->make_fluff = 0;
    layer->in_alpha_draw = 0;
    RS_gsysStrcpy(layer->name, name);
}

// Returns how far a layer of clouds is above or below the camera.
float RS_skyLayerGetCameraDistance(const SkyLayer *layer)
{
    return RS_abs(current_view->camera->draw_position.u.values[1] - layer->height);
}

// Frees the texture of a layer of clouds.
void RS_skyLayerFree(SkyLayer *layer)
{
    RS_textureCacheRemoveTexture(layer->texture);
}

// Sets up a zone of drifting clouds. Their picture comes in two textures, for the colors and for the transparency: "<name>c" and "<name>a", or the
// two of the model with that name. Every cloud gets its first place.
void RS_skyZoneInit(SKYzone *zone, const char *name, float height, float height_variance, float speed, int count, int draw_behind_layers)
{
    char texture_name[128];

    sprintf(texture_name, "%sc", name);
    if (!RS_textureFind(texture_name, 0)) {
        Material *material = &RS_modelGetMaterials(name)->materials[0];

        RS_memCopy(&zone->color_texture, RS_materialGetTexture(material, 0), sizeof(TextureObject));
        RS_memCopy(&zone->alpha_texture, RS_materialGetTexture(material, 1), sizeof(TextureObject));
    } else {
        TextureFile *file = RS_textureFind(texture_name, 0);
        RS_textureInitFromFile(&zone->color_texture, 0, file, 0, 1, 1.0f);

        sprintf(texture_name, "%sa", name);
        file = RS_textureFind(texture_name, 0);
        RS_textureInitFromFile(&zone->alpha_texture, 0, file, 0, 1, 1.0f);
    }

    zone->height = height;
    zone->height_variance = height_variance;
    zone->speed = speed;
    zone->count = count;
    zone->range = current_game->far_distance;
    zone->draw_behind_layers = draw_behind_layers;
    RS_gsysStrcpy(zone->name, name);
    zone->positions = (Vec3 *)RS_memAlloc(count * sizeof(Vec3), 0);
    zone->sizes = (SkyZoneSize *)RS_memAlloc(count * sizeof(SkyZoneSize), 0);
    zone->speeds = (float *)RS_memAlloc(count * sizeof(float), 0);
    for (unsigned int i = 0; i < zone->count; i++)
        RS_skyZoneResetCloud(zone, i, 1);
}

// Frees what a zone of drifting clouds has.
void RS_skyZoneFree(SKYzone *zone)
{
    RS_textureCacheRemoveTexture(&zone->color_texture);
    RS_textureCacheRemoveTexture(&zone->alpha_texture);
    RS_memFree(zone->positions);
    RS_memFree(zone->speeds);
    RS_memFree(zone->sizes);
}

// Takes the settings of a zone of drifting clouds from the registry, from the folder with the name of its texture.
void RS_skyZoneLoadParams(SKYzone *zone)
{
    char path[256];

    sprintf(path, "%s/%s", sky_registry_folder, zone->name);
    RegistryKey *key = RS_regFind(level_registry, path);

    if (key) {
        RS_regGetFloat(key, "Height", &zone->height);
        RS_regGetFloat(key, "Height Variance", &zone->height_variance);
        RS_regGetFloat(key, "Speed", &zone->speed);
        RS_regGetBool(key, "Draw Behind Layers", &zone->draw_behind_layers);
    }
}

// Gives one of the drifting clouds of a zone a new height, speed and size at random, and a new place as well if moves is not 0.
void RS_skyZoneResetCloud(SKYzone *zone, int index, int moves)
{
    zone->positions[index].u.values[1] = zone->height + zone->height_variance * RS_randFloat();
    zone->speeds[index] = sky_cloud_least_speed + sky_cloud_speed_random * RS_randFloat();
    zone->sizes[index].width = sky_cloud_least_size + sky_cloud_size_random * RS_randFloat();
    zone->sizes[index].length = sky_cloud_least_size + sky_cloud_size_random * RS_randFloat();

    if (moves) {
        zone->positions[index].u.values[0] = zone->range * (RS_randFloat() * 2.0f - 1.0f);
        zone->positions[index].u.values[2] = zone->range * (RS_randFloat() * 2.0f - 1.0f);
    }
}

// Makes a light set for parts of the sky, with two lights from two directions. Without a second color the second light is black.
void RS_skyLightInit(SkyLight *light, const Color *ambient_color, const Color *directional_color, const char *name, float pitch, float yaw,
    int overbright, const Color *directional2_color, float pitch2, float yaw2)
{
    LightSetOptions options;

    RS_gsysStrcpy(light->name, name ? name : "sky_light");
    RS_memClear(&options, sizeof(options));
    options.flags = overbright ? LIGHT_SET_OVERBRIGHT : 0;
    *(Color *)&options.ambient_color = light->ambient_color = *ambient_color;
    light->directional_color = *directional_color;
    if (directional2_color)
        light->directional2_color = *directional2_color;
    else
        light->directional2_color.r = light->directional2_color.g = light->directional2_color.b = light->directional2_color.a = 0;
    light->overbright = overbright;
    light->light_set = RS_lightSetCreate(name ? name : "sky_light", &options);
    RS_skyLightSetAngles(light, pitch, yaw);
    RS_skyLightSetSecondAngles(light, pitch2, yaw2);
}

// Removes the light set of a light of the sky.
void RS_skyLightFree(SkyLight *light)
{
    RS_lightSetFree(light->light_set);
}

// Turns both directions of a light of the sky on, for the parts of the sky that use its light set.
void RS_skyLightApply(SkyLight *light, int mode)
{
    if (mode == SKY_DRAW_LIGHTS) {
        RS_lightAddDirectional(light->light_set, FRAME_LIGHT_MAIN, (const LightColor *)&light->directional_color, &light->direction, ALL_VIEWS);
        RS_lightAddDirectional(light->light_set, 0, (const LightColor *)&light->directional2_color, &light->direction2, ALL_VIEWS);
    }
}

// Sets where the first light of a light of the sky comes from.
void RS_skyLightSetAngles(SkyLight *light, float pitch, float yaw)
{
    light->directional_angles.x = pitch;
    light->directional_angles.y = yaw;
    RS_lightAnglesToDirection(&light->direction, &light->directional_angles);
}

// Sets where the second light of a light of the sky comes from.
void RS_skyLightSetSecondAngles(SkyLight *light, float pitch, float yaw)
{
    light->directional2_angles.x = pitch;
    light->directional2_angles.y = yaw;
    RS_lightAnglesToDirection(&light->direction2, &light->directional2_angles);
}

// Frees the textures of the beams of sunlight.
void RS_raysOfGodFree(RaysOfGod *rays)
{
    for (unsigned int i = 0; i < RAY_OF_GOD_TEXTURES; i++)
        RS_textureFree(&rays->textures[i]);
}

// Lets all beams of sunlight start again.
void RS_raysOfGodRestart(RaysOfGod *rays)
{
    for (unsigned int i = 0; i < RAYS_OF_GOD_COUNT; i++) {
        RayOfGod *ray = &rays->rays[i];

        ray->state = RAY_OF_GOD_NEW;
        ray->time_left = 0.0f;
        ray->fade = 0.0f;
        ray->drift.RS_clear();
    }
}

// Takes the textures of the bolts out of the cache. Those of their tops and of the halos stay in it.
void RS_lightningFree(Lightning *lightning)
{
    for (unsigned int i = 0; i < lightning->texture_count; i++)
        RS_textureCacheRemoveTexture(&lightning->textures[i]);
    RS_textureCacheRemoveTexture(RS_materialGetTexture(&lightning->material, 0));
    RS_textureCacheRemoveTexture(RS_materialGetTexture(&lightning->material, 1));
}

// Says whether the lightning is drawn. RS_lightningInit turns it on.
void RS_lightningSetOn(unsigned char is_on)
{
    is_lightning_on = is_on;
}

// Loads the texture of the wisps of cloud. RS_fluffSpawn adds to the last ones that were set up. Without a texture there are none.
void RS_fluffInit(SkyFluff *fluff, const char *texture_name)
{
    TextureFile *file = RS_textureFind(texture_name, 0);

    if (file) {
        RS_textureInitFromFile(&fluff->texture, 0, file, 0, 0, 0.0f);
        fluff->places = RS_placeListCreate(MAX_SKY_FLUFF);
        current_fluff = fluff;
    } else {
        fluff->places = 0;
        current_fluff = 0;
    }

    for (unsigned int i = 0; i < SKY_VIEWS; i++)
        fluff->fade[i] = 1.0f;
}

// Frees what the wisps of cloud have.
void RS_fluffFree(SkyFluff *fluff)
{
    if (fluff->places) {
        RS_textureCacheRemoveTexture(&fluff->texture);
        RS_placeListDestroy(fluff->places);
    }
    current_fluff = 0;
}

// Moves all wisps of cloud for one frame and removes those that are over.
void RS_fluffUpdate(SkyFluff *fluff, float seconds)
{
    if (fluff->places) {
        int place = RS_placeListFirst(fluff->places);

        while (place != NO_INDEX) {
            int next = RS_placeListNext(fluff->places, place);

            if (!RS_fluffUpdateParticle(&fluff->particles[place], seconds))
                RS_placeListGiveBack(fluff->places, place);
            place = next;
        }
    }
}

// Adds a wisp of cloud that comes towards a view, if there is room for one.
void RS_fluffSpawn(int view, const Color *color, const float *density)
{
    SkyFluff *fluff = current_fluff;

    if (fluff && fluff->places) {
        int place = RS_placeListTake(fluff->places);

        if (place != NO_INDEX)
            RS_fluffInitParticle(&fluff->particles[place], view, color, density);
    }
}

// Makes a sky that only has stars.
SKYstars *RS_skyStarsCreate(int type)
{
    SKYstars *sky = new SKYstars(type);
    RS_skyStarsInit(sky);
    return sky;
}

void SKYstars::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Sets up a sky that only has stars.
void RS_skyStarsInit(SKYbasic *sky)
{
    RS_skySetUp(sky, "gfxSkyStars");
}

// Makes the sky with the turning stars.
SKYrotatingStars *RS_skyRotatingStarsCreate(int type)
{
    SKYrotatingStars *sky = new SKYrotatingStars(type);
    RS_skyRotatingStarsInit(sky);
    return sky;
}

void SKYrotatingStars::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Updates the sky with the turning stars (SKYrotatingStars) for one frame: the stars turn, and then comes what all skies share.
void SKYrotatingStars::RS_update()
{
    RS_skyRotatingStarsTurn(this);
    RS_skyUpdate(this);
}

// Lets the rotating stars turn in another direction and at another speed, reached little by little in the given time.
void RS_skyRotatingStarsTurnTowards(SKYrotatingStars *stars, float direction_x, float direction_y, float speed, float time)
{
    RS_starsTurnTowards(stars, direction_x, direction_y, speed, time);
}
