// The class LEVEL_E_01_Luke.

class type_info;
#pragma implementation "LEVEL_E_01_Luke"

#include "audio/events.h"
#include "common.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "math/vector.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "sky/sky.h"

// The settings of the level on Endor with Luke: first on a speeder bike in the forest, then on foot.
void LEVEL_E_01_Luke::RS_overrideDefaults()
{
    RS_gameCreateVegetationSettings(this);
    LEVELcamp::RS_overrideDefaults();
    folder = "E_01_Luke";
    sound.unk_6 = 0;
    sound.surface = SURFACE_GRASS;
    player_manager_start_flags = PLAYERS_ATST_CAMERA_STAYS;
    switch (part) {
    case 0:
        in_space = 0;
        has_gravity = 1;
        is_on_speeder_bike = 1;
        far_distance = 1200.0f;
        light_texture.flags = WORLD_LIGHT_TEXTURE;
        light_texture.modulates_ambient = 1;
        light_texture.texture = "dappledlightOBJ";
        light_texture.texture_2 = "dappledlight";
        light_texture.slope_y = 0.0025f;
        light_texture.scale = 0.162f;
        vegetation->pictures_have_two_lights = 1;
        vegetation->fern_sway = 1.0f;
        projected_shadow_alpha = 60;
        has_shadow_light = 1;
        post_effects.motion_blur_scale = 60;
        post_effects.motion_blur_bias = 0;
        frame_memory_size = 800 * 1024;
        texture_buffer_size = 3500 * 1024;
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
        RS_radarsSetRange(&radars_switch, 4000.0f);
        break;
    case 1:
        in_space = 0;
        has_gravity = 1;
        is_on_speeder_bike = 0;
        far_distance = 400.0f;
        light_texture.flags = WORLD_LIGHT_TEXTURE;
        light_texture.modulates_ambient = 1;
        light_texture.texture = "dappledlightOBJ";
        light_texture.texture_2 = "dappledlight";
        light_texture.slope_y = 0.0082f;
        light_texture.scale = 2.4f;
        vegetation->pictures_have_two_lights = 1;
        vegetation->fern_sway = 1.0f;
        vegetation->pictures_same_in_all_parts = 1;
        light_distance = 300.0f;
        projected_shadow_alpha = 115;
        matrix_count = 2048;
        has_shadow_light = 1;
        frame_memory_size = 800 * 1024;
        texture_buffer_size = 5000 * 1024;
        models.second_shade_count = 96;
        models.first_shade_count = 3;
        flags |= GAME_UNK_200;
        RS_playerSetStartWeapons(0, endor_luke_start_weapons);
        bots.unk_2 = 1;
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
        RS_radarsSetRange(&radars_switch, 1000.0f);
        RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
        break;
    }
    laser_light_size = 2.0f;
}

int LEVEL_E_01_Luke::RS_getPartPlayerType(int part, int player)
{
    if (part == 0)
        return PLAYER::PLAYER_TYPE_SPEEDER_BIKE;
    return PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI;
}

int LEVEL_E_01_Luke::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Loads a part of the level, with the light set "Forest". Without a sky in its data it gets that of Endor.
void LEVEL_E_01_Luke::RS_levelStart()
{
    LightSetOptions options;
    RS_memClear(&options, sizeof(options));
    options.flags = LIGHT_SET_SCALE_2;
    light_set = RS_lightSetCreate("Forest", &options);

    LEVELcamp::RS_levelStart();
    if (!RS_skyCreate(0, 0)) {
        RS_skyEndorCreate(15);
    }
}

// Updates the level and lets its first light sway: both of its angles swing around a middle value. The color of the light on the rims of objects
// follows the angle between that light and the view of the first player.
void LEVEL_E_01_Luke::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);

    light_angles[0].x = sinf(shading_state->time * 0.61f * 2.0f) * 25.0f + 125.0f;
    light_angles[0].y = cosf(shading_state->time * 0.72f * 2.0f) * 30.0f + 65.0f;

    Vec3 direction;
    RS_lightAnglesToDirection(&direction, &light_angles[0]);
    RS_renderingComputeDynamicRimLighting(&direction, &RS_viewGet(0)->camera->forward[1]);
}

// Sets up the lights of the level. Its own light set gets the ambient color and the first two lights as well.
void LEVEL_E_01_Luke::RS_setLights()
{
    GAME::RS_setLights();
    RS_lightSetSetAmbientColor(light_set, &ambient_color);
    for (unsigned int i = 0; i < 2; i++) {
        Vec3 direction;
        RS_lightAnglesToDirection(&direction, &light_angles[i]);
        RS_lightAddDirectional(light_set, i == 0, &light_colors[i], &direction, 255);
    }
}

void LEVEL_E_01_Luke::RS_free()
{
    GAMElevel::RS_free();
    RS_lightSetFree(light_set);
    light_set = 0;
}

// Starts the background sound of the level: one for its first part, another one for the rest.
void LEVEL_E_01_Luke::RS_startAmbience()
{
    if (part == 0)
        RS_eventTurnOn("atmo_endor_speederbike");
    else
        RS_eventTurnOn("atmo_endor");
}

// Stops the background sound of the level: one for its first part, another one for the rest.
void LEVEL_E_01_Luke::RS_stopAmbience()
{
    if (part == 0)
        RS_eventTurnOff("atmo_endor_speederbike");
    else
        RS_eventTurnOff("atmo_endor");
}
