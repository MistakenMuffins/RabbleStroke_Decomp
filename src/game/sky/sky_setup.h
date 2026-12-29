#ifndef SKY_SETUP_H
#define SKY_SETUP_H

#include "sky/sky.h"

// What all skies share when they are set up: no parts yet but the dome (none if dome_name is 0), the settings from the registry, and the wisps of cloud.
inline void RS_skySetUp(SKYbasic *sky, const char *dome_name)
{
    RS_transformReset(&sky->RS_changeTransform());
    sky->RS_applyTransform();
    RS_skySetParallax(sky, 0, 0.0f, 0.0f, 0.0f, 0.0f);

    // A 0 ends each list: all of them are empty.
    sky->objects[0] = 0;
    sky->layers[0] = 0;
    sky->zones[0] = 0;
    sky->lightnings[0] = 0;
    sky->lights[0] = 0;
    sky->suns[0] = 0;
    sky->rays[0] = 0;

    if (dome_name)
        sky->main_dome.RS_init(dome_name, 0, SKY_OBJECT_DOME);
    RS_objectAddType(sky, GRP_SKY);
    RS_skyLoadParams(sky);
    sky->fluff = new SkyFluff;
    RS_fluffInit(sky->fluff, "fluffy");
}

#endif
