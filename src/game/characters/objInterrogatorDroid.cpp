// The classes WPNinterrogatorDroid, OBJinterrogatorDroid and OBJinterrogatorDroidAI.

class type_info;
#pragma implementation "WPNinterrogatorDroid"
#pragma implementation "OBJinterrogatorDroid"
#pragma implementation "OBJinterrogatorDroidAI"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "objects/object.h"

extern const NodeNames interrogator_droid_node_names;
extern const LaserParams interrogator_droid_laser_params;
extern const LaserShotParams interrogator_droid_laser_shot_params;
extern const float interrogator_droid_laser_aim_limit;

OBJinterrogatorDroidAI *OBJinterrogatorDroidAI::RS_create(int type)
{
    return new OBJinterrogatorDroidAI(type);
}

WPNCtrlBase *WPNinterrogatorDroid::RS_getWeapon(int index)
{
    return &laser;
}

void OBJinterrogatorDroid::RS_delete()
{
    RS_free();
    delete this;
}

// Gives an interrogator droid the settings of its laser, which fires from node 0 of its model.
inline void RS_setUpWeapons(WPNinterrogatorDroid &weapons, R3Object *owner)
{
    RS_weaponsSetOwner(&weapons, owner);

    WPNCtrlLaser &laser = weapons.laser;
    RS_laserSetSettings(&laser, &interrogator_droid_laser_params, &interrogator_droid_laser_shot_params, &interrogator_droid_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_SMALL_LASER;
    RS_laserSetMuzzle(&laser, 0);
}

// Sets up the interrogator droid without an AI: only the names of its nodes and its laser.
void OBJinterrogatorDroid::RS_init()
{
    node_names = &interrogator_droid_node_names;
    RS_setUpWeapons(*this, this);
}

// Releases the laser of the interrogator droid and removes its model.
void OBJinterrogatorDroid::RS_free()
{
    RS_weaponsRelease(*this);
    RS_gameObjSetModel(this, 0);
}

// Updates the interrogator droid for one frame: its laser, as long as it has health left.
void OBJinterrogatorDroid::RS_update()
{
    if (health > 0)
        RS_weaponsUpdate(*this);
}

void OBJinterrogatorDroid::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(sound_object, "blaster_laser");
}

// An interrogator droid is destroyed: it explodes.
int OBJinterrogatorDroid::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "generic_xplo_tiny");
    RS_eventPlayFromHitAtObject(this, message, "VFX_intdroidXplo");
    return 1;
}

// Sets up a computer-controlled interrogator droid: the droid itself, its AI and its weapon.
void OBJinterrogatorDroidAI::RS_initFromLevel(void *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_ALL, 0);
    weapon.RS_set(this, -1, record, 0);
    RS_addWeapon(&weapon);
    RS_modelInstanceUpdatePose(model_handle);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_AI_AVOID);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a computer-controlled interrogator droid for one frame: its laser, as long as it has health left, and its AI.
void OBJinterrogatorDroidAI::RS_update()
{
    if (health > 0)
        RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

int OBJinterrogatorDroidAI::RS_handleMessage(Message *message)
{
    return RS_takeHit(message, 0);
}

int OBJinterrogatorDroidAI::RS_getBotFlags()
{
    return BOT_NEVER_RUNS_AWAY;
}

int OBJinterrogatorDroidAI::RS_getBotKind()
{
    return BOT_TYPE_INTERROGATOR_DROID;
}

// How high above the ground its bot flies.
float OBJinterrogatorDroidAI::RS_getBotHeight()
{
    return 1.3f;
}
