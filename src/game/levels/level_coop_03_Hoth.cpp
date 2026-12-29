// The class LEVEL_coop_03_Hoth.

class type_info;
#pragma implementation "LEVEL_coop_03_Hoth"

#include "audio/events.h"
#include "common.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_coop_03_Hoth::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_SNOW_SPEEDER;
}

int LEVEL_coop_03_Hoth::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the battle of Hoth for two players together.
void LEVEL_coop_03_Hoth::RS_overrideDefaults()
{
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_03_Hoth";
    projected_shadow_alpha = 80;
    fifo_size = 1400 * 1024;
    frame_memory_size = 2300 * 1024;
    far_distance = 8800.0f;
    in_space = 0;
    has_gravity = 1;
    vm_page_count = 416;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
    Color snow = { 255, 255, 255, 128 };
    effects.RS_setDirtColor(snow);
    player_manager_start_flags = PLAYERS_FIRST_AREA_IS_SMALLER;
}

void LEVEL_coop_03_Hoth::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    if (!RS_skyCreate(0, 0)) {
        RS_skyHothCreate(15, 0);
    }
}

void LEVEL_coop_03_Hoth::RS_startAmbience()
{
    RS_eventTurnOn("atmo_hoth");
}

void LEVEL_coop_03_Hoth::RS_stopAmbience()
{
    RS_eventTurnOff("atmo_hoth");
}
