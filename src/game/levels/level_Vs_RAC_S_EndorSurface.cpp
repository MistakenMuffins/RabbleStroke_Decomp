// The class LEVEL_vs_RAC_S_EndorSurface.

class type_info;
#pragma implementation "LEVEL_vs_RAC_S_EndorSurface"

#include "graphics/view.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "math/vector.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "sky/sky.h"

int LEVEL_vs_RAC_S_EndorSurface::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_SPEEDER_BIKE;
}

int LEVEL_vs_RAC_S_EndorSurface::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the race of the speeder bikes through the forest of Endor.
void LEVEL_vs_RAC_S_EndorSurface::RS_overrideDefaults()
{
    RS_gameCreateVegetationSettings(this);
    LEVELversus::RS_overrideDefaults();
    in_space = 0;
    folder = "RAC_S_EndorSurface";
    far_distance = 1200.0f;
    has_gravity = 1;
    light_texture.flags = WORLD_LIGHT_TEXTURE;
    light_texture.modulates_ambient = 1;
    light_texture.texture = "dappledlightOBJ";
    light_texture.texture_2 = "dappledlight";
    light_texture.slope_y = 0.0025f;
    light_texture.scale = 0.162f;
    vegetation->pictures_have_two_lights = 1;
    vegetation->fern_sway = 4.0f;
    has_shadow_light = 1;
    projected_shadow_alpha = 60;
    player_manager_start_flags = PLAYERS_ATST_CAMERA_STAYS;
    post_effects.motion_blur_scale = 60;
    post_effects.motion_blur_bias = 0;
    vm_page_count = 66;
    frame_memory_size = 1400 * 1024;
    fifo_size = 1500 * 1024;
    matrix_count = 2048;
    laser_light_size = 2.0f;
}

// Loads the race, with the light set "Forest". Without a sky in its data it gets that of Endor.
void LEVEL_vs_RAC_S_EndorSurface::RS_levelStart()
{
    LightSetOptions options;
    RS_memClear(&options, sizeof(options));
    options.flags = LIGHT_SET_SCALE_2;
    light_set = RS_lightSetCreate("Forest", &options);

    LEVELversus::RS_levelStart();
    if (!RS_skyCreate(0, 0)) {
        RS_skyEndorCreate(15);
    }
}

// Updates the race; its first light sways as in LEVEL_E_01_Luke::RS_update.
void LEVEL_vs_RAC_S_EndorSurface::RS_update(float seconds, int is_paused)
{
    LEVELversus::RS_update(seconds, is_paused);

    light_angles[0].x = sinf(shading_state->time * 0.61f * 2.0f) * 25.0f + 125.0f;
    light_angles[0].y = cosf(shading_state->time * 0.72f * 2.0f) * 30.0f + 65.0f;

    Vec3 direction;
    RS_lightAnglesToDirection(&direction, &light_angles[0]);
    RS_renderingComputeDynamicRimLighting(&direction, &RS_viewGet(0)->camera->forward[1]);
}

void LEVEL_vs_RAC_S_EndorSurface::RS_setLights()
{
    GAME::RS_setLights();
    RS_lightSetSetAmbientColor(light_set, &ambient_color);
    for (unsigned int i = 0; i < 2; i++) {
        Vec3 direction;
        RS_lightAnglesToDirection(&direction, &light_angles[i]);
        RS_lightAddDirectional(light_set, i == 0, &light_colors[i], &direction, 255);
    }
}

void LEVEL_vs_RAC_S_EndorSurface::RS_free()
{
    GAMElevel::RS_free();
    RS_lightSetFree(light_set);
    light_set = 0;
}
