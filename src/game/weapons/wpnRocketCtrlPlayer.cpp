// The classes WPNplayerRocket and WPNplayerLockingRocket.

class type_info;
#pragma implementation "WPNplayerRocket"
#pragma implementation "WPNplayerLockingRocket"

#include "hud/target_computer.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "player/player.h"
#include "player/stats.h"
#include "weapons/locking_rocket.h"
#include "weapons/weapon.h"

// Finds what a player's rockets need: the weapon of its ship with this index. In a multiplayer level the settings say which rockets they are and how
// good, else the upgrade of that kind says how good.
void WPNplayerRocket::RS_init(int index)
{
    if (!player)
        return;
    WPNbasic *weapons = dynamic_cast<WPNbasic *>(ship);
    if (!weapons)
        return;
    WPNCtrlBase *weapon = RS_ownerGetWeapon(weapons, index);
    if (!weapon)
        return;
    if (!(control = dynamic_cast<WPNCtrlRocket *>(weapon)))
        return;

    RS_reset();
    ammo = params.max_ammo;

    RocketShotParams shot;
    const VersusSettings *versus = RS_saveGetVersusRules(&current_saved_game, -1);
    if (versus) {
        unsigned char versus_kind;
        unsigned char level;
        if (index == 0) {
            unsigned char upgrade = versus->first_upgrades[player->player];
            level = upgrade >> 4;
            versus_kind = upgrade & 15;
        } else {
            versus_kind = versus->second_kinds[player->player];
            level = versus->second_levels[player->player];
        }

        int kind;
        switch (versus_kind) {
        case 0:
            kind = 1;
            break;
        case 1:
            kind = 2;
            break;
        case 2:
            kind = 0;
            break;
        case 4:
            kind = 5;
            break;
        default:
            control = 0;
            return;
        }

        switch (level) {
        case 1:
            homing_level = 1;
            break;
        case 2:
            homing_level = 2;
            break;
        case 3:
            homing_level = 3;
            break;
        default:
            homing_level = 0;
            break;
        }

        switch (kind) {
        case ROCKET_CLUSTER_MISSILE:
            shot.speed = 500.0f;
            shot.damage = cluster_missile_damages[homing_level];
            break;
        case ROCKET_PROTON_TORPEDO:
            shot.speed = 400.0f;
            shot.damage = torpedo_damages[homing_level];
            break;
        case ROCKET_SONIC_MINE:
            shot.speed = 400.0f;
            shot.damage = torpedo_damages[homing_level];
            break;
        case ROCKET_CONCUSSION_MISSILE:
        default:
            shot.speed = 500.0f;
            shot.damage = concussion_missile_damages[homing_level];
            break;
        }
        shot.kind = kind;
        control->RS_setKind(&shot, 0);
    } else {
        int level;
        if (control->shot.kind == ROCKET_PROTON_TORPEDO)
            level = current_saved_game.RS_getUpgrade(UPGRADE_PROTON_TORPEDOES);
        else if (control->shot.kind == ROCKET_CLUSTER_MISSILE)
            level = current_saved_game.RS_getUpgrade(UPGRADE_CLUSTER_MISSILES);
        else if (control->shot.kind == ROCKET_CONCUSSION_MISSILE)
            level = current_saved_game.RS_getUpgrade(UPGRADE_CONCUSSION_MISSILES);
        else
            level = 0;

        switch (level) {
        case 1:
            homing_level = 1;
            break;
        case 2:
            homing_level = 2;
            break;
        case 3:
            homing_level = 3;
            break;
        default:
            homing_level = 0;
            break;
        }

        shot.kind = control->shot.kind;
        shot.speed = params.speed;
        shot.damage = params.damage[homing_level];
        control->RS_setKind(&shot, 0);
    }
}

// Updates a player's rockets for one frame. From the second level of the upgrade on, the first press of the button looks for a target and the next
// one fires; cluster missiles find a target of their own. Sonic mines come back after a while.
void WPNplayerRocket::RS_update(float seconds)
{
    if (!control)
        return;

    int needs_lock = 0;
    int is_homing = homing_level == 2 || homing_level == 3;
    if (is_homing && control->shot.kind != ROCKET_CLUSTER_MISSILE)
        needs_lock = 1;

    WPNplayerSecondary::RS_updateTrigger(seconds);
    if (is_released) {
        if (ammo > 0) {
            if (needs_lock && !is_locking) {
                is_locking = 1;
                RS_targetCompSetMaxLocks(&target_computer_switch, player->player, 1);
                RS_targetCompSetLockMode(&target_computer_switch, player->player, 1);
            } else {
                RS_useAmmo();
                control->is_unguided = 1;
                control->RS_aimAt(0, 0);
                if (needs_lock) {
                    WeaponTarget target;
                    if (RS_targetCompTakeLocks(&target_computer_switch, player->player, &target, 1)) {
                        if (control->homing.turn_speed > 0.0f)
                            control->is_unguided = 0;
                        control->RS_aimAt(&target, 1);
                    }
                    is_locking = 0;
                    RS_targetCompSetLockMode(&target_computer_switch, player->player, 0);
                    RS_targetCompClearLocks(&target_computer_switch, player->player);
                }
                if (is_homing && control->shot.kind == ROCKET_CLUSTER_MISSILE) {
                    switch (player->RS_getObject()->affiliation) {
                    case SIDE_TEAM_1:
                        control->RS_aimAtType(GRP_AIMING_AID_TEAM_1);
                        break;
                    case SIDE_TEAM_2:
                        control->RS_aimAtType(GRP_AIMING_AID_TEAM_2);
                        break;
                    case SIDE_TEAM_3:
                        control->RS_aimAtType(GRP_AIMING_AID_TEAM_3);
                        break;
                    case SIDE_TEAM_4:
                        control->RS_aimAtType(GRP_AIMING_AID_TEAM_4);
                        break;
                    default:
                        control->RS_aimAtType(GRP_AIMING_AID_TEAM_1);
                        break;
                    }
                    if (control->homing.turn_speed > 0.0f)
                        control->is_unguided = 0;
                }
                RS_fireOne();
                unk_88(0);
            }
        } else {
            unk_88(0);
        }
    }

    if (control->shot.kind == ROCKET_SONIC_MINE && ammo < params.max_ammo) {
        reload_progress += seconds;
        if (reload_progress >= reload_time) {
            ammo++;
            reload_progress -= reload_time;
        }
    }
    RS_hudMax();
}

// Updates the weapon with the locking rockets for one frame: it locks on while the button is held and fires all rockets in turn
// when it is let go. After a short press without a target it fires one rocket that swerves.
void WPNplayerLockingRocket::RS_update(float seconds)
{
    if (!control)
        return;

    unsigned int count;
    float last_trigger_time = trigger_time;

    WPNplayerSecondary::RS_updateTrigger(seconds);

    int room = max_locks - queue_count;

    if (ammo < max_locks)
        room = ammo - queue_count;

    RS_targetCompSetMaxLocks(&target_computer_switch, player->player, RS_getLockLimit());

    switch (tap_state) {
    case ROCKET_TAP_READY:
        tap_time = RS_max(tap_time - seconds, 0.0f);
        if (trigger_kind && trigger_time <= 0.0f)
            RS_targetCompSetTapFlag(&target_computer_switch, player->player, 1, 0);
        break;
    case ROCKET_TAP_FIRED:
        tap_time -= seconds * 2.0f;
        if (tap_time <= 0.0f) {
            tap_time = 0.5f;
            tap_state = ROCKET_TAP_READY;
        }
        break;
    case ROCKET_TAP_WAITING:
        tap_time += seconds * 2.0f;
        if (tap_time >= 1.0f) {
            if (RS_useAmmo()) {
                int flight_pattern = control->flight_pattern;

                control->flight_pattern = 4;
                control->homing_level = 1;
                control->RS_aimAt(0, 0);
                control->is_unguided = 1;
                RS_fireOne();
                unk_88(0);
                control->homing_level = 0;
                control->flight_pattern = flight_pattern;
            }
            if (trigger_kind)
                RS_targetCompSetTapFlag(&target_computer_switch, player->player, 1, 0);
            tap_state = ROCKET_TAP_FIRED;
        }
        break;
    }

    if (is_released) {
        count = RS_targetCompTakeLocks(&target_computer_switch, player->player, &queue[queue_count],
            ROCKET_QUEUE_SIZE - queue_count);

        if (count) {
            RS_targetCompClearLocks(&target_computer_switch, player->player);
            if (queue_count == 0) {
                launch_count = 0;
                launch_wait = 0.0f;
            }
            queue_count += count;
        } else if (last_trigger_time <= 0.15f && room) {
            switch (tap_state) {
            case ROCKET_TAP_READY:
                if (tap_time > 0.0f)
                    break;
                // Falls through.
            case ROCKET_TAP_FIRED:
                if (trigger_kind)
                    RS_targetCompSetTapFlag(&target_computer_switch, player->player, 0, 0);
                tap_state = ROCKET_TAP_WAITING;
                break;
            case ROCKET_TAP_WAITING:
                break;
            }
        }
    }

    if (trigger_time > 0.0f) {
        if (!was_held)
            RS_ownerBroadcastWeaponEvent(player, WEAPON_EVENT_ROCKET_BUTTON, this);
        was_held = 1;
    } else {
        was_held = 0;
    }

    if (room && trigger_time > 0.1f) {
        RS_targetCompSetLockMode(&target_computer_switch, player->player, 1);
        RS_targetCompSetMaxLocks(&target_computer_switch, player->player, room);
    } else {
        RS_targetCompSetLockMode(&target_computer_switch, player->player, 0);
    }

    if (queue_count) {
        launch_wait -= seconds;
        if (launch_wait <= 0.0f) {
            if (RS_useAmmo()) {
                control->RS_aimAt(queue, 1);
                if (control->homing.turn_speed > 0.0f)
                    control->is_unguided = 0;
                if (control->shot.kind == ROCKET_CLUSTER_MISSILE) {
                    R3Object *object = RS_handleToObject(queue[0].object_handle);

                    if (object) {
                        switch (object->affiliation) {
                        case SIDE_TEAM_1:
                            control->RS_aimAtType(GRP_AIMING_AID_TEAM_2);
                            break;
                        case SIDE_TEAM_2:
                            control->RS_aimAtType(GRP_AIMING_AID_TEAM_1);
                            break;
                        default:
                            control->RS_aimAtType(GRP_AIMING_AID_TEAM_1);
                            break;
                        }
                    }
                }
                RS_fireOne();
                unk_88(0);
            } else {
                unk_88(0);
            }

            queue_count--;
            if (queue_count) {
                launch_count++;
                launch_wait = salvo_size == 0 || launch_count % salvo_size == 0
                    ? salvo_wait : shot_wait;
                for (count = 0; count < queue_count; count++)
                    queue[count] = queue[count + 1];
            }
        }
    }

    if (ammo < params.max_ammo) {
        reload_progress += seconds;
        if (reload_progress >= reload_time) {
            ammo++;
            reload_progress -= reload_time;
        }
    }

    RS_hudMax();
}

extern "C" {

// Does nothing.
void fn_7F30E8B4(WPNplayerRocket *rockets, int unk_r4)
{
}

}

int WPNplayerRocket::RS_getKind()
{
    return PLAYER_WEAPON_ROCKET;
}

WPNplayerRocket::WPNplayerRocket(R3Object &ship, const RocketParams *params) : WPNplayerSecondary(&ship)
{
    this->ship = &ship;
    control = 0;
    reload_time = 10.0f;
    RS_resetRegen();
    this->params = *params;
}

void WPNplayerRocket::RS_release()
{
}

// Fires one rocket of a player and tells his other weapons and the statistics.
void WPNplayerRocket::RS_fireOne()
{
    control->RS_fire();
    if (trigger_kind)
        RS_ownerBroadcastWeaponEvent(player, WEAPON_EVENT_FIRED, this);
    else
        RS_ownerBroadcastWeaponEvent(player, WEAPON_EVENT_2, this);
    RS_statsAddSecondaryShot(&level_stats, player->player);
}

// Puts a player's rockets back: no locks.
void WPNplayerRocket::RS_reset()
{
    is_locking = 0;
    RS_targetCompSetLockMode(&target_computer_switch, player->player, 0);
    RS_targetCompClearLocks(&target_computer_switch, player->player);
}

// Starts the wait for a player's next rocket again.
void WPNplayerRocket::RS_resetRegen()
{
    reload_progress = 0.0f;
}

// What a player's rockets do for an event: a locked target is forgotten when another weapon is charged.
void WPNplayerRocket::RS_onEvent(WeaponEvent event, WPNPlayerBase *source)
{
    WPNplayerSecondary::RS_onEvent(event, source);
    switch (event) {
    case WEAPON_EVENT_CHARGED:
        ignores_release = 1;
        RS_targetCompSetLockMode(&target_computer_switch, player->player, 0);
        RS_targetCompClearLocks(&target_computer_switch, player->player);
        is_locking = 0;
        break;
    case WEAPON_EVENT_RESET:
        RS_reset();
        ammo = params.max_ammo;
        break;
    }
}

WPNplayerLockingRocket::WPNplayerLockingRocket(R3Object &ship, const LockingRocketParams *params, PLAYERaiming &aiming)
    : WPNplayerRocket(ship, params)
{
    salvo_size = params->salvo_size;
    shot_wait = params->shot_wait;
    salvo_wait = params->salvo_wait;
    reload_time = params->reload_time;
    this->aiming = &aiming;
    tap_state = 0;
    queue_count = 0;
    launch_count = 0;
    was_held = 0;
    max_locks = 4;
    unk_c4 = 1;
    tap_time = 0.5f;
    launch_wait = 0.0f;
    RS_clearLocks();
}

// Sets up the weapon with the locking rockets.
void WPNplayerLockingRocket::RS_init(int index)
{
    WPNplayerRocket::RS_init(index);
    if (control && aiming)
        aiming->RS_setDamagePerLock(control->shot.damage);
}

void WPNplayerLockingRocket::RS_release()
{
}

// Lets a player's rockets forget their targets, and the targeting computer, too.
void WPNplayerLockingRocket::RS_clearLocks()
{
    RS_forgetTargets();
}

// What a player's rockets with several targets do for an event. At the start they are all there again.
void WPNplayerLockingRocket::RS_onEvent(WeaponEvent event, WPNPlayerBase *source)
{
    WPNplayerSecondary::RS_onEvent(event, source);
    switch (event) {
    case WEAPON_EVENT_CHARGED:
        ignores_release = 1;
        RS_targetCompSetLockMode(&target_computer_switch, player->player, 0);
        RS_targetCompClearLocks(&target_computer_switch, player->player);
        is_locking = 0;
        break;
    case WEAPON_EVENT_RESET:
        RS_reset();
        ammo = params.max_ammo;
        break;
    }
    if (event == WEAPON_EVENT_RESET)
        RS_forgetTargets();
}

// Tells the targeting computer how many locks the player can make: not more than he has rockets.
void WPNplayerLockingRocket::RS_hudMax()
{
    RS_targetCompSetMaxLocks(&target_computer_switch, player->player, RS_getLockLimit());
}
