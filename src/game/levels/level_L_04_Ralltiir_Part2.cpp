// The class LEVEL_L_04_Ralltiir_Part2.

class type_info;
#pragma implementation "LEVEL_L_04_Ralltiir_Part2"

#include "audio/events.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "sky/sky.h"

// The settings of the second level of Ralltiir: part 0 outside, part 1 on foot in a building.
void LEVEL_L_04_Ralltiir_Part2::RS_overrideDefaults()
{
    LEVELcamp::RS_overrideDefaults();
    folder = "L_04_Ralltiir_Part2";
    matrix_count = 2048;
    in_space = 0;
    has_gravity = 1;
    models.unk_10 = 1;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
    RS_radarsSetRange(&radars_switch, 1000.0f);
    RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
    if (part == 0) {
        far_distance = 800.0f;
        portal_flags |= 4;
        sound.unk_6 = 2;
        sound.unk_0 = 0.5f;
        sound.ground_kind = 3;
        sound.surface = SURFACE_DIRT;
        uses_shadow_angles = 1;
        sound.unk_70 = 0;
        has_shadow_light = 1;
        shadow_angles.x = 35.0f;
        shadow_angles.y = 181.0f;
        frame_memory_size = 1200 * 1024;
        fifo_size = 1800 * 1024;
        vm_page_count = 341;
        cutscene_memory = &ralltiir_part2_start_cutscene_memory;
    } else if (part == 1) {
        far_distance = 500.0f;
        portal_flags |= 2;
        cockpit_view_angle = 70.0f;
        view_angle = 70.0f;
        portal_effect_kind = 3;
        sound.unk_6 = 3;
        sound.unk_0 = 0.5f;
        sound.ground_kind = 1;
        sound.surface = SURFACE_GROUND;
        sound.unk_78 = 1;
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
        sound.unk_3c = 0;
        sound.unk_38 = 100000.0f;
        sound.reverb.is_on = 1;
        sound.reverb.time = 0.6f;
        sound.reverb.pre_delay = 0.01f;
        sound.reverb.damping = 0.8f;
        sound.reverb.coloration = 0.67f;
        sound.reverb.crosstalk = 1.0f;
        sound.reverb.mix = 1.0f;
        frame_memory_size = 600 * 1024;
        vm_page_count = 166;
        fifo_size = 700 * 1024;
        lightmap_block_count = 924;
        texture_buffer_size = 3300 * 1024;
        cutscene_memory = &ralltiir_part2_second_cutscene_memory;
    } else {
        in_space = 1;
        has_gravity = 0;
        texture_buffer_size = 6000 * 1024;
    }
    flags |= GAME_COPIES_ALL_COLORS;
}

int LEVEL_L_04_Ralltiir_Part2::RS_getPartPlayerType(int part, int player)
{
    if (part == 0)
        return PLAYER::PLAYER_TYPE_ATST;
    return PLAYER::PLAYER_TYPE_LUKE_RALLTIIR;
}

int LEVEL_L_04_Ralltiir_Part2::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Loads the prison on Ralltiir. Its first part is outside.
void LEVEL_L_04_Ralltiir_Part2::RS_levelStart()
{
    LEVELcamp::RS_levelStart();
    if (part == 0) {
        if (!RS_skyCreate(0, 0))
            RS_skyRalltiirSurfaceCreate(15);
    } else {
        RS_skyCreate(0, 0);
    }
}

void LEVEL_L_04_Ralltiir_Part2::RS_startAmbience()
{
    if (part == 0)
        RS_eventTurnOn("atmo_ralltiir");
    if (part == 1)
        RS_eventTurnOn("atmo_ralltiir2_sub2");
}

void LEVEL_L_04_Ralltiir_Part2::RS_stopAmbience()
{
    if (part == 0)
        RS_eventTurnOff("atmo_ralltiir");
    if (part == 1)
        RS_eventTurnOff("atmo_ralltiir2_sub2");
}
