// The class LEVEL_B_03_Bespin.

class type_info;
#pragma implementation "LEVEL_B_03_Bespin"

#include "audio/events.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "player/player.h"
#include "sky/sky.h"

// The settings of the bonus level on Bespin: part 0 on foot, part 1 in craft.
void LEVEL_B_03_Bespin::RS_overrideDefaults()
{
    LEVELbonus::RS_overrideDefaults();
    in_space = 0;
    folder = "B_03_Bespin";
    switch (part) {
    case 0:
        in_space = 0;
        has_gravity = 1;
        far_distance = 1200.0f;
        portal_flags = 2;
        models.unk_10 = 1;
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
        sound.unk_70 = 0;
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
        matrix_count = 2048;
        vm_page_count = 191;
        frame_memory_size = 800 * 1024;
        texture_buffer_size = 3000 * 1024;
        break;
    case 1:
        projected_shadow_alpha = 140;
        sound.unk_6 = 2;
        far_distance = 40000.0f;
        in_space = 0;
        has_gravity = 1;
        laser_light_size = 110.0f;
        player_manager_start_flags |= PLAYERS_FLAT_BORDER | PLAYERS_WITHOUT_GROUND;
        texture_buffer_size = 6 * 1024 * 1024;
        frame_memory_size = 500 * 1024;
        break;
    }
}

int LEVEL_B_03_Bespin::RS_getPartPlayerType(int part, int player)
{
    if (part != 0)
        return PLAYER::PLAYER_TYPE_FALCON;
    return PLAYER::PLAYER_TYPE_LEIA_BESPIN;
}

int LEVEL_B_03_Bespin::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Loads the bonus level on Bespin: the sky from its data in the first part, the clouds of Bespin in the second.
void LEVEL_B_03_Bespin::RS_levelStart()
{
    LEVELbonus::RS_levelStart();
    if (part == 0)
        RS_skyCreate(0, 0);
    else
        RS_skyBespinCloudsCreate(15, BESPIN_UNDER_CITY, 0);
}

void LEVEL_B_03_Bespin::RS_startAmbience()
{
    if (part == 0)
        RS_eventTurnOn("atmo_bespin_sub1");
    if (part == 1)
        RS_eventTurnOn("atmo_bespin");
}

// Stops the background sound of one part of the level on Bespin that LEVEL_B_03_Bespin::RS_startAmbience has started for the other.
void LEVEL_B_03_Bespin::RS_stopAmbience()
{
    if (part == 0)
        RS_eventTurnOn("atmo_bespin_sub1");
    if (part == 1)
        RS_eventTurnOff("atmo_bespin");
}
