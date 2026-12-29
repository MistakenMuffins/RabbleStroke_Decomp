// The class LEVEL_vs_RAM_W_Tatooine.

class type_info;
#pragma implementation "LEVEL_vs_RAM_W_Tatooine"

#include "audio/events.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

int LEVEL_vs_RAM_W_Tatooine::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_LUKE_FARMBOY;
}

int LEVEL_vs_RAM_W_Tatooine::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// The settings of the rampage on Tatooine, on foot: the players are Luke (LEVEL_vs_RAM_W_Tatooine::RS_getPartPlayerType).
void LEVEL_vs_RAM_W_Tatooine::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "RAM_W_Tatooine";
    matrix_count = 2048;
    sound.unk_6 = 0; // set again below
    in_space = 0;
    has_gravity = 1;
    far_distance = 800.0f;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
    RS_radarsSetRange(&radars_switch, 1000.0f);
    RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
    sound.unk_6 = 3;
    sound.surface = SURFACE_DIRT;
    frame_memory_size = 1800 * 1024;
    vm_page_count = 166;
}

void LEVEL_vs_RAM_W_Tatooine::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    RS_skyCreate(0, 0);
}
