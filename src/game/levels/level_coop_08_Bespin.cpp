// The classes HARVEYSbespin and LEVEL_coop_08_Bespin.

class type_info;
#pragma implementation "HARVEYSbespin"
#pragma implementation "LEVEL_coop_08_Bespin"

#include "effects/effect.h"
#include "hud/hud.h"
#include "levels/harveys.h"
#include "levels/level.h"
#include "player/player.h"
#include "sky/sky.h"

// The area.
#define X_MIN -1900.0f

#define X_MAX 4000.0f
#define Z_MIN -2800.0f
#define Z_MAX 3200.0f

// The settings of Bespin for two players together: first among the gas platforms, then above the city.
void LEVEL_coop_08_Bespin::RS_overrideDefaults()
{
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_08_Bespin";
    laser_light_size = 100.0f;
    far_distance = part == 0 ? 40000.0f : 15000.0f;
    projected_shadow_alpha = 140;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
    in_space = 0;
    has_gravity = 1;
    if (part == 0) {
        texture_counts[0] = 64;
        texture_counts[1] = 96;
        vm_page_count = 41;
        fifo_size = 1500 * 1024;
        frame_memory_size = 1000 * 1024;
    } else {
        tiles.far_building_count = 1;
        tiles.far_buildings[0] = 9;
        texture_counts[0] = 192;
        texture_counts[1] = 384;
        texture_counts[2] = 384;
        texture_counts[3] = 256;
        texture_counts[4] = 256;
        bots.bloke_plane_count = 3;
        vm_page_count = 116;
        frame_memory_size = 750 * 1024;
        fifo_size = 2400 * 1024;
    }
    bloom.phong_source = 1;
    bloom.illum_source = 1;
    bloom.gauss_amplify = 0;
    bloom.gauss_tap_scale = 0.76f;
    bloom.is_filled_in = 1;
    bloom.color.r = 255;
    bloom.color.g = 255;
    bloom.color.b = 255;
    bloom.color.a = 85;
}

// One frame of the battle in the background of Bespin: once a player has been in the area, laser shots every 0.02 seconds and smoke every 0.1 seconds at random
// places in it. Only in part 1 of the level.
void HARVEYSbespin::RS_updateBattle(float seconds)
{
    if (!is_on || RS_levelGetPart(current_level) != 1)
        return;
    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        const Vec3 &position = player_manager->RS_getPlayer(i)->RS_getObject()->transform.position;
        if (position.u.values[0] >= X_MIN && position.u.values[0] <= X_MAX && position.u.values[2] >= Z_MIN && position.u.values[2] <= Z_MAX)
            seen_players |= 1 << i;
    }
    if (!seen_players)
        return;
    laser_timer -= seconds;
    while (laser_timer <= 0.0f) {
        Transform place;
        RS_transformReset(&place);
        laser_timer += 0.02f;
        HARVEYS::RS_getRandomPlaceInBox(&place.position, X_MIN, 100.0f, Z_MIN, X_MAX, 200.0f, Z_MAX);
        HARVEYS::RS_getRandomDirectionNear(&place.rotation[2], &y_vector, 0.125f * 3.1415927f, 0.375f * 3.1415927f);
        place.rotation[0].RS_setPerpendicular(place.rotation[2]);
        RS_laserShotCreate(&bespin_battle_laser, &place, -1, 0.0f, 0.0f, 0, -1, 0);
    }
    smoke_timer -= seconds;
    while (smoke_timer <= 0.0f) {
        smoke_timer += 0.1f;
        Vec3 position;
        HARVEYS::RS_getRandomPlaceInBox(&position, X_MIN, 300.0f, Z_MIN, X_MAX, 400.0f, Z_MAX);
        RS_fxSpawnSmokePuff(&position, 20.0f, 50.0f, 25.0f, 10.0f, 20.0f, 0.0f, 0.0f, 1.0f, 0, 0, 0, 0);
    }
}

int LEVEL_coop_08_Bespin::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_AWING;
}

int LEVEL_coop_08_Bespin::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// Loads Bespin for two players together: first the gas platforms, then the city.
void LEVEL_coop_08_Bespin::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    if (part == 0) {
        player_manager->flags |= PLAYERS_WITHOUT_GROUND | PLAYERS_FLAT_BORDER;
        RS_skyBespinCloudsCreate(15, BESPIN_BETWEEN_CLOUDS, 1);
    } else {
        RS_skyBespinCreate(15);
    }
    RS_resetBattle();
}

void LEVEL_coop_08_Bespin::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (!is_paused)
        RS_updateBattle(seconds);
}

void HARVEYSbespin::RS_resetBattle()
{
    seen_players = 0;
    laser_timer = 0.0f;
    smoke_timer = 0.0f;
}
