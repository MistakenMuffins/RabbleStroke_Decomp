// The classes OBJbakuraMissileTowerAI, WPNTurretMissile, WPNturretWeaponsMissile, WPNbakuraMissileTower and OBJbakuraMissileTower.

class type_info;
#pragma implementation "OBJbakuraMissileTowerAI"
#pragma implementation "WPNturretWeaponsMissile"
#pragma implementation "WPNbakuraMissileTower"
#pragma implementation "OBJbakuraMissileTower"
#pragma implementation "WPNTurretMissile"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "objects/object.h"

extern const RocketShotParams bakura_missile_shot_params;
extern const RocketHomingParams bakura_missile_homing_params;

OBJbakuraMissileTowerAI::OBJbakuraMissileTowerAI(int type) : OBJbakuraMissileTower(type), AIturret(this)
{
}

int OBJbakuraMissileTowerAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// Sets up the weapons of a missile tower on Bakura: its missiles, which may follow a target.
void WPNbakuraMissileTower::RS_initWeapon(R3Object *owner)
{
    WPNCtrlRocket &rocket = this->rocket;

    RS_weaponsSetOwner(this, owner);
    rocket.RS_setKind(&bakura_missile_shot_params, &bakura_missile_homing_params);
    if (rocket.homing.turn_speed > 0.0f)
        rocket.is_unguided = 0;
    rocket.flight_pattern = 1;
}

void OBJbakuraMissileTower::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

// Sets up a missile tower on Bakura that the computer does not control: its weapons and how far it turns up and down.
void OBJbakuraMissileTower::RS_init()
{
    node_names = &bakura_missile_tower_node_names;
    RS_initWeapon(this);
    OBJturret::RS_init(2, 3, 0);
    RS_setPitchLimits(0.0f, 1.483529806f); // 85 degrees
}

void OBJbakuraMissileTower::RS_update()
{
    RS_weaponsUpdate(*this);
}

extern "C" {

int RS_bakuramistowDestroyed(OBJbakuraMissileTower *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_bakuramistowXplo");
    RS_eventPlayFromHitAtObject(object, message, "generic_xplo_small");
    return 1;
}

}

void OBJbakuraMissileTower::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "bakura_turret_homing_missile");
}

void OBJbakuraMissileTowerAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

// Sets up a missile tower. It can tilt from 0 to 85 degrees.
static inline void RS_setUpTower(OBJbakuraMissileTower *tower)
{
    tower->node_names = &bakura_missile_tower_node_names;
    tower->RS_initWeapon(tower);
    tower->OBJturret::RS_init(2, 3, 0);
    tower->min_pitch = 0.0f;
    tower->max_pitch = 1.483529806f; // 85 degrees
}

// Sets up a missile tower on Bakura that the computer controls.
void OBJbakuraMissileTowerAI::RS_initFromLevel(void *record)
{
    RS_setUpTower(this);
    RS_aiInit(record, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, 1);
    RS_setAimNode(4);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a missile tower on Bakura for one frame: its weapons and its AI.
void OBJbakuraMissileTowerAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

// Gives a turret's missiles their owner: as for all rockets.
void WPNTurretMissile::RS_setOwner(R3Object *owner)
{
    WPNCtrlRocket::RS_setOwner(owner);
}

// The update of a turret's missiles for one frame: the one of all weapons, which does nothing.
void WPNTurretMissile::RS_update()
{
    WPNCtrlBase::RS_update();
}

// Constructor of the rocket launcher of a turret.
WPNTurretMissile::WPNTurretMissile(WPNbasic *weapons, int index, int port_count, const int *ports)
    : WPNCtrlRocketPorts(weapons, index, port_count, ports)
{
}

WPNTurretMissile::~WPNTurretMissile()
{
}

// The weapon of a turret with missiles: it has only one.
WPNCtrlBase *WPNturretWeaponsMissile::RS_getWeapon(int index)
{
    return index == 0 ? &rocket : 0;
}
