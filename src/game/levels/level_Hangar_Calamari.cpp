// The class LEVEL_Hangar_Calamari.

class type_info;
#pragma implementation "LEVEL_Hangar_Calamari"

#include "audio/events.h"
#include "levels/hangar.h"
#include "levels/level.h"
#include "sky/sky.h"

// The settings of the hangar on a ship of the Mon Calamari. With two players it has smaller pictures.
void LEVEL_Hangar_Calamari::RS_overrideDefaults()
{
    LEVELhangar::RS_overrideDefaults();
    folder = "hangarcalamari";
    switch (player_count) {
    case 1:
        texture_buffer_size = 3100 * 1024;
        frame_memory_size = 400 * 1024;
        fifo_size = 350 * 1024;
        models.first_shade_count = 16;
        models.second_shade_count = 38;
        models.first_shade_size = 224;
        models.second_shade_size = 80;
        break;
    case 2:
        models.first_shade_count = 24;
        models.second_shade_count = 50;
        models.first_shade_size = 160;
        models.second_shade_size = 64;
        frame_memory_size = 450 * 1024;
        fifo_size = 550 * 1024;
        matrix_count = 2048;
        break;
    }
    sound.surface = SURFACE_GROUND;
    sound.reverb.is_on = 1;
    sound.reverb.time = 0.6f;
    sound.reverb.pre_delay = 0.01f;
    sound.reverb.damping = 0.8f;
    sound.reverb.coloration = 0.67f;
    sound.reverb.crosstalk = 1.0f;
    sound.reverb.mix = 1.0f;
}

int LEVEL_Hangar_Calamari::RS_getHangarIndex()
{
    return 0;
}

// Loads the hangar of the Calamari with a light set for its portals and a sky with stars.
void LEVEL_Hangar_Calamari::RS_levelStart()
{
    LightSetOptions options;
    RS_memClear(&options, sizeof(options));
    options.flags = LIGHT_SET_HAS_MAPS | LIGHT_SET_SCALE_2;
    portal_light_set = RS_lightSetCreate("Portals", &options);
    LEVELhangar::RS_levelStart();
    RS_skyStarsCreate(15);
}

void LEVEL_Hangar_Calamari::RS_free()
{
    LEVELhangar::RS_free();
    RS_lightSetFree(portal_light_set);
    portal_light_set = 1;
}

// Sets up the lights of the hangar of the Calamari: the first light of the level at a 16th of its brightness.
void LEVEL_Hangar_Calamari::RS_setLights()
{
    GAME::RS_setLights();
    RS_lightSetSetAmbientColor(portal_light_set, &calamari_hangar_ambient_color);
    Vec3 direction;
    LightColor color;
    RS_lightAnglesToDirection(&direction, &light_angles[0]);
    color.red = light_colors[0].red >> 4;
    color.green = light_colors[0].green >> 4;
    color.blue = light_colors[0].blue >> 4;
    color.alpha = light_colors[0].alpha >> 4;
    RS_lightAddDirectional(portal_light_set, 1, &color, &direction, 255);
}

void LEVEL_Hangar_Calamari::RS_startLeaveMusic()
{
    RS_eventTurnOn("mus_r3_hangar_calamari_go");
    RS_musicKeepZone();
}
