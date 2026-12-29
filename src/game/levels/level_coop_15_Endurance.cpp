// The class LEVEL_coop_15_Endurance.

class type_info;
#pragma implementation "LEVEL_coop_15_Endurance"

#include "levels/level.h"
#include "player/player.h"
#include "sky/sky.h"

// What the two players start as in the level with the Endurance: an X-wing and an A-wing.
int LEVEL_coop_15_Endurance::RS_getPartPlayerType(int part, int player)
{
    switch (player) {
    case 0:
        return PLAYER::PLAYER_TYPE_XWING;
    case 1:
        return PLAYER::PLAYER_TYPE_AWING;
    default:
        return PLAYER::PLAYER_TYPE_XWING;
    }
}

int LEVEL_coop_15_Endurance::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the level with the Endurance for two players together. It is in space, but it has gravity.
void LEVEL_coop_15_Endurance::RS_overrideDefaults()
{
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_15_Endurance";
    models.queue_parts = 5400;
    models.queue_instances = 1560;
    tiles.max_quad_tiles = 3584;
    tiles.emboss_depth_scale = 2.5f;
    tiles.emboss_depth_scale_bias = 0.95f;
    tiles.fade_start = 900.0f;
    tiles.fade_end = 1200.0f;
    tiles.emboss_off_distance = 350.0f;
    tiles.normal_general_bend = 0.294f;
    tiles.normal_height_bend = 0.009f;
    tiles.normal_bend_bias = 0.0f;
    far_distance = 4000.0f;
    in_space = 1;
    has_gravity = 1;
    projected_shadow_alpha = 130;
    vm_page_count = 41;
    fifo_size = 1800 * 1024;
    frame_memory_size = 1000 * 1024;
    player_manager_start_flags = PLAYERS_FIRST_AREA_IS_SMALLER;
}

void LEVEL_coop_15_Endurance::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    if (!RS_skyCreate(0, 0))
        RS_skyStarsCreate(15);
    RS_resetBattle();
}

void LEVEL_coop_15_Endurance::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (!is_paused)
        RS_updateBattle(seconds);
}
