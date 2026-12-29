// The class LEVEL_vs_RAM_F_Hoth.

class type_info;
#pragma implementation "LEVEL_vs_RAM_F_Hoth"

#include "audio/events.h"
#include "common.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_vs_RAM_F_Hoth::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_vs_RAM_F_Hoth::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// The settings of the rampage on Hoth.
void LEVEL_vs_RAM_F_Hoth::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "RAM_F_Hoth";
    vm_page_count = 66;
    fifo_size = 2000 * 1024;
    models.second_shade_count = 128;
    models.first_shade_count = 3;
    matrix_count = 64;
    frame_memory_size = 1900 * 1024;
    projected_shadow_alpha = 160;
    in_space = 0;
    far_distance = 8000.0f;
    has_gravity = 1;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
    RS_radarsSetRange(&radars_switch, 8000.0f);
    Color snow = { 255, 255, 255, 128 };
    effects.RS_setDirtColor(snow);
}

// Loads the rampage on Hoth.
void LEVEL_vs_RAM_F_Hoth::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    RS_skyHothCreate(15, 1);
}

void LEVEL_vs_RAM_F_Hoth::RS_startAmbience()
{
    RS_eventTurnOn("atmo_hoth");
}

void LEVEL_vs_RAM_F_Hoth::RS_stopAmbience()
{
    RS_eventTurnOff("atmo_hoth");
}
