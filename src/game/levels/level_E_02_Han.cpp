// The class LEVEL_E_02_Han.

class type_info;
#pragma implementation "LEVEL_E_02_Han"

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

// The settings of the second Endor level, with Han: part 0 in the open, the others on foot.
void LEVEL_E_02_Han::RS_overrideDefaults()
{
    RS_gameCreateVegetationSettings(this);
    LEVELendorCommon::RS_overrideDefaults();
    folder = "E_02_Han";
    in_space = 0;
    has_gravity = 1;
    vegetation->pictures_have_two_lights = 1;
    vegetation->fern_sway = 4.0f;
    vegetation->pictures_same_in_all_parts = 1;
    far_distance = 400.0f;
    light_distance = 300.0f;
    projected_shadow_alpha = 115;
    has_shadow_light = 1;
    if (part == 0) {
        sound.unk_70 = 0;
        sound.unk_6 = 2;
        light_texture.flags = WORLD_LIGHT_TEXTURE;
        light_texture.modulates_ambient = 1;
        light_texture.slope_y = 0.0082f;
        light_texture.scale = 1.4f;
        light_texture.texture = "dappledlightOBJ";
        light_texture.texture_2 = "dappledlight";
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
        RS_radarsSetRange(&radars_switch, 1000.0f);
        RS_commandCrossesUseEwokOrders(&command_cross_switch);
        flags |= GAME_UNK_200;
        player_manager_start_flags = PLAYERS_ATST_CAMERA_STAYS;
        texture_counts[3] = 4;
        texture_counts[4] = 4;
        texture_counts[1] = 32;
        texture_counts[2] = 14;
        texture_counts[0] = 6;
        models.second_shade_count = 5;
        models.first_shade_count = 3;
        models.first_picture_count = 0;
        models.second_picture_count = 0;
        EffectSettings &effects = this->effects;
        effects.contrails.con_trail_count = 0;
        effects.RS_setWaterRippleCount(0, 0);
        effects.blast_wave_count = 1;
        fifo_size = 1400 * 1024;
        matrix_count = 2800;
        frame_memory_size = 1500 * 1024;
        vm_page_count = 310;
        cutscene_memory = &han_start_cutscene_memory;
    } else {
        sound.unk_6 = 1;
        sound.unk_0 = 0.5f;
        sound.ground_kind = 1;
        sound.surface = SURFACE_GROUND;
        if (part == 2)
            sound.unk_70 = 0;
        else
            sound.unk_78 = 1;
        sound.unk_8 = 340.0f;
        sound.unk_2c = 1.5f;
        sound.unk_1c = -5.0f;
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
        models.unk_10 = 1;
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
        RS_radarsSetRange(&radars_switch, 1000.0f);
        RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
        texture_counts[0] = 6;
        texture_counts[1] = 12;
        texture_counts[2] = 16;
        texture_counts[3] = 16;
        texture_counts[4] = 16;
        lightmap_block_count = 1600;
        models.second_picture_count = 0;
        models.second_shade_count = 32;
        models.first_shade_count = 3;
        models.first_picture_count = 0;
        EffectSettings &effects = this->effects;
        effects.shockwave_count = 1;
        effects.shocksphere_count = 1;
        effects.RS_setWaterRippleCount(0, 0);
        effects.contrails.con_trail_count = 0;
        effects.blast_wave_count = 1;
        matrix_count = 2048;
        frame_memory_size = 500 * 1024;
        vm_page_count = 136;
        portal_flags |= 2;
        if (part == 1) {
            texture_buffer_size = 2850 * 1024;
            cutscene_memory = &han_second_cutscene_memory;
        } else {
            texture_buffer_size = 3550 * 1024;
        }
    }
    flags |= GAME_COPIES_ALL_COLORS;
}

int LEVEL_E_02_Han::RS_getPartPlayerType(int part, int player)
{
    if (part == 0)
        return PLAYER::PLAYER_TYPE_ATST;
    return PLAYER::PLAYER_TYPE_HAN_ENDOR;
}

int LEVEL_E_02_Han::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Loads the level of Han on Endor. Only its first part is in the forest and has the light set and the sky for it.
void LEVEL_E_02_Han::RS_levelStart()
{
    if (part == 0) {
        LightSetOptions options;
        RS_memClear(&options, sizeof(options));
        options.flags = LIGHT_SET_SCALE_2;
        light_set = RS_lightSetCreate("Forest", &options);
    }

    LEVELcamp::RS_levelStart();
    if (part == 0) {
        if (!RS_skyCreate(0, 0))
            RS_skyEndorCreate(15);
    }
}

// Updates the level of Han on Endor: its first light sways in the first part. See LEVEL_E_01_Luke::RS_update, which does the same
// with other numbers.
void LEVEL_E_02_Han::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (part == 0) {
        Vec3 direction;
        light_angles[0].x = sinf(shading_state->time * 0.915f) * 25.0f + 125.0f;
        light_angles[0].y = cosf(shading_state->time * 1.08f) * 30.0f + 65.0f;
        RS_lightAnglesToDirection(&direction, &light_angles[0]);
        RS_renderingComputeDynamicRimLighting(&direction, &RS_viewGet(0)->camera->forward[1]);
    }
}

// Sets up the lights of the level of Han on Endor, and those of the forest in its first part: a new color for the shadow side and
// for the two lights.
void LEVEL_E_02_Han::RS_setLights()
{
    GAME::RS_setLights();
    if (part == 0) {
        RS_lightSetSetAmbientColor(light_set, &ambient_color);
        for (unsigned int i = 0; i < 2; i++) {
            Vec3 direction;
            RS_lightAnglesToDirection(&direction, &light_angles[i]);
            RS_lightAddDirectional(light_set, i == 0, &light_colors[i], &direction, 255);
        }
    }
}

// The end of a part of the level of Han on Endor: removes the light set of the forest, which only the first part has.
void LEVEL_E_02_Han::RS_free()
{
    GAMElevel::RS_free();
    if (part == 0) {
        RS_lightSetFree(light_set);
        light_set = 0;
    }
}

void LEVEL_E_02_Han::RS_startAmbience()
{
    if (part == 0)
        RS_eventTurnOn("atmo_endor");
    if (part == 1)
        RS_eventTurnOn("atmo_endor_han_sub2");
}

void LEVEL_E_02_Han::RS_stopAmbience()
{
    if (part == 0)
        RS_eventTurnOff("atmo_endor");
    if (part == 1)
        RS_eventTurnOff("atmo_endor_han_sub2");
}
