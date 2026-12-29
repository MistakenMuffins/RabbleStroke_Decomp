// The class LEVEL_B_01_DeathStarEscape.

class type_info;
#pragma implementation "LEVEL_B_01_DeathStarEscape"

#include "audio/events.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

// The settings of the bonus level in which one escapes from the Death Star, on foot. Its last part has another glow.
void LEVEL_B_01_DeathStarEscape::RS_overrideDefaults()
{
    LEVELbonus::RS_overrideDefaults();
    folder = "B_01_DeathStarEscape";
    in_space = 0;
    has_gravity = 1;
    view_angle = cockpit_view_angle = 70.0f;
    matrix_count = 2048;
    fifo_size = 900 * 1024;
    frame_memory_size = 800 * 1024;
    vm_page_count = 241;
    if (part == 0 || part == 1)
        texture_buffer_size = 3500 * 1024;
    bloom.illum_source = 1;
    bloom.is_filled_in = 1;
    if (part == 1) {
        bloom.gauss_amplify = 67;
        bloom.gauss_tap_scale = 0.8f;
        bloom.color.r = 100;
        bloom.color.g = 85;
        bloom.color.b = 65;
        bloom.color.a = 150;
    } else {
        bloom.gauss_amplify = 31;
        bloom.gauss_tap_scale = 1.59661f;
        bloom.color.r = 100;
        bloom.color.g = 100;
        bloom.color.b = 160;
        bloom.color.a = 210;
    }
    models.unk_10 = 1;
    flags |= GAME_COPIES_ALL_COLORS;
    portal_flags = 3;
    projected_shadow_alpha = 150;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
    RS_radarsSetRange(&radars_switch, 1000.0f);
    RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
    sound.unk_6 = 1;
    sound.unk_0 = 0.5f;
    sound.ground_kind = 1;
    sound.surface = SURFACE_GROUND;
    sound.unk_8 = 340.0f;
    sound.unk_2c = 1.5f;
    sound.unk_1c = -5.0f;
    sound.unk_c = 1.0f;
    sound.unk_10 = 0.0f;
    sound.unk_14 = 0.8f;
    sound.unk_18 = 0.9f;
    sound.unk_20 = 0.0f;
    sound.unk_24 = 0.0f;
    sound.unk_28 = 0.0f;
    sound.unk_30 = 10;
    sound.unk_34 = 0.5f;
    sound.unk_38 = 100000.0f;
    sound.unk_3c = 0;
    sound.reverb.is_on = 1;
    sound.reverb.time = 0.6f;
    sound.reverb.pre_delay = 0.01f;
    sound.reverb.damping = 0.8f;
    sound.reverb.coloration = 0.67f;
    sound.reverb.crosstalk = 1.0f;
    sound.reverb.mix = 1.0f;
    sound.unk_78 = 0;
    RS_playerSetStartWeapons(0, death_star_escape_start_weapons);
}

// What the player starts as in each part of the escape from the Death Star: Luke in different clothes.
int LEVEL_B_01_DeathStarEscape::RS_getPartPlayerType(int part, int player)
{
    if (part == 1)
        return PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER;
    if (part == 2)
        return PLAYER::PLAYER_TYPE_LUKE_FARMBOY;
    return PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER;
}

int LEVEL_B_01_DeathStarEscape::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Loads the escape from the Death Star. Only its last part is outside.
void LEVEL_B_01_DeathStarEscape::RS_levelStart()
{
    LEVELbonus::RS_levelStart();
    player_manager->flags |= PLAYERS_NEAR_CAMERA;
    if (part == 2) {
        if (!RS_skyCreate(0, 0))
            RS_skyStarsCreate(15);
    }
}

void LEVEL_B_01_DeathStarEscape::RS_free()
{
    GAMElevel::RS_free();
}

// Starts the background sound of the escape from the Death Star.
void LEVEL_B_01_DeathStarEscape::RS_startAmbience()
{
    if (part == 0)
        RS_eventTurnOn("atmo_ds1_sub1");
    else if (part == 1)
        RS_eventTurnOn("atmo_ds1_sub2");
    else if (part == 2)
        RS_eventTurnOn("atmo_ds1_sub3");
}

// Stops the background sound of the escape from the Death Star.
void LEVEL_B_01_DeathStarEscape::RS_stopAmbience()
{
    if (part == 0)
        RS_eventTurnOff("atmo_ds1_sub1");
    else if (part == 1)
        RS_eventTurnOff("atmo_ds1_sub2");
    else if (part == 2)
        RS_eventTurnOff("atmo_ds1_sub3");
}
