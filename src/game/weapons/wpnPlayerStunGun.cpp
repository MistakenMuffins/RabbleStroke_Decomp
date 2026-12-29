// The class WPNPlayerStunGun.

class type_info;
#pragma implementation "WPNPlayerStunGun"

#include "hud/hud.h"
#include "hud/target_computer.h"
#include "player/input.h"
#include "player/player.h"
#include "weapons/weapon.h"

// Finds what a player's stun gun needs: the controller and the weapon of its owner with this index.
void WPNPlayerStunGun::RS_init(int index)
{
    if (!(control_input = owner->RS_getInput()))
        return;
    WPNbasic *weapons = dynamic_cast<WPNbasic *>(character);
    if (!weapons)
        return;
    WPNCtrlBase *weapon = RS_ownerGetWeapon(weapons, index);
    if (!weapon)
        return;
    if (!(control = dynamic_cast<WPNCtrlStunGun *>(weapon)))
        return;

    RS_reset();
}

// Updates a player's stun gun for one frame. It charges while its button is held and fires when that is let go, if it was charged fully. Meanwhile
// the player's line for aiming is shown.
void WPNPlayerStunGun::RS_update(float seconds)
{
    if (!control)
        return;

    if (control_input->RS_getFirstTrigger() > 0.5f) {
        if (!is_charging) {
            RS_playerStunGunCountAmmo(this);
            is_empty = ammo <= 0;
            is_charging = 1;
        }
        if (held_time < params.charge_time) {
            held_time += seconds;
            if (held_time >= params.charge_time)
                RS_ownerBroadcastWeaponEvent(owner, WEAPON_EVENT_CHARGED, this);
        }
        charge = held_time / params.charge_time;
        if (charge > 1.0f)
            charge = 1.0f;
        if (charge > 0.1f)
            is_aiming = 1;
        if (charge > 0.9f)
            RS_targetCompSetCharged(&target_computer_switch, owner->player, 1);
        RS_crosshairsSetCharge(&crosshairs_switch, owner->player, charge);

        if (is_aiming) {
            TAGpoint point;
            Transform aim = *owner->RS_getTransform();
            aim.position.RS_setAlong(character->transform.position, aim.rotation[2], 5.0f);
            RS_tagPointSetTransform(&point, &aim);
            owner->RS_setAimPoint(&point);
            owner->RS_setAimPointUsed(1);
        }
    } else {
        if (charge >= 1.0f)
            RS_shoot();
        charge = 0.0f;
        held_time = 0.0f;
        RS_targetCompSetCharged(&target_computer_switch, owner->player, 0);
        RS_crosshairsSetCharge(&crosshairs_switch, owner->player, 0.0f);
        is_charging = 0;
        if (is_aiming) {
            owner->RS_setAimPointUsed(0);
            is_aiming = 0;
        }
    }
}

// Fires a player's stun gun. A shot takes 10 from the ammo of the weapon.
void WPNPlayerStunGun::RS_shoot()
{
    control->shot.speed = params.speed;
    control->shot.damage = params.damage;
    control->ignored_object_handle = owner->RS_getObject()->handle;
    control->RS_fire();

    WPNbasic *weapons = dynamic_cast<WPNbasic *>(character);
    if (weapons) {
        float ammo = weapons->RS_getAmmo(0) - 10.0f;
        if (ammo < 0.0f)
            ammo = 0.0f;
        weapons->RS_setAmmo(0, ammo);
    }
    RS_playerStunGunCountAmmo(this);
    RS_ownerBroadcastWeaponEvent(owner, WEAPON_EVENT_2, this);
}

int WPNPlayerStunGun::RS_getKind()
{
    return PLAYER_WEAPON_ION;
}

// Constructor of the stun gun that a player holds. params may be 0.
WPNPlayerStunGun::WPNPlayerStunGun(R3Object *character, PLAYER *owner, const StunGunParams *params)
    : WPNplayerSecondary(owner->RS_getObject())
{
    this->character = character;
    this->owner = owner;
    control = 0;
    is_aiming = 0;
    if (params) {
        this->params = *params;
    } else {
        this->params.speed = 10.0f;
        this->params.damage = 100;
        this->params.charge_time = 5.0f;
    }
}

void WPNPlayerStunGun::RS_release()
{
}

// Puts a player's stun gun back: no charge, and no aiming.
void WPNPlayerStunGun::RS_reset()
{
    charge = 0.0f;
    held_time = 0.0f;
    RS_targetCompSetCharged(&target_computer_switch, owner->player, 0);
    RS_crosshairsSetCharge(&crosshairs_switch, owner->player, 0.0f);
    is_charging = 0;
    if (is_aiming) {
        owner->RS_setAimPointUsed(0);
        is_aiming = 0;
    }
}

// What a player's stun gun does for an event: it counts its ammo again when a weapon has fired.
void WPNPlayerStunGun::RS_onEvent(WeaponEvent event, WPNPlayerBase *source)
{
    WPNplayerSecondary::RS_onEvent(event, source);
    switch (event) {
    case WEAPON_EVENT_RESET:
        RS_reset();
        break;
    case WEAPON_EVENT_FIRED:
        RS_playerStunGunCountAmmo(this);
        break;
    }
}

// Gives a player's stun gun its settings; 0: it keeps those that it has.
void RS_playerStunGunSetSettings(WPNPlayerStunGun *gun, const StunGunParams *params)
{
    if (params)
        gun->params = *params;
}

// Counts how often a player's stun gun can still fire. A shot uses 10 of what its weapon has.
int RS_playerStunGunCountAmmo(WPNPlayerStunGun *gun)
{
    WPNbasic *weapons = dynamic_cast<WPNbasic *>(gun->character);
    if (weapons)
        gun->ammo = (int)(weapons->RS_getAmmo(0) * 0.1f);
    return gun->ammo;
}
