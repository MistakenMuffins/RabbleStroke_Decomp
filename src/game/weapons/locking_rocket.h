#ifndef LOCKING_ROCKET_H
#define LOCKING_ROCKET_H

// What needs both a player's rockets with several targets and the targeting computer.

#include "player/player.h"
#include "hud/target_computer.h"

// Forgets the targets, also in the targeting computer.
inline void WPNplayerLockingRocket::RS_forgetTargets()
{
    reload_progress = 0.0f;
    launch_wait = 0.0f;
    queue_count = 0;
    launch_count = 0;
    was_held = 0;
    RS_targetCompSetLockMode(&target_computer_switch, player->player, 0);
    RS_targetCompClearLocks(&target_computer_switch, player->player);
}

#endif
