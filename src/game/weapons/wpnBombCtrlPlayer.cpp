// The class WPNPlayerBomb.

class type_info;
#pragma implementation "WPNPlayerBomb"

#include "hud/hud.h"
#include "hud/target_computer.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "player/player.h"
#include "player/stats.h"
#include "weapons/weapon.h"

// Finds what a player's bombs need: the controller and the weapon of its ship with this index. The level of the upgrade decides how much damage they
// do and whether they break up.
void WPNPlayerBomb::RS_init(int index)
{
    PLAYER *player = dynamic_cast<PLAYER *>(ship);
    control_input = player->RS_getInput();
    control = dynamic_cast<WPNCtrlBomb *>(RS_ownerGetWeapon(dynamic_cast<WPNbasic *>(ship), index));

    int upgrade;
    const VersusSettings *versus = RS_saveGetVersusRules(&current_saved_game, -1);
    if (versus)
        upgrade = versus->second_levels[player->player];
    else
        upgrade = current_saved_game.RS_getUpgrade(UPGRADE_BOMBS);

    int level;
    switch (upgrade) {
    case 1:
        level = 1;
        break;
    case 2:
        level = 2;
        break;
    case 3:
        level = 3;
        break;
    default:
        level = 0;
        break;
    }
    control->params.blast_radius = params.blast_radius;
    control->params.speed = params.speed;
    control->params.damage = params.damage[level];
    control->params.is_cluster = level == 2 || level == 3;
    RS_reset();
    ammo = params.max_ammo;
}

// Updates a player's bombs for one frame. The first press of the button starts the aiming, the next ones let bombs fall. While it aims, the cross
// shows where a bomb would fall.
void WPNPlayerBomb::RS_update(float seconds)
{
    if (!control)
        return;

    WPNplayerSecondary::RS_updateTrigger(seconds);
    if (is_released) {
        if (!is_aiming) {
            RS_setAiming(1);
        } else if (RS_useAmmo()) {
            reload_time_left = params.reload_time;
            control->RS_fire();
            RS_statsAddSecondaryShot(&level_stats, this->player->player);
            if (ammo <= 0)
                RS_setAiming(0);
        }
    }

    reload_time_left -= seconds;
    if (reload_time_left <= 0.0f) {
        reload_time_left = params.reload_time;
        if (ammo < params.max_ammo)
            ammo++;
    }

    if (is_aiming) {
        if (RS_targetDisplayGetBombCamera(&target_display_switch, this->player->player)) {
            float stick = control_input->axis_averages[3];
            if (RS_abs(stick) > 0.3f) {
                int player = this->player->player;
                float value = RS_targetDisplayGetCameraHeight(&target_display_switch, player);
                float step = seconds * -2.0f;
                RS_targetDisplaySetCameraHeight(&target_display_switch, player, value + stick * step);
            }
        }

        RS_bombsSetAngles(control, -80.0f, 0.0f);
        Vec3 place;
        if (RS_bombsFindImpact(control, &place)) {
            RS_targetCompMoveBombCross(&target_computer_switch, this->player->player, &place);
            RS_targetDisplaySetBombPlace(&target_display_switch, this->player->player, &place);
        } else {
            RS_targetCompMoveBombCross(&target_computer_switch, this->player->player, 0);
            RS_targetDisplaySetBombPlace(&target_display_switch, this->player->player, 0);
        }
    }
}

int WPNPlayerBomb::RS_getKind()
{
    return PLAYER_WEAPON_BOMB;
}

WPNPlayerBomb::WPNPlayerBomb(R3Object &ship, const PlayerBombParams *params) : WPNplayerSecondary(&ship)
{
    this->ship = &ship;
    control = 0;
    this->params = *params;
}

void WPNPlayerBomb::RS_release()
{
}

// Puts a player's bombs back: no aiming, and a full time until the next one is there.
void WPNPlayerBomb::RS_reset()
{
    is_aiming = 0;
    reload_time_left = params.reload_time;
    RS_targetCompShowBombCross(&target_computer_switch, player->player, 0);
    RS_targetDisplaySetCameraHeight(&target_display_switch, player->player, 1.0f);
}

// What a player's bombs do for an event: the aiming ends when another weapon fires.
void WPNPlayerBomb::RS_onEvent(WeaponEvent event, WPNPlayerBase *source)
{
    WPNplayerSecondary::RS_onEvent(event, source);
    switch (event) {
    case WEAPON_EVENT_RESET:
        RS_reset();
        ammo = params.max_ammo;
        break;
    case WEAPON_EVENT_CHARGED:
        ignores_release = 1;
        RS_setAiming(0);
        break;
    case WEAPON_EVENT_FIRED:
    case WEAPON_EVENT_ROCKET_BUTTON:
        if (is_aiming)
            RS_setAiming(0);
        break;
    }
}

// Starts or ends the aiming of a player's bombs. It only starts while there are bombs left.
void WPNPlayerBomb::RS_setAiming(int is_on)
{
    if (is_on) {
        if (!is_aiming && ammo > 0) {
            is_aiming = 1;
            player->RS_startBombView();
            RS_targetCompShowBombCross(&target_computer_switch, player->player, 1);
        }
    } else if (is_aiming) {
        is_aiming = 0;
        player->RS_endBombView();
        RS_targetCompShowBombCross(&target_computer_switch, player->player, 0);
    }
}
