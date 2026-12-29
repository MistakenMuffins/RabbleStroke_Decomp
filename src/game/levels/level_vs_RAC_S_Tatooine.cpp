// The class LEVEL_vs_RAC_S_Tatooine.

class type_info;
#pragma implementation "LEVEL_vs_RAC_S_Tatooine"

#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

int LEVEL_vs_RAC_S_Tatooine::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_SWOOP_BIKE;
}

int LEVEL_vs_RAC_S_Tatooine::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// The settings of the race on Tatooine.
void LEVEL_vs_RAC_S_Tatooine::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "RAC_S_Tatooine";
    matrix_count = 2048;
    vm_page_count = 216;
    sound.unk_6 = 0; // set again below
    far_distance = 4400.0f;
    frame_memory_size = 1800 * 1024;
    in_space = 0;
    has_gravity = 1;
    sound.unk_6 = 2;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
    laser_light_size = 2.0f;
}

void LEVEL_vs_RAC_S_Tatooine::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    RS_skyCreate(0, 0);
}
