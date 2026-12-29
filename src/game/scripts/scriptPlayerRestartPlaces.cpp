#include "globals.h"
#include "player/player.h"
#include "scripts/script.h"
#include "weapons/laser.h"

static inline void RS_setPlayerRestart(int player, int handle)
{
    L3Dobject *restart = RS_l3dFromHandle(handle);
    PLAYERinfo *info = player_manager->RS_getInfo(player);
    if (info)
        info->RS_setRestart(restart);
}

// Script command: chooses among all restart places of the level where a player starts again after he was shot down: any one but not the last
// one again, the one nearest to him, or the one furthest from the other players.
int RS_scriptChooseRestart(const ChooseRestartCommand *command)
{
    const Vec3 *other_positions[2];
    const Vec3 *position = 0;
    unsigned int other_count = 0;
    unsigned int i;
    unsigned int j;

    for (i = 0; i < player_manager->RS_getCount(); i++) {
        PLAYER *player = player_manager->RS_getPlayer(i);
        if (player) {
            if (i == command->player)
                position = &player->RS_getTransform()->position;
            else
                other_positions[other_count++] = &player->RS_getTransform()->position;
        }
    }

    // All distances are squares.
    float nearest = 0.0f;
    float furthest = 0.0f;
    int furthest_handle = 0;
    int nearest_handle = 0;
    int handle = RS_l3dFindByClass(L3D_CLASS_RESTART, 0);
    L3Dobject *restart;
    for (i = 0; (restart = RS_l3dFromHandle(handle)); i++) {
        float distance = 0.0f;
        for (j = 0; j < other_count; j++)
            distance += RS_vec3DistanceSquared(other_positions[j], &restart->position);
        if (i == 0 || distance > furthest) {
            furthest_handle = handle;
            furthest = distance;
        }
        if (position) {
            // BUG: for the first place distance is still the one to the other players.
            if (i == 0 || (distance = RS_vec3DistanceSquared(position, &restart->position)) < nearest) {
                nearest = distance;
                nearest_handle = handle;
            }
        }
        handle = RS_l3dFindByClass(L3D_CLASS_RESTART, handle);
    }

    if (i) {
        switch (command->kind) {
        case RESTART_ANY:
            if (i == 1)
                j = 0;
            else {
                j = RS_randIntMax(i - 1);
                while (j == last_random_restart)
                    j = RS_randIntMax(i - 1);
            }
            last_random_restart = j;
            handle = RS_l3dFindByClass(L3D_CLASS_RESTART, 0);
            for (i = 0; i < j; i++)
                handle = RS_l3dFindByClass(L3D_CLASS_RESTART, handle);
            RS_setPlayerRestart(command->player, handle);
            break;
        case RESTART_FURTHEST_FROM_OTHERS:
            RS_setPlayerRestart(command->player, furthest_handle);
            break;
        case RESTART_NEAREST:
            if (position)
                RS_setPlayerRestart(command->player, nearest_handle);
            break;
        }
    }
    return 0;
}

// For a script command: a player starts again, with the health and the weapons that he has now, unless he gets another craft.
void RS_scriptRestartPlayer(int player, int place)
{
    PLAYERinfo *info = player_manager->RS_getInfo(player);
    if (info->player) {
        PlayerSavedState state;
        info->RS_saveState(&state, 1, 1);
        info = player_manager->RS_getInfo(player);
        int type = info->player->type;
        info->RS_restart(0, place, 1);
        if (!player_manager->is_paused) {
            info = player_manager->RS_getInfo(player);
            if (info->player && info->player->type == type)
                info->RS_restoreState(&state, PLAYER_STATE_WEAPONS);
        }
    }
}
