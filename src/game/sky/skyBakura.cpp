// The class SKYbakuraSpace.

class type_info;
#pragma implementation "SKYbakuraSpace"

#include "sky/sky.h"

SKYbakuraSpace *RS_skyBakuraSpaceCreate(int type)
{
    SKYbakuraSpace *sky = new SKYbakuraSpace(type);
    RS_skyBakuraSpaceInit(sky);
    return sky;
}

void SKYbakuraSpace::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Sets up the sky of the space around Bakura.
void RS_skyBakuraSpaceInit(SKYbakuraSpace *sky)
{
    RS_skyInitMainDome(sky, "BakuraSpaceSky");
    RS_skyAddDomeObject(sky, &sky->planet, "BakuraSpacePlanet", SKY_OBJECT_PLANET, 0);
    RS_skyAddDomeObject(sky, &sky->moon, "BakuraSpaceMoon", SKY_OBJECT_MOON, 0);
    RS_skyAddDomeObject(sky, &sky->ice_moon, "BakuraSpaceIceMoon", SKY_OBJECT_MOON, 0);
}
