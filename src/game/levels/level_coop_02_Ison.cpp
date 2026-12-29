// The class LEVEL_coop_02_Ison.

class type_info;
#pragma implementation "LEVEL_coop_02_Ison"

#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_coop_02_Ison::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_coop_02_Ison::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the Ison Corridor for two players together.
void LEVEL_coop_02_Ison::RS_overrideDefaults()
{
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_02_Ison";
    in_space = 1;
    has_gravity = 0;
    models.first_shade_count = 4;
    models.second_shade_count = 32;
    models.first_shade_size = 256;
    models.second_shade_size = 48;
    far_distance = 15000.0f;
    vm_page_count = 116;
    fifo_size = 1800 * 1024;
    frame_memory_size = 1000 * 1024;
    player_manager_start_flags = PLAYERS_FIRST_AREA_IS_SMALLER;
}

// Loads the Ison Corridor for two players together.
void LEVEL_coop_02_Ison::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    if (part == 0)
        RS_skyIsonCreate(15);
    else
        RS_skyIson02Create(15);
    player_manager->flags |= PLAYERS_WITHOUT_GROUND;
}
