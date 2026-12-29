// The class SKYendor.

class type_info;
#pragma implementation "SKYendor"

#include "globals.h"
#include "sky/sky.h"

SKYendor *RS_skyEndorCreate(int type)
{
    SKYendor *sky = new SKYendor(type);
    RS_skyEndorInit(sky);
    return sky;
}

void SKYendor::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Sets up the sky of Endor. How far it moves up and down with the camera depends on whether the level has a landscape.
void RS_skyEndorInit(SKYbasic *sky)
{
    RS_skyInitMainDome(sky, "EndorSky");
    if (current_game->has_no_landscape != 1)
        RS_skySetParallax(sky, 1, 21.0f, 8.0f, 0.0f, 40.0f);
    else
        RS_skySetParallax(sky, 1, 20.0f, 16.8f, 20.7f, 51.0f);
}
