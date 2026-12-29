// The classes OBJrepublicGunshipAI, OBJrepublicGunshipWingGun, OBJrepublicGunshipWingGunAI, OBJrepublicGunshipDoorGun, OBJrepublicGunshipDoorGunAI and more.

class type_info;
#pragma implementation "OBJrepublicGunshipAI"
#pragma implementation "OBJrepublicGunship"
#pragma implementation "OBJrepublicGunshipWingGun"
#pragma implementation "OBJrepublicGunshipWingGunAI"
#pragma implementation "OBJrepublicGunshipDoorGun"
#pragma implementation "OBJrepublicGunshipDoorGunAI"
#pragma implementation "WPNgunShipCtrlRocket"
#pragma implementation "OBJrepublicGunshipWingMissile"
#pragma implementation "OBJcraftAI"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"

enum { GUNSHIP_GUN_COUNT = 6, GUNSHIP_LEFT_MISSILES = 6, GUNSHIP_RIGHT_MISSILES = 7, GUNSHIP_PART_COUNT = 8 };

extern const NodeNames gunship_wing_gun_node_names;
extern const LaserParams gunship_wing_gun_laser_params;
extern const SalvoShotParams gunship_wing_gun_shot_params;
extern const float gunship_wing_gun_aim_limit;
extern const NodeNames gunship_door_gun_node_names;
extern const LaserParams gunship_door_gun_laser_params;
extern const SalvoShotParams gunship_door_gun_shot_params;
extern const float gunship_door_gun_aim_limit;
extern const NodeNames gunship_missiles_node_names;
extern const RocketShotParams gunship_rocket_shot_params;
extern const RocketHomingParams gunship_rocket_homing_params;
extern const NodeNames republic_gunship_node_names;

// Sets up a computer-controlled gunship from the level data: the ship itself, and the guns and missiles that go with it.
void OBJrepublicGunshipAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    L3DrepublicGunship *l3d_gunship = static_cast<L3DrepublicGunship *>(l3d_obj);

    RS_initCraftAI(l3d_gunship);
    const Transform &transform = this->transform;
    object_flags |= OBJECT_NO_LOCK_ON;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    last_speed = transform.speed;
    tilt = 0.0f;
    missile_wait = 0.0f;
    missile_side = 1;

    RS_objectsCreateAtNodes(&part_handles[0], l3d_gunship->wing_guns, model_handle, &transform, &gunship_part_nodes[0], 2);
    RS_objectsCreateAtNodes(&part_handles[2], l3d_gunship->door_guns, model_handle, &transform, &gunship_part_nodes[2], 2);
    part_handles[4] = RS_objectCreateAtNode(l3d_gunship->left_turret, model_handle, &transform, gunship_part_nodes[4]);
    part_handles[5] = RS_objectCreateAtNode(l3d_gunship->right_turret, model_handle, &transform, gunship_part_nodes[5]);
    gun_count = 6;

    OBJrepublicGunshipWingMissile *missiles = RS_republicGunshipMissilesCreate(priority);
    RS_republicGunshipMissilesInit(missiles, l3d_gunship, 1, handle);
    part_handles[6] = missiles->WObject::handle;
    missiles = RS_republicGunshipMissilesCreate(priority);
    RS_republicGunshipMissilesInit(missiles, l3d_gunship, 0, handle);
    part_handles[7] = missiles->WObject::handle;
}

// Updates the computer-controlled gunship for one frame: it tilts when it gets faster or slower, its guns and missiles move with it, and the missiles
// of its two sides take turns.
void OBJrepublicGunshipAI::RS_update()
{
    OBJrepublicGunshipAI__RS_updateCraftAI(this);

    if (control == 0) {
        Transform &transform = RS_changeTransform();
        if (frame_seconds != 0.0f) {
            float acceleration = (transform.speed - last_speed) / frame_seconds;
            last_speed = transform.speed;

            float highest = 30.0f;
            float target = acceleration * 4.0f;
            if (target > highest)
                target = highest;
            else if (target < -30.0f)
                target = -30.0f;

            float step = RS_abs(target - tilt) * frame_seconds;
            if (step < 0.01f)
                step = 0.01f;
            if (tilt < target) {
                tilt += step;
                if (tilt > target)
                    tilt = target;
            } else if (tilt > target) {
                tilt -= step;
                if (tilt < target)
                    tilt = target;
            }
        }
        RS_mtxRotateLocalAxisDeg(&transform, 0, tilt);
    }

    RS_objectsMoveToNodes(part_handles, model_handle, &this->transform, gunship_part_nodes, GUNSHIP_PART_COUNT);

    int gun_count = 0;
    for (unsigned int i = 0; i < GUNSHIP_GUN_COUNT; i++) {
        if (part_handles[i] != NO_HANDLE && RS_handleToObject(part_handles[i]))
            gun_count++;
        else
            part_handles[i] = NO_HANDLE;
    }
    this->gun_count = gun_count;

    if (missile_wait > 0.0f) {
        missile_wait -= frame_seconds;
        if (!(missile_wait > 0.0f)) {
            missile_side ^= 1;
            if (missile_side && part_handles[GUNSHIP_LEFT_MISSILES] == NO_HANDLE)
                missile_side = 0;
            if (!missile_side && part_handles[GUNSHIP_RIGHT_MISSILES] == NO_HANDLE)
                missile_side = 1;
        }
    }
}

static inline void RS_setUpWingGun(OBJrepublicGunshipWingGun *gun)
{
    gun->node_names = &gunship_wing_gun_node_names;
    gun->RS_setOwner(gun);
    RS_laserSalvoSetSettings(&gun->laser, &gunship_wing_gun_laser_params, &gunship_wing_gun_shot_params, &gunship_wing_gun_aim_limit);
    gun->RS_init(1, 2, 0);
    gun->min_turn = -1.57079637f;
    gun->max_turn = 1.57079637f;
    gun->min_pitch = -90.0f;
    gun->max_pitch = 90.0f;
    gun->has_turn_from_zero = 0;
}

// It turns only away from the ship.
static inline void RS_setSide(OBJrepublicGunshipWingGun *gun, int is_left)
{
    const float straight = 0.0f;

    gun->is_left = is_left;
    if (gun->is_left) {
        gun->min_turn = straight;
        gun->max_turn = 1.57079637f;
    } else {
        gun->min_turn = -1.57079637f;
        gun->max_turn = straight;
    }
}

// Sets up a gun under a wing of the gunship: its laser, its AI and how far it can turn: only away from the ship.
void OBJrepublicGunshipWingGunAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpWingGun(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, -1);

    RS_setSide(this, !((L3DrepublicGunshipGun *)l3d_obj)->is_right);
    RS_setPitchLimits(0.0f, 0.0f);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

static inline void RS_setUpDoorGun(OBJrepublicGunshipDoorGun *gun)
{
    gun->node_names = &gunship_door_gun_node_names;
    gun->RS_setOwner(gun);
    RS_laserSalvoSetSettings(&gun->laser, &gunship_door_gun_laser_params, &gunship_door_gun_shot_params, &gunship_door_gun_aim_limit);
    gun->RS_init(1, 2, 0);
    gun->min_turn = -1.57079637f;
    gun->max_turn = 1.57079637f;
    gun->min_pitch = -90.0f;
    gun->max_pitch = 90.0f;
    gun->has_turn_from_zero = 0;
}

// Sets up a gun in a door of the gunship: its laser, its AI, its model and how far it can turn: only away from the ship.
void OBJrepublicGunshipDoorGunAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_setUpDoorGun(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);

    is_left = !((L3DrepublicGunshipGun *)l3d_obj)->is_right;
    RS_objectSetModelByName(this, is_left ? "grndRepublicGunshipTurretGunLeft" : "grndRepublicGunshipTurretGunRight", 0, 0);
    RS_turretSetNodes(*this, 0, -1);
    if (is_left) {
        RS_setTurnLimits(0.0f, 1.57079637f);
    } else {
        RS_setTurnLimits(-1.57079637f, 0.0f);
        has_turn_from_zero = 1;
    }
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Whether the missiles of this side may fire now. If so, both sides have to wait for a second.
inline int OBJrepublicGunshipAI::RS_takeTurn(int side)
{
    if (!RS_modelInstanceGetVisibleViews(model_handle))
        return 0;
    if (missile_wait > 0.0f)
        return 0;
    if ((missile_side && !side) || (!missile_side && side))
        return 0;
    missile_wait = 1.0f;
    return 1;
}

// Fires a missile of the gunship, if it is this side's turn and a player sees the gunship.
int WPNgunShipCtrlRocket::RS_fire()
{
    R3Object *object = RS_handleToObject(gunship_handle);
    if (skips_shot) {
        skips_shot = 0;
        return 0;
    }
    if (object) {
        OBJrepublicGunshipAI *gunship = dynamic_cast<OBJrepublicGunshipAI *>(object);
        if (gunship && gunship->RS_takeTurn(side))
            return WPNCtrlRocket::RS_fire();
    }
    return 0;
}

inline void OBJrepublicGunshipWingMissile::RS_setUpWeapons(int gunship_handle)
{
    RS_weaponsSetOwner(this, this);

    WPNgunShipCtrlRocket &rocket = this->rocket;
    rocket.RS_setGunship(gunship_handle, side);
    rocket.RS_setKind(&gunship_rocket_shot_params, &gunship_rocket_homing_params);
    rocket.RS_setMuzzleNode(side == 0);
    if (rocket.homing.turn_speed > 0.0f)
        rocket.is_unguided = 0;
    rocket.flight_pattern = 4;
    rocket.ignored_object_handle = gunship_handle;
}

// Sets up the missiles under one wing of the gunship: their weapon, their AI, their model and what makes them a target.
void RS_republicGunshipMissilesInit(OBJrepublicGunshipWingMissile *missiles, void *unk_record, int side, int gunship_handle)
{
    missiles->side = side;
    missiles->node_names = &gunship_missiles_node_names;
    missiles->RS_setUpWeapons(gunship_handle);

    missiles->RS_aiInit(unk_record, AI_SETS_SIDE, 0);
    RS_objectSetModelByName(missiles, missiles->side ? "grndRepublicGunshipMissileLeft" : "grndRepublicGunshipMissileRight", 0, 0);
    missiles->weapon.RS_set(missiles, -1, unk_record, 1);
    missiles->RS_addWeapon(&missiles->weapon);
    RS_objectAddType(missiles, GRP_DESTRUCTIBLE);
    missiles->tree_item = RS_collideAddObject(missiles);
    RS_objectFindRooms(missiles);
}

OBJrepublicGunshipWingGunAI::OBJrepublicGunshipWingGunAI(int type) : OBJrepublicGunshipWingGun(type), AIturret(this)
{
}

int OBJrepublicGunshipWingGunAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJrepublicGunshipDoorGunAI::OBJrepublicGunshipDoorGunAI(int type) : OBJrepublicGunshipDoorGun(type), AIturret(this)
{
}

int OBJrepublicGunshipDoorGunAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// Creates the missiles under one wing of the gunship.
OBJrepublicGunshipWingMissile *RS_republicGunshipMissilesCreate(int priority)
{
    return new OBJrepublicGunshipWingMissile(priority);
}

// How many rockets are under a wing of the gunship.
unsigned int OBJrepublicGunshipWingMissile::RS_getWeaponCount()
{
    return 2;
}

// The rockets under a wing of the gunship: its only kind of weapon, whatever number is asked for.
WPNCtrlBase *OBJrepublicGunshipWingMissile::RS_getWeapon(int index)
{
    return &rocket;
}

template <> void RepublicGunship::RS_update()
{
}

extern "C" {

void RS_republicGunshipSetEngineEffect(RepublicGunship *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "republic_gunship_engine");
    else
        RS_eventTurnOffAtObject(*object, "republic_gunship_engine");
}

int RS_republicgunshipDestroyed(RepublicGunship *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_republicgunshipXplo");
    RS_eventPlayFromHitAtObject(object, message, "republic_gunship_xplo");
    return 1;
}

}

// Something hits the gunship: only its part for the computer's control deals with that.
int OBJrepublicGunshipAI::RS_handleMessage(Message *message)
{
    return RS_aiMoveTakeHit(this, message, 0);
}

void OBJrepublicGunshipWingGun::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJrepublicGunshipWingGun::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "republic_gunship_laser");
}

void OBJrepublicGunshipWingGunAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

void OBJrepublicGunshipWingGunAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

void OBJrepublicGunshipDoorGun::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJrepublicGunshipDoorGun::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "republic_gunship_laser");
}

void OBJrepublicGunshipDoorGunAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

void OBJrepublicGunshipDoorGunAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

// Updates the missiles under a wing of the gunship for one frame.
void OBJrepublicGunshipWingMissile::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

void OBJrepublicGunshipWingMissile::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "republic_gunship_missile");
}

// Removes the missiles under a wing of the gunship.
void OBJrepublicGunshipWingMissile::RS_delete()
{
    RS_weaponsRelease(*this);
    RS_gameObjSetModel(this, 0);
    delete this;
}

template <> RepublicGunship *RepublicGunship::RS_create(int type)
{
    return new RepublicGunship(type);
}

// Removes what belongs to a Republic gunship: its separate parts, and what all ships have.
template <> void RepublicGunship::RS_free()
{
    RS_setSoundOn(0);
    for (unsigned int i = 0; i < 8; i++) {
        if (part_handles[i] != NO_HANDLE)
            RS_objectRemoveByHandle(part_handles[i]);
    }
    OBJcraft::RS_free();
}

template <> void RepublicGunship::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the gunship, without the objects that go with it.
template <> void RepublicGunship::RS_init()
{
    node_names = &republic_gunship_node_names;
    OBJcraft::RS_init();
    for (unsigned int i = 0; i < 8; i++)
        part_handles[i] = NO_HANDLE;
    RS_setSoundOn(1);
}
