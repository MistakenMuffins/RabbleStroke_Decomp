// The class LEVEL_vs_TAG_F_Kothlis.

class type_info;
#pragma implementation "LEVEL_vs_TAG_F_Kothlis"

#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

// The settings of the game of tag on Kothlis: the same as those of the rampage there.
void LEVEL_vs_TAG_F_Kothlis::RS_overrideDefaults()
{
    RS_gameCreateVegetationSettings(this);
    LEVELversus::RS_overrideDefaults();
    folder = "TAG_F_Kothlis";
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
    vm_page_count = 166;
    frame_memory_size = 1900 * 1024;
    fifo_size = 1800 * 1024;
    effects.leaf_count = 256;
}

int LEVEL_vs_TAG_F_Kothlis::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_vs_TAG_F_Kothlis::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

void LEVEL_vs_TAG_F_Kothlis::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    if (!RS_skyCreate(0, 0)) {
        RS_skyKothlisSurfaceCreate(15);
    }
}
