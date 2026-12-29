// The class LEVEL_vs_RAM_W_Endor.

class type_info;
#pragma implementation "LEVEL_vs_RAM_W_Endor"

#include "graphics/view.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "math/vector.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "sky/sky.h"

// The settings of the forest on Endor for two players against each other.
void LEVEL_vs_RAM_W_Endor::RS_overrideDefaults()
{
    RS_gameCreateVegetationSettings(this);
    LEVELversus::RS_overrideDefaults();
    folder = "RAM_W_Endor";
    in_space = 0;
    has_gravity = 1;
    vegetation->pictures_have_two_lights = 1;
    vegetation->fern_sway = 4.0f;
    vegetation->pictures_same_in_all_parts = 1;
    far_distance = 250.0f;
    light_distance = 300.0f;
    models.first_shade_count = 3;
    has_shadow_light = 1;
    light_texture.flags = WORLD_LIGHT_TEXTURE;
    light_texture.texture = "dappledlightOBJ";
    light_texture.texture_2 = "dappledlight";
    projected_shadow_alpha = 115;
    light_texture.modulates_ambient = 1;
    models.second_shade_count = 96;
    light_texture.slope_y = 0.0082f;
    light_texture.scale = 1.4f;
    matrix_count = 2700;
    flags |= GAME_UNK_200 | GAME_COPIES_ALL_COLORS;
    flags &= ~(GAME_PLAYERS_GROW | GAME_WINGMEN_GROW);
    fifo_size = 1500 * 1024;
    frame_memory_size = 1800 * 1024;
    vm_page_count = 191;
    player_manager_start_flags = PLAYERS_ATST_CAMERA_STAYS;
    RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
    RS_radarsSetRange(&radars_switch, 1000.0f);
    RS_commandCrossesUseEwokOrders(&command_cross_switch);
}

int LEVEL_vs_RAM_W_Endor::RS_getPartPlayerType(int part, int player)
{
    return PLAYER::PLAYER_TYPE_ATST;
}

int LEVEL_vs_RAM_W_Endor::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Loads the rampage, with the light set "Forest". Without a sky in its data it gets that of Endor.
void LEVEL_vs_RAM_W_Endor::RS_levelStart()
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

// Moves the sun a little for each frame, and sets the color that depends on where it is seen from.
void LEVEL_vs_RAM_W_Endor::RS_update(float seconds, int is_paused)
{
    Vec3 direction;

    LEVELversus::RS_update(seconds, is_paused);
    light_angles[0].x = sinf(shading_state->time * 0.915f) * 25.0f + 125.0f;
    light_angles[0].y = cosf(shading_state->time * 1.08f) * 30.0f + 65.0f;
    RS_lightAnglesToDirection(&direction, &light_angles[0]);
    RS_renderingComputeDynamicRimLighting(&direction, &RS_viewGet(0)->camera->forward[1]);
}

void LEVEL_vs_RAM_W_Endor::RS_setLights()
{
    GAME::RS_setLights();
    RS_lightSetSetAmbientColor(light_set, &ambient_color);
    for (unsigned int i = 0; i < 2; i++) {
        Vec3 direction;
        RS_lightAnglesToDirection(&direction, &light_angles[i]);
        RS_lightAddDirectional(light_set, i == 0, &light_colors[i], &direction, 255);
    }
}

void LEVEL_vs_RAM_W_Endor::RS_free()
{
    GAMElevel::RS_free();
    RS_lightSetFree(light_set);
    light_set = 0;
}
