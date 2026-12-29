// The classes SKYprefsbeltDay and SKYprefsbeltNight.

class type_info;
#pragma implementation "SKYprefsbeltDay"
#pragma implementation "SKYprefsbeltNight"

#include "globals.h"
#include "models/model_queue.h"
#include "sky/sky.h"

// Sets up the sky of Prefsbelt by day: three rings of clouds, a layer of clouds and a band around the horizon. cloud_height: of the layer; -1: the usual 1500.
void RS_skyPrefsbeltDayInit(SKYprefsbeltDay *sky, float cloud_height)
{
    RS_skyInitMainDome(sky, "PrefsbeltDaySky");
    RS_skyAddDomeObject(sky, &sky->inner_clouds, "PrefsbeltDayCloudsInner", SKY_OBJECT_CLOUD, 0);
    RS_skyAddDomeObject(sky, &sky->middle_clouds, "PrefsbeltDayCloudsMiddle", SKY_OBJECT_CLOUD, 0);
    RS_skyAddDomeObject(sky, &sky->outer_clouds, "PrefsbeltDayCloudsOuter", SKY_OBJECT_CLOUD, 0);
    sky->inner_clouds.RS_setPositionScale(1.0f, 0.975f, 1.0f);
    sky->middle_clouds.RS_setPositionScale(1.0f, 0.975f, 1.0f);
    sky->outer_clouds.RS_setPositionScale(1.0f, 0.975f, 1.0f);

    if (cloud_height == -1.0f)
        cloud_height = 1500.0f;

    SkyLayer *clouds = &sky->clouds;
    RS_skyAddLayer(sky, clouds, "academyCloudUpper", cloud_height, 8.0f, 12.0f, 0.9f, 8800.0f, 140, 0, 0, 0);
    clouds->is_doubled = 1;
    clouds->double_speed = 1.4f;
    clouds->near_ratio = 0.0f;
    clouds->far_ratio = 0.5f;
    RS_skySetHorizonBand(sky, 1, "PrefsbeltDaySky_horizonband", -1.842f, 0.472f);
}

// Updates the sky of Prefsbelt by day for one frame: the three rings of clouds turn, the outer one the fastest.
// BUG: RS_skyUpdate is not called. All other skies but SKYyavinSurface do that here, and nothing else does it for them. This sky has no
// zones of clouds and no lightning, so little is missing: "autoRotate" and "makefluff" in the settings do nothing.
void SKYprefsbeltDay::RS_update()
{
    SKYobject *outer = &outer_clouds;
    SKYobject *middle = &middle_clouds;
    SKYobject *inner = &inner_clouds;
    outer->RS_setRotation(0.0f, RS_remainder(outer_clouds.rotation_1.u.values[1] + frame_seconds * 0.63f, 360.0f), 0.0f);
    middle->RS_setRotation(0.0f, RS_remainder(middle_clouds.rotation_1.u.values[1] + frame_seconds * 0.41f, 360.0f), 0.0f);
    inner->RS_setRotation(0.0f, RS_remainder(inner_clouds.rotation_1.u.values[1] + frame_seconds * 0.24f, 360.0f), 0.0f);
}

SKYprefsbeltDay *RS_skyPrefsbeltDayCreate(int type, float cloud_height)
{
    SKYprefsbeltDay *sky = new SKYprefsbeltDay(type);
    RS_skyPrefsbeltDayInit(sky, cloud_height);
    return sky;
}

void SKYprefsbeltDay::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

SKYprefsbeltNight *RS_skyPrefsbeltNightCreate(int type)
{
    SKYprefsbeltNight *sky = new SKYprefsbeltNight(type);
    RS_skyPrefsbeltNightInit(sky);
    return sky;
}

void SKYprefsbeltNight::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Sets up the sky of Prefsbelt at night.
void RS_skyPrefsbeltNightInit(SKYprefsbeltNight *sky)
{
    // BUG: this has no effect, because RS_skyInitMainDome sets the parallax back to 0. So the parts don't move up and down with the camera unless
    // the settings in the registry say so.
    RS_skySetParallax(sky, 1, 59.0f, -10.0f, 1500.0f, 0.0f);
    RS_skyInitMainDome(sky, "PrefsbeltSky");
    RS_skyAddDomeObject(sky, &sky->atmosphere, "PrefsbeltAtmosphere", SKY_OBJECT_ATMOSPHERE, 0);
    sky->main_dome.RS_setScale(4.0f, 4.0f, 4.0f);
    sky->atmosphere.RS_setScale(4.0f, 4.0f, 4.0f);
}
