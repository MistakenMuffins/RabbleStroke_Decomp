// The droids: OBJdroid is what they share, OBJdroidMouseBot a mouse bot, and OBJdroidRUnit an R2 or R5 unit, whose head turns. OBJdroidMouseBotAI,
// OBJr5CharacterAI and OBJr2D2CharacterAI are those that the computer controls.

class type_info;
#pragma implementation "OBJdroidRUnitAI"
#pragma implementation "AIMOVEdroidRUnit"
#pragma implementation "OBJdroid"
#pragma implementation "OBJdroidRUnit"
#pragma implementation "OBJdroidMouseBot"
#pragma implementation "OBJdroidMouseBotAI"
#pragma implementation "OBJr5CharacterAI"
#pragma implementation "OBJr2D2CharacterAI"

#include "ai/ai_collision.h"
#include "audio/events.h"
#include "characters/character.h"
#include "characters/droid.h"
#include "globals.h"
#include "math/vector.h"
#include "objects/object.h"

extern const NodeNames droid_r_unit_parts; // its head

// Moves an R2 or R5 unit for one frame, and turns its head: every two to four seconds it looks another way, at most 90 degrees to the side. The head turns
// twice as fast as the angle that is left, so it slows down at the end.
void AIMOVEdroidRUnit::RS_aiUpdate(float seconds)
{
    AIMOVE::RS_aiUpdate(seconds);
    OBJdroidRUnit *droid = RS_getDroid();
    float angle = RS_transformGetHeading(&droid->transform);

    float change = RS_angleDifference(head_turn, wanted_head_turn);
    if (change > 3.14159265f)
        change -= 6.28318531f;
    if (change > 6.28318531f)
        change = 6.28318531f;
    else if (change < -6.28318531f)
        change = -6.28318531f;
    head_turn += change * seconds * 2.0f;
    if (head_turn >= 6.28318531f)
        head_turn -= 6.28318531f;
    else if (head_turn < 0.0f)
        head_turn += 6.28318531f;

    look_time -= seconds;
    if (look_time <= 0.0f) {
        look_time = RS_randRange(2.0f, 4.0f);
        wanted_head_turn = RS_randFloatMax(1.57079633f);
        if (RS_randInt() & 0x80)
            wanted_head_turn = 6.28318531f - wanted_head_turn;
    }

    angle += head_turn;
    if (angle > 3.14159265f)
        angle -= 6.28318531f;
    RS_simaSetPart(*droid, 0, angle);
}

AIMOVEdroidRUnit::~AIMOVEdroidRUnit()
{
}

OBJdroid::OBJdroid(int type) : R3Object(type)
{
    object_flags |= OBJECT_ON_GROUND;
    RS_aiCollisionInit(nearby);
}

// Takes the droid out of the lists of what is near.
OBJdroid::~OBJdroid()
{
    RS_aiCollisionRemove(&nearby);
}

// Sets up what all droids share.
void OBJdroid::RS_init()
{
    RS_droidInit(this);
}

void OBJdroid::RS_free()
{
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Updates a droid for one frame: only its place in the lists of what is near.
void OBJdroid::RS_update()
{
    RS_aiCollisionMove(&nearby, &transform);
}

void OBJdroid::RS_delete()
{
    RS_free();
    delete this;
}

void OBJdroid::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    RS_eventPlayFromHitAtObject(this, message, "VFX_droidHit");
}

// A droid is destroyed: it explodes.
int OBJdroid::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_droidXplo");
    RS_eventPlayFromHitAtObject(this, message, "generic_small_xplo");
    return 1;
}

// Sets up a mouse bot.
void OBJdroidMouseBot::RS_init()
{
    RS_mouseBotInit(this);
}

void OBJdroidMouseBot::RS_free()
{
    RS_setSoundOn(0);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Starts or stops the sound that a mouse bot always makes.
void OBJdroidMouseBot::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, "mousebot_engine");
    else
        RS_eventTurnOffAtObject(*this, "mousebot_engine");
}

// A mouse bot is destroyed: it explodes.
int OBJdroidMouseBot::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_mouseBotXplo");
    RS_eventPlayFromHitAtObject(this, message, "mousebot_xplo");
    return 1;
}

// Updates a mouse bot for one frame: its place in the lists of what is near, and its sound.
void OBJdroidMouseBot::RS_update()
{
    RS_mouseBotUpdate(this);
}

OBJdroidMouseBotAI *OBJdroidMouseBotAI::RS_create(int type)
{
    return new OBJdroidMouseBotAI(type);
}

// Sets up a mouse bot that the computer controls from the level data.
void OBJdroidMouseBotAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_mouseBotInit(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a mouse bot that the computer controls for one frame.
void OBJdroidMouseBotAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    RS_mouseBotUpdate(this);
}

NearbyEntry *OBJdroidMouseBotAI::RS_getNearby()
{
    return &nearby;
}

// Sets up an R2 or R5 unit, without its AI.
void OBJdroidRUnit::RS_init()
{
    RS_droidInit(this);
    last_speed = 0.0f;
    node_names = &droid_r_unit_parts;
    RS_setSoundOn(1);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_aiCollisionSetRadius(&nearby, 0.6f);
}

void OBJdroidRUnit::RS_free()
{
    RS_setSoundOn(0);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Updates an R2 or R5 unit for one frame: its place in the lists of what is near, and its sound.
void OBJdroidRUnit::RS_update()
{
    RS_droidRUnitUpdate(this);
}

// Starts or stops the sound that an R2 or R5 unit always makes.
void OBJdroidRUnit::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, "rx_droid_engine");
    else
        RS_eventTurnOffAtObject(*this, "rx_droid_engine");
}

// An R2 or R5 unit is destroyed: it explodes.
int OBJdroidRUnit::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_droidXplo");
    RS_eventPlayFromHitAtObject(this, message, "rx_droid_xplo");
    return 1;
}

// Sets up an R2 or R5 unit that the computer controls from the level data: the droid itself, its AI and its types. Its head looks to the front.
void AIMOVEdroidRUnit::RS_setUp(L3Dobject *l3d_obj)
{
    OBJdroidRUnit *droid = RS_getDroid();

    droid->RS_init();
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    head_turn = 0.0f;
    wanted_head_turn = 0.0f;
    look_time = 0.0f;
    RS_modelInstanceUpdatePose(droid->model_handle);
    RS_objectAddType(droid, GRP_DESTRUCTIBLE);
    RS_objectAddType(droid, GRP_AI_AVOID);
    droid->tree_item = RS_collideAddObject(droid);
    RS_objectFindRooms(droid);
}

template <class SELF>
OBJdroidRUnitAI<SELF>::OBJdroidRUnitAI(int type) : OBJdroidRUnit(type), AIMOVEdroidRUnit(this)
{
}

template <class AI_CLASS>
OBJdroidRUnitAI<AI_CLASS>::~OBJdroidRUnitAI()
{
}

OBJr5CharacterAI *OBJr5CharacterAI::RS_create(int type)
{
    return new OBJr5CharacterAI(type);
}

void OBJr5CharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    RS_droidRUnitUpdate(this);
}

int OBJr5CharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

NearbyEntry *OBJr5CharacterAI::RS_getNearby()
{
    return &nearby;
}

OBJdroidRUnit *OBJr5CharacterAI::RS_getDroid()
{
    return this;
}

OBJr2D2CharacterAI *OBJr2D2CharacterAI::RS_create(int type)
{
    return new OBJr2D2CharacterAI(type);
}

void OBJr2D2CharacterAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    RS_droidRUnitUpdate(this);
}

int OBJr2D2CharacterAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

NearbyEntry *OBJr2D2CharacterAI::RS_getNearby()
{
    return &nearby;
}

OBJdroidRUnit *OBJr2D2CharacterAI::RS_getDroid()
{
    return this;
}
