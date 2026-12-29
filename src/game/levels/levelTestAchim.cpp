// The class LEVELtestAchim.

class type_info;
#pragma implementation "LEVELtestAchim"

#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

int LEVELtestAchim::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_XWING;
}

// The settings of a programmer's test level.
void LEVELtestAchim::RS_overrideDefaults()
{
    GAMElevel::RS_overrideDefaults();
    folder = "testAchim";
    models.first_shade_count = 4;
    models.second_shade_count = 64;
    models.first_shade_size = 256;
    models.second_shade_size = 48;
    far_distance = 8000.0f;
}

// Loads a programmer's test level.
void LEVELtestAchim::RS_levelStart()
{
    RS_levelLoad(this);
    player_manager->flags |= PLAYERS_WITHOUT_GROUND;
}

// The end of LEVELtestAchim: only calls GAMElevel's version.
void LEVELtestAchim::RS_end()
{
    GAMElevel::RS_end();
}
