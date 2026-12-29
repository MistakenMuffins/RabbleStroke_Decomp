// The class WPNCtrlStunGun.

class type_info;
#pragma implementation "WPNCtrlStunGun"

#include "characters/character.h"
#include "objects/object.h"
#include "weapons/weapon.h"

// Makes a shot at its muzzle, or where the owner is if it has none.
int WPNCtrlStunGun::RS_fire()
{
    Transform start;

    if (muzzle_object_handle != -1 && muzzle != -1) {
        R3Object *object = RS_handleToObject(muzzle_object_handle);
        if (!object)
            return 0;
        RS_modelGetNodeTransform(&start, object->model_handle, &object->transform, muzzle);
    } else {
        start = owner->transform;
    }

    WPNstunGun *shot = RS_stunShotCreate(&start, this->shot.speed, this->shot.damage, this->shot.size, owner->handle, this->shot.last_size,
                                         this->shot.size_time);
    if (shot)
        RS_stunShotIgnoreObject(shot, ignored_object_handle);
    weapons->RS_playWeaponSound(index, &start, 0);
    return 1;
}

int WPNCtrlStunGun::RS_getKind()
{
    return 0;
}

void WPNCtrlStunGun::RS_setOwner(R3Object *owner)
{
    RS_weaponBaseSetOwner(this, owner);
    RS_resetSettings(0);
}

void WPNCtrlStunGun::RS_resetSettings(int)
{
    shot.speed = 20.0f;
    shot.damage = 100;
    target = 0;
}

// Sets the muzzle of a stun gun, which belongs to its owner.
void RS_stunGunSetMuzzle(WPNCtrlStunGun *gun, int muzzle)
{
    gun->muzzle = muzzle;
    gun->muzzle_object_handle = gun->owner->handle;
}

// Sets the speed, the damage and the sizes of a stun gun's shots; params 0 leaves them.
void RS_stunGunSetSettings(WPNCtrlStunGun *gun, const StunGunShotParams *params)
{
    if (params)
        gun->shot = *params;
}

// Straight ahead with kind 0 or without a target, at an object with kind 1. Returns whether the weapon can do it.
int WPNCtrlStunGun::RS_aimAt(const WeaponTarget *target, int kind)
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

int WPNCtrlStunGun::RS_aimAtPosition(const Vec3 *position)
{
    return 0;
}
