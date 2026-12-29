// The classes WPNdeathStarGun, OBJdeathStarGun, OBJdeathStarGunAI, WPNdeathStar2Turret, OBJdeathStar2Turret and more.

class type_info;
#pragma implementation "WPNdeathStarGun"
#pragma implementation "OBJdeathStarGun"
#pragma implementation "OBJdeathStarGunAI"
#pragma implementation "WPNdeathStar2Turret"
#pragma implementation "OBJdeathStar2Turret"
#pragma implementation "OBJdeathStar2TurretAI"

#include "audio/events.h"
#include "characters/character.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "level_data/level_objects.h"
#include "level_data/object_create.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/object.h"

extern const NodeNames death_star_gun_node_names;
extern const NodeNames death_star_2_turret_node_names;
extern const LaserParams death_star_gun_laser_params;
extern const SalvoShotParams death_star_gun_shot_params;
extern const float death_star_gun_aim_limit;
extern const LaserParams death_star_2_turret_laser_params;
extern const SalvoShotParams death_star_2_turret_shot_params;
extern const float death_star_2_turret_aim_limit;

// Sets up a turret of the first Death Star for its level data: what all turrets share, its weapons, its AI and its model. The class is OBJdeathStarGunAI,
// from its constructor.
void OBJdeathStarGunAI::RS_initFromLevel(L3DdeathStarGun *record)
{
    node_names = &death_star_gun_node_names;
    RS_initWeapon(this);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    OBJturret::RS_init(2, 3, 0); // the parts of its model that turn it and move it up and down
    RS_aiInit(record, AI_SETS_SIDE, 0);
    RS_turretSetNodes(*this, 0, -1);
    switch (record->look) {
    default:
        RS_objectSetModelByName(this, record->model_name, 0, 0);
        break;
    case DEATH_STAR_GUN_MID:
        RS_objectSetModelByName(this, "fltDS1TurretMid", 0, 0);
        break;
    case DEATH_STAR_GUN_LOW:
        RS_objectSetModelByName(this, "fltDS1TurretLow", 0, 0);
        break;
    }
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_turretRestoreDestroyed(*this);
}

// Sets up a turret of the second Death Star from the level data.
void OBJdeathStar2TurretAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    L3DdeathStarGun *record = (L3DdeathStarGun *)l3d_obj;

    node_names = &death_star_2_turret_node_names;
    RS_initWeapon(this);
    OBJturret::RS_init(2, 3, 0);
    RS_aiInit(record, AI_SETS_SIDE, 0);
    RS_turretSetNodes(*this, 0, -1);
    switch ((unsigned int)record->look) {
    case DEATH_STAR_2_TURRET_01:
        RS_objectSetModelByName(this, "fltDS2Turret01", 0, 0);
        break;
    case DEATH_STAR_2_TURRET_02:
        RS_objectSetModelByName(this, "fltDS2Turret02", 0, 0);
        break;
    case DEATH_STAR_2_TURRET_03:
        RS_objectSetModelByName(this, "fltDS2Turret03", 0, 0);
        break;
    default:
        RS_objectSetModelByName(this, record->model_name, 0, 0);
        break;
    }
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_turretRestoreDestroyed(*this);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
}

OBJdeathStarGunAI::OBJdeathStarGunAI(int type) : OBJdeathStarGun(type), AIturret(this)
{
}

int OBJdeathStarGunAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJdeathStar2TurretAI::OBJdeathStar2TurretAI(int type) : OBJdeathStar2Turret(type), AIturret(this)
{
}

int OBJdeathStar2TurretAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

void WPNdeathStarGun::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &death_star_gun_laser_params, &death_star_gun_shot_params, &death_star_gun_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

void OBJdeathStarGun::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJdeathStarGun::RS_update()
{
    RS_weaponsUpdate(*this);
}

// Shows the turret destroyed. Without a name it takes the model whose name ends in Destroyed01. Returns whether there is such a model.
int OBJdeathStarGun::RS_setDestroyedModel(const char *model_name)
{
    char name[256];

    if (!model_name) {
        RS_gsysStrcpy(name, RS_modelInstanceGetName(model_handle));
        RS_gsysStrcat(name, "Destroyed01");
        model_name = name;
    }
    return OBJturret::RS_setDestroyedModel(model_name);
}

void OBJdeathStarGun::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_dsturretHit");
    RS_hitPlaySound(message);
}

extern "C" {

int RS_dsturretDestroyed_7F2E80DC(OBJdeathStarGun *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_dsturretXplo");
    RS_eventPlayFromHitAtObject(object, message, "deathstar_turret_xplo");
    return 1;
}

}

void OBJdeathStarGun::RS_playWeaponSound(int, void *, int)
{
    RS_eventPlayAtObject(*this, "deathstar_turret_laser");
}

// How large a turret of the first Death Star is, by its look. Returns how that is known.
int OBJdeathStarGunAI::RS_getSize(L3Dobject *l3d_obj, float *size)
{
    switch (((L3DdeathStarGun *)l3d_obj)->look) {
    case DEATH_STAR_GUN_LOW:
        *size = RS_modelGetReach("fltDS1TurretLow");
        return OBJECT_SIZE_KNOWN;
    case DEATH_STAR_GUN_MID:
        *size = RS_modelGetReach("fltDS1TurretMid");
        return OBJECT_SIZE_KNOWN;
    default:
        return OBJECT_SIZE_OF_MODEL;
    }
}

void OBJdeathStarGunAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

void OBJdeathStarGunAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

void WPNdeathStar2Turret::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &death_star_2_turret_laser_params, &death_star_2_turret_shot_params, &death_star_2_turret_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

void OBJdeathStar2Turret::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJdeathStar2Turret::RS_update()
{
    RS_weaponsUpdate(*this);
}

// Shows the turret destroyed. Without a name it takes the model whose name ends in Destroyed01. Returns whether there is such a model.
int OBJdeathStar2Turret::RS_setDestroyedModel(const char *model_name)
{
    char name[256];

    if (!model_name) {
        RS_gsysStrcpy(name, RS_modelInstanceGetName(model_handle));
        RS_gsysStrcat(name, "Destroyed01");
        model_name = name;
    }
    return OBJturret::RS_setDestroyedModel(model_name);
}

void OBJdeathStar2Turret::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    RS_eventPlayFromHitAtObject(this, message, "VFX_ds2turretHit");
}

extern "C" {

int RS_ds2turretDestroyed_7F2E83BC(OBJdeathStar2Turret *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_ds2turretXplo");
    RS_eventPlayFromHitAtObject(object, message, "deathstar_turret_xplo");
    return 1;
}

}

void OBJdeathStar2Turret::RS_playWeaponSound(int, void *, int)
{
    RS_eventPlayAtObject(*this, "deathstar_turret_laser");
}

// How large a turret of the second Death Star is, by its look. Returns how that is known.
int OBJdeathStar2TurretAI::RS_getSize(L3Dobject *l3d_obj, float *size)
{
    switch ((unsigned int)((L3DdeathStarGun *)l3d_obj)->look) {
    case DEATH_STAR_2_TURRET_01:
        *size = RS_modelGetReach("fltDS2Turret01");
        return OBJECT_SIZE_KNOWN;
    case DEATH_STAR_2_TURRET_02:
        *size = RS_modelGetReach("fltDS2Turret02");
        return OBJECT_SIZE_KNOWN;
    case DEATH_STAR_2_TURRET_03:
        *size = RS_modelGetReach("fltDS2Turret03");
        return OBJECT_SIZE_KNOWN;
    default:
        return OBJECT_SIZE_OF_MODEL;
    }
}

void OBJdeathStar2TurretAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

void OBJdeathStar2TurretAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}
