// The class LEVEL_vs_DOG_F_EndorSpace.

class type_info;
#pragma implementation "LEVEL_vs_DOG_F_EndorSpace"

#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

// What the two players start as above Endor: an X-wing and a B-wing.
int LEVEL_vs_DOG_F_EndorSpace::RS_getPartPlayerType(int part, int player)
{
    switch (player) {
    case 1:
        return PLAYER::PLAYER_TYPE_BWING;
    case 0:
        return PLAYER::PLAYER_TYPE_XWING;
    default:
        return PLAYER::PLAYER_TYPE_XWING;
    }
}

int LEVEL_vs_DOG_F_EndorSpace::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the dogfight above Endor.
void LEVEL_vs_DOG_F_EndorSpace::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "DOG_F_EndorSpace";
    in_space = 1;
    has_gravity = 0;
    models.first_shade_count = 4;
    models.second_shade_count = 64;
    models.first_shade_size = 256;
    models.second_shade_size = 48;
    far_distance = 15000.0f;
    vm_page_count = 66;
    frame_memory_size = 1000 * 1024;
    fifo_size = 2000 * 1024;
}

// Loads the dogfight above Endor.
void LEVEL_vs_DOG_F_EndorSpace::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    if (!RS_skyCreate(0, 0))
        RS_skyEndorSpaceCreate(15, 0);
    player_manager->flags |= PLAYERS_WITHOUT_GROUND;
}
