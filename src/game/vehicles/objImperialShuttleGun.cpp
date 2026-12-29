// The classes OBJimperialShuttleGunLaser, OBJimperialShuttleGunWeapons and OBJimperialShuttleGun.

class type_info;
#pragma implementation "OBJimperialShuttleGunLaser"
#pragma implementation "OBJimperialShuttleGunWeapons"
#pragma implementation "OBJimperialShuttleGun"

#include "objects/object.h"
#include "weapons/weapon.h"

extern int shuttle_gun_muzzle_order[2]; // {0, 1}: which muzzle to use
extern const LaserParams shuttle_gun_laser_params;
extern const LaserShotParams shuttle_gun_laser_shot_params;
extern const float shuttle_gun_laser_aim_limit;
extern const NodeNames shuttle_gun_node_names;

int OBJimperialShuttleGunLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, alternating between the muzzles
        RS_laserSetMuzzle(this, shuttle_gun_muzzle_order[next_muzzle]);
        next_muzzle ^= 1;
        return RS_projectileFire(this);

    case 1: // two shots, starting from the next muzzle
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, shuttle_gun_muzzle_order[next_muzzle]);
            next_muzzle ^= 1;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;

    case 2: // both muzzles in order; returns 0 even when both shots were fired
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, shuttle_gun_muzzle_order[i]);
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

void OBJimperialShuttleGunLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJimperialShuttleGunLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJimperialShuttleGunLaser::RS_setFireMode(int fire_mode)
{
    this->fire_mode = fire_mode;
    switch (fire_mode) {
    case 1:
        next_muzzle &= ~1;
        break;
    case 2:
        next_muzzle = 0;
        break;
    }
}

void OBJimperialShuttleGunWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSetSettings(&laser, &shuttle_gun_laser_params, &shuttle_gun_laser_shot_params, &shuttle_gun_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

WPNCtrlBase *OBJimperialShuttleGunWeapons::RS_getWeapon(int index)
{
    return &laser;
}

unsigned int OBJimperialShuttleGunWeapons::RS_getWeaponCount()
{
    return 1;
}

// Fires a weapon of the shuttle's gun: it has only the laser.
int OBJimperialShuttleGunWeapons::RS_fireWeapon(int index)
{
    switch (index) {
    case 0:
        return laser.RS_fire();
    default:
        return 0;
    }
}

// Turns the gun of the imperial shuttle to where it aims: three parts of its model.
void OBJimperialShuttleGun::RS_resetModelParts()
{
    SIMAhandler &parts = *this;

    RS_simaSetPart(parts, 2, aim_angles[0]);
    RS_simaSetPart(parts, 3, aim_angles[1]);
    RS_simaSetPart(parts, 4, aim_angles[2]);
}

// Sets up the gun of the imperial shuttle.
void OBJimperialShuttleGun::RS_init()
{
    node_names = &shuttle_gun_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    is_aim_changed = 1;
    RS_resetParts();
}

// Removes what a gun has that a player can sit at: releases its weapons and its model.
void OBJimperialShuttleGun::RS_free()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

void OBJimperialShuttleGun::RS_setAimPitch(float angle)
{
    if (aim_angles[0] != angle) {
        aim_angles[0] = angle;
        is_aim_changed = 1;
    }
}

// Aims straight ahead.
void OBJimperialShuttleGun::RS_resetParts()
{
    aim_angles[0] = 0.0f;
    aim_angles[1] = 0.0f;
    aim_angles[2] = 0.0f;
    is_aim_changed = 1;
}

// Passes on where the player aims, if that has changed.
void OBJimperialShuttleGun::RS_poseParts()
{
    if (is_aim_changed) {
        RS_simaSetPart(*this, 2, aim_angles[0]);
        RS_simaSetPart(*this, 2 + 1, aim_angles[1]);
        RS_simaSetPart(*this, 2 + 2, aim_angles[2]);
        is_aim_changed = 0;
    }
}

void OBJimperialShuttleGun::RS_update()
{
    RS_simaUpdateModel(*this);
    RS_poseParts();
    RS_weaponsUpdate(*this);
}

// The guns that a player can sit at. Removes the gun: its weapon and its model.
void OBJimperialShuttleGun::RS_delete()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}
