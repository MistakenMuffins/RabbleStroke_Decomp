// The class LEVEL_B_04_Dagobah.

class type_info;
#pragma implementation "LEVEL_B_04_Dagobah"

#include "audio/events.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "player/player.h"

int LEVEL_B_04_Dagobah::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_LUKE_DAGOBAH;
}

int LEVEL_B_04_Dagobah::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the training on Dagobah, on foot in the rain.
void LEVEL_B_04_Dagobah::RS_overrideDefaults()
{
    RS_gameCreateRainSettings(this);
    LEVELbonus::RS_overrideDefaults();
    folder = "B_04_Dagobah";
    far_distance = 200.0f;
    sound.unk_6 = 3;
    sound.surface = SURFACE_MUD;
    matrix_count = 2048;
    frame_memory_size = 900 * 1024;
    vm_page_count = 66;
    texture_buffer_size = 2800 * 1024;
    flags |= GAME_COPIES_ALL_COLORS;
    in_space = 0;
    sound.unk_70 = 0;
    has_gravity = 1;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
    RS_radarsSetRange(&radars_switch, 1000.0f);
    RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
    RS_playerSetStartWeapons(0, dagobah_start_weapons);
    bots.has_ground_objects = 1;
}

// Loads the training on Dagobah and makes its rain.
void LEVEL_B_04_Dagobah::RS_levelStart()
{
    LEVELbonus::RS_levelStart();
    RS_skyCreate(0, 0);
    falling_rain = new FallingRain(1.0f);
}

// Starts the background sounds of the training on Dagobah.
void LEVEL_B_04_Dagobah::RS_startAmbience()
{
    RS_eventTurnOn("atmo_dagobah");
    RS_eventTurnOn("dagobah_rain");
}

// Stops the background sounds of the training on Dagobah.
void LEVEL_B_04_Dagobah::RS_stopAmbience()
{
    RS_eventTurnOff("atmo_dagobah");
    RS_eventTurnOff("dagobah_rain");
    dagobah_rain_voice = -1;
}

// The end of the training on Dagobah: frees the rain, which has fallen since LEVEL_B_04_Dagobah::RS_levelStart loaded the level.
void LEVEL_B_04_Dagobah::RS_free()
{
    delete falling_rain;
    GAMElevel::RS_free();
}
