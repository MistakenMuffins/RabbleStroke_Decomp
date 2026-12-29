#ifndef DROID_H
#define DROID_H

// What the droids that drive around share. The classes are in character.h.

#include "ai/ai_collision.h"
#include "characters/character.h"
#include "audio/events.h"

// Puts a new droid into the lists for AI collisions, with a radius of 0.2.
inline void RS_droidInit(OBJdroid *droid)
{
    RS_transformReset(&droid->RS_changeTransform());
    RS_aiCollisionAdd(&droid->nearby, &droid->transform.position, 0.2f, droid, 0);
    droid->RS_applyTransform();
}

// Sets up a mouse bot, without its AI.
inline void RS_mouseBotInit(OBJdroidMouseBot *droid)
{
    RS_droidInit(droid);
    droid->RS_setSoundOn(1);
    droid->last_speed = 0.0f;
}

// Updates a mouse bot for one frame, without its AI: its sound starts and stops when it does.
inline void RS_mouseBotUpdate(OBJdroidMouseBot *droid)
{
    const Transform &place = droid->transform;

    RS_aiCollisionMove(&droid->nearby, &place);
    float speed = place.speed;
    if (speed != 0.0f) {
        if (droid->last_speed == 0.0f)
            RS_eventTurnOnAtObject(*droid, "mousebot_moving");
    } else if (droid->last_speed != 0.0f) {
        RS_eventTurnOffAtObject(*droid, "mousebot_moving");
    }
    droid->last_speed = speed;
}

// The same for a droid of the R units, whose model has parts that move.
inline void RS_droidRUnitUpdate(OBJdroidRUnit *droid)
{
    const Transform &place = droid->transform;

    RS_aiCollisionMove(&droid->nearby, &place);
    RS_simaUpdateModel(*droid);
    float speed = place.speed;
    if (speed != 0.0f) {
        if (droid->last_speed == 0.0f)
            RS_eventTurnOnAtObject(*droid, "rx_droid_moving");
    } else if (droid->last_speed != 0.0f) {
        RS_eventTurnOffAtObject(*droid, "rx_droid_moving");
    }
    droid->last_speed = speed;
}

#endif
