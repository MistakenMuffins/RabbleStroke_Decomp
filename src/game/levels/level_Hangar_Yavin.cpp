// The class LEVEL_Hangar_Yavin.

class type_info;
#pragma implementation "LEVEL_Hangar_Yavin"

#include "audio/events.h"
#include "levels/hangar.h"
#include "levels/level.h"
#include "objects/object_table.h"

int LEVEL_Hangar_Yavin::RS_getHangarIndex()
{
    return 3;
}

// The settings of the hangar on Yavin.
void LEVEL_Hangar_Yavin::RS_overrideDefaults()
{
    LEVELhangar::RS_overrideDefaults();
    folder = "hangaryavin";
    switch (player_count) {
    case 1:
        fifo_size = 500 * 1024;
        texture_buffer_size = 6300 * 1024;
        break;
    case 2:
        models.first_shade_count = 24;
        models.second_shade_count = 48;
        models.first_shade_size = 160;
        models.second_shade_size = 64;
        frame_memory_size = 700 * 1024;
        fifo_size = 800 * 1024;
        matrix_count = 2048;
        texture_buffer_size = 5700 * 1024;
        break;
    }
    sound.surface = SURFACE_GRITTY;
    sound.reverb.is_on = 1;
    sound.reverb.time = 0.6f;
    sound.reverb.pre_delay = 0.01f;
    sound.reverb.damping = 0.8f;
    sound.reverb.coloration = 0.67f;
    sound.reverb.crosstalk = 1.0f;
    sound.reverb.mix = 1.0f;
}

// Loads the hangar on Yavin, with its own light set.
void LEVEL_Hangar_Yavin::RS_levelStart()
{
    LightSetOptions options;
    RS_memClear(&options, sizeof(options));
    options.flags = LIGHT_SET_HAS_MAPS | LIGHT_SET_SCALE_2;
    portal_light_set = RS_lightSetCreate("Portals", &options);
    LEVELhangar::RS_levelStart();
}

void LEVEL_Hangar_Yavin::RS_free()
{
    LEVELhangar::RS_free();
    RS_lightSetFree(portal_light_set);
    portal_light_set = 1;
}

// Sets up the lights of the hangar on Yavin: two lights of its own, from above at different angles.
void LEVEL_Hangar_Yavin::RS_setLights()
{
    GAME::RS_setLights();
    LightAngles angles;
    Vec3 direction;
    angles.x = 137.0f;
    angles.y = 0.0f;
    RS_lightSetSetAmbientColor(portal_light_set, &yavin_hangar_ambient_color);
    RS_lightAnglesToDirection(&direction, &angles);
    RS_lightAddDirectional(portal_light_set, 1, &yavin_hangar_light_color, &direction, 255);
    angles.x = 45.0f;
    RS_lightAnglesToDirection(&direction, &angles);
    RS_lightAddDirectional(portal_light_set, 0, &yavin_hangar_opposite_light_color, &direction, 255);
}

void LEVEL_Hangar_Yavin::RS_startLeaveMusic()
{
    RS_eventTurnOn("mus_r3_hangar_yavin_go");
    RS_musicKeepZone();
}
