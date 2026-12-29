// The class LEVEL_B_07_Endurance.

class type_info;
#pragma implementation "LEVEL_B_07_Endurance"

#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

// The settings of the bonus level aboard the Endurance, on foot.
void LEVEL_B_07_Endurance::RS_overrideDefaults()
{
    LEVELbonus::RS_overrideDefaults();
    has_gravity = 1;
    folder = "B_07_Endurance";
    cockpit_view_angle = 70.0f;
    view_angle = 70.0f;
    vm_page_count = 216;
    frame_memory_size = 1000 * 1024;
    matrix_count = 4 * 1024;
    flags |= GAME_COPIES_ALL_COLORS;
    in_space = 0;
    texture_buffer_size = 4000 * 1024;
    sound.unk_6 = 0;
    sound.unk_70 = 0;
    sound.reverb.is_on = 1;
    sound.reverb.time = 0.6f;
    sound.reverb.pre_delay = 0.01f;
    sound.reverb.damping = 0.8f;
    sound.reverb.coloration = 0.67f;
    sound.reverb.crosstalk = 1.0f;
    sound.reverb.mix = 1.0f;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
    RS_radarsSetRange(&radars_switch, 1000.0f);
    RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
    bots.never_run_away = 1;
}

int LEVEL_B_07_Endurance::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_LUKE_FARMBOY;
}

int LEVEL_B_07_Endurance::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

void LEVEL_B_07_Endurance::RS_levelStart()
{
    LEVELbonus::RS_levelStart();
    RS_skyCreate(0, 0);
}

// Updates the bonus level aboard the Endurance. While the game runs it sets the place of the counters of kind 3.
void LEVEL_B_07_Endurance::RS_update(float seconds, int is_paused)
{
    if (!is_paused)
        RS_hudCountersSetCount(&hud_timers, 3, -1, 0.0f, 0.08f, -1.0f);
    GAMElevel::RS_update(seconds, is_paused);
}
