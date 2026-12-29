// The class LEVEL_vs_TAG_S_Hoth.

class type_info;
#pragma implementation "LEVEL_vs_TAG_S_Hoth"

#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_vs_TAG_S_Hoth::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_SNOW_SPEEDER;
}

int LEVEL_vs_TAG_S_Hoth::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the game of tag of the snowspeeders on Hoth.
void LEVEL_vs_TAG_S_Hoth::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "TAG_S_Hoth";
    projected_shadow_alpha = 160;
    far_distance = 8800.0f;
    in_space = 0;
    has_gravity = 1;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
    Color snow = { 255, 255, 255, 128 };
    effects.RS_setDirtColor(snow);
    vm_page_count = 66;
    matrix_count = 64;
    fifo_size = 2000 * 1024;
    frame_memory_size = 1900 * 1024;
}

void LEVEL_vs_TAG_S_Hoth::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    if (!RS_skyCreate(0, 0)) {
        RS_skyHothCreate(15, 0);
    }
}
