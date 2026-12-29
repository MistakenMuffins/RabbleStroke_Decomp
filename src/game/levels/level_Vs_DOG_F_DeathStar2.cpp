// The class LEVEL_vs_DOG_F_DeathStar2.

class type_info;
#pragma implementation "LEVEL_vs_DOG_F_DeathStar2"

#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "player/player_config.h"

int LEVEL_vs_DOG_F_DeathStar2::RS_getPartPlayerType(int part, int player)
{
    if (player == 1)
        return PLAYER::PLAYER_TYPE_FALCON;
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_vs_DOG_F_DeathStar2::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the dogfight on the second Death Star. It is in space, but it has gravity.
void LEVEL_vs_DOG_F_DeathStar2::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "DOG_F_DeathStar2";
    in_space = 1;
    has_gravity = 1;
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
    projected_shadow_alpha = 150;
    vm_page_count = 191;
    fifo_size = 2600 * 1024;
    frame_memory_size = 1000 * 1024;
}

// Loads the dogfight at the second Death Star, with the sky from its data. The X-wing gets the speeds of the Millennium Falcon, so that the two are equal
// against each other.
void LEVEL_vs_DOG_F_DeathStar2::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    RS_skyCreate(0, 0);
    player_manager->flags |= PLAYERS_NO_CHASE_CAMERA;
    player_configs.entries[PLAYER::PLAYER_TYPE_XWING]->RS_copySpeeds(player_configs.entries[PLAYER::PLAYER_TYPE_FALCON]);
}
