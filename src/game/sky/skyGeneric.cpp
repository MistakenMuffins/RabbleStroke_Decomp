// The class SKYgeneric.

class type_info;
#pragma implementation "SKYgeneric"

#include "cutscene/cutscene.h"
#include "globals.h"
#include "graphics/image.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "models/model.h"
#include "sky/lightning.h"
#include "sky/sky.h"
#include "stdlib.h"

// Makes the sky as l3d_obj says, or as the first sky in the level's data if that is 0. Returns 0 if there is none.
SKYgeneric *RS_skyCreate(L3Dobject *l3d_obj, const char *name)
{
    if (!l3d_obj)
        l3d_obj = RS_l3dFromHandle(RS_l3dFindByClass(L3D_CLASS_SKY, 0));
    if (!l3d_obj)
        return 0;

    SKYgeneric *sky = new SKYgeneric(15);
    if (name)
        RS_skySetRegistryFolder(sky, name);
    RS_skyGenericInit(sky, l3d_obj);
    return sky;
}

// Removes the sky that the level's data describes, with everything that RS_skyGenericInit has made for it.
void SKYgeneric::RS_delete()
{
    RS_skyFree(this);
    for (unsigned int i = 0; i < dome_count; i++)
        delete domes[i];
    if (layer_count)
        delete[] own_layers;
    if (zone_count)
        delete[] own_zones;
    if (lightning)
        delete lightning;
    delete rays_of_god;
    delete this;
}

// Sets up a sky that is described by its models: they all have the name from the level data, with a number, "_layer_1" and so on. As many are used as there
// are.
void RS_skyGenericInit(SKYgeneric *sky, L3Dobject *l3d_obj)
{
    char name[256];
    unsigned int i;

    sky->l3d_obj = l3d_obj;
    sky->time = 0.0f;
    RS_skyGenericFindDomeModel(sky, name, 0, 0);
    RS_skyInitMainDome(sky, name);

    for (i = 0; i < 2; i++)
        RS_skyAddLight(sky, &sky->own_lights[i], &sky_generic_ambient_color, &sky_generic_directional_color, sky_generic_light_names[i], 168.5f, 290.0f, 0, 0, 0.0f, 0.0f);
    SKYobject *main_dome = &sky->main_dome;
    main_dome->light_set = sky->own_lights[0].light_set;
    main_dome->use_extra_light = 0;

    for (sky->dome_count = 0; sky->dome_count < 4 && RS_skyGenericFindDomeModel(sky, name, sky->dome_count + 1, 0); sky->dome_count++)
        ;
    if (sky->dome_count) {
        for (i = 0; i < sky->dome_count; i++) {
            int is_animated;

            RS_skyGenericFindDomeModel(sky, name, i + 1, &is_animated);
            if (!is_animated)
                sky->domes[i] = new SKYobject;
            else
                sky->domes[i] = new SKYanimatedObject(animated_sky_model_names);
            RS_skyAddDomeObject(sky, sky->domes[i], name, SKY_OBJECT_CLOUD, 0);
            sky->domes[i]->use_extra_light = 0;
            sky->domes[i]->RS_loadParams();
            sky->domes[i]->light_set = (&sky->own_lights[sky->domes[i]->extra_light_index])->light_set;
        }
    }

    for (sky->layer_count = 0; sky->layer_count < 4 && RS_skyGenericFindLayerModel(sky, name, sky->layer_count); sky->layer_count++)
        ;
    if (sky->layer_count) {
        sky->own_layers = new SkyLayer[sky->layer_count];
        for (i = 0; i < sky->layer_count; i++) {
            RS_skyGenericFindLayerModel(sky, name, i);
            RS_skyAddLayer(sky, &sky->own_layers[i], name, 500.0f - i * 50.0f, 24.0f, 12.0f, i * 0.1f + 2.0f, 25000.0f, 0, 0, 0, 0);
        }
    }

    if (RS_skyGenericFindHorizonBandModel(sky, name))
        RS_skySetHorizonBand(sky, 1, name, 1.0f, 0.0f);

    for (sky->zone_count = 0; sky->zone_count < 4 && RS_skyGenericFindZoneModel(sky, name, sky->zone_count); sky->zone_count++)
        ;
    if (sky->zone_count) {
        sky->own_zones = new SKYzone[sky->zone_count];
        for (i = 0; i < sky->zone_count; i++) {
            RS_skyGenericFindZoneModel(sky, name, i);
            RS_skyAddZone(sky, &sky->own_zones[i], name, 900.0f, 200.0f, 1.0f, 16, 0);
        }
    }

    if (RS_textureFind("lightningHalo", 0)) {
        sky->lightning = new Lightning;
        RS_skyAddLightning(sky, sky->lightning, "lightning", sky->layer_count ? sky->own_layers : 0);
    } else {
        sky->lightning = 0;
    }

    if (RS_textureFind("rayOfGodSpot", 0)) {
        sky->rays_of_god = new RaysOfGod;
        RS_skyAddRaysOfGod(sky, sky->rays_of_god, "rays");
    } else {
        sky->rays_of_god = 0;
    }

    RS_skyLoadParams(sky);
}

// For level data that stands for something else than an object: RS_skyCreate makes the sky from it. The flag keeps it out of the lists of objects that wait or
// are too far away. Returns 0, for no object.
int SKYgeneric::RS_load(L3Dobject *l3d_obj)
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common)
        common->flags |= L3D_COMMON_NEVER_FAR;
    return 0;
}

// Updates a sky that is described by its models: the four values of its animated parts go from 0 to 1 again and again, once in 14 minutes.
void SKYgeneric::RS_update()
{
    time += frame_seconds * 0.0012f;
    float value = RS_remainder(time, 1.0f);

    for (int i = 0; i < dome_count; i++) {
        SKYanimatedObject *dome = dynamic_cast<SKYanimatedObject *>(domes[i]);

        if (dome) {
            for (int part = 0; part < 4; part++)
                RS_skyAnimatedObjectSetPart(dome, part, value);
        }
    }
    RS_skyUpdate(this);
}

// Draws the sky: nothing more than what all skies do. Several kinds of skies have one like this.
void SKYgeneric::RS_draw(int mode)
{
    SKYbasic::RS_draw(mode);
}

// Writes the name of the model for a part of a sky and returns whether that model is loaded. The first part is main_dome, which has to be there.
int RS_skyGenericFindDomeModel(SKYgeneric *sky, char *result, int index, int *is_animated)
{
    L3Dcommon *common = sky->l3d_obj->RS_getCommon();

    if (is_animated)
        *is_animated = 0;
    if (index == 0) {
        RS_gsysStrcpy(result, common->vrml);
        return 1;
    }

    sprintf(result, "%s_%ld", common->vrml, index);
    if (RS_modelIsLoaded(result)) {
        if (is_animated) {
            // It is animated if there is an animation with its name.
            char animation_name[128];
            sprintf(animation_name, "%s_an", result);
            if (RS_textureFind(animation_name, 0))
                *is_animated = 1;
        }
        return 1;
    }
    return 0;
}

// Writes the name of the model for one of a sky's layers and returns whether that model is loaded.
int RS_skyGenericFindLayerModel(SKYgeneric *sky, char *result, int index)
{
    sprintf(result, "%s_layer_%ld", sky->l3d_obj->RS_getCommon()->vrml, index + 1);
    if (RS_modelIsLoaded(result))
        return 1;
    return 0;
}

// Writes the name of the model for the band around the horizon and returns whether that model is loaded.
int RS_skyGenericFindHorizonBandModel(SKYgeneric *sky, char *result)
{
    sprintf(result, "%s_horizonband", sky->l3d_obj->RS_getCommon()->vrml);
    if (RS_modelIsLoaded(result))
        return 1;
    return 0;
}

// Writes the name of the model for one of a sky's zones and returns whether that model is loaded.
int RS_skyGenericFindZoneModel(SKYgeneric *sky, char *result, int index)
{
    sprintf(result, "%s_zone_%ld", sky->l3d_obj->RS_getCommon()->vrml, index + 1);
    if (RS_modelIsLoaded(result))
        return 1;
    return 0;
}
