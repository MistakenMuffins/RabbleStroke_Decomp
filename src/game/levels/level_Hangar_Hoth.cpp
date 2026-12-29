// The class LEVEL_Hangar_Hoth.

class type_info;
#pragma implementation "LEVEL_Hangar_Hoth"

#include "audio/events.h"
#include "levels/hangar.h"
#include "levels/level.h"

// The settings of the hangar on Hoth.
void LEVEL_Hangar_Hoth::RS_overrideDefaults()
{
    LEVELhangar::RS_overrideDefaults();
    folder = "hangarhoth";
    far_distance = 100.0f;
    switch (player_count) {
    case 1:
        frame_memory_size = 700 * 1024;
        fifo_size = 400 * 1024;
        matrix_count = 2048;
        texture_buffer_size = 4700 * 1024;
        vm_page_count = 128;
        break;
    case 2:
        frame_memory_size = 1800 * 1024;
        fifo_size = 1500 * 1024;
        matrix_count = 3192;
        texture_buffer_size = 3200 * 1024;
        vm_page_count = 200;
        break;
    }
    models.second_shade_count = 60;
    models.first_shade_count = 8;
    models.first_picture_count = 0;
    models.second_picture_count = 0;
    sound.surface = SURFACE_SNOW;
    sound.reverb.is_on = 1;
    sound.reverb.time = 0.6f;
    sound.reverb.pre_delay = 0.01f;
    sound.reverb.damping = 0.8f;
    sound.reverb.coloration = 0.67f;
    sound.reverb.crosstalk = 1.0f;
    sound.reverb.mix = 1.0f;
}

int LEVEL_Hangar_Hoth::RS_getHangarIndex()
{
    return 1;
}

// Loads the hangar on Hoth: only calls the version of LEVELhangar.
void LEVEL_Hangar_Hoth::RS_levelStart()
{
    LEVELhangar::RS_levelStart();
}

void LEVEL_Hangar_Hoth::RS_startLeaveMusic()
{
    RS_eventTurnOn("mus_r3_hangar_hoth_go");
    RS_musicKeepZone();
}
