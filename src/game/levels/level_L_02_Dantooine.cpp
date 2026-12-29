// The class LEVEL_L_02_Dantooine.

class type_info;
#pragma implementation "LEVEL_L_02_Dantooine"

#include "audio/events.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "player/player.h"
#include "player/player_config.h"

// The settings of Dantooine: parts 0 and 2 outside in the rain, part 1 on foot.
void LEVEL_L_02_Dantooine::RS_overrideDefaults()
{
    RS_gameCreateRainSettings(this);
    LEVELcamp::RS_overrideDefaults();
    folder = "L_02_Dantooine";
    matrix_count = 2048;
    switch (part) {
    case 0:
    case 2:
        in_space = 0;
        has_gravity = 1;
        is_on_speeder_bike = 1;
        sound.unk_6 = 0;
        flags |= GAME_NO_LEVEL_GLOW | GAME_UNK_1 | 4;
        far_distance = 4400.0f;
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
        RS_radarsSetRange(&radars_switch, 8000.0f);
        RS_radarsTurnOffArrows(&radars_switch);
        rain->min_drops /= 4;
        if (part == 0) {
            vm_page_count = 116;
            frame_memory_size = 950 * 1024;
            fifo_size = 1250 * 1024;
            texture_buffer_size = 3192 * 1024;
            cutscene_memory = &dantooine_start_cutscene_memory;
        } else {
            cutscene_memory = &dantooine_third_cutscene_memory;
            vm_page_count = 191;
            frame_memory_size = 1500 * 1024;
            fifo_size = 2000 * 1024;
            texture_buffer_size = 2200 * 1024;
            models.first_picture_count = 1;
            models.second_picture_count = 0;
            sound.surface = SURFACE_GRITTY;
        }
        break;
    case 1: {
        fifo_size = 2100 * 1024;
        far_distance = 800.0f;
        texture_buffer_size = 3192 * 1024;
        in_space = 0;
        has_gravity = 1;
        is_on_speeder_bike = 0;
        sound.surface = SURFACE_GRASS;
        sound.unk_78 = 1;
        models.first_picture_count = 0;
        models.second_picture_count = 0;
        cutscene_memory = &dantooine_second_cutscene_memory;
        sound.unk_6 = 3;
        frame_memory_size = 1600 * 1024;
        vm_page_count = 291;
        models.second_shade_count = 32;
        models.first_shade_count = 3;
        EffectSettings &effects = this->effects;
        effects.contrails.con_trail_count = 0;
        effects.blast_wave_count = 1;
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
        RS_radarsSetRange(&radars_switch, 1000.0f);
        RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
        water.wave_texture_size = 128;
        water.reflection_map_size = 64;
        flags |= GAME_COPIES_ALL_COLORS | GAME_UNK_200;
        break;
    }
    }
    if (part == 0 || part == 2)
        laser_light_size = 8.0f;
}

// What the player starts as in each part of the level on Dantooine: a speeder bike or Luke on foot.
int LEVEL_L_02_Dantooine::RS_getPartPlayerType(int part, int player)
{
    switch (part) {
    case 0:
    case 2:
        return PLAYER::PLAYER_TYPE_DANTOOINE_BIKE;
    default:
        return PLAYER::PLAYER_TYPE_LUKE_DANTOOINE;
    }
}

int LEVEL_L_02_Dantooine::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Loads the level on Dantooine and makes its rain.
void LEVEL_L_02_Dantooine::RS_levelStart()
{
    LEVELcamp::RS_levelStart();
    RS_skyCreate(0, 0);
    falling_rain = new FallingRain(part == 1 ? 1.0f : 0.25f);
}

// The end of a part of the level on Dantooine: frees the rain.
void LEVEL_L_02_Dantooine::RS_free()
{
    if (falling_rain) {
        delete falling_rain;
        falling_rain = 0;
    }
    GAMElevel::RS_free();
}

// The speeder bikes on Dantooine: they turn a little faster and can fly much higher.
void LEVEL_L_02_Dantooine::RS_adjustSpeederBike(PLAYERconfigEntrySpeederBike *config)
{
    // It is one in any case, so the conversion does nothing.
    PLAYERconfigEntryCraft *craft = dynamic_cast<PLAYERconfigEntryCraft *>(static_cast<PLAYERconfigEntry *>(config));

    craft->hover_ceiling = 18.0f;
    craft->hover_ceiling_soft = 2.0f;
    craft->hover_height = 4.0f;
    craft->hover_gravity = -80.0f;
    craft->yaw_scale *= 1.2f;
    craft->pitch_scale *= 1.2f;
}

// Starts the background sounds of the level on Dantooine: its rain, and its thunder where that isn't in the rain's own sound.
void LEVEL_L_02_Dantooine::RS_startAmbience()
{
    if (part == 1) {
        RS_eventTurnOn("atmo_dantooine_rain_intense");
    } else {
        RS_eventTurnOn("atmo_dantooine_rain");
        RS_eventTurnOn("dantooine_background_thunder");
    }
}

// Stops the background sounds of the level on Dantooine: its rain, and its thunder where that isn't in the rain's own sound.
void LEVEL_L_02_Dantooine::RS_stopAmbience()
{
    if (part == 1) {
        RS_eventTurnOff("atmo_dantooine_rain_intense");
    } else {
        RS_eventTurnOff("atmo_dantooine_rain");
        RS_eventTurnOff("dantooine_background_thunder");
    }
}
