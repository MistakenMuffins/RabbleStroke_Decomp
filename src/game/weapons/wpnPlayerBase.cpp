// The classes WPNPlayerBase and WPNplayerSecondary.

class type_info;
#pragma implementation "WPNPlayerBase"
#pragma implementation "WPNplayerSecondary"

#include "hud/hud.h"
#include "hud/target_computer.h"
#include "player/input.h"
#include "player/player.h"
#include "weapons/weapon.h"

WPNPlayerBase::WPNPlayerBase(R3Object *ship)
{
    is_blocked = 0;
    player = dynamic_cast<PLAYER *>(ship);
}

WPNplayerSecondary::WPNplayerSecondary(R3Object *ship) : WPNPlayerBase(ship)
{
    trigger_time = 0.0f;
    is_released = 0;
    ignores_release = 0;
    ammo = 0;
    is_first_trigger_off = 0;
    is_second_trigger_off = 0;
    player = dynamic_cast<PLAYER *>(ship);
    if (!player) {
        input = 0;
    } else {
        input = player->RS_getInput();
        trigger_kind = 0;
    }
}

// The usual ones do nothing.
void WPNPlayerBase::RS_setMuzzleObject(int object_handle)
{
}

// The usual ones do nothing.
void WPNPlayerBase::RS_ignoreObject(int object_handle)
{
}

// The usual one does nothing.
void WPNPlayerBase::RS_setLeadsTarget(int leads_target)
{
}

PLAYER *WPNplayerSecondary::RS_getPlayer()
{
    return player;
}

// The usual one cannot aim.
int WPNPlayerBase::RS_aimAt(const WeaponTarget *target, int kind)
{
    return 0;
}

// The usual one cannot aim.
int WPNPlayerBase::RS_aimAtPosition(const Vec3 *position)
{
    return 0;
}

PLAYERWeaponManager::PLAYERWeaponManager()
{
    for (unsigned int i = 0; i < 4; i++)
        weapons[i] = 0;
}

// Does nothing.
void fn_7F2FE520(PLAYERWeaponManager *player)
{
}

// Takes all weapons away from a player.
void PLAYERWeaponManager::RS_removeAllWeapons()
{
    for (unsigned int i = 0; i <= PLAYER_WEAPON_SLOTS - 1; i++) {
        if (weapons[i])
            RS_removeWeapon(weapons[i]);
    }
}

// Takes a weapon away from a player, out of all slots that it is in.
void PLAYERWeaponManager::RS_removeWeapon(WPNPlayerBase *weapon)
{
    if (weapon) {
        for (unsigned int i = 0; i < PLAYER_WEAPON_SLOTS; i++) {
            if (weapons[i] == weapon) {
                RS_crosshairsSetWeapon(&crosshairs_switch, weapons[i], 1);
                weapons[i]->RS_release();
                weapons[i] = 0;
            }
        }
    }
}

// Puts another weapon, or none, into one of a player's slots.
// index: which weapon of his ship that is, see WPNPlayerBase::RS_init.
void RS_ownerSetWeaponSlot(PLAYERWeaponManager *owner, int slot, WPNPlayerBase *weapon, int index)
{
    if (owner->weapons[slot]) {
        RS_crosshairsSetWeapon(&crosshairs_switch, owner->weapons[slot], 1);
        owner->weapons[slot]->RS_release();
    }
    owner->weapons[slot] = weapon;
    if (weapon) {
        weapon->RS_init(index);
        RS_crosshairsSetWeapon(&crosshairs_switch, owner->weapons[slot], 0);
    }
}

// The weapon in one of a player's slots, or 0.
WPNPlayerBase *PLAYERWeaponManager::RS_getWeapon(int slot)
{
    return weapons[slot];
}

// Updates a player's weapons for one frame.
void PLAYERWeaponManager::RS_updateWeapons(float seconds)
{
    for (unsigned int i = 0; i <= PLAYER_WEAPON_SLOTS - 1; i++) {
        if (weapons[i])
            weapons[i]->RS_update(seconds);
    }
}

// Tells all of a player's weapons about an event.
void RS_ownerBroadcastWeaponEvent(PLAYERWeaponManager *player, WeaponEvent event, WPNPlayerBase *source)
{
    for (unsigned int i = 0; i < 4; i++) {
        if (player->weapons[i])
            player->weapons[i]->RS_onEvent(event, source);
    }
}

// Tells a player's weapons that their muzzles belong to another object.
void PLAYERWeaponManager::RS_setMuzzleObject(int object_handle)
{
    for (unsigned int i = 0; i <= PLAYER_WEAPON_SLOTS - 1; i++) {
        if (weapons[i])
            weapons[i]->RS_setMuzzleObject(object_handle);
    }
}

// Tells a player's weapons of an object that their shots do not hit, next to their owner.
void PLAYERWeaponManager::RS_ignoreObject(int object_handle)
{
    for (unsigned int i = 0; i <= PLAYER_WEAPON_SLOTS - 1; i++) {
        if (weapons[i])
            weapons[i]->RS_ignoreObject(object_handle);
    }
}

WPNplayerSecondary::~WPNplayerSecondary()
{
}

// Looks at the button of a rocket or grenade launcher: how long it has been held, and whether it was let go in this frame.
void WPNplayerSecondary::RS_updateTrigger(float seconds)
{
    if (!input)
        return;

    float pressure;

    if (trigger_kind) {
        if (!is_second_trigger_off && !is_blocked)
            pressure = input->RS_getSecondTrigger();
        else
            pressure = 0.0f;
    } else {
        if (!is_first_trigger_off && !is_blocked)
            pressure = input->RS_getFirstTrigger();
        else
            pressure = 0.0f;
    }

    if (pressure > 0.5f) {
        trigger_time += seconds;
        this->is_released = 0;
    } else {
        int is_released = trigger_time > 0.0f && !ignores_release;

        ignores_release = 0;
        trigger_time = 0.0f;
        this->is_released = is_released;
    }
}

extern "C" {

// Does nothing.
void fn_7F2FE970(WPNplayerSecondary *weapon)
{
}

}

// The object that a player's weapon belongs to.
R3Object *WPNplayerSecondary::RS_getShip()
{
    return player->RS_getObject();
}

// What all of a player's weapons with a button of their own do for an event. 5 to 8 lock and unlock the two buttons; then, and at the start, the
// button counts as not pressed until it was let go.
void WPNplayerSecondary::RS_onEvent(WeaponEvent event, WPNPlayerBase *source)
{
    int is_button_reset = 0;

    WPNPlayerBase::RS_onEvent(event, source);
    switch (event) {
    case WEAPON_EVENT_LOCK_SECOND:
        is_second_trigger_off = 1;
        is_button_reset = 1;
        break;
    case WEAPON_EVENT_UNLOCK_SECOND:
        is_second_trigger_off = 0;
        is_button_reset = 1;
        break;
    case WEAPON_EVENT_LOCK_FIRST:
        is_first_trigger_off = 1;
        is_button_reset = 1;
        break;
    case WEAPON_EVENT_UNLOCK_FIRST:
        is_first_trigger_off = 0;
        is_button_reset = 1;
        break;
    case WEAPON_EVENT_RESET:
        is_button_reset = 1;
        break;
    }
    if (is_button_reset) {
        trigger_time = 0.0f;
        is_released = 0;
        ignores_release = 1;
    }
}

// What all weapons of a player do for an event: WEAPON_EVENT_RESET and WEAPON_EVENT_WINGS_OPEN let them fire, WEAPON_EVENT_WINGS_CLOSED and the last
// two hide the targeting computer's picture.
void WPNPlayerBase::RS_onEvent(WeaponEvent event, WPNPlayerBase *source)
{
    switch (event) {
    case WEAPON_EVENT_WINGS_OPEN:
        is_blocked = 0;
        RS_targetCompSetHidden(&target_computer_switch, player->player, 0, 0);
        break;
    case WEAPON_EVENT_RESET:
        is_blocked = 0;
        RS_targetCompSetHidden(&target_computer_switch, player->player, 0, 1);
        break;
    case WEAPON_EVENT_WINGS_CLOSED:
    case WEAPON_EVENT_11:
        is_blocked = 1;
        RS_targetCompSetHidden(&target_computer_switch, player->player, 1, 0);
        break;
    case WEAPON_EVENT_12:
        is_blocked = 0;
        RS_targetCompSetHidden(&target_computer_switch, player->player, 0, 0);
        break;
    }
}
