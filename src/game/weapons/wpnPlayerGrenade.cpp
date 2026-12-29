// The class WPNPlayerGrenade.

class type_info;
#pragma implementation "WPNPlayerGrenade"

#include "hud/target_computer.h"
#include "player/player.h"
#include "player/stats.h"
#include "weapons/weapon.h"

// Finds what a player's grenades need: the controller and the weapon of its owner with this index.
void WPNPlayerGrenade::RS_init(int index)
{
    if (!owner)
        return;
    actor = dynamic_cast<PLAYERactor *>(owner);
    if (!(control_input = owner->RS_getInput()))
        return;
    WPNbasic *weapons = dynamic_cast<WPNbasic *>(character);
    if (!weapons)
        return;
    WPNCtrlBase *weapon = RS_ownerGetWeapon(weapons, index);
    if (!weapon)
        return;
    if (!(control = dynamic_cast<WPNCtrlGrenade *>(weapon)))
        return;

    life_time = 1.5f;
    RS_reset();
    ammo = params.max_ammo;
}

// Does nothing.
void WPNPlayerGrenade::RS_update(float seconds)
{
    char unused[100];
}

// Throws one of a player's grenades at the place that he aims at. It explodes about when it gets there, unless keeps_life_time is set. start: where
// it starts; 0: beside the player's head.
void WPNPlayerGrenade::RS_throw(const Transform *start, int keeps_life_time)
{
    if (!RS_useAmmo())
        return;

    Transform place;
    Vec3 target;
    if (!start) {
        place = *owner->RS_getTransform();
        place.position.RS_addScaled(place.rotation[1], 1.5f);
        place.position.RS_addScaled(place.rotation[0], -0.5f);
    } else {
        place = *start;
    }

    float life_time = this->life_time;
    if (!RS_targetCompGetAimPlace(&target_computer_switch, owner->player, &target))
        target.RS_setAlong(owner->RS_getTransform()->position, owner->RS_getTransform()->rotation[2], 30.0f);
    control->RS_setStart(&place);

    if (!keeps_life_time) {
        if (start) {
            place.rotation[2] = start->rotation[2];
            place.rotation[1] = start->rotation[1];
            place.rotation[0] = start->rotation[0];
        }
        Vec3 from = place.position;
        life_time = RS_grenadeCalcThrow(&place, &from, &target, life_time - 0.5f, 30.0f) + 0.005f;
        control->shot.life_time = life_time;
        control->RS_setStart(&place);
    } else {
        control->shot.life_time = this->life_time;
        control->RS_setStart(&place);
    }
    control->RS_fire();
    RS_statsAddSecondaryShot(&level_stats, owner->player);
}

int WPNPlayerGrenade::RS_getKind()
{
    return PLAYER_WEAPON_GRENADE;
}

// How many grenades a player can have.
float WPNPlayerGrenade::RS_getMaxAmmo()
{
    return params.max_ammo;
}

// Sets how many grenades a player can have.
void WPNPlayerGrenade::RS_setMaxAmmo(int max_ammo)
{
    params.max_ammo = max_ammo;
}

extern "C" {

void fn_7F302588(WPNPlayerGrenade *grenades, float value)
{
    grenades->params.unk_10 = value;
}

}

// Constructor of the grenades of a player on foot. params may be 0.
WPNPlayerGrenade::WPNPlayerGrenade(OBJcharacter &character, PLAYER *owner, const GrenadeParams *params) : WPNplayerSecondary(&character)
{
    this->character = &character;
    this->owner = owner;
    control = 0;
    if (!params) {
        for (int i = 0; i < 4; i++)
            this->params.unk_0[i] = 100;
        this->params.unk_10 = 10.0f;
        this->params.max_ammo = 10;
    } else {
        this->params = *params;
    }
}

void WPNPlayerGrenade::RS_release()
{
}

// Does nothing.
void WPNPlayerGrenade::RS_reset()
{
}

// What a player's grenades do for an event.
void WPNPlayerGrenade::RS_onEvent(WeaponEvent event, WPNPlayerBase *source)
{
    WPNplayerSecondary::RS_onEvent(event, source);
    switch (event) {
    case WEAPON_EVENT_RESET:
        RS_reset();
        ammo = params.max_ammo;
        break;
    case WEAPON_EVENT_CHARGED:
        ignores_release = 1;
        break;
    }
}
