// The classes OBJmilleniumFalconGunLaser, OBJmilleniumFalconGunWeapons and OBJmilleniumFalconGun.

class type_info;
#pragma implementation "OBJmilleniumFalconGunLaser"
#pragma implementation "OBJmilleniumFalconGunWeapons"
#pragma implementation "OBJmilleniumFalconGun"

#include "audio/events.h"
#include "objects/object.h"
#include "weapons/weapon.h"

extern const int falcon_gun_muzzle_order[8]; // {0, 4, 1, 5, 2, 6, 3, 7}: the order of the muzzles
extern const LaserParams falcon_gun_laser_params;
extern const LaserShotParams falcon_gun_laser_shot_params;
extern const float falcon_gun_laser_aim_limit;
extern const NodeNames falcon_gun_node_names;

// Fires a laser with eight muzzles.
int OBJmilleniumFalconGunLaser::RS_fire()
{
    switch (fire_mode) {
    case 0: // one shot, from each muzzle in turn
        RS_laserSetMuzzle(this, falcon_gun_muzzle_order[next_muzzle]);
        next_muzzle = (next_muzzle + 1) & 7;
        return RS_projectileFire(this);

    case 1: // two shots, starting from the next muzzle
        for (unsigned int i = 0; i < 2; i++) {
            RS_laserSetMuzzle(this, falcon_gun_muzzle_order[next_muzzle]);
            next_muzzle = (next_muzzle + 1) & 7;
            if (!RS_projectileFire(this))
                return 0;
        }
        return 1;

    case 2: // all muzzles in order; returns 0 even when every shot was fired
        for (unsigned int i = 0; i < 8; i++) {
            RS_laserSetMuzzle(this, falcon_gun_muzzle_order[i]);
            if (!RS_projectileFire(this))
                return 0;
        }
        break;
    }
    return 0;
}

void OBJmilleniumFalconGunLaser::RS_setOwner(R3Object *owner)
{
    RS_laserSetOwner(this, owner);
    RS_resetSettings(0);
}

void OBJmilleniumFalconGunLaser::RS_resetSettings(int)
{
    RS_laserResetSettings(this, 0);
    next_muzzle = 0;
    fire_mode = 0;
}

void OBJmilleniumFalconGunLaser::RS_setFireMode(int fire_mode)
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

void OBJmilleniumFalconGunWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSetSettings(&laser, &falcon_gun_laser_params, &falcon_gun_laser_shot_params, &falcon_gun_laser_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

WPNCtrlBase *OBJmilleniumFalconGunWeapons::RS_getWeapon(int index)
{
    return &laser;
}

unsigned int OBJmilleniumFalconGunWeapons::RS_getWeaponCount()
{
    return 1;
}

// Fires its laser.
int OBJmilleniumFalconGunWeapons::RS_fireWeapon(int index)
{
    switch (index) {
    case 0:
        return laser.RS_fire();
    default:
        return 0;
    }
}

// Turns the gun of the Millennium Falcon to where it aims: three parts of its model.
void OBJmilleniumFalconGun::RS_resetModelParts()
{
    SIMAhandler &parts = *this;

    RS_simaSetPart(parts, 8, aim_angles[0]);
    RS_simaSetPart(parts, 9, aim_angles[1]);
    RS_simaSetPart(parts, 10, aim_angles[2]);
}

// Sets up the gun of the Millennium Falcon.
void OBJmilleniumFalconGun::RS_init()
{
    node_names = &falcon_gun_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    is_aim_changed = 1;
    RS_resetParts();
    RS_setSoundOn(1);
}

void OBJmilleniumFalconGun::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

void OBJmilleniumFalconGun::RS_setAimPitch(float angle)
{
    if (aim_angles[0] != angle) {
        aim_angles[0] = angle;
        is_aim_changed = 1;
    }
}

// Aims straight ahead.
void OBJmilleniumFalconGun::RS_resetParts()
{
    aim_angles[0] = 0.0f;
    aim_angles[1] = 0.0f;
    aim_angles[2] = 0.0f;
    is_aim_changed = 1;
}

// Passes on where the player aims, if that has changed.
void OBJmilleniumFalconGun::RS_poseParts()
{
    if (is_aim_changed) {
        RS_simaSetPart(*this, 8, aim_angles[0]);
        RS_simaSetPart(*this, 8 + 1, aim_angles[1]);
        RS_simaSetPart(*this, 8 + 2, aim_angles[2]);
        is_aim_changed = 0;
    }
}

void OBJmilleniumFalconGun::RS_update()
{
    RS_simaUpdateModel(*this);
    RS_poseParts();
    RS_weaponsUpdate(*this);
}

void OBJmilleniumFalconGun::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(sound_object, "falcon_gunport_laser");
}

extern "C" {

void RS_falconGunportSetEngineEffect(OBJmilleniumFalconGun *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "falcon_gunport_engine");
    else
        RS_eventTurnOffAtObject(*object, "falcon_gunport_engine");
}

}

void OBJmilleniumFalconGun::RS_delete()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}
