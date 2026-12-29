// The class SKYralltiirSurface.

class type_info;
#pragma implementation "SKYralltiirSurface"

#include "sky/sky.h"

SKYralltiirSurface *RS_skyRalltiirSurfaceCreate(int type)
{
    SKYralltiirSurface *sky = new SKYralltiirSurface(type);
    RS_skyRalltiirSurfaceInit(sky);
    return sky;
}

void SKYralltiirSurface::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Sets up the sky of Ralltiir.
void RS_skyRalltiirSurfaceInit(SKYbasic *sky)
{
    RS_skyInitMainDome(sky, "RalltirSurfaceSky");
}
