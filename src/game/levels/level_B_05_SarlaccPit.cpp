// The class LEVEL_B_05_SarlaccPit.

class type_info;
#pragma implementation "LEVEL_B_05_SarlaccPit"

#include "audio/events.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

// The settings of the bonus level at the pit of the Sarlacc, on foot.
void LEVEL_B_05_SarlaccPit::RS_overrideDefaults()
{
    LEVELbonus::RS_overrideDefaults();
    in_space = 0;
    folder = "B_05_SarlaccPit";
    has_gravity = 1;
    far_distance = 800.0f;
    sound.unk_6 = 3;
    matrix_count = 3000;
    vm_page_count = 216;
    frame_memory_size = 2000 * 1024;
    fifo_size = 1500 * 1024;
    texture_buffer_size = 3900 * 1024;
    sound.unk_70 = 0;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
    RS_radarsSetRange(&radars_switch, 1000.0f);
    RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
    models.second_picture_count = 0;
    models.first_shade_size = 384;
    models.first_shade_count = 5;
    models.second_shade_size = 48;
    models.second_shade_count = 32;
    shadow_distance = 100.0f;
    shadow_camera_distance = 200.0f;
    models.first_picture_count = 0;
    RS_playerSetStartWeapons(0, sarlacc_pit_start_weapons);
    bots.has_ground_objects = 1;
}

int LEVEL_B_05_SarlaccPit::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_LUKE_JEDI;
}

int LEVEL_B_05_SarlaccPit::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

void LEVEL_B_05_SarlaccPit::RS_levelStart()
{
    LEVELbonus::RS_levelStart();
    RS_skyCreate(0, 0);
}

void LEVEL_B_05_SarlaccPit::RS_startAmbience()
{
    RS_eventTurnOn("atmo_tatooine");
}

void LEVEL_B_05_SarlaccPit::RS_stopAmbience()
{
    RS_eventTurnOff("atmo_tatooine");
}
