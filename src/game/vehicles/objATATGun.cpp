// The classes OBJaTATGunWeapons, OBJaTATGun and OBJaTATGunLaser.

class type_info;
#pragma implementation "OBJaTATGunWeapons"
#pragma implementation "OBJaTATGun"
#pragma implementation "OBJaTATGunLaser"

#include "objects/object.h"
#include "player_craft/player_gun.h"

extern const LaserParams atat_gun_laser_params;
extern const SalvoShotParams atat_gun_shot_params;
extern const float atat_gun_aim_limit;

OBJaTATGun::OBJaTATGun(int type) : OBJcraft(type), SIMAhandler(this)
{
}

void OBJaTATGunWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &atat_gun_laser_params, &atat_gun_shot_params, &atat_gun_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

WPNCtrlBase *OBJaTATGunWeapons::RS_getWeapon(int index)
{
    return &laser;
}

void OBJaTATGun::RS_resetModelParts()
{
}

// Sets up the gun on an AT-AT: its weapons, and how much damage its laser does.
void OBJaTATGun::RS_init()
{
    node_names = &atat_gun_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
}

// Removes what a gun has that a player can sit at: releases its weapons and its model.
void OBJaTATGun::RS_free()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Moves the model and updates its weapons for one frame.
void OBJaTATGun::RS_update()
{
    RS_simaUpdateModel(*this);
    RS_weaponsUpdate(*this);
}

// The guns that a player can sit at. Removes the gun: its weapon and its model.
void OBJaTATGun::RS_delete()
{
    RS_weaponsRelease(*this);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}
