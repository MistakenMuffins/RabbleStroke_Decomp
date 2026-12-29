// The class LEVEL_Hangar_Imperial.

class type_info;
#pragma implementation "LEVEL_Hangar_Imperial"

#include "audio/events.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "levels/hangar.h"
#include "levels/level.h"
#include "player/player.h"
#include "shading/tev.h"
#include "sky/sky.h"

// The lights of LEVEL_Hangar_Imperial, and its fog. They fade to other colors when RS_imperialHangarChange has been called.
void LEVEL_Hangar_Imperial::RS_setLights()
{
    RS_colorLerp(&current_game->ambient_color, &imperial_hangar_old_fog_color, &imperial_hangar_fog_color, RS_tweenGetValue(&change));
    RS_colorLerp(&current_game->light_color, &imperial_hangar_old_light_color, &imperial_hangar_light_color, RS_tweenGetValue(&change));
    GAME::RS_setLights();

    LightColor ambient_color;
    RS_colorLerp((Color *)&ambient_color, (const Color *)&imperial_hangar_changed_ambient_color, (const Color *)&imperial_hangar_ambient_color,
                 RS_tweenGetValue(&change));
    RS_lightSetSetAmbientColor(portal_light_set, &ambient_color);

    Vec3 direction;
    RS_lightAnglesToDirection(&direction, &light_angles[0]);
    LightColor color;
    color.red = light_colors[0].red >> 4;
    color.green = light_colors[0].green >> 4;
    color.blue = light_colors[0].blue >> 4;
    color.alpha = light_colors[0].alpha >> 4;
    RS_lightAddDirectional(portal_light_set, 1, &color, &direction, 255);
}

// The Imperial hangar changes, but only once: other lights, other music, and the script of the place where the player starts runs.
void RS_imperialHangarChange(LEVEL_Hangar_Imperial *level)
{
    if (level->has_changed)
        return;
    level->has_changed = 1;
    RS_tweenGoTo(&level->change, 1.0f, 0.5f, 0.0f);
    L3DplayerStart *start = player_manager->start;
    if (start->restart_script)
        RS_scriptRun(start->RS_getAddress(start->restart_script), 1, start, start);
    RS_eventTurnOn("mus_arcade_hangar");
}

int LEVEL_Hangar_Imperial::RS_getHangarIndex()
{
    return 2;
}

// The settings of the Imperial hangar.
void LEVEL_Hangar_Imperial::RS_overrideDefaults()
{
    LEVELhangar::RS_overrideDefaults();
    texture_buffer_size = 6 * 1024 * 1024;
    sound.surface = SURFACE_GROUND;
    sound.reverb.is_on = 1;
    sound.reverb.time = 0.6f;
    sound.reverb.pre_delay = 0.01f;
    sound.reverb.damping = 0.8f;
    sound.reverb.coloration = 0.67f;
    sound.reverb.crosstalk = 1.0f;
    sound.reverb.mix = 1.0f;
    folder = "hangarimperial";
}

// Loads the Imperial hangar with a light set for its portals and a sky with stars. The buttons are hidden at first.
void LEVEL_Hangar_Imperial::RS_levelStart()
{
    LightSetOptions options;
    RS_memClear(&options, sizeof(options));
    options.flags = LIGHT_SET_HAS_MAPS | LIGHT_SET_SCALE_2;
    portal_light_set = RS_lightSetCreate("Portals", &options);
    RS_tweenStart(&change, 0.0f, 0.0f, 0.0f, 0.0f);
    has_changed = 0;
    LEVELhangar::RS_levelStart();
    RS_tweenStart(&buttons->fade, 0.0f, 0.0f, 0.0f, 0.0f);
    RS_skyStarsCreate(15);
}

void LEVEL_Hangar_Imperial::RS_free()
{
    LEVELhangar::RS_free();
    RS_lightSetFree(portal_light_set);
    portal_light_set = 1;
}

// Updates the Imperial hangar for one frame, then the change of its fog and lights.
void LEVEL_Hangar_Imperial::RS_update(float seconds, int is_paused)
{
    LEVELhangar::RS_update(seconds, is_paused);
    if (!is_paused)
        RS_tweenUpdate(&change, seconds);
}
