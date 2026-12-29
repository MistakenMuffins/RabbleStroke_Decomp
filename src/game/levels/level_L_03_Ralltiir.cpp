// The classes HARVEYSralltiir and LEVEL_L_03_Ralltiir.

class type_info;
#pragma implementation "HARVEYSralltiir"
#pragma implementation "LEVEL_L_03_Ralltiir"

#include "audio/events.h"
#include "hud/hud.h"
#include "levels/harveys.h"
#include "levels/level.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_L_03_Ralltiir::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_SNOW_SPEEDER;
}

int LEVEL_L_03_Ralltiir::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// The settings of the level on Ralltiir.
void LEVEL_L_03_Ralltiir::RS_overrideDefaults()
{
    LEVELcamp::RS_overrideDefaults();
    folder = "L_03_Ralltiir";
    matrix_count = 1024;
    in_space = 0;
    has_gravity = 1;
    far_distance = 8800.0f;
    uses_shadow_angles = 1;
    shadow_angles.x = 150.0f;
    shadow_angles.y = 43.7f;
    sound.unk_6 = 2;
    has_shadow_light = 1;
    bots.has_ground_objects = 1;
    tiles.building_shadow_length = 250.0f;
    frame_memory_size = 1250 * 1024;
    fifo_size = 2050 * 1024;
    texture_buffer_size = 2100 * 1024;
    max_mini_shadow_casters = 256;
    unk_84 = 256;
    max_blinking_lights = 80;
    effects.has_missile_trails = 32;
    vm_page_count = 185;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
    RS_radarsTurnOffArrows(&radars_switch);
    if (part == 1)
        cutscene_memory = &ralltiir_second_cutscene_memory;
}

void LEVEL_L_03_Ralltiir::RS_levelStart()
{
    LEVELcamp::RS_levelStart();
    if (!RS_skyCreate(0, 0))
        RS_skyRalltiirSurfaceCreate(15);
    RS_resetBattle();
}

void LEVEL_L_03_Ralltiir::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (!is_paused)
        RS_updateBattle(seconds);
}

void LEVEL_L_03_Ralltiir::RS_startAmbience()
{
    RS_eventTurnOn("atmo_l03");
}

void LEVEL_L_03_Ralltiir::RS_stopAmbience()
{
    RS_eventTurnOff("atmo_l03");
}

void HARVEYSralltiir::RS_resetBattle()
{
    laser_timer = 0.0f;
}

// One frame of the battle in the background of Ralltiir: fires laser shots from random places below the horizon, one every 0.02 seconds.
void HARVEYSralltiir::RS_updateBattle(float seconds)
{
    if (!is_on)
        return;
    laser_timer -= seconds;
    while (laser_timer <= 0.0f) {
        laser_timer += 0.02f;
        Transform place;
        RS_transformReset(&place);
        HARVEYS::RS_getRandomPlaceAroundCameras(&place.position, 5000.0f, 600.0f, -140.0f, -100.0f, 0);
        HARVEYS::RS_getRandomDirectionNear(&place.rotation[2], &y_vector, 0.125f * 3.1415927f, 0.375f * 3.1415927f);
        place.rotation[0].RS_setPerpendicular(place.rotation[2]);
        RS_laserShotCreate(&ralltiir_battle_laser, &place, -1, 0.0f, 0.0f, 0, -1, 0);
    }
}
