// The classes WPNCtrlRocket and WPNCtrlRocketPorts.

class type_info;
#pragma implementation "WPNCtrlRocket"
#pragma implementation "WPNCtrlRocketPorts"

#include "characters/character.h"
#include "globals.h"
#include "objects/object.h"
#include "weapons/rocket.h"
#include "weapons/weapon.h"

// These make a rocket and set it up.

// Makes a rocket of its kind, at its muzzle or where the owner is, and chooses how it flies. Returns 0 if the object with the muzzle is gone.
int WPNCtrlRocket::RS_fire()
{
    int is_homing = 0;
    Transform start;
    ClusterMissileHoming cluster_homing;
    WPNrocketHoming *homing;

    if (RS_canHome() && (target || target_type != OBJECT_TYPE_COUNT))
        is_homing = 1;
    rocket_handle = -1;
    homing = 0;

    if (muzzle_object_handle != -1 && muzzle != -1) {
        R3Object *object = RS_handleToObject(muzzle_object_handle);
        if (!object)
            return 0;
        RS_modelGetNodeTransform(&start, object->model_handle, &object->transform, muzzle);
    } else {
        start = owner->transform;
    }
    start.velocity.RS_setScaled(start.rotation[2], shot.speed);
    start.speed = shot.speed;

    if (!this->smoke) {
        if (owner->affiliation == SIDE_IMPERIAL)
            this->smoke = 4;
        else
            this->smoke = 1;
    }
    int smoke;
    switch (this->smoke) {
    default:
        smoke = 0;
        break;
    case 3:
        smoke = 2;
        break;
    case 4:
        smoke = 3;
        break;
    case 2:
        smoke = 1;
        break;
    }

    if (is_homing) {
        cluster_homing.params.turn_speed = this->homing.turn_speed;
        cluster_homing.params.max_cosine = this->homing.max_cosine;
        cluster_homing.params.min_cosine = this->homing.min_cosine;
        cluster_homing.params.range = this->homing.range;
        cluster_homing.params.longest_time = this->homing.longest_time;
        cluster_homing.params.shortest_time = this->homing.shortest_time;
        if (!target)
            cluster_homing.target.object_handle = -1;
        else
            cluster_homing.target = *target;
        cluster_homing.target_type = target_type;
    }

    switch (shot.kind) {
    case ROCKET_PROTON_TORPEDO: {
        WPNprotonTorpedoEx *rocket = WPNprotonTorpedoEx::RS_create(&start, shot.damage, owner->handle, target, weapon_type);
        homing = rocket;
        rocket_handle = rocket->handle;
        rocket->RS_addHandle(ignored_object_handle);
        break;
    }
    case ROCKET_CONCUSSION_MISSILE: {
        WPNconcussionMissileEx *rocket = WPNconcussionMissileEx::RS_create(&start, shot.damage, owner->handle, target, smoke, weapon_type);
        homing = rocket;
        rocket_handle = rocket->handle;
        rocket->RS_addHandle(ignored_object_handle);
        break;
    }
    case ROCKET_CLUSTER_MISSILE:
        if (!is_homing)
            rocket_handle = RS_clusterMissileFire(&start, shot.speed, shot.damage, owner->handle)->handle;
        else
            rocket_handle = RS_clusterMissileCreate(&start, shot.speed, shot.damage, owner->handle, &cluster_homing)->handle;
        break;
    case ROCKET_GRENADE: {
        WPNgrenadeRocket *rocket = WPNgrenadeRocket::RS_create(&start, shot.damage, owner->handle, target, weapon_type);
        homing = rocket;
        rocket->top_speed = rocket->acceleration = shot.speed;
        is_homing = 1;
        rocket_handle = rocket->handle;
        rocket->RS_addHandle(ignored_object_handle);
        break;
    }
    case ROCKET_RALLTIIR_MISSILE: {
        WPNralltiirSDMissile *rocket = WPNralltiirSDMissile::RS_create(&start, shot.damage, owner->handle, 0, weapon_type);
        rocket_handle = rocket->handle;
        rocket->RS_addHandle(ignored_object_handle);
        break;
    }
    case ROCKET_SONIC_MINE: {
        WPNsonicMine *rocket = WPNsonicMine::RS_create(&start, shot.damage, owner->handle, target, weapon_type);
        homing = 0;
        rocket_handle = rocket->handle;
        rocket->RS_addHandle(ignored_object_handle);
        break;
    }
    }

    if ((is_homing || homing_level) && homing) {
        homing->RS_setLevel(homing_level);
        float turn_speed;
        if (!homing_level || is_homing)
            turn_speed = this->homing.turn_speed;
        else
            turn_speed = 0.0f;
        homing->turn_speed = turn_speed * 0.017453292f;
        switch (flight_pattern) {
        case 0:
            break;
        case 1: {
            int side = RS_randIntMax(1); // the left or the right
            float extra = RS_randFloatMax(40.0f);
            RS_homingSetSpiral(homing, 1.0f, ((side - 1) | 1) * (extra + 360.0f), 2.5f, 2.5f);
            break;
        }
        case 2: {
            int side = RS_randIntMax(1); // the left or the right
            float extra = RS_randFloatMax(100.0f);
            RS_homingSetSpiral(homing, 3.0f, ((side - 1) | 1) * (extra + 700.0f), 15.0f, 5.0f);
            break;
        }
        case 3: {
            int side = RS_randIntMax(1); // the left or the right
            float extra = RS_randFloatMax(200.0f);
            RS_homingSetSpiral(homing, 5.0f, ((side - 1) | 1) * (extra + 1100.0f), 20.0f, 10.0f);
            break;
        }
        case 4:
            RS_homingSetJink(homing, 1.0f, 5.0f, 5.0f, 5.0f);
            break;
        case 5:
            RS_homingSetJink(homing, 3.0f, 5.0f, 15.0f, 5.0f);
            break;
        case 6:
            RS_homingSetJink(homing, 5.0f, 30.0f, 15.0f, 5.0f);
            break;
        case 7:
            RS_homingSetJink(homing, 15.0f, 50.0f, 15.0f, 5.0f);
            break;
        }
    }

    weapons->RS_playWeaponSound(index, &start, shot.kind);
    return 1;
}

int WPNCtrlRocket::RS_getKind()
{
    return 3;
}

void WPNCtrlRocket::RS_setOwner(R3Object *owner)
{
    RS_weaponBaseSetOwner(this, owner);
    RS_resetSettings(0);
}

void WPNCtrlRocket::RS_resetSettings(int)
{
    shot.kind = ROCKET_PROTON_TORPEDO;
    shot.speed = 200.0f;
    shot.damage = 100;
    homing.turn_speed = 0.0f;
    target = 0;
    target_type = OBJECT_TYPE_COUNT;
    is_unguided = 1;
    flight_pattern = 0;
    homing_level = 0;
    muzzle = -1;
    muzzle_object_handle = -1;
    smoke = 0;
    rocket_handle = -1;
}

// Sets the muzzle of a weapon that fires rockets; it belongs to the weapon's owner.
void WPNCtrlRocket::RS_setMuzzleNode(int muzzle)
{
    this->muzzle = muzzle;
    muzzle_object_handle = owner->handle;
}

// Sets which rocket a weapon fires and how the rocket follows its target. Without homing it flies straight ahead.
void WPNCtrlRocket::RS_setKind(const RocketShotParams *shot, const RocketHomingParams *homing)
{
    if (shot)
        this->shot = *shot;
    if (homing)
        this->homing = *homing;
    else
        is_unguided = 1;

    if (weapon_type == WEAPON_ID_NONE) {
        switch (this->shot.kind) {
        case ROCKET_PROTON_TORPEDO:
            weapon_type = WEAPON_ID_TORPEDO;
            break;
        case ROCKET_CONCUSSION_MISSILE:
            weapon_type = WEAPON_ID_CONCUSSION_MISSILE;
            break;
        case ROCKET_CLUSTER_MISSILE:
            weapon_type = WEAPON_ID_CLUSTER_MISSILE;
            break;
        case ROCKET_GRENADE:
            weapon_type = WEAPON_ID_GRENADE_ROCKET;
            break;
        case ROCKET_RALLTIIR_MISSILE:
            weapon_type = WEAPON_ID_RALLTIIR_MISSILE;
            break;
        case ROCKET_SONIC_MINE:
            weapon_type = WEAPON_ID_SONIC_MINE;
            break;
        }
    }
}

// Straight ahead with kind 0 or without a target, at an object with kind 1. Returns whether the weapon can do it.
int WPNCtrlRocket::RS_aimAt(const WeaponTarget *target, int kind)
{
    if (!target || kind == 0) {
        this->target = 0;
        return 1;
    }
    if (kind != 1)
        return 0;
    this->target = target;
    return 1;
}

int WPNCtrlRocket::RS_aimAtPosition(const Vec3 *position)
{
    return 0;
}

// The rockets look for a target of this object type by themselves.
int WPNCtrlRocket::RS_aimAtType(int type)
{
    target_type = type;
    target = 0;
    return 1;
}

// Fires from the next port of the ship's model.
int WPNCtrlRocketPorts::RS_fire()
{
    unsigned char next = next_port + 1;

    muzzle = ports[next_port];
    muzzle_object_handle = owner->handle;
    next_port = next % port_count;
    return WPNCtrlRocket::RS_fire();
}
