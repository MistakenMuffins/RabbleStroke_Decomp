// The class LEVEL_coop_06_Kothlis.

class type_info;
#pragma implementation "LEVEL_coop_06_Kothlis"

#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

// The settings of Kothlis for two players together.
void LEVEL_coop_06_Kothlis::RS_overrideDefaults()
{
    RS_gameCreateVegetationSettings(this);
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_06_Kothlis";
    vegetation->uses_sprites = 1;
    vegetation->random_scale_count = 16;
    vegetation->lying_plants_max_angle = 35.0f;
    vegetation->random_plants_min_height = -290.0f;
    vegetation->random_plants_min_x = -5850.0f;
    vegetation->random_plants_min_z = -9019.0f;
    vegetation->random_plants_max_x = 5926.0f;
    vegetation->random_plants_max_z = 2629.0f;
    vegetation->standing_places[0] = -0.576f;
    vegetation->standing_sizes[0] = 0.508f;
    vegetation->standing_places[1] = 2.117f;
    vegetation->standing_sizes[1] = 0.417f;
    vegetation->lying_places[0] = 1.0f;
    vegetation->lying_sizes[0] = 1.0f;
    vegetation->lying_places[1] = 0.1792f;
    vegetation->lying_sizes[1] = 2.0167f;
    in_space = 0;
    has_gravity = 1;
    projected_shadow_alpha = 140;
    far_distance = 8800.0f;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
    in_space = 0;
    bots.bloke_plane_count = 1;
    vm_page_count = 256;
    frame_memory_size = 2325 * 1024;
    fifo_size = 1550 * 1024;
    texture_buffer_size = 1616 * 1024;
    models.second_shade_size = 32;
    models.first_shade_size = 200;
    models.second_shade_count = 48;
    models.first_shade_count = 3;
    texture_counts[0] = 2;
    texture_counts[1] = 10;
    texture_counts[2] = 8;
    texture_counts[3] = 14;
    texture_counts[4] = 14;
    flags |= GAME_COPIES_ALL_COLORS;
    effects.leaf_count = 128;
    cutscene_memory = &coop_kothlis_cutscene_memory;
}

int LEVEL_coop_06_Kothlis::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_coop_06_Kothlis::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

void LEVEL_coop_06_Kothlis::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    if (!RS_skyCreate(0, 0)) {
        RS_skyKothlisSurfaceCreate(15);
    }
}
