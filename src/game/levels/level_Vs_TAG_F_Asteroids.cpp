// The class LEVEL_vs_TAG_F_Asteroids.

class type_info;
#pragma implementation "LEVEL_vs_TAG_F_Asteroids"

#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

int LEVEL_vs_TAG_F_Asteroids::RS_getPartPlayerType(int part, int player)
{
    if (player == 1)
        return PLAYER::PLAYER_TYPE_FALCON;
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_vs_TAG_F_Asteroids::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the game of tag in the asteroid field: the same as those of the dogfight there.
void LEVEL_vs_TAG_F_Asteroids::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "TAG_F_Asteroids";
    far_distance = 8800.0f;
    in_space = 1;
    has_gravity = 0;
    vm_page_count = 116;
    frame_memory_size = 1000 * 1024;
    fifo_size = 1500 * 1024;
}

void LEVEL_vs_TAG_F_Asteroids::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    RS_skyCreate(0, 0);
}
