// The class LEVEL_vs_TAG_F_Tatooine.

class type_info;
#pragma implementation "LEVEL_vs_TAG_F_Tatooine"

#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

int LEVEL_vs_TAG_F_Tatooine::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_SKY_HOPPER;
}

int LEVEL_vs_TAG_F_Tatooine::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// The settings of the game of tag on Tatooine.
void LEVEL_vs_TAG_F_Tatooine::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "TAG_F_Tatooine";
    matrix_count = 1024;
    in_space = 0;
    has_gravity = 1;
    far_distance = 8800.0f;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
    bots.has_ground_objects = 1;
    frame_memory_size = 1800 * 1024;
}

void LEVEL_vs_TAG_F_Tatooine::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    RS_skyCreate(0, 0);
}
