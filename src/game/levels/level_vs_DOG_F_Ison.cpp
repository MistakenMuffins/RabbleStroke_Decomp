// The class LEVEL_vs_DOG_F_Ison.

class type_info;
#pragma implementation "LEVEL_vs_DOG_F_Ison"

#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_vs_DOG_F_Ison::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_vs_DOG_F_Ison::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the dogfight in the Ison Corridor.
void LEVEL_vs_DOG_F_Ison::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "DOG_F_Ison";
    in_space = 1;
    has_gravity = 0;
    models.first_shade_count = 4;
    models.second_shade_count = 32;
    models.first_shade_size = 256;
    models.second_shade_size = 48;
    far_distance = 8000.0f;
    vm_page_count = 16;
    frame_memory_size = 600 * 1024;
    fifo_size = 1500 * 1024;
}

// Loads the dogfight in the Ison Corridor.
void LEVEL_vs_DOG_F_Ison::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    RS_skyIsonCreate(15);
    player_manager->flags |= PLAYERS_WITHOUT_GROUND;
}
