// The class LEVEL_vs_RAM_F_GasPlatform.

class type_info;
#pragma implementation "LEVEL_vs_RAM_F_GasPlatform"

#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_vs_RAM_F_GasPlatform::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_AWING;
}

int LEVEL_vs_RAM_F_GasPlatform::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the rampage at the gas platforms of Bespin.
void LEVEL_vs_RAM_F_GasPlatform::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "RAM_F_GasPlatform";
    laser_light_size = 100.0f;
    projected_shadow_alpha = 140;
    far_distance = 40000.0f;
    texture_counts[0] = 64;
    texture_counts[1] = 96;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
    in_space = 0;
    has_gravity = 1;
    max_object_count = 768;
    object_node_count = 7680;
    vm_page_count = 416;
    frame_memory_size = 2000 * 1024;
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

// Loads the rampage at the gas platforms of Bespin.
void LEVEL_vs_RAM_F_GasPlatform::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    player_manager->flags |= PLAYERS_WITHOUT_GROUND | PLAYERS_FLAT_BORDER;
    RS_skyBespinCloudsCreate(15, BESPIN_BETWEEN_CLOUDS, 1);
}
