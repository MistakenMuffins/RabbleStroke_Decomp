// The class WPNPlayerLaser.

class type_info;
#pragma implementation "WPNPlayerLaser"

#include "characters/character.h"
#include "hud/hud.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "objects/object_search.h"
#include "player/input.h"
#include "player/player.h"
#include "player/stats.h"
#include "weapons/weapon.h"

// Finds what a player's laser needs: the player, the controller, and the weapon of its ship with this index.
void WPNPlayerLaser::RS_init(int index)
{
    if (!player && !(player = dynamic_cast<PLAYER *>(ship)))
        return;
    if (!(input = player->RS_getInput()))
        return;
    WPNbasic *weapons = dynamic_cast<WPNbasic *>(ship);
    if (!weapons)
        return;
    WPNCtrlBase *weapon = RS_ownerGetWeapon(weapons, index);
    if (!weapon)
        return;
    if (!(this->laser = dynamic_cast<WPNCtrlLaser *>(weapon)))
        return;

    if (player && ship && player->RS_getObject()->handle != ship->handle)
        this->laser->ignored_object_handle = player->RS_getObject()->handle;
    salvo_laser = dynamic_cast<WPNCtrlSalvoLaser *>(weapon);
    RS_reset();
    RS_playerLaserSetTargetTypes(this, 0);
    RS_laserSetShotFlags(this->laser, 3);
}

inline int RS_getLaserLevel(const WPNPlayerLaser *laser)
{
    const VersusSettings *versus = RS_saveGetVersusRules(&current_saved_game, -1);

    if (versus)
        return versus->first_upgrades[laser->player->player] != 0;
    return current_saved_game.RS_getUpgrade(UPGRADE_LASERS) == 1;
}

// Gives a player's laser its settings for the level of the upgrade. level_settings may be 0: then it keeps those that it has.
void RS_playerLaserSetLevelSettings(WPNPlayerLaser *laser, int unk_r4, const WPNPlayerLaser::PARABase *const *level_settings)
{
    if (!laser->laser)
        return;

    int level = RS_getLaserLevel(laser);

    if (level_settings)
        laser->level_settings = level_settings;
    laser->level = level;
    if (!laser->level_settings)
        return;

    laser->settings = laser->RS_getLevelSettings(level);

    SalvoShotParams shot;
    float aim_limit = laser->settings->aim_limit * 0.017453292f;

    shot.speed = laser->settings->RS_getSpeed();
    shot.acceleration = laser->settings->acceleration;
    shot.acceleration_start = laser->settings->acceleration_start;
    shot.damage = 10;
    if (laser->salvo_laser) {
        const WPNPlayerLaser::PARASalvo *salvo = dynamic_cast<const WPNPlayerLaser::PARASalvo *>(laser->settings);

        if (salvo) {
            shot.shot_gap = salvo->shot_gap;
            shot.shot_count = salvo->shot_count;
        } else {
            shot.shot_count = 3;
            shot.shot_gap = 0.2f;
        }
        RS_laserSalvoSetSettings(laser->salvo_laser, 0, &shot, &aim_limit);
    } else {
        RS_laserSetSettings(laser->laser, 0, &shot, &aim_limit);
    }
    laser->RS_setAimAngle();
}

// Fires a player's laser. The first shot after a pause and one with a full charge do more damage. Bots hear the shot.
// age: how long ago it was fired, in seconds, for more than one shot in a frame.
void RS_projectileHitCause(WPNPlayerLaser *laser, int is_first, float age)
{
    if (laser->target_types) {
        R3Object *object = laser->muzzle_object_handle != NO_HANDLE ? RS_handleToObject(laser->muzzle_object_handle) : laser->ship;
        Vec3 line; // UNUSED after this
        Transform muzzle;
        const Transform *start;
        if (laser->muzzle == -1) {
            start = &laser->ship->transform;
        } else {
            RS_modelGetNodeTransform(&muzzle, object->model_handle, &object->transform, laser->muzzle);
            start = &muzzle;
        }
        line.RS_setScaled(start->rotation[2], laser->settings->range);
    } else {
        laser->target.object_handle = NO_HANDLE;
    }

    if (laser->charge_time >= laser->settings->charge_time) {
        laser->laser->RS_setFireMode(2);
        laser->laser->RS_setDamage(laser->settings->damages->levels[laser->level].charged);
        RS_statsSetCause(&level_stats, laser->player->player, 2);
    } else if (is_first) {
        laser->laser->RS_setFireMode(1);
        laser->laser->RS_setDamage(laser->settings->damages->levels[laser->level].first);
        RS_statsSetCause(&level_stats, laser->player->player, 1);
    } else {
        laser->laser->RS_setFireMode(0);
        laser->laser->RS_setDamage(laser->settings->damages->levels[laser->level].normal);
        RS_statsSetCause(&level_stats, laser->player->player, 0);
    }
    RS_laserSetShotAge(laser->laser, age);
    laser->laser->RS_fire();
    RS_ownerBroadcastWeaponEvent(laser->player, WEAPON_EVENT_FIRED, laser);
    laser->charge_time = 0.0f;

    HitNews news;
    news.position = laser->ship->transform.position;
    news.flags = 0;
    RS_botsHearHit(&news);
}

// Updates a player's laser for one frame. It fires as soon as its button is pressed, then again and again, the quicker the further it is pressed.
// While it does not fire, its charge grows.
void WPNPlayerLaser::RS_update(float seconds)
{
    if (!this->laser || !level_settings)
        return;

    float trigger = is_second_trigger ? input->RS_getSecondTrigger() : input->RS_getFirstTrigger();
    if (is_blocked)
        trigger = 0.0f;
    trigger = (trigger - settings->trigger_start) / (settings->trigger_end - settings->trigger_start);
    trigger = RS_clamp(trigger, 0.0f, 1.0f);

    if (trigger > 0.0f) {
        if (!is_firing) {
            if (charge_time >= settings->first_shot_gap)
                RS_projectileHitCause(this, 1, 0.0f);
            is_firing = 1;
            wait_time = 0.0f;
        } else if (settings->shot_gap >= 0.0f) {
            float age = 0.0f;
            float gap = RS_lerp(settings->shot_gap * settings->slowest_gap, settings->shot_gap, trigger);
            while (wait_time >= gap) {
                RS_projectileHitCause(this, 0, age);
                age += gap;
                wait_time -= gap;
            }
            wait_time += seconds;
        }
    } else {
        is_firing = 0;
    }

    float charge = RS_playerLaserGetCharge(this);
    RS_crosshairsSetLaserCharge(&crosshairs_switch, player->player, charge);
    if (charge_time < 1e37f)
        charge_time += seconds;
}

PLAYER *WPNPlayerLaser::RS_getPlayer()
{
    return player;
}

// The object that the weapon belongs to.
R3Object *WPNPlayerLaser::RS_getShip()
{
    return ship;
}

// Constructor of a player's laser. owner may be 0: then the ship itself is the player.
WPNPlayerLaser::WPNPlayerLaser(R3Object &ship, int muzzle, int muzzle_object_handle, PLAYER *owner)
    : WPNPlayerBase(owner ? owner->RS_getObject() : &ship)
{
    this->ship = &ship;
    laser = 0;
    level_settings = 0;
    this->muzzle_object_handle = muzzle_object_handle;
    this->muzzle = muzzle;
    target.object_handle = -1;
    is_second_trigger = 1;
}

// Sets the muzzle from which a player's laser looks for a target.
void RS_playerLaserSetSearchMuzzle(WPNPlayerLaser *laser, int muzzle, int object_handle)
{
    laser->muzzle_object_handle = object_handle;
    laser->muzzle = muzzle;
}

int WPNPlayerLaser::RS_getKind()
{
    return PLAYER_WEAPON_LASER;
}

void WPNPlayerLaser::RS_release()
{
}

// Sets which types of objects a player's laser aims at by itself; 0: none, it fires straight ahead.
void RS_playerLaserSetTargetTypes(WPNPlayerLaser *laser, const int *target_types)
{
    laser->target_types = target_types;
    if (!target_types) {
        laser->laser->RS_aimAt(0, 0);
        laser->target.object_handle = NO_HANDLE;
    } else {
        laser->RS_setAimAngle();
    }
}

// Puts a player's laser back: it is not firing and has its full charge.
void WPNPlayerLaser::RS_reset()
{
    is_firing = 0;
    charge_time = 1e37f;
    wait_time = 0.0f;
}

// Sets the object whose model has the muzzles of a player's laser.
void WPNPlayerLaser::RS_setMuzzleObject(int object_handle)
{
    if (this->laser)
        RS_laserSetMuzzleObject(this->laser, object_handle);
    if (salvo_laser)
        RS_laserSetMuzzleObject(salvo_laser, object_handle);
}

// Sets an object that a player's laser does not hit.
void WPNPlayerLaser::RS_ignoreObject(int object_handle)
{
    if (this->laser)
        this->laser->ignored_object_handle = object_handle;
    if (salvo_laser)
        salvo_laser->ignored_object_handle = object_handle;
}

int WPNPlayerLaser::RS_aimAt(const WeaponTarget *target, int kind)
{
    return this->laser->RS_aimAt(target, kind);
}

int WPNPlayerLaser::RS_aimAtPosition(const Vec3 *position)
{
    return this->laser->RS_aimAtPosition(position);
}

// Sets whether a player's laser aims at where its target is going to be.
void WPNPlayerLaser::RS_setLeadsTarget(int leads_target)
{
    this->laser->RS_setLeadsTarget(leads_target);
}

// How far a player's laser is charged for its next shot, from 0 to 1.
float RS_playerLaserGetCharge(const WPNPlayerLaser *laser)
{
    if (!laser->laser || !laser->settings)
        return 0.0f;
    return RS_min(laser->charge_time, laser->settings->charge_time) / laser->settings->charge_time;
}

// Handles an event for a player's laser: 5 and 6 are for a laser on the second button, 7 and 8 for one on the first. The first of each pair locks it,
// the other one lets it fire again.
void WPNPlayerLaser::RS_onEvent(WeaponEvent event, WPNPlayerBase *source)
{
    WPNPlayerBase::RS_onEvent(event, source);
    switch (event) {
    case WEAPON_EVENT_LOCK_SECOND:
        if (is_second_trigger)
            is_blocked = 1;
        break;
    case WEAPON_EVENT_UNLOCK_SECOND:
        if (is_second_trigger)
            is_blocked = 0;
        break;
    case WEAPON_EVENT_LOCK_FIRST:
        if (!is_second_trigger)
            is_blocked = 1;
        break;
    case WEAPON_EVENT_UNLOCK_FIRST:
        if (!is_second_trigger)
            is_blocked = 0;
        break;
    }
}
