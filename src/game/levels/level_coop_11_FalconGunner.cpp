// The class LEVEL_coop_11_FalconGunner.

class type_info;
#pragma implementation "LEVEL_coop_11_FalconGunner"

#include "audio/events.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_coop_11_FalconGunner::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_FALCON_GUN;
}

int LEVEL_coop_11_FalconGunner::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the level in which two players are the gunners of the Millennium Falcon.
void LEVEL_coop_11_FalconGunner::RS_overrideDefaults()
{
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_11_FalconGunner";
    far_distance = 8000.0f;
    in_space = 1;
    has_gravity = 0;
    texture_buffer_size = 5 * 1024 * 1024;
    player_manager_start_flags = PLAYERS_FIRST_AREA_IS_SMALLER;
}

// Loads the level with the two gunners of the Falcon. Its stars turn.
void LEVEL_coop_11_FalconGunner::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    player_manager->flags |= PLAYERS_WITHOUT_GROUND;
    if (!RS_skyCreate(0, 0))
        RS_skyRotatingStarsCreate(15);
}

void LEVEL_coop_11_FalconGunner::RS_startAmbience()
{
    RS_eventTurnOn("atmo_falcon_gunner");
}

void LEVEL_coop_11_FalconGunner::RS_stopAmbience()
{
    RS_eventTurnOff("atmo_falcon_gunner");
}
