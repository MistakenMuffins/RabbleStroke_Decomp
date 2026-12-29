// The classes OBJdagobahBird and OBJdagobahBirdAI.

class type_info;
#pragma implementation "OBJdagobahBird"
#pragma implementation "OBJdagobahBirdAI"

#include "animation/animation.h"
#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "objects/object.h"

extern const AnimationSet dagobah_bird_animations;
extern const char *const dagobah_bird_animation_names[];

// Loads the animation of a bird of Dagobah, the one for flying, and starts its sound.
void OBJdagobahBird::RS_init()
{
    RS_astLoadAnimations(*this, 46, &dagobah_bird_animations, "dagobahBird", dagobah_bird_animation_names, dagobah_bird_animations.name_count, 0);
    RS_astSetEventCallback(*this, RS_dagobahBirdOnAnimEvent);
    RS_setSoundOn(1);
}

void OBJdagobahBird::RS_free()
{
    RS_setSoundOn(0);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

void OBJdagobahBird::RS_update()
{
    RS_astUpdate(*this);
}

// Starts or stops the sound of a bird of Dagobah.
void OBJdagobahBird::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, "dagobah_bird_engine");
    else
        RS_eventTurnOffAtObject(*this, "dagobah_bird_engine");
}

// The animation of a bird of Dagobah has come to an event: it flaps its wings.
void RS_dagobahBirdOnAnimEvent(AnimEvent *event)
{
    OBJdagobahBird *bird = static_cast<OBJdagobahBird *>(event->player->handler);

    RS_eventPlayAtObject(*bird, "dagobah_bird_flap");
}

OBJdagobahBirdAI *OBJdagobahBirdAI::RS_create(int type)
{
    return new OBJdagobahBirdAI(type);
}

void OBJdagobahBirdAI::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a bird of Dagobah that the computer controls from the level data.
void OBJdagobahBirdAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_init();
    RS_aiInit(l3d_obj, AI_SETS_ALL, 4);
    RS_astStartPlaying(*this);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a bird on Dagobah for one frame: its animation and its AI.
void OBJdagobahBirdAI::RS_update()
{
    RS_astUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

int OBJdagobahBirdAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}
