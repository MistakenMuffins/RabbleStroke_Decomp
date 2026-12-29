// The class LEVEL_Training.

class type_info;
#pragma implementation "LEVEL_Training"

#include "audio/events.h"
#include "common.h"
#include "globals.h"
#include "hud/hud.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "math/vector.h"
#include "math_asm.h"
#include "player/player.h"

// The settings of the training level: part 0, 2 and 3 on foot, the others in craft.
void LEVEL_Training::RS_overrideDefaults()
{
    LEVELcamp::RS_overrideDefaults();
    folder = "Training";
    matrix_count = 2048;
    sound.unk_6 = 0;
    vm_page_count = 116;
    has_gravity = 1;
    sound.unk_70 = 0;
    in_space = 0;
    has_gravity = 1;
    switch (part) {
    case 0:
        shadow_distance = 5.0f;
        portal_flags |= 0x1000;
    case 2:
    case 3:
        far_distance = 800.0f;
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
        RS_radarsSetRange(&radars_switch, 1000.0f);
        RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
        sound.unk_6 = 3;
        sound.surface = SURFACE_DIRT;
        frame_memory_size = 1300 * 1024;
        fifo_size = 1200 * 1024;
        matrix_count = 2048;
        break;
    case 4:
    case 5:
        is_on_speeder_bike = 1;
    case 1:
        far_distance = part == 1 ? 8800.0f : 4400.0f;
        sound.unk_6 = 2;
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
        frame_memory_size = 1200 * 1024;
        break;
    }
    flags |= GAME_SHADOWS_LATE;
    RS_commandCrossesUseTrainingOrders(&command_cross_switch);
    RS_radarsTurnOffArrows(&radars_switch);
    bots.has_ground_objects = 1;
    player_manager_start_flags = PLAYERS_MAY_LEAVE_ROOMS;
}

// Sets the lights, the haze and the fog of the training level, which has the same time of the day as the clock of the console. Part 0 has settings of its
// own, and only parts 1 and 5 have the haze, in the morning and in the evening.
void LEVEL_Training::RS_setTimeOfDay()
{
    if (part == 0) {
        light_count = 2;
        switch (time_of_day) {
        case TIME_MORNING:
            ambient_color.red = 32;
            ambient_color.green = 34;
            ambient_color.blue = 34;
            ambient_color.alpha = 255;
            light_colors[0].red = 40;
            light_colors[0].green = 40;
            light_colors[0].blue = 28;
            light_colors[0].alpha = 255;
            light_angles[0].x = light_angles[0].y = 10.0f;
            light_colors[1].red = 42;
            light_colors[1].green = 15;
            light_colors[1].blue = 4;
            light_colors[1].alpha = 255;
            light_angles[1].x = 162.0f;
            light_angles[1].y = 237.5f;
            break;
        case TIME_DAY:
            ambient_color.red = 53;
            ambient_color.green = 43;
            ambient_color.blue = 34;
            ambient_color.alpha = 255;
            light_colors[0].red = 112;
            light_colors[0].green = 106;
            light_colors[0].blue = 89;
            light_colors[0].alpha = 255;
            light_angles[0].x = 136.5f;
            light_angles[0].y = 352.5f;
            light_colors[1].red = 37;
            light_colors[1].green = 34;
            light_colors[1].blue = 20;
            light_colors[1].alpha = 255;
            light_angles[1].x = 51.8f;
            light_angles[1].y = 261.2f;
            break;
        case TIME_EVENING:
            ambient_color.red = 40;
            ambient_color.green = 31;
            ambient_color.blue = 27;
            ambient_color.alpha = 255;
            light_colors[0].red = 95;
            light_colors[0].green = 62;
            light_colors[0].blue = 39;
            light_colors[0].alpha = 255;
            light_angles[0].x = 127.0f;
            light_angles[0].y = 162.5f;
            light_colors[1].red = 68;
            light_colors[1].green = 36;
            light_colors[1].blue = 19;
            light_colors[1].alpha = 255;
            light_angles[1].x = 295.0f;
            light_angles[1].y = 360.0f;
            break;
        case TIME_NIGHT:
            ambient_color.red = 12;
            ambient_color.green = 15;
            ambient_color.blue = 22;
            ambient_color.alpha = 255;
            light_colors[0].red = 21;
            light_colors[0].green = 26;
            light_colors[0].blue = 32;
            light_colors[0].alpha = 255;
            light_angles[0].x = 110.0f;
            light_angles[0].y = 122.5f;
            light_colors[1].red = 15;
            light_colors[1].green = 14;
            light_colors[1].blue = 13;
            light_colors[1].alpha = 255;
            light_angles[1].x = 7.5f;
            light_angles[1].y = 282.28f;
            break;
        }
    } else {
        light_count = 1;
        switch (time_of_day) {
        case TIME_MORNING:
            ambient_color.red = 35;
            ambient_color.green = 32;
            ambient_color.blue = 36;
            ambient_color.alpha = 255;
            light_colors[0].red = 127;
            light_colors[0].green = 103;
            light_colors[0].blue = 48;
            light_colors[0].alpha = 255;
            light_angles[0].x = light_angles[0].y = 10.0f;
            break;
        case TIME_DAY:
            ambient_color.red = 57;
            ambient_color.green = 45;
            ambient_color.blue = 43;
            ambient_color.alpha = 255;
            light_colors[0].red = 127;
            light_colors[0].green = 121;
            light_colors[0].blue = 106;
            light_colors[0].alpha = 255;
            light_angles[0].x = 162.5f;
            light_angles[0].y = 135.0f;
            break;
        case TIME_EVENING:
            ambient_color.red = 40;
            ambient_color.green = 31;
            ambient_color.blue = 38;
            ambient_color.alpha = 255;
            light_colors[0].red = 93;
            light_colors[0].green = 66;
            light_colors[0].blue = 46;
            light_colors[0].alpha = 255;
            light_angles[0].x = 22.3f;
            light_angles[0].y = 95.7f;
            break;
        case TIME_NIGHT:
            ambient_color.red = 13;
            ambient_color.green = 16;
            ambient_color.blue = 20;
            ambient_color.alpha = 255;
            light_colors[0].red = 39;
            light_colors[0].green = 46;
            light_colors[0].blue = 57;
            light_colors[0].alpha = 255;
            light_angles[0].x = 20.0f;
            light_angles[0].y = 0.0f;
            if (part == 2)
                light_angles[0].y = 215.0f;
            break;
        }
    }

    if ((part == 1 || part == 5) && (time_of_day == TIME_EVENING || time_of_day == TIME_MORNING)) {
        if (part == 5)
            layered_fog_flags = 0;
        if (time_of_day == TIME_EVENING) {
            ambient_color.red = 39;
            ambient_color.green = 43;
            ambient_color.blue = 68;
            ambient_color.alpha = 255;
            light_angles[0].x = 3.0f;
            light_angles[0].y = 30.0f;
            light_scattering.is_on = 1;
            light_scattering.atmo_density = 0.0886f;
            light_scattering.haze_particles = 0.0655f;
            light_scattering.atmo_haze_contribution = 0.409f;
            light_scattering.sun_size = 0.992f;
            light_scattering.terrain_ref_r = 0.0088f;
            light_scattering.terrain_ref_g = 0.0099f;
            light_scattering.terrain_ref_b = 0.0111f;
            light_scattering.terrain_ref_intensity = 1.592f;
            light_scattering.sun_size_tweak = -0.035f;
            light_scattering.sky_darkzone_pushout = 0.13f;
            light_scattering.color_tweak_r = 1.392f;
            light_scattering.color_tweak_g = 1.546f;
            light_scattering.color_tweak_b = 1.664f;
            light_scattering.sun_color_tweak_r = 1.0f;
            light_scattering.sun_color_tweak_g = 0.496f;
            light_scattering.sun_color_tweak_b = 0.284f;
            light_scattering.haze_tweak_r = 1.257f;
            light_scattering.haze_tweak_g = 0.971f;
            light_scattering.haze_tweak_b = 0.787f;
        } else {
            ambient_color.red = 48;
            ambient_color.green = 51;
            ambient_color.blue = 70;
            ambient_color.alpha = 255;
            light_colors[0].red = 130;
            light_colors[0].green = 106;
            light_colors[0].blue = 49;
            light_colors[0].alpha = 255;
            light_angles[0].x = 5.0f;
            light_angles[0].y = 25.0f;
            light_scattering.is_on = 1;
            light_scattering.atmo_density = 0.14f;
            light_scattering.haze_particles = 0.07f;
            light_scattering.atmo_haze_contribution = 0.409f;
            light_scattering.sun_size = 0.998f;
            light_scattering.terrain_ref_r = 0.0088f;
            light_scattering.terrain_ref_g = 0.0099f;
            light_scattering.terrain_ref_b = 0.0111f;
            light_scattering.terrain_ref_intensity = 1.924f;
            light_scattering.sun_size_tweak = -0.031055f;
            light_scattering.sky_darkzone_pushout = 0.13f;
            light_scattering.color_tweak_r = 1.392f;
            light_scattering.color_tweak_g = 1.541f;
            light_scattering.color_tweak_b = 1.664f;
            light_scattering.sun_color_tweak_r = 1.0f;
            light_scattering.sun_color_tweak_g = 0.496f;
            light_scattering.sun_color_tweak_b = 0.284f;
            light_scattering.haze_tweak_r = 1.257f;
            light_scattering.haze_tweak_g = 0.971f;
            light_scattering.haze_tweak_b = 0.787f;
        }
    } else {
        light_scattering.is_on = 0;
    }

    if (part == 5)
        shadow_distance = 70.0f;

    if (part != 0) {
        switch (time_of_day) {
        case TIME_DAY:
            if (part == 5) {
                fog.type = 4;
                fog.start = 254.0f;
                fog.end = 27600.0f;
                fog.color.r = 140;
                fog.color.g = 151;
                fog.color.b = 141;
                fog.color.a = 0;
            } else {
                fog.type = 4;
                fog.start = 3196.0f;
                fog.end = 27616.0f;
                fog.color.r = 138;
                fog.color.g = 170;
                fog.color.b = 186;
                fog.color.a = 0;
            }
            break;
        case TIME_EVENING:
            fog.type = 4;
            fog.start = 2077.0f;
            fog.end = 27596.0f;
            fog.color.r = 124;
            fog.color.g = 127;
            fog.color.b = 131;
            fog.color.a = 0;
            break;
        case TIME_NIGHT:
            if (part == 5) {
                fog.type = 4;
                fog.start = 254.0f;
                fog.end = 27600.0f;
                fog.color.r = 15;
                fog.color.g = 18;
                fog.color.b = 22;
                fog.color.a = 0;
            } else {
                fog.type = 4;
                fog.start = 2334.0f;
                fog.end = 10000.0f;
                fog.color.r = 15;
                fog.color.g = 18;
                fog.color.b = 22;
                fog.color.a = 0;
            }
            layered_fog_flags &= ~LAYERED_FOG_COLOR_MODE;
            layered_fogs[0].layers[0].color_up_near.r = 50;
            layered_fogs[0].layers[0].color_up_near.g = 47;
            layered_fogs[0].layers[0].color_up_near.b = 49;
            break;
        case TIME_MORNING:
            fog.type = 4;
            fog.start = 3137.0f;
            fog.end = 10000.0f;
            fog.color.r = 116;
            fog.color.g = 123;
            fog.color.b = 112;
            fog.color.a = 0;
            break;
        }
    }
}

// What the player starts as in each part of the training on Tatooine: a skyhopper, a land speeder, a swoop bike, or Luke on foot.
int LEVEL_Training::RS_getPartPlayerType(int part, int player)
{
    switch (part) {
    case 1:
        return PLAYER::PLAYER_TYPE_SKY_HOPPER;
    case 4:
        return PLAYER::PLAYER_TYPE_LAND_SPEEDER;
    case 5:
        return PLAYER::PLAYER_TYPE_SWOOP_BIKE;
    default:
        return PLAYER::PLAYER_TYPE_LUKE_FARMBOY_REG_BELT;
    }
}

int LEVEL_Training::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Loads a part of the training level, with the sky for the time of the day.
void LEVEL_Training::RS_levelStart()
{
    LEVELcamp::RS_levelStart();
    timer_offset = 0.0f;
    switch (time_of_day) {
    case TIME_MORNING:
        RS_skyCreate(RS_l3dAddOfClass(L3D_CLASS_SKY, "TatooineMorningSky"), "Sky_Dawn");
        break;
    case TIME_DAY:
        RS_skyCreate(RS_l3dAddOfClass(L3D_CLASS_SKY, "TatooineDaySky"), "Sky_Day");
        break;
    case TIME_EVENING:
        RS_skyCreate(RS_l3dAddOfClass(L3D_CLASS_SKY, "TatooineSunsetSky"), "Sky_Dusk");
        break;
    case TIME_NIGHT:
        RS_skyCreate(RS_l3dAddOfClass(L3D_CLASS_SKY, "TatooineNightSky"), "Sky_Night");
        break;
    }
}

// Updates the training level: its timer moves down while the first player has the command cross open.
void LEVEL_Training::RS_update(float seconds, int is_paused)
{
    float lowest = 0.0f;

    if (!is_paused) {
        if (RS_commandCrossIsOpen(&command_cross_switch, 0))
            timer_offset = RS_min(timer_offset + seconds * 2.0f, 1.0f);
        else
            timer_offset = RS_max(timer_offset - seconds * 2.0f, lowest);
        RS_hudTimersSetTime(&hud_timers, HUD_TIMER_TRAINING, -1.0f,
            (1.0f - RS_cos(timer_offset * 3.14159265f)) * 0.1f + 0.03f, -1.0f, -1.0f);
    }
    GAMElevel::RS_update(seconds, is_paused);
}

// Works out what time of the day it is by the clock of the console, for the training level.
int RS_timeOfDayInit()
{
    OSCalendarTime clock;
    OSTicksToCalendarTime(OSGetTime(), &clock);
    if (clock.hour >= 6 && clock.hour <= 9)
        time_of_day = TIME_MORNING;
    else if (clock.hour >= 10 && clock.hour <= 15)
        time_of_day = TIME_DAY;
    else if (clock.hour >= 16 && clock.hour <= 19)
        time_of_day = TIME_EVENING;
    else
        time_of_day = TIME_NIGHT;
    return time_of_day;
}

// Starts the background sound of the training level on Tatooine.
void LEVEL_Training::RS_startAmbience()
{
    if (part == 0)
        RS_eventTurnOn("atmo_tatooine_int");
    else if (part == 5)
        RS_eventTurnOn("atmo_tatooine_speeder");
    else
        RS_eventTurnOn("atmo_tatooine");
}

// Stops the background sound of the training level on Tatooine.
void LEVEL_Training::RS_stopAmbience()
{
    if (part == 0)
        RS_eventTurnOff("atmo_tatooine_int");
    else if (part == 5)
        RS_eventTurnOff("atmo_tatooine_speeder");
    else
        RS_eventTurnOff("atmo_tatooine");
}
