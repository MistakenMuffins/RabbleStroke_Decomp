// The classes SKYkothlis and SKYkothlisSurface.

class type_info;
#pragma implementation "SKYkothlis"
#pragma implementation "SKYkothlisSurface"

#include "globals.h"
#include "sky/sky.h"

SKYkothlis *RS_skyKothlisCreate(int type)
{
    SKYkothlis *sky = new SKYkothlis(type);
    RS_skyKothlisInit(sky);
    return sky;
}

void SKYkothlis::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Sets up the sky of the space around Kothlis.
void RS_skyKothlisInit(SKYkothlis *sky)
{
    RS_skyInitMainDome(sky, "KothlisSky");
    RS_skyAddDomeObject(sky, &sky->planets, "KothlisPlanets", SKY_OBJECT_PLANET, 0);
}

SKYkothlisSurface *RS_skyKothlisSurfaceCreate(int type)
{
    SKYkothlisSurface *sky = new SKYkothlisSurface(type);
    RS_skyKothlisSurfaceInit(sky);
    return sky;
}

void SKYkothlisSurface::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Sets up the sky of Kothlis: a ring of clouds, two zones of drifting ones and a band around the horizon.
void RS_skyKothlisSurfaceInit(SKYkothlisSurface *sky)
{
    RS_skyInitMainDome(sky, "KothlisSurfaceSky");
    RS_skyAddDomeObject(sky, &sky->clouds, "KothlisSurfaceClouds", SKY_OBJECT_CLOUD, 0);
    sky->cloud_angle = 0.0f;
    RS_skyAddZone(sky, &sky->zones_of_clouds[0], "cloud0", 900.0f, 200.0f, 1.0f, 16, 0);
    RS_skyAddZone(sky, &sky->zones_of_clouds[1], "cloud1", 1100.0f, 200.0f, 0.9f, 16, 0);
    RS_skySetHorizonBand(sky, 1, "KothlisSurfaceSky_horizonband", -1.842f, 0.472f);
}

// Updates the sky of Kothlis for one frame: the ring of clouds turns.
void SKYkothlisSurface::RS_update()
{
    // In degrees per second.
    static const float cloud_speed = 0.41f;

    RS_skyUpdate(this);
    cloud_angle = RS_remainder(cloud_angle + frame_seconds * cloud_speed, 360.0f);
    clouds.RS_setRotation(0.0f, cloud_angle, 0.0f);
}
