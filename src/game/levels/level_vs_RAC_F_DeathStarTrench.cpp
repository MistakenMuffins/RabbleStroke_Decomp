// The class LEVEL_vs_RAC_F_DeathStarTrench.

class type_info;
#pragma implementation "LEVEL_vs_RAC_F_DeathStarTrench"

#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_vs_RAC_F_DeathStarTrench::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_vs_RAC_F_DeathStarTrench::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the race through the trench of the Death Star. It is in space, but it has gravity.
void LEVEL_vs_RAC_F_DeathStarTrench::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "RAC_F_DeathStarTrench";
    far_distance = 4000.0f;
    in_space = 1;
    has_gravity = 1;
    projected_shadow_alpha = 130;
    vm_page_count = 36;
    frame_memory_size = 600 * 1024;
    fifo_size = 1500 * 1024;
    flags |= GAME_YWING_HAS_TORPEDOES;
}

// Loads the race through the trench of the Death Star. Its sky is the one of Yavin.
void LEVEL_vs_RAC_F_DeathStarTrench::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    if (!RS_skyCreate(0, 0))
        RS_skyYavinCreate(15, 300.0f);
    player_manager->flags |= PLAYERS_ONE_START_SHOT | PLAYERS_DROID_IS_SAFE | PLAYERS_NO_OWN_BLASTS;
}
