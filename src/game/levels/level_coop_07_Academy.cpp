// The class LEVEL_coop_07_Academy.

class type_info;
#pragma implementation "LEVEL_coop_07_Academy"

#include "audio/events.h"
#include "common.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "main/main_loop.h"
#include "player/player.h"
#include "shading/layered_fog.h"
#include "sky/sky.h"

// The settings of the Imperial Academy for two players together. Its first part depends on the clock of the console: from 6 to 17 o'clock it is part 1,
// in the rain, else part 0. academy_first_part can choose the part as well.
void LEVEL_coop_07_Academy::RS_overrideDefaults()
{
    OSCalendarTime clock;
    OSTicksToCalendarTime(OSGetTime(), &clock);
    if (clock.hour >= 6 && clock.hour <= 17)
        next_part = 1;
    else
        next_part = 0;
    if (academy_first_part <= 1)
        next_part = academy_first_part;
    RS_gameCreateRainSettings(this);
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_07_Academy";
    models.queue_parts = 300;
    models.queue_instances = 300;
    tiles.max_quad_tiles = 1792;
    tiles.quads_follow_landscape = 1;
    tiles.emboss_depth_scale = 2.5f;
    tiles.emboss_depth_scale_bias = 0.95f;
    tiles.fade_start = 900.0f;
    tiles.fade_end = 1200.0f;
    projected_shadow_alpha = 140;
    in_space = 0;
    has_gravity = 1;
    if (part == 0) {
        layered_fogs[0].layers[0].top_level = -21.1f;
        layered_fogs[0].layers[0].bottom_level = -146.2f;
        layered_fogs[0].near_distance = -930.0f;
        layered_fogs[0].far_distance = 290.0f;
        layered_fogs[0].max_intensity = 219;
        layered_fogs[0].layers[0].in_offset = -20.0f;
        layered_fogs[0].layers[0].color_up_near.r = 87;
        layered_fogs[0].layers[0].color_up_near.g = 94;
        layered_fogs[0].layers[0].color_up_near.b = 99;
        layered_fogs[0].layers[0].color_up_near.a = 255;
        layered_fogs[1].layers[0].top_level = -151.1f;
        layered_fogs[1].layers[0].bottom_level = -200.8f;
        layered_fogs[1].near_distance = 2.7f;
        layered_fogs[1].far_distance = 150.1f;
        layered_fogs[1].max_intensity = 205;
        layered_fogs[1].layers[0].color_up_near.r = 106;
        layered_fogs[1].layers[0].color_up_near.g = 113;
        layered_fogs[1].layers[0].color_up_near.b = 129;
        layered_fogs[1].layers[0].color_up_near.a = 255;
        layered_fog_flags = LAYERED_FOG_ON | LAYERED_FOG_SQUARED;
    } else {
        rain->min_drops /= 2;
        layered_fogs[0].layers[0].top_level = 650.0f;
        layered_fogs[0].layers[0].bottom_level = -247.0f;
        layered_fogs[0].near_distance = -2416.0f;
        layered_fogs[0].far_distance = 1100.0f;
        layered_fogs[0].max_intensity = 160;
        layered_fogs[0].layers[0].color_up_near.r = 149;
        layered_fogs[0].layers[0].color_up_near.g = 146;
        layered_fogs[0].layers[0].color_up_near.b = 152;
        layered_fogs[0].layers[0].color_up_near.a = 255;
        layered_fog_flags = LAYERED_FOG_ON | LAYERED_FOG_SQUARED;
    }
    vm_page_count = 366;
    frame_memory_size = 2200 * 1024;
    fifo_size = 1700 * 1024;
    far_distance = 8800.0f;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
    bots.bloke_plane_count = 1;
    player_manager_start_flags = PLAYERS_FIRST_AREA_IS_SMALLER;
}

int LEVEL_coop_07_Academy::RS_getPartPlayerType(int part, int player)
{
    if (part == 0)
        return PLAYER::PLAYER_TYPE_SNOW_SPEEDER;
    return PLAYER::PLAYER_TYPE_YWING;
}

int LEVEL_coop_07_Academy::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// Loads the Imperial Academy for two players together: first by night, then by day in the rain.
void LEVEL_coop_07_Academy::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    if (part == 0) {
        RS_skyPrefsbeltNightCreate(15);
        falling_rain = 0;
        for (unsigned int i = 0; i < game_hud.player_count; i++)
            RS_radarsSetNoisy(&radars_switch, i, 1);
    } else {
        RS_skyPrefsbeltDayCreate(15, -1.0f);
        falling_rain = new FallingRain(0.5f);
    }
}

// The end of a part of the Imperial Academy: frees the rain.
void LEVEL_coop_07_Academy::RS_free()
{
    if (falling_rain) {
        delete falling_rain;
        falling_rain = 0;
    }
    GAMElevel::RS_free();
}

// What comes after a part of the Imperial Academy for two players together. After a won one always the menus; else what
// GAMElevel's version says.
int LEVEL_coop_07_Academy::RS_getNextStep()
{
    if (end_state == LEVEL_END_WON)
        return NEXT_STEP_MENUS;
    return GAMElevel::RS_getNextStep();
}

void LEVEL_coop_07_Academy::RS_startAmbience()
{
    RS_eventTurnOn("atmo_academy");
}

void LEVEL_coop_07_Academy::RS_stopAmbience()
{
    RS_eventTurnOff("atmo_academy");
}
