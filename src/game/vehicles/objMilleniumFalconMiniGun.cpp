// The classes OBJmilleniumFalconMiniGunLaser, OBJmilleniumFalconMiniGunWeapons and OBJmilleniumFalconMiniGun.

class type_info;
#pragma implementation "OBJmilleniumFalconMiniGunLaser"
#pragma implementation "OBJmilleniumFalconMiniGunWeapons"
#pragma implementation "OBJmilleniumFalconMiniGun"

#include "objects/object.h"
#include "weapons/weapon.h"

extern const LaserParams falcon_mini_gun_laser_params;
extern const LaserShotParams falcon_mini_gun_laser_shot_params;
extern const float falcon_mini_gun_laser_aim_limit;
extern const NodeNames falcon_mini_gun_node_names;

void OBJmilleniumFalconMiniGunLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJmilleniumFalconMiniGunLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

// Fires the laser of the Millennium Falcon's small gun.
int OBJmilleniumFalconMiniGunLaser::RS_fire()
{
    RS_laserSetMuzzle(this, falcon_mini_gun_muzzles[0]);
    return RS_projectileFire(this);
}

void OBJmilleniumFalconMiniGunLaser::RS_setFireMode(int fire_mode)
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

void OBJmilleniumFalconMiniGunWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSetSettings(&laser, &falcon_mini_gun_laser_params, &falcon_mini_gun_laser_shot_params, &falcon_mini_gun_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

WPNCtrlBase *OBJmilleniumFalconMiniGunWeapons::RS_getWeapon(int index)
{
    return &laser;
}

unsigned int OBJmilleniumFalconMiniGunWeapons::RS_getWeaponCount()
{
    return 1;
}

// Fires the small gun of the Millennium Falcon, its only weapon. Returns whether there was a shot.
int OBJmilleniumFalconMiniGunWeapons::RS_fireWeapon(int index)
{
    switch (index) {
    case 0:
        RS_laserSetMuzzle(&laser, falcon_mini_gun_muzzles[0]);
        return RS_projectileFire(&laser);
    default:
        return 0;
    }
}

// Turns the small gun of the Millennium Falcon to where it aims: two parts of its model.
void OBJmilleniumFalconMiniGun::RS_resetModelParts()
{
    SIMAhandler &parts = *this;

    RS_simaSetPart(parts, 1, aim_angles[0]);
    RS_simaSetPart(parts, 2, aim_angles[1]);
}

// Sets up the small gun of the Millennium Falcon.
void OBJmilleniumFalconMiniGun::RS_init()
{
    node_names = &falcon_mini_gun_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    is_aim_changed = 1;
    RS_resetParts();
}

void OBJmilleniumFalconMiniGun::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

void OBJmilleniumFalconMiniGun::RS_setAimPitch(float angle)
{
    if (aim_angles[0] != angle) {
        aim_angles[0] = angle;
        is_aim_changed = 1;
    }
}

// Aims straight ahead.
void OBJmilleniumFalconMiniGun::RS_resetParts()
{
    aim_angles[0] = 0.0f;
    aim_angles[1] = 0.0f;
    is_aim_changed = 1;
}

// Passes on where the player aims, if that has changed.
void OBJmilleniumFalconMiniGun::RS_poseParts()
{
    if (is_aim_changed) {
        RS_simaSetPart(*this, 1, aim_angles[0]);
        RS_simaSetPart(*this, 2, aim_angles[1]);
        is_aim_changed = 0;
    }
}

void OBJmilleniumFalconMiniGun::RS_update()
{
    RS_simaUpdateModel(*this);
    RS_poseParts();
    RS_weaponsUpdate(*this);
}

void OBJmilleniumFalconMiniGun::RS_delete()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}
