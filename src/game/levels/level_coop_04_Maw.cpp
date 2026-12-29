// The class LEVEL_coop_04_Maw.

class type_info;
#pragma implementation "LEVEL_coop_04_Maw"

#include "hud/hud.h"
#include "levels/level.h"
#include "player/player.h"
#include "sky/sky.h"

// What the two players start as in the Maw: a Y-wing and an A-wing.
int LEVEL_coop_04_Maw::RS_getPartPlayerType(int part, int player)
{
    switch (player) {
    case 0:
        return PLAYER::PLAYER_TYPE_YWING;
    case 1:
        return PLAYER::PLAYER_TYPE_AWING;
    default:
        return PLAYER::PLAYER_TYPE_YWING;
    }
}

int LEVEL_coop_04_Maw::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the Maw for two players together: first in space, then on the ground.
void LEVEL_coop_04_Maw::RS_overrideDefaults()
{
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_04_Maw";
    far_distance = 8800.0f;
    switch (part) {
    case 0:
        in_space = 1;
        has_gravity = 0;
        fifo_size = 2000 * 1024;
        frame_memory_size = 800 * 1024;
        break;
    case 1:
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
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
        vm_page_count = 416;
        frame_memory_size = 1900 * 1024;
        fifo_size = 1700 * 1024;
        player_manager_start_flags = PLAYERS_FIRST_AREA_IS_SMALLER;
        break;
    }
}

// Loads the Maw for two players together: first in space, then on the ground.
void LEVEL_coop_04_Maw::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    if (part == 0) {
        if (!RS_skyCreate(0, 0))
            RS_skyMawCreate(15);
        player_manager->flags |= PLAYERS_WITHOUT_GROUND;
    } else {
        if (!RS_skyCreate(0, 0))
            RS_skyMawSurfaceCreate(15);
    }
}
