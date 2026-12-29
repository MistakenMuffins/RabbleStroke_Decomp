// The class WPNPlayerShield.

class type_info;
#pragma implementation "WPNPlayerShield"

#include "hud/hud.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "weapons/weapon.h"

// Updates a player's shield for one frame. It is on while its button is held and its charge lasts; while it is off, the charge comes back.
void WPNPlayerShield::RS_update(float seconds)
{
    WPNplayerSecondary::RS_updateTrigger(seconds);
    if (trigger_time > 0.0f) {
        if (!is_used_up && !is_on && charge > 0.1f)
            RS_playerShieldSetOn(this, 1);
    } else {
        is_used_up = 0;
        if (is_on)
            RS_playerShieldSetOn(this, 0);
    }

    if (is_on) {
        charge -= seconds * use_rate;
        if (charge <= 0.0f) {
            charge = 0.0f;
            is_used_up = 1;
            RS_playerShieldSetOn(this, 0);
        }
    } else {
        charge += seconds * refill_rate;
        if (charge > 1.0f)
            charge = 1.0f;
    }
    RS_crosshairsSetCharge(&crosshairs_switch, player->player, charge);
}

int WPNPlayerShield::RS_getKind()
{
    return PLAYER_WEAPON_SHIELD;
}

// Finds the weapon of its ship with this index, which it fires.
void WPNPlayerShield::RS_init(int)
{
    return RS_reset();
}

void WPNPlayerShield::RS_release()
{
}

// Puts a player's shield back: off, with a full charge.
void WPNPlayerShield::RS_reset()
{
    is_on = 0;
    charge = 1.0f;
    sparks_handle = -1;
    is_used_up = 0;
}

// What a player's shield does for an event.
void WPNPlayerShield::RS_onEvent(WeaponEvent event, WPNPlayerBase *source)
{
    WPNplayerSecondary::RS_onEvent(event, source);
    if (event == WEAPON_EVENT_RESET)
        RS_reset();
}

// Turns a player's shield on or off, with its sparks.
void RS_playerShieldSetOn(WPNPlayerShield *shield, int is_on)
{
    if (is_on) {
        if (!shield->is_on) {
            shield->is_on = 1;
            shield->sparks_handle = RS_ionSparksAdd(shield->ship->handle, 2, 0);
        }
    } else if (shield->is_on) {
        shield->is_on = 0;
        if (shield->sparks_handle != -1)
            RS_objectRemoveByHandle(shield->sparks_handle);
        shield->sparks_handle = -1;
    }
}
