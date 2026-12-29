// The class LEVEL_vs_RAM_F_Asteroids.

class type_info;
#pragma implementation "LEVEL_vs_RAM_F_Asteroids"

#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_vs_RAM_F_Asteroids::RS_getPartPlayerType(int part, int player)
{
    if (player == 1)
        return PLAYER::PLAYER_TYPE_FALCON_GUN;
    return PLAYER::PLAYER_TYPE_FALCON;
}

int LEVEL_vs_RAM_F_Asteroids::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the rampage in the asteroid field.
void LEVEL_vs_RAM_F_Asteroids::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "RAM_F_Asteroids";
    far_distance = 8000.0f;
    in_space = 1;
    has_gravity = 0;
    bots.unk_1 = 1;
    vm_page_count = 116;
    frame_memory_size = 1000 * 1024;
    fifo_size = 1500 * 1024;
}

// Loads the rampage in the asteroid field: with the sky from its data, or stars if there is none.
void LEVEL_vs_RAM_F_Asteroids::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    if (!RS_skyCreate(0, 0))
        RS_skyStarsCreate(15);
    player_manager->flags |= PLAYERS_WITHOUT_GROUND;
}
