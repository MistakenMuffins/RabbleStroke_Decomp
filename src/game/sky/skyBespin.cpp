// The classes SKYbespin and SKYbespinClouds.

class type_info;
#pragma implementation "SKYbespin"
#pragma implementation "SKYbespinClouds"

#include "globals.h"
#include "graphics/view.h"
#include "math_asm.h"
#include "shading/layered_fog.h"
#include "sky/sky.h"

// Sets up the sky of Bespin: the dome, which turns, two rings of clouds at the horizon and a layer of clouds above.
void RS_skyBespinInit(SKYbespin *sky)
{
    RS_skyInitMainDome(sky, "BespinSky");
    SKYobject *dome = &sky->main_dome;
    RS_skyObjectSetModelFlags(dome, 128);
    dome->RS_setScale(64.0f, 54.8f, 64.0f);
    dome->RS_setOffset(0.0f, -1307.0f, 0.0f);
    dome->auto_rotate = 1.22f;

    RS_skyAddDomeObject(sky, &sky->outer_clouds, "BespinHorizonCloudsOuter", SKY_OBJECT_CLOUD, 0);
    RS_skyAddDomeObject(sky, &sky->inner_clouds, "BespinHorizonCloudsInner", SKY_OBJECT_CLOUD, 0);
    sky->outer_clouds.RS_setPositionScale(1.0f, 0.998f, 1.0f);
    sky->inner_clouds.RS_setPositionScale(1.0f, 0.998f, 1.0f);
    sky->outer_clouds.RS_setScale(1.4f, 1.0f, 1.4f);
    sky->inner_clouds.RS_setScale(1.4f, 1.0f, 1.4f);

    SkyLayer *layer = &sky->upper_clouds;
    RS_skyAddLayer(sky, layer, "bespinCloudUpper", 2400.0f, 24.0f, 12.0f, 4.0f, 25000.0f, 140, 0, 0, 0);
    layer->near_ratio = 0.0f;
    layer->make_fluff = 1;
    layer->is_doubled = 1;
    layer->double_speed = 1.4f;
    layer->far_ratio = 0.475f;
    sky->layered_fog_enable = 1;
}

// Sets up the sky of Bespin between the clouds: two rings of clouds at the horizon, a layer of clouds above and one below, and the city far away if
// has_city is not 0. height: BESPIN_BETWEEN_CLOUDS or, with other models and the layers much farther apart, BESPIN_UNDER_CITY.
void RS_skyBespinCloudsInit(SKYbespinClouds *sky, int height, int has_city)
{
    if (height == BESPIN_UNDER_CITY) {
        RS_skyInitMainDome(sky, "BespinUnderCity");
        RS_skyAddDomeObject(sky, &sky->outer_clouds, "BespinUnderCityCloudsOuter", SKY_OBJECT_CLOUD, 0);
        RS_skyAddDomeObject(sky, &sky->inner_clouds, "BespinUnderCityCloudsInner", SKY_OBJECT_CLOUD, 0);
        sky->layers_at_far_z = 1;
    } else {
        RS_skyInitMainDome(sky, "BespinSkyClouds");
        RS_skyAddDomeObject(sky, &sky->outer_clouds, "BespinHorizonCloudsOuter", SKY_OBJECT_CLOUD, 0);
        RS_skyAddDomeObject(sky, &sky->inner_clouds, "BespinHorizonCloudsInner", SKY_OBJECT_CLOUD, 0);
    }

    sky->layered_fog_enable = 1;
    SKYobject *dome = &sky->main_dome;
    RS_skyObjectSetModelFlags(dome, 128);
    sky->outer_clouds.RS_setPositionScale(1.0f, 0.998f, 1.0f);
    sky->inner_clouds.RS_setPositionScale(1.0f, 0.998f, 1.0f);
    sky->outer_clouds.RS_setScale(1.4f, 1.0f, 1.4f);
    sky->inner_clouds.RS_setScale(1.4f, 1.0f, 1.4f);

    if (has_city) {
        RS_skyAddDomeObject(sky, &sky->city, "BespinCityVista", SKY_OBJECT_BESPINCITYVISTA, 0);
        sky->city.RS_setPositionScale(1.0f, 0.998f, 1.0f);
        Material *material = RS_modelInstanceGetMaterials(sky->city.model)->materials;
        material->flags |= MATERIAL_BLENDED_ALPHA_TESTED;
    }

    switch (height) {
    case BESPIN_BETWEEN_CLOUDS: {
        SkyLayer *upper_clouds = &sky->upper_clouds;
        SkyLayer *lower_clouds = &sky->lower_clouds;

        dome->RS_setScale(64.0f, 64.0f, 64.0f);
        RS_skyAddLayer(sky, upper_clouds, "bespinCloudUpper", 1500.0f, 23.0f, 12.0f, 1.5f, 25000.0f, 140, 0, 0, 0);
        RS_skyAddLayer(sky, lower_clouds, "bespinCloudLower", -1500.0f, 26.0f, 12.0f, 1.5f, 25000.0f, 70, 1, 0, 0);
        upper_clouds->near_ratio = 0.0f;
        upper_clouds->far_ratio = 0.125f;
        lower_clouds->near_ratio = 0.0f;
        lower_clouds->far_ratio = 0.125f;
        upper_clouds->make_fluff = 1;
        lower_clouds->make_fluff = 1;
        break;
    }
    case BESPIN_UNDER_CITY: {
        SkyLayer *upper_clouds = &sky->upper_clouds;
        SkyLayer *lower_clouds = &sky->lower_clouds;

        dome->RS_setScale(160.0f, 160.0f, 160.0f);
        RS_skySetParallax(sky, 1, -6.5f, -16.9f, -2000.0f, -10000.0f);
        dome->RS_setPositionScale(1.0f, 0.8f, 1.0f);
        dome->RS_setOffset(0.0f, -1500.0f, 0.0f);
        RS_skyAddLayer(sky, upper_clouds, "bespinCloudUpper", 2000.0f, 4.8f, 3.0f, 1.5f, 44000.0f, 140, 0, 0, 0);
        RS_skyAddLayer(sky, lower_clouds, "bespinCloudLower", -13500.0f, 4.0f, 3.0f, 1.5f, 44000.0f, 70, 1, 0, 0);
        upper_clouds->near_ratio = 0.0f;
        upper_clouds->far_ratio = 0.425f;
        lower_clouds->near_ratio = 0.0f;
        lower_clouds->far_ratio = 0.425f;
        break;
    }
    }

    SkyLayer *upper_clouds = &sky->upper_clouds;
    SkyLayer *lower_clouds = &sky->lower_clouds;
    upper_clouds->is_doubled = 1;
    upper_clouds->double_speed = 1.4f;
    lower_clouds->is_doubled = 1;
    lower_clouds->double_speed = 1.4f;
}

SKYbespin *RS_skyBespinCreate(int type)
{
    SKYbespin *sky = new SKYbespin(type);
    RS_skyBespinInit(sky);
    return sky;
}

void SKYbespin::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Updates the sky of Bespin for one frame: what all skies share, and the two rings of clouds at the horizon, which turn by 0.63 (the outer one) and 0.24
// degrees per second.
void SKYbespin::RS_update()
{
    RS_skyUpdate(this);

    SKYobject *outer = &outer_clouds;
    outer->RS_setRotation(0.0f, RS_remainder(outer_clouds.rotation_1.u.values[1] + frame_seconds * 0.63f, 360.0f), 0.0f);

    SKYobject *inner = &inner_clouds;
    inner->RS_setRotation(0.0f, RS_remainder(inner_clouds.rotation_1.u.values[1] + frame_seconds * 0.24f, 360.0f), 0.0f);
}

// Draws the sky of Bespin. The deeper the camera is in the layered fog, the less one sees of the clouds: the layer above disappears, the rings at the horizon
// keep at least a tenth.
void SKYbespin::RS_draw(int mode)
{
    float inside = current_layered_fog->inside[current_view_number];

    upper_clouds.tint.a = (unsigned char)((1.0f - inside) * 255.0f);

    inside = RS_min(inside, 0.9f);
    unsigned char alpha = (unsigned char)((1.0f - inside) * 255.0f);
    outer_clouds.tint.a = alpha;
    inner_clouds.tint.a = alpha;

    SKYbasic::RS_draw(mode);
}

// Creates the sky of Bespin between the clouds and sets it up.
SKYbespinClouds *RS_skyBespinCloudsCreate(int type, int height, int has_city)
{
    SKYbespinClouds *sky = new SKYbespinClouds(type);
    RS_skyBespinCloudsInit(sky, height, has_city);
    return sky;
}

void SKYbespinClouds::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Updates the sky of Bespin between the clouds for one frame, exactly as SKYbespin::RS_update does.
void SKYbespinClouds::RS_update()
{
    RS_skyUpdate(this);

    SKYobject *outer = &outer_clouds;
    outer->RS_setRotation(0.0f, RS_remainder(outer_clouds.rotation_1.u.values[1] + frame_seconds * 0.63f, 360.0f), 0.0f);

    SKYobject *inner = &inner_clouds;
    inner->RS_setRotation(0.0f, RS_remainder(inner_clouds.rotation_1.u.values[1] + frame_seconds * 0.24f, 360.0f), 0.0f);
}

// Draws the sky of Bespin between the clouds. The deeper the camera is in the layered fog, the less one sees of its parts: the two layers of clouds
// disappear, the city keeps at least a 40th and the rings at the horizon a tenth.
void SKYbespinClouds::RS_draw(int mode)
{
    float inside = current_layered_fog->inside[current_view_number];

    unsigned char alpha = (unsigned char)((1.0f - inside) * 255.0f);
    upper_clouds.tint.a = alpha;
    lower_clouds.tint.a = alpha;

    inside = RS_min(inside, 0.975f);
    city.tint.a = (unsigned char)((1.0f - inside) * 255.0f);

    inside = RS_min(inside, 0.9f);
    alpha = (unsigned char)((1.0f - inside) * 255.0f);
    outer_clouds.tint.a = alpha;
    inner_clouds.tint.a = alpha;

    SKYbasic::RS_draw(mode);
}
