// The classes SKYison and SKYison02.

class type_info;
#pragma implementation "SKYison"
#pragma implementation "SKYison02"

#include "sky/sky.h"

SKYison *RS_skyIsonCreate(int type)
{
    SKYison *sky = new SKYison(type);
    RS_skyIsonInit(sky);
    return sky;
}

void SKYison::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Sets up the sky of the Ison Corridor.
void RS_skyIsonInit(SKYison *sky)
{
    RS_skyInitMainDome(sky, "IsonSky");
    RS_skyAddDomeObject(sky, &sky->nebula, "IsonNebula", SKY_OBJECT_NEBULA, 0);
}

SKYison02 *RS_skyIson02Create(int type)
{
    SKYison02 *sky = new SKYison02(type);
    RS_skyIson02Init(sky);
    return sky;
}

void SKYison02::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Sets up the second sky of the Ison Corridor.
void RS_skyIson02Init(SKYison02 *sky)
{
    RS_skyInitMainDome(sky, "IsonSky2");
    RS_skyAddDomeObject(sky, &sky->nebula, "IsonNebula2", SKY_OBJECT_NEBULA, 0);
}
