// The classes OBJwaterPlanetTurret and OBJwaterPlanetTurretAI.

class type_info;
#pragma implementation "OBJwaterPlanetTurret"
#pragma implementation "OBJwaterPlanetTurretAI"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "level_data/object_create.h"
#include "objects/object.h"

extern const LaserParams water_turret_laser_params;
extern const SalvoShotParams water_turret_salvo_params;
extern const float water_turret_aim_limit;
extern const NodeNames water_turret_node_names;

OBJwaterPlanetTurretAI::OBJwaterPlanetTurretAI(int type) : OBJwaterPlanetTurret(type), AIturret(this)
{
}

int OBJwaterPlanetTurretAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// Sets up the laser of a turret on the water planet.
void OBJwaterPlanetTurret::RS_initWeapons(R3Object *owner)
{
    RS_setOwner(owner);
    RS_laserSalvoSetSettings(&laser, &water_turret_laser_params, &water_turret_salvo_params, &water_turret_aim_limit);
    laser.RS_setWeaponType(1);
}

void OBJwaterPlanetTurret::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJwaterPlanetTurret::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJwaterPlanetTurret::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_dsturretHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_dsturretDestroyed_7F2EAB14(OBJwaterPlanetTurret *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_dsturretXplo");
    RS_eventPlayFromHitAtObject(object, message, "omega4_turret_xplo");
    return 1;
}

}

void OBJwaterPlanetTurret::RS_playWeaponSound(int, void *, int)
{
    RS_eventPlayAtObject(*this, "omega4_turret_laser");
}

// What has to be known before a turret of the water planet is made: 1, and it leaves the size alone.
int OBJwaterPlanetTurretAI::RS_getSize(L3Dobject *l3d_obj, float *size)
{
    return 1;
}

void OBJwaterPlanetTurretAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

// Sets up a turret of the water planet from the level data.
void OBJwaterPlanetTurretAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    node_names = &water_turret_node_names;
    RS_initWeapons(this);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    OBJturret::RS_init(2, 3, 0);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, -1);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_turretRestoreDestroyed(*this);
}

void OBJwaterPlanetTurretAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}
