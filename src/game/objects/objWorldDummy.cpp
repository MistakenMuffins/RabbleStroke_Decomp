
class type_info;
#pragma implementation "OBJWorldDummy"

#include "asteroids/asteroid_field.h"
#include "levels/level.h"
#include "objects/object.h"
#include "tiles/tile_map.h"

void OBJWorldDummy::RS_delete()
{
    delete this;
}

// Something has hit the world itself: asks all that want to know of it. If nobody has a use for the message, the level shows the effect of a hit.
int OBJWorldDummy::RS_handleMessage(Message *message)
{
    int is_used = 0;

    if (message) {
        for (unsigned int i = 0; i < 4; i++) {
            if (handlers[i])
                is_used = (is_used != 0) | (handlers[i](message) != 0);
        }
        if (!is_used && current_level)
            current_level->RS_playHitEffects(message);
    }
    return -1;
}

extern "C" {

// Lets a function know when something hits the world itself (OBJWorldDummy::RS_handleMessage).
void RS_worldDummyAddHandler(int (*callback)(const Message *message))
{
    for (int i = 0; i < 4; i++) {
        if (world_dummy->handlers[i] == callback)
            return;
    }
    // BUG: it only looks at the first place, so there can never be more than one function.
    for (int i = 0; i < 4; i++) {
        if (!world_dummy->handlers[i])
            world_dummy->handlers[i] = callback;
        return;
    }
}

// Takes a function out of the list of those that get the messages to the landscape (see RS_worldDummyAddHandler, which adds them).
void RS_worldDummyRemoveHandler(int (*callback)(const Message *message))
{
    // BUG: it only looks at the first place, like RS_worldDummyAddHandler.
    for (int i = 0; i < 4; i++) {
        if (world_dummy->handlers[i] == callback)
            world_dummy->handlers[i] = 0;
        return;
    }
}

}

// Creates the object that stands for the world itself, for example as the one who is responsible for damage.
int RS_worldDummyCreate(void)
{
    OBJWorldDummy *dummy = new OBJWorldDummy(GRP_ROCKETS);
    world_dummy = dummy;
    RS_transformReset(&dummy->RS_changeTransform());
    dummy->RS_applyTransform();
    for (unsigned int i = 0; i < 4; i++)
        dummy->handlers[i] = 0;
    RS_collideSetLandscapeObject(world_dummy->handle);
    return 1;
}

// Removes the object that stands for the world itself.
void RS_worldDummyRemove()
{
    if (world_dummy)
        RS_objectRemove(world_dummy);
    world_dummy = 0;
    RS_collideSetLandscapeObject(-1);
}
