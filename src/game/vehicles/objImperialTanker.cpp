// The classes OBJimperialTanker and OBJimperialTankerAI.

class type_info;
#pragma implementation "OBJimperialTanker"
#pragma implementation "OBJimperialTankerAI"

#include "asteroids/asteroid_field.h"
#include "audio/events.h"
#include "characters/character.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"

extern const EngineGlows imperial_tanker_engine_glows;

// Updates a computer-controlled tanker for one frame: its engine and its AI. What stands in its way is destroyed.
void OBJimperialTankerAI::RS_update()
{
    Sphere sphere;
    GroundHit hit;

    RS_updateEngine(frame_seconds);
    RS_aiUpdate(frame_seconds);
    if (frame_seconds != 0.0f && RS_calcSphere(&sphere)) {
        float distance = transform.speed * frame_seconds;
        if (distance < 0.1f)
            distance = 1.0f;
        if (RS_sweepHitsAsteroids(&transform.position, &transform.rotation[2], distance, sphere.radius * 0.7f, 0x10, &hit)) {
            Message message;
            message.RS_setHit(NO_HANDLE, 0, NO_HANDLE, 0, 200000, 0, &hit);
            RS_objectSendMessageByHandle(&message, hit.object_handle);
        }
    }
}

OBJimperialTanker *OBJimperialTanker::RS_create(int type)
{
    return new OBJimperialTanker(type);
}

void OBJimperialTanker::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the tanker of the Empire.
void OBJimperialTanker::RS_init()
{
    node_names = &tanker_node_names;
    RS_objectAddDrawFlags(this, 0, DRAW_ENGINES);
    RS_setSoundOn(1);
}

void OBJimperialTanker::RS_free()
{
    RS_setSoundOn(0);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

void OBJimperialTanker::RS_update()
{
    RS_updateEngine(frame_seconds);
}

extern "C" {

int RS_imperialtankerDestroyed(OBJimperialTanker *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "imperial_tanker_xplo");
    RS_eventPlayFromHitAtObject(object, message, "VFX_imperialtankerXplo");
    return 1;
}

void RS_imperialTankerSetEngineEffect(OBJimperialTanker *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "imperial_tanker_engine");
    else
        RS_eventTurnOffAtObject(*object, "imperial_tanker_engine");
}

}

const EngineGlows *OBJimperialTanker::RS_getEngineGlows()
{
    return &imperial_tanker_engine_glows;
}

OBJimperialTankerAI *OBJimperialTankerAI::RS_create(int type)
{
    return new OBJimperialTankerAI(type);
}

// The part without the AI, as in OBJimperialTanker::RS_init.
inline void RS_setUpTanker(OBJimperialTanker *tanker)
{
    tanker->node_names = &tanker_node_names;
    RS_objectAddDrawFlags(tanker, 0, DRAW_ENGINES);
    tanker->RS_setSoundOn(1);
}

// Sets up a computer-controlled tanker of the Empire.
void OBJimperialTankerAI::RS_initFromLevel(void *unk_record)
{
    RS_setUpTanker(this);
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

int OBJimperialTankerAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}
