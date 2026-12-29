// The class LEVEL_vs_DOG_F_Bespin.

class type_info;
#pragma implementation "LEVEL_vs_DOG_F_Bespin"

#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_vs_DOG_F_Bespin::RS_getPartPlayerType(int part, int player)
{
    if (player != 1)
        return PLAYER::PLAYER_TYPE_XWING;
    return PLAYER::PLAYER_TYPE_FALCON;
}

int LEVEL_vs_DOG_F_Bespin::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the dogfight on Bespin.
void LEVEL_vs_DOG_F_Bespin::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "DOG_F_Bespin";
    laser_light_size = 100.0f;
    far_distance = 15000.0f;
    projected_shadow_alpha = 140;
    texture_counts[0] = 192;
    texture_counts[1] = 384;
    texture_counts[2] = 384;
    texture_counts[3] = 256;
    texture_counts[4] = 256;
    tiles.far_building_count = 1;
    tiles.far_buildings[0] = 9;
    bots.bloke_plane_count = 3;
    vm_page_count = 91;
    frame_memory_size = 1100 * 1024;
    in_space = 0;
    fifo_size = 2400 * 1024;
    has_gravity = 1;
    bloom.phong_source = 1;
    bloom.illum_source = 1;
    bloom.gauss_amplify = 0;
    bloom.gauss_tap_scale = 0.76f;
    bloom.is_filled_in = 1;
    bloom.color.r = 255;
    bloom.color.g = 255;
    bloom.color.b = 255;
    bloom.color.a = 85;
}

// Loads the dogfight on Bespin.
void LEVEL_vs_DOG_F_Bespin::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    RS_skyBespinCreate(15);
}
