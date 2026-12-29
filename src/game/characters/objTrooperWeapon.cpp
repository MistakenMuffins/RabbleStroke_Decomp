// The classes WPNgenericTrooperLaser and WPNgenericTrooper.

class type_info;
#pragma implementation "WPNgenericTrooperLaser"
#pragma implementation "WPNgenericTrooper"

#include "characters/character.h"
#include "levels/level_numbers.h"
#include "models/model_queue.h"
#include "objects/object.h"
#include "weapons/weapon.h"

// How fast the shots of a trooper's laser are at first, see WPNgenericTrooper::RS_initWeapon.
extern const float trooper_laser_speed; // 30
extern const float trooper_laser_slow_speed; // 17

extern const LaserParams trooper_laser_params;
extern const LaserShotParams trooper_laser_shot_params;
extern const float trooper_aim_limit; // 1 degree, in radians
extern const GrenadeShotParams trooper_grenade_params;
extern const StunGunShotParams trooper_stun_gun_params;

// Sets up his laser, his grenades and his stun gun. The shots of his laser start with a speed of 30, or of 17 if the level on the Endurance was played before
// this one; WPNgenericTrooperLaser::RS_fire sets the speed of each shot anew.
void WPNgenericTrooper::RS_initWeapon(R3Object *owner)
{
    WPNCtrlLaser &laser = this->laser;

    RS_weaponsSetOwner(this, owner);
    const LaserParams *params = RS_getLaserParams();
    const LaserShotParams *shot = RS_getLaserShotParams();
    RS_laserSetSettings(&laser, params, shot, RS_getAimLimit());
    RS_laserSetMuzzle(&laser, muzzle_node);
    laser.weapon_type = WEAPON_ID_SMALL_LASER;
    if (RS_levelHistoryGet(0, 1) == LEVEL_NUMBER_B_07_ENDURANCE)
        laser.shot.speed = trooper_laser_slow_speed;
    else
        laser.shot.speed = trooper_laser_speed;

    WPNCtrlGrenade &grenade = this->grenade;
    WPNCtrlStunGun &stun_gun = this->stun_gun;
    RS_grenadesSetSettings(&grenade, RS_getGrenadeParams());
    RS_stunGunSetSettings(&stun_gun, RS_getStunGunParams());
    RS_stunGunSetMuzzle(&stun_gun, muzzle_node);
    stun_gun.weapon_type = WEAPON_ID_SMALL_LASER;
}

const LaserParams *WPNgenericTrooper::RS_getLaserParams()
{
    return &trooper_laser_params;
}

const LaserShotParams *WPNgenericTrooper::RS_getLaserShotParams()
{
    return &trooper_laser_shot_params;
}

const float *WPNgenericTrooper::RS_getAimLimit()
{
    return &trooper_aim_limit;
}

const GrenadeShotParams *WPNgenericTrooper::RS_getGrenadeParams()
{
    return &trooper_grenade_params;
}

const StunGunShotParams *WPNgenericTrooper::RS_getStunGunParams()
{
    return &trooper_stun_gun_params;
}

// Fires the laser of a trooper. How fast the shot is goes by how far away the target is.
int WPNgenericTrooperLaser::RS_fire()
{
    shot.speed = trooper_shot_speed;
    return OBJGndBlokeLaser::RS_fire();
}

// Gives one of a trooper's three weapons: 0: his laser, 1: his grenades, 2: his stun gun.
WPNCtrlBase *WPNgenericTrooper::RS_getWeapon(int index)
{
    switch (index) {
    case 1:
        return &grenade;
    case 2:
        return &stun_gun;
    default:
        return &laser;
    }
}

unsigned int WPNgenericTrooper::RS_getWeaponCount()
{
    return 3;
}
