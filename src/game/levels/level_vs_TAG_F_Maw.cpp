// The class LEVEL_vs_TAG_F_Maw.

class type_info;
#pragma implementation "LEVEL_vs_TAG_F_Maw"

#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_vs_TAG_F_Maw::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_AWING;
}

int LEVEL_vs_TAG_F_Maw::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the game of tag in the Maw.
void LEVEL_vs_TAG_F_Maw::RS_overrideDefaults()
{
    LEVELversus::RS_overrideDefaults();
    folder = "TAG_F_Maw";
    far_distance = 8800.0f;
    in_space = 1;
    has_gravity = 1;
    flags |= GAME_LIGHTS_GLOW;
    texture_counts[0] = 64;
    texture_counts[1] = 96;
    texture_counts[2] = 128;
    texture_counts[3] = 128;
    texture_counts[4] = 256;
    max_object_count = 768;
    object_node_count = 7680;
    frame_memory_size = 2100 * 1024;
    fifo_size = 1600 * 1024;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
}

void LEVEL_vs_TAG_F_Maw::RS_levelStart()
{
    LEVELversus::RS_levelStart();
    if (!RS_skyCreate(0, 0)) {
        RS_skyMawSurfaceCreate(15);
    }
}
