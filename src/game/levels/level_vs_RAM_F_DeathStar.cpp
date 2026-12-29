// The class LEVEL_vs_RAM_F_DeathStar.

class type_info;
#pragma implementation "LEVEL_vs_RAM_F_DeathStar"

#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_vs_RAM_F_DeathStar::RS_getPartPlayerType(int part, int player)
{
    if (player == 1)
        return PLAYER::PLAYER_TYPE_FALCON;
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_vs_RAM_F_DeathStar::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the rampage on the Death Star. It is in space, but it has gravity.
void LEVEL_vs_RAM_F_DeathStar::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "RAM_F_DeathStar";
    far_distance = 4000.0f;
    in_space = 1;
    has_gravity = 1;
    projected_shadow_alpha = 130;
    vm_page_count = 16;
    frame_memory_size = 550 * 1024;
    fifo_size = 2000 * 1024;
}

void LEVEL_vs_RAM_F_DeathStar::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    if (!RS_skyCreate(0, 0)) {
        RS_skyYavinCreate(15, 0.0f);
    }
}
