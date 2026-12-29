// The class SKYendorSpace.

class type_info;
#pragma implementation "SKYendorSpace"

#include "globals.h"
#include "sky/sky.h"

// Sets up the sky of the space around Endor, with the ships of the rebels far away if has_rebels is not 0. The moon of Endor consists of three models.
void RS_skyEndorSpaceInit(SKYendorSpace *sky, int has_rebels)
{
    RS_skyInitMainDome(sky, "EndorSpaceSky");
    sky->cloud_angle = 0.0f;
    RS_skyAddLight(sky, &sky->light, &endor_space_ambient_color, &endor_space_directional_color, "light", 168.5f, 290.0f, 0, 0, 0.0f, 0.0f);

    RS_skyAddDomeObject(sky, &sky->deathstar, "EndorSpaceDeathstar", SKY_OBJECT_DEATHSTAR, 0);
    sky->deathstar.RS_setRotation(0.0f, 180.0f, 0.0f);
    sky->deathstar.RS_setPositionScale(0.98f, 0.98f, 0.98f);

    if (has_rebels) {
        RS_skyAddDomeObject(sky, &sky->rebels, "EndorSpaceRebels", SKY_OBJECT_SPACESHIPS, 0);
        sky->rebels.RS_setRotation(0.0f, 180.0f, 0.0f);
        sky->rebels.RS_setPositionScale(0.98f, 0.98f, 0.98f);
    }

    RS_skyAddDomeObject(sky, &sky->stratosphere, "EndorSpaceStrat", SKY_OBJECT_PLANET, 0);
    sky->stratosphere.RS_setScale(1.0f, 0.45f, 1.0f);
    sky->stratosphere.RS_setOffset(0.0f, -45.1f, 0.0f);
    sky->stratosphere.RS_setRotation2(0.0f, 0.0f, -8.0f);

    RS_skyAddDomeObject(sky, &sky->endor, "EndorSpace", SKY_OBJECT_PLANET, 0);
    sky->endor.RS_setScale(1.0f, 0.45f, 1.0f);
    sky->endor.RS_setOffset(0.0f, -60.6f, 0.0f);
    sky->endor.RS_setRotation2(0.0f, 0.0f, -10.0f);
    sky->endor.RS_setLightSet(sky->light.light_set);

    RS_skyAddDomeObject(sky, &sky->clouds, "EndorSpaceClouds", SKY_OBJECT_PLANETCLOUDS, 0);
    sky->clouds.RS_setScale(1.0f, 0.45f, 1.0f);
    sky->clouds.RS_setOffset(0.0f, -60.8f, 0.0f);
    sky->clouds.RS_setRotation2(0.0f, 0.0f, -10.0f);
    sky->clouds.RS_setLightSet(sky->light.light_set);

    RS_skyAddDomeObject(sky, &sky->sun, "EndorSpaceSun", SKY_OBJECT_SUN, 0);
    sky->sun.RS_setRotation(0.0f, 180.0f, 0.0f);
}

SKYendorSpace::SKYendorSpace(int type) : SKYbasic(type)
{
}

SKYendorSpace *RS_skyEndorSpaceCreate(int type, int has_rebels)
{
    SKYendorSpace *sky = new SKYendorSpace(type);
    RS_skyEndorSpaceInit(sky, has_rebels);
    return sky;
}

void SKYendorSpace::RS_delete()
{
    RS_skyFree(this);
    delete this;
}

// Updates the sky of the space around Endor for one frame: the clouds of the moon turn by a quarter of a degree per second.
void SKYendorSpace::RS_update()
{
    RS_skyUpdate(this);
    cloud_angle = RS_remainder(cloud_angle + frame_seconds * -0.25f, 360.0f);
    clouds.RS_setRotation(0.0f, cloud_angle, 0.0f);
}
