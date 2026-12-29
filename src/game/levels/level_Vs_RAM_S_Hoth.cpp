// The class LEVEL_vs_RAM_S_Hoth.

class type_info;
#pragma implementation "LEVEL_vs_RAM_S_Hoth"

#include "audio/events.h"
#include "common.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_vs_RAM_S_Hoth::RS_getPartPlayerType(int part, int player)
{
    if (player == 1)
        return PLAYER::PLAYER_TYPE_FALCON;
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_vs_RAM_S_Hoth::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the rampage on the ground of Hoth.
void LEVEL_vs_RAM_S_Hoth::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "RAM_S_Hoth";
    projected_shadow_alpha = 160;
    far_distance = 8800.0f;
    in_space = 0;
    has_gravity = 1;
    Color snow = { 255, 255, 255, 128 };
    effects.RS_setDirtColor(snow);
    matrix_count = 64;
    fifo_size = 1000 * 1024;
    frame_memory_size = 1900 * 1024;
}

void LEVEL_vs_RAM_S_Hoth::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    if (!RS_skyCreate(0, 0)) {
        RS_skyHothCreate(15, 0);
    }
}

void LEVEL_vs_RAM_S_Hoth::RS_startAmbience()
{
    RS_eventTurnOn("atmo_hoth");
}

void LEVEL_vs_RAM_S_Hoth::RS_stopAmbience()
{
    RS_eventTurnOff("atmo_hoth");
}
