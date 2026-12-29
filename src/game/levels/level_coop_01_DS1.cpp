// The classes HARVEYSds1 and LEVEL_coop_01_DS1.

class type_info;
#pragma implementation "HARVEYSds1"
#pragma implementation "LEVEL_coop_01_DS1"

#include "effects/effect.h"
#include "hud/hud.h"
#include "levels/harveys.h"
#include "levels/level.h"
#include "player/player.h"
#include "sky/sky.h"

// One frame of the battle in the background of the first Death Star: laser shots every 0.02 seconds and explosions every 0.05 seconds, at random places around
// the players.
void HARVEYSds1::RS_updateBattle(float seconds)
{
    if (!is_on)
        return;
    laser_timer -= seconds;
    while (laser_timer <= 0.0f) {
        laser_timer += 0.02f;
        Transform place;
        RS_transformReset(&place);
        HARVEYS::RS_getRandomPlaceAroundCameras(&place.position, 2000.0f, 600.0f, 20.0f, 200.0f, 0);
        HARVEYS::RS_getRandomDirectionNear(&place.rotation[2], &y_vector, 0.125f * 3.1415927f, 0.375f * 3.1415927f);
        place.rotation[0].RS_setPerpendicular(place.rotation[2]);
        RS_laserShotCreate(&death_star_battle_laser, &place, -1, 0.0f, 0.0f, 0, -1, 0);
    }
    explosion_timer -= seconds;
    while (explosion_timer <= 0.0f) {
        explosion_timer += 0.05f;
        Vec3 position;
        HARVEYS::RS_getRandomPlaceAroundCameras(&position, 2000.0f, 600.0f, 100.0f, 370.0f, 0);
        RS_fxSpawnExploWithRotation(-1, &position, 40.0f, 30.0f, 1.0f, 1.0f, 12, 20, 0.0f, false, true, false);
    }
}

// What the two players start as in the attack on the first Death Star: an X-wing and a Y-wing.
int LEVEL_coop_01_DS1::RS_getPartPlayerType(int part, int player)
{
    switch (player) {
    case 0:
        return PLAYER::PLAYER_TYPE_XWING;
    case 1:
        return PLAYER::PLAYER_TYPE_YWING;
    default:
        return PLAYER::PLAYER_TYPE_XWING;
    }
}

int LEVEL_coop_01_DS1::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the attack on the first Death Star for two players together. It is in space, but it has gravity.
void LEVEL_coop_01_DS1::RS_overrideDefaults()
{
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_01_DS1";
    far_distance = 4000.0f;
    in_space = 1;
    has_gravity = 1;
    projected_shadow_alpha = 130;
    vm_page_count = 16;
    frame_memory_size = 1100 * 1024;
    fifo_size = 2000 * 1024;
    if (part == 0)
        texture_buffer_size = 2500 * 1024;
    flags |= GAME_YWING_HAS_TORPEDOES;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
    if (part == 0 || part == 2)
        player_manager_start_flags = PLAYERS_FIRST_AREA_IS_SMALLER;
}

// Loads the attack on the first Death Star for two players together. The sky is that of Yavin. Its rebel moon ("YavinRebelMoon") moves
// with the time, and in each later part it starts further on: SKYyavin::RS_update adds this number, probably seconds, to SKYyavin::time.
void LEVEL_coop_01_DS1::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    if (!RS_skyCreate(0, 0)) {
        float moon_start_time;
        if (part) {
            if (part == 1)
                moon_start_time = 180.0f;
            else
                moon_start_time = 300.0f;
        } else {
            moon_start_time = 0.0f;
        }
        RS_skyYavinCreate(15, moon_start_time);
    }
    if (part == 2)
        player_manager->flags |= PLAYERS_ONE_START_SHOT | PLAYERS_DROID_IS_SAFE | PLAYERS_NO_OWN_BLASTS;
    RS_resetBattle();
}

// The end of a part of the attack on the first Death Star for two players together: the battle in the background is told, too (its version does nothing).
void LEVEL_coop_01_DS1::RS_free()
{
    harveys_unk_10();
    GAMElevel::RS_free();
}

void LEVEL_coop_01_DS1::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (!is_paused)
        RS_updateBattle(seconds);
}

void HARVEYSds1::RS_resetBattle()
{
    laser_timer = 0.0f;
    explosion_timer = 0.0f;
}
