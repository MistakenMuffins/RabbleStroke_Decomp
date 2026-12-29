// The classes OBJhothGenerator, OBJhothIonCannonWeapons, OBJhothIonCannon, OBJhothIonCannonCS, OBJhothCratesAI and more.

class type_info;
#pragma implementation "OBJhothGenerator"
#pragma implementation "OBJhothIonCannonWeapons"
#pragma implementation "OBJhothIonCannon"
#pragma implementation "OBJhothIonCannonCS"
#pragma implementation "OBJhothCratesAI"
#pragma implementation "OBJHothCannonWeapons"
#pragma implementation "OBJhothCannon"
#pragma implementation "OBJhothCannonAI"
#pragma implementation "OBJHothTurretWeapons"
#pragma implementation "OBJhothTurret"
#pragma implementation "OBJhothTurretAI"
#pragma implementation "OBJhothObservationTowerWeapons"
#pragma implementation "OBJhothObservationTower"
#pragma implementation "OBJhothObservationTowerAI"

#include "audio/events.h"
#include "characters/character.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/object.h"

extern const NodeNames hoth_cannon_node_names;
extern const NodeNames hoth_turret_node_names;
extern const int hoth_turret_aim_nodes[];
extern const NodeNames hoth_tower_node_names;
extern const LaserParams hoth_ion_cannon_laser_params;
extern const LaserParams hoth_ion_cannon_tiles_laser_params;
extern const SalvoShotParams hoth_ion_cannon_shot_params;
extern const SalvoShotParams hoth_ion_cannon_tiles_shot_params;
extern const float hoth_ion_cannon_aim_limit;
extern const LaserParams hoth_cannon_laser_params;
extern const LaserParams hoth_cannon_tiles_laser_params;
extern const SalvoShotParams hoth_cannon_shot_params;
extern const SalvoShotParams hoth_cannon_tiles_shot_params;
extern const float hoth_cannon_aim_limit;
extern const LaserParams hoth_turret_laser_params;
extern const LaserParams hoth_turret_tiles_laser_params;
extern const SalvoShotParams hoth_turret_shot_params;
extern const SalvoShotParams hoth_turret_tiles_shot_params;
extern const float hoth_turret_aim_limit;
extern const LaserParams hoth_tower_laser_params;
extern const LaserParams hoth_tower_tiles_laser_params;
extern const SalvoShotParams hoth_tower_shot_params;
extern const SalvoShotParams hoth_tower_tiles_shot_params;
extern const float hoth_tower_aim_limit;

// What a cannon has without its AI, as in OBJhothTurret::RS_init.
inline void RS_setUpTurret(OBJhothCannon *turret)
{
    turret->node_names = &hoth_cannon_node_names;
    turret->OBJturret::RS_init(1, 2, 0);
    turret->min_turn = -1.5707964f; // -90 degrees
    turret->max_turn = 1.5707964f;
    turret->RS_initWeapons(turret);
    turret->RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(turret, SHADOW_FAR_DETAIL, 0);
}

// Sets up one of the cannons on Hoth: what all turrets share, its weapons, its AI and the limits of its angles.
void OBJhothCannonAI::RS_initFromLevel(void *record)
{
    RS_setUpTurret(this);
    RS_aiInit(record, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, -1);
    min_pitch = 0.0f;
    max_pitch = 0.34906584f; // 20 degrees
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Sets up a turret on Hoth, without its AI: a table for node_names, the node that others aim at, what all turrets share, the limits of its angles and its weapon. Compare
// RS_setUpTurret in OBJhothCannonAI::RS_initFromLevel.
void OBJhothTurret::RS_init()
{
    node_names = &hoth_turret_node_names;
    has_destroyed_model = 0;
    RS_setAimNodes(hoth_turret_aim_nodes, 1);
    OBJturret::RS_init(1, 2, 0);
    min_turn = -1.5707964f; // -90 degrees
    max_turn = 1.5707964f;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_setSoundOn(1);
}

OBJhothObservationTower *OBJhothObservationTower::RS_create(int type)
{
    return new OBJhothObservationTower(type);
}

// What the gun of an observation tower has without its AI.
template <class TURRET>
inline void RS_setUpTurret_2(TURRET *turret)
{
    turret->node_names = &hoth_tower_node_names;
    turret->OBJturret::RS_init(1, 2, 0);
    turret->min_turn = -1.5707964f; // -90 degrees
    turret->max_turn = 1.5707964f;
    turret->RS_initWeapons(turret);
    turret->RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(turret, SHADOW_FAR_DETAIL, 0);
}

// Sets up the gun of an observation tower on Hoth: what all turrets share, its weapons, its AI and the limits of its angles.
void OBJhothObservationTowerAI::RS_initFromLevel(void *record)
{
    RS_setUpTurret_2(this);
    RS_aiInit(record, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, -1);
    min_pitch = 0.0f;
    max_pitch = 0.34906584f; // 20 degrees
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Constructor of the ion cannon of the base on Hoth.
OBJhothIonCannon::OBJhothIonCannon(int type) : OBJsimpleAI(type), SIMAhandler(this)
{
}

OBJhothCannonAI::OBJhothCannonAI(int type) : OBJhothCannon(type), AIturret(this)
{
}

int OBJhothCannonAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJhothTurretAI::OBJhothTurretAI(int type) : OBJhothTurret(type), AIturret(this)
{
}

int OBJhothTurretAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJhothObservationTowerAI::OBJhothObservationTowerAI(int type) : OBJhothObservationTower(type), AIturret(this)
{
}

int OBJhothObservationTowerAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJhothGenerator *OBJhothGenerator::RS_create(int type)
{
    return new OBJhothGenerator(type);
}

// Sets up a generator on Hoth, which hums.
void OBJhothGenerator::RS_init(L3Dobject *l3d_obj)
{
    OBJsimpleAI::RS_init(l3d_obj);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_eventTurnOnAtObject(*this, "hoth_generator_hum");
}

void OBJhothGenerator::RS_delete()
{
    RS_eventTurnOffAtObject(*this, "hoth_generator_hum");
    OBJsimple::RS_free();
    delete this;
}

void OBJhothGenerator::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_hothgeneratorHit");
    RS_hitPlaySound(message);
}

// The generator on Hoth is destroyed: it explodes and stops humming.
int OBJhothGenerator::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_hothgeneratorXplo");
    RS_eventTurnOffAtObject(*this, "hoth_generator_hum");
    RS_eventPlayFromHitAtObject(this, message, "hoth_generator_xplo");
    return 1;
}

void OBJhothIonCannonWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    if (current_game->has_no_landscape)
        RS_laserSalvoSetSettings(&laser, &hoth_ion_cannon_tiles_laser_params, &hoth_ion_cannon_tiles_shot_params, &hoth_ion_cannon_aim_limit);
    else
        RS_laserSalvoSetSettings(&laser, &hoth_ion_cannon_laser_params, &hoth_ion_cannon_shot_params, &hoth_ion_cannon_aim_limit);
}

// Creates an ion cannon of Hoth.
OBJhothIonCannon *OBJhothIonCannon::RS_create(int type)
{
    return new OBJhothIonCannon(type);
}

// Sets up the ion cannon on Hoth. Its first shot comes after a second.
void OBJhothIonCannon::RS_init(L3Dobject *l3d_obj)
{
    node_names = &hoth_ion_cannon_node_names;
    OBJsimpleAI::RS_init(l3d_obj);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    fire_time = 1.0f;
    RS_initWeapons(this);
}

// Removes the ion cannon on Hoth.
void OBJhothIonCannon::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJsimple::RS_free();
    delete this;
}

// Updates the ion cannon on Hoth for one frame: its weapon, its model and its AI. It fires every five seconds.
void OBJhothIonCannon::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_simaUpdateModel(*this);
    RS_aiUpdate(frame_seconds);
    fire_time -= frame_seconds;
    if (fire_time <= 0.0f) {
        fire_time = 5.0f;
        RS_fireWeapon(0);
    }
}

void OBJhothIonCannon::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "hoth_ion_cannon_fire");
}

void OBJhothIonCannon::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_hothioncannonHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_hothioncannonDestroyed_7F296BD0(OBJhothIonCannon *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_hothioncannonXplo");
    RS_eventPlayFromHitAtObject(object, message, "hoth_ion_cannon_xplo");
    return 1;
}

}

OBJhothIonCannonCS *OBJhothIonCannonCS::RS_create(int type)
{
    return new OBJhothIonCannonCS(type);
}

void OBJhothIonCannonCS::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the ion cannon of the cutscenes.
void OBJhothIonCannonCS::RS_init()
{
    node_names = &hoth_ion_cannon_node_names;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_initWeapons(this);
}

// Releases what the ion cannon of the cutscenes has: its model and its weapon.
void OBJhothIonCannonCS::RS_free()
{
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    RS_weaponsRelease(*this);
}

// Updates the ion cannon of the cutscenes for one frame: its weapon and its model.
void OBJhothIonCannonCS::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_simaUpdateModel(*this);
}

void OBJhothIonCannonCS::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_hothioncannonHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_hothioncannonDestroyed_7F296E64(OBJhothIonCannonCS *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_hothioncannonXplo");
    RS_eventPlayFromHitAtObject(object, message, "hoth_ion_cannon_xplo");
    return 1;
}

}

void OBJHothCannonWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    if (current_game->has_no_landscape)
        RS_laserSalvoSetSettings(&laser, &hoth_cannon_tiles_laser_params, &hoth_cannon_tiles_shot_params, &hoth_cannon_aim_limit);
    else
        RS_laserSalvoSetSettings(&laser, &hoth_cannon_laser_params, &hoth_cannon_shot_params, &hoth_cannon_aim_limit);
}

void OBJhothCannon::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJhothCannon::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJhothCannon::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "hoth_tower_turret_fire");
}

void OBJhothCannon::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_hothcannonHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_hothcannonDestroyed(OBJhothCannon *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_hothcannonXplo");
    RS_eventPlayFromHitAtObject(object, message, "hoth_tower_turret_xplo");
    return 1;
}

}

// Creates one of the computer-controlled guns of Hoth.
OBJhothCannonAI *OBJhothCannonAI::RS_create(int type)
{
    return new OBJhothCannonAI(type);
}

void OBJhothCannonAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

void OBJhothCannonAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

void OBJHothTurretWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    if (current_game->has_no_landscape)
        RS_laserSalvoSetSettings(&laser, &hoth_turret_tiles_laser_params, &hoth_turret_tiles_shot_params, &hoth_turret_aim_limit);
    else
        RS_laserSalvoSetSettings(&laser, &hoth_turret_laser_params, &hoth_turret_shot_params, &hoth_turret_aim_limit);
}

// Releases what a turret on Hoth has: its sound part (RS_setSoundOn with 0), its weapon and what all turrets have.
void OBJhothTurret::RS_delete()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJhothTurret::RS_update()
{
    RS_weaponsUpdate(*this);
}

// Shows a turret on Hoth destroyed. Without a name it takes the model whose name ends in DEST. Returns whether the turret has such a model now.
int OBJhothTurret::RS_setDestroyedModel(const char *model_name)
{
    char name[256];

    if (!model_name) {
        RS_gsysStrcpy(name, RS_modelInstanceGetName(model_handle));
        RS_gsysStrcat(name, "DEST");
        model_name = name;
    }
    if (OBJturret::RS_setDestroyedModel(model_name))
        has_destroyed_model = 1;
    return has_destroyed_model;
}

void OBJhothTurret::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_hothturretHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_hothturretDestroyed(OBJhothTurret *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_hothturretXplo");
    RS_eventPlayFromHitAtObject(object, message, "hoth_laser_turret_xplo");
    return 1;
}

}

void OBJhothTurret::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "hoth_laser_turret_fire");
}

extern "C" {

void RS_hothLaserTurretSetEngineEffect(OBJhothTurret *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "hoth_laser_turret_motor");
    else
        RS_eventTurnOffAtObject(*object, "hoth_laser_turret_motor");
}

}

// Creates a computer-controlled turret of Hoth.
OBJhothTurretAI *OBJhothTurretAI::RS_create(int type)
{
    return new OBJhothTurretAI(type);
}

// Removes a computer-controlled turret on Hoth: what OBJhothTurret::RS_delete does, then the object goes.
void OBJhothTurretAI::RS_delete()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

// Sets up a computer-controlled turret on Hoth: the turret itself, its AI and the limits of its angles. Compare OBJhothCannonAI::RS_initFromLevel.
void OBJhothTurretAI::RS_initFromLevel(void *record)
{
    OBJhothTurret::RS_init();
    RS_aiInit(record, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, -1);
    min_pitch = 0.0f;
    max_pitch = 0.34906584f; // 20 degrees
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a computer-controlled turret on Hoth for one frame: its weapons, then its AI.
void OBJhothTurretAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

void OBJhothObservationTowerWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);
    if (current_game->has_no_landscape)
        RS_laserSalvoSetSettings(&laser, &hoth_tower_tiles_laser_params, &hoth_tower_tiles_shot_params, &hoth_tower_aim_limit);
    else
        RS_laserSalvoSetSettings(&laser, &hoth_tower_laser_params, &hoth_tower_shot_params, &hoth_tower_aim_limit);
}

void OBJhothObservationTower::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

// Sets up the gun of an observation tower on Hoth, without an AI. The same as RS_setUpTurret in OBJhothCannonAI::RS_initFromLevel.
void OBJhothObservationTower::RS_init()
{
    node_names = &hoth_tower_node_names;
    OBJturret::RS_init(1, 2, 0);
    min_turn = -1.5707964f; // -90 degrees
    max_turn = 1.5707964f;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
}

void OBJhothObservationTower::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJhothObservationTower::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "hoth_tower_turret_fire");
}

void OBJhothObservationTower::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_hothobservationHit");
}

extern "C" {

int RS_hothobservationDestroyed(OBJhothObservationTower *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_hothobservationXplo");
    RS_eventPlayFromHitAtObject(object, message, "hoth_tower_turret_xplo");
    return 1;
}

}

// Creates a computer-controlled gun of an observation tower on Hoth.
OBJhothObservationTowerAI *OBJhothObservationTowerAI::RS_create(int type)
{
    return new OBJhothObservationTowerAI(type);
}

void OBJhothObservationTowerAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

void OBJhothObservationTowerAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

OBJhothCratesAI *OBJhothCratesAI::RS_create(int type)
{
    return new OBJhothCratesAI(type);
}

// Sets up crates on Hoth.
void OBJhothCratesAI::RS_init(L3Dobject *l3d_obj)
{
    OBJsimpleAI::RS_init(l3d_obj);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
}

void OBJhothCratesAI::RS_delete()
{
    OBJsimple::RS_free();
    delete this;
}

void OBJhothCratesAI::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_hothcrateHit");
}

extern "C" {

int RS_hothcrateDestroyed(OBJhothCratesAI *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_hothcrateXplo");
    RS_eventPlayFromHitAtObject(object, message, "crates_xplo");
    return 1;
}

}
