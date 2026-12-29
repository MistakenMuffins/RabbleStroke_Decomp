// The classes HARVEYSexecutor and LEVEL_B_06_Executor.

class type_info;
#pragma implementation "HARVEYSexecutor"
#pragma implementation "LEVEL_B_06_Executor"

#include "effects/effect.h"
#include "levels/harveys.h"
#include "levels/level.h"
#include "player/player.h"
#include "sky/sky.h"

// One frame of the battle in the background of the Executor: laser shots and explosions every 0.01 seconds, at random places in a box around the first player.
// Only the height of the box does not depend on him.
void HARVEYSexecutor::RS_updateBattle(float seconds)
{
    static const Vec3 laser_low = {{values: {-2000.0f, 0.0f, -2000.0f}}};
    static const Vec3 laser_high = {{values: {2000.0f, 700.0f, 2000.0f}}};
    static const Vec3 explosion_low = {{values: {-2000.0f, 0.0f, -2000.0f}}};
    static const Vec3 explosion_high = {{values: {2000.0f, 500.0f, 2000.0f}}};

    if (!is_on)
        return;
    laser_timer -= seconds;
    while (laser_timer <= 0.0f) {
        laser_timer += 0.01f;
        Transform place;
        RS_transformReset(&place);
        PLAYER *player = player_manager->RS_getPlayer(0);
        if (player) {
        Vec3 low;
        Vec3 high;
        Vec3 center = player->RS_getObject()->transform.position;
        center.u.values[1] = 600.0f;
        low.RS_setSum(laser_low, center);
        high.RS_setSum(laser_high, center);
        HARVEYS::RS_getRandomPlaceInBox(&place.position, low.u.values[0], low.u.values[1], low.u.values[2], high.u.values[0], high.u.values[1],
                                        high.u.values[2]);
        } else {
            break;
        }
        HARVEYS::RS_getRandomDirectionNear(&place.rotation[2], &y_vector, 0.0f, 3.1415927f);
        place.rotation[0].RS_setPerpendicular(place.rotation[2]);
        RS_laserShotCreate(&executor_battle_laser, &place, -1, 0.0f, 0.0f, 0, -1, 0);
    }
    explosion_timer -= seconds;
    while (explosion_timer <= 0.0f) {
        explosion_timer += 0.01f;
        Vec3 position;
        PLAYER *player = player_manager->RS_getPlayer(0);
        if (player) {
        Vec3 low;
        Vec3 high;
        Vec3 center = player->RS_getObject()->transform.position;
        center.u.values[1] = 650.0f;
        low.RS_setSum(explosion_low, center);
        high.RS_setSum(explosion_high, center);
        HARVEYS::RS_getRandomPlaceInBox(&position, low.u.values[0], low.u.values[1], low.u.values[2], high.u.values[0], high.u.values[1],
                                        high.u.values[2]);
        } else {
            break;
        }
        RS_fxSpawnExplo(-1, &position, 30.0f, 90.0f, 1.0f, 1.2f, 0.0f, false, true);
    }
}

int LEVEL_B_06_Executor::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_AWING;
}

int LEVEL_B_06_Executor::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the bonus level with the Executor. Its second part has more objects than usual.
void LEVEL_B_06_Executor::RS_overrideDefaults()
{
    LEVELbonus::RS_overrideDefaults();
    folder = "B_06_Executor";
    in_space = 1;
    has_gravity = 0;
    sound.unk_6 = 2;
    if (part == 1) {
        far_distance = 6000.0f;
        max_object_count = 1024;
        object_node_count = 10 * 1024;
        object_tree_depth = 12;
        object_tree_node_count = 600;
        fifo_size = 2048 * 1024;
        frame_memory_size = 800 * 1024;
        vm_page_count = 341;
        texture_buffer_size = 3000 * 1024;
    } else {
        far_distance = 15000.0f;
        frame_memory_size = 700 * 1024;
        vm_page_count = 16;
        texture_buffer_size = 3000 * 1024;
    }
}

// Loads the bonus level with the Executor.
void LEVEL_B_06_Executor::RS_levelStart()
{
    LEVELbonus::RS_levelStart();
    if (!RS_skyCreate(0, 0))
        RS_skyEndorSpaceCreate(15, 0);
    player_manager->flags |= PLAYERS_WITHOUT_GROUND;
    if (part == 1)
        RS_resetBattle();
}

// Updates the bonus level with the Executor, and the battle around it in the second part. The battle of Bakura has it in its
// first part.
void LEVEL_B_06_Executor::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (part == 1) {
        if (!is_paused)
            RS_updateBattle(seconds);
    }
}

void HARVEYSexecutor::RS_resetBattle()
{
    near_players = 0;
    seen_players = 0;
    explosion_timer = 0.0f;
    laser_timer = 0.0f;
}
