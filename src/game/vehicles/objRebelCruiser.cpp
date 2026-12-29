// The classes OBJrebelCruiser, OBJrebelCruiserAI, OBJrebelCruiserIson and OBJrebelCruiserIsonAI.

class type_info;
#pragma implementation "OBJrebelCruiser"
#pragma implementation "OBJrebelCruiserAI"
#pragma implementation "OBJrebelCruiserIson"
#pragma implementation "OBJrebelCruiserIsonAI"

#include "audio/events.h"
#include "characters/character.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "objects/object.h"

extern const EngineGlows rebel_cruiser_engine_glows;

OBJrebelCruiserIsonAI *OBJrebelCruiserIsonAI::RS_create(int type)
{
    return new OBJrebelCruiserIsonAI(type);
}

int OBJrebelCruiserAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

int OBJrebelCruiserIsonAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJrebelCruiser *OBJrebelCruiser::RS_create(int type)
{
    return new OBJrebelCruiser(type);
}

void OBJrebelCruiser::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a rebel cruiser: a table for node_names, the node that others aim at and its sound.
void OBJrebelCruiser::RS_init()
{
    node_names = &rebel_cruiser_node_names;
    RS_objectAddDrawFlags(this, 0, DRAW_ENGINES);
    RS_setAimNodes(rebel_cruiser_aim_nodes, 1);
    RS_setSoundOn(1);
}

void OBJrebelCruiser::RS_free()
{
    RS_setSoundOn(0);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

void OBJrebelCruiser::RS_update()
{
    RS_updateEngine(frame_seconds);
}

extern "C" {

int RS_rebelcruiserDestroyed(OBJrebelCruiser *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_rebelcruiserXplo");
    RS_eventPlayFromHitAtObject(object, message, "frigate_xplo");
    return 1;
}

void RS_frigateSetEngineEffect(OBJrebelCruiser *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "frigate_engine");
    else
        RS_eventTurnOffAtObject(*object, "frigate_engine");
}

}

const EngineGlows *OBJrebelCruiser::RS_getEngineGlows()
{
    return &rebel_cruiser_engine_glows;
}

OBJrebelCruiserAI *OBJrebelCruiserAI::RS_create(int type)
{
    return new OBJrebelCruiserAI(type);
}

void OBJrebelCruiserAI::RS_delete()
{
    RS_setSoundOn(0);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// The part without the AI, as in OBJrebelCruiser::RS_init.
inline void RS_setUpCruiser(OBJrebelCruiser *cruiser)
{
    cruiser->node_names = &rebel_cruiser_node_names;
    RS_objectAddDrawFlags(cruiser, 0, DRAW_ENGINES);
    cruiser->RS_setAimNodes(rebel_cruiser_aim_nodes, 1);
    cruiser->RS_setSoundOn(1);
}

// Sets up a computer-controlled rebel cruiser.
void OBJrebelCruiserAI::RS_initFromLevel(void *unk_record)
{
    RS_setUpCruiser(this);
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_CAM_COLLIDES);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a computer-controlled ship for one frame: its engine and its AI.
void OBJrebelCruiserAI::RS_update()
{
    RS_updateEngine(frame_seconds);
    RS_aiUpdate(frame_seconds);
}

void OBJrebelCruiserIsonAI::RS_delete()
{
    RS_setSoundOn(0);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Sets up the computer-controlled rebel cruiser of Ison. The same as OBJrebelCruiserAI::RS_initFromLevel, but cameras can go through it.
void OBJrebelCruiserIsonAI::RS_initFromLevel(void *unk_record)
{
    RS_setUpCruiser(this);
    RS_aiInit(unk_record, AI_SETS_ALL, 0);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a rebel cruiser of Ison that the computer controls for one frame: its engine and its AI.
void OBJrebelCruiserIsonAI::RS_update()
{
    RS_updateEngine(frame_seconds);
    RS_aiUpdate(frame_seconds);
}
