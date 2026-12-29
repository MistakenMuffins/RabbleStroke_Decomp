// The class LEVEL_coop_12_Asteroids.

class type_info;
#pragma implementation "LEVEL_coop_12_Asteroids"

#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_coop_12_Asteroids::RS_getPartPlayerType(int part, int player)
{
    if (player == 1)
        return PLAYER::PLAYER_TYPE_FALCON_GUN;
    return PLAYER::PLAYER_TYPE_FALCON;
}

int LEVEL_coop_12_Asteroids::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the asteroid field for two players together.
void LEVEL_coop_12_Asteroids::RS_overrideDefaults()
{
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_12_Asteroids";
    far_distance = 8000.0f;
    in_space = 1;
    has_gravity = 0;
    vm_page_count = 116;
    fifo_size = 1500 * 1024;
    frame_memory_size = 1000 * 1024;
}

// Loads the asteroid field for two players together: with the sky from its data, or stars if there is none.
void LEVEL_coop_12_Asteroids::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    if (!RS_skyCreate(0, 0))
        RS_skyStarsCreate(15);
    player_manager->flags |= PLAYERS_WITHOUT_GROUND;
}
