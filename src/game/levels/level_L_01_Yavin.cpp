// The classes HARVEYSyavin and LEVEL_L_01_Yavin.

class type_info;
#pragma implementation "HARVEYSyavin"
#pragma implementation "LEVEL_L_01_Yavin"

#include "audio/events.h"
#include "effects/effect.h"
#include "globals.h"
#include "hud/captions.h"
#include "hud/hud.h"
#include "levels/harveys.h"
#include "levels/level.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "sky/sky.h"

// The settings of the Yavin level: part 0 has no players, 1 and 2 are in the air, 3 and 4 on foot.
void LEVEL_L_01_Yavin::RS_overrideDefaults()
{
    RS_gameCreateLandscapeSettings(this);
    RS_gameCreateVegetationSettings(this);
    LEVELcamp::RS_overrideDefaults();
    folder = "L_01_Yavin";
    in_space = 0;
    has_gravity = 1;
    switch (part) {
    case 0:
        has_players = 0;
        sound.unk_6 = 2;
        texture_buffer_size = 5500 * 1024;
        far_distance = 8800.0f;
        break;
    case 1:
    case 2: {
        far_distance = 8800.0f;
        sound.unk_6 = 2;
        landscape->has_slope_limit = 1;
        landscape->slope_limit_height = 7421;
        landscape->steepest_angle = 28.0f;
        landscape->steep_slope_angle = 1.0f;
        vegetation->random_scale_count = 16;
        vegetation->pictures_have_two_lights = 1;
        vegetation->uses_sprites = 1;
        vegetation->lying_plants_max_angle = 15.0f;
        vegetation->random_plants_min_height = -1e+37f;
        vegetation->standing_places[0] = 0.355f;
        vegetation->standing_sizes[0] = 1.422f;
        vegetation->standing_places[1] = 0.598f;
        vegetation->standing_sizes[1] = 1.821f;
        vegetation->lying_places[0] = 1.0f;
        vegetation->lying_sizes[0] = 1.0f;
        vegetation->lying_places[1] = 0.1792f;
        vegetation->lying_sizes[1] = 2.0167f;
        if (part == 1) {
            vegetation->random_plants_min_x = -3946.0f;
            vegetation->random_plants_min_z = -2416.0f;
            vegetation->random_plants_max_x = 3046.0f;
            vegetation->random_plants_max_z = 9038.0f;
        } else {
            vegetation->random_plants_min_x = -9000.0f;
            vegetation->random_plants_min_z = -1500.0f;
            vegetation->random_plants_max_x = 2000.0f;
            vegetation->random_plants_max_z = 4500.0f;
            EffectSettings &effects = this->effects;
            effects.water_ripple_count = 256;
        }
        EffectSettings &effects = this->effects;
        effects.leaf_count = 256;
        light_texture.flags = WORLD_LIGHT_TEXTURE;
        light_texture.modulates_ambient = 1;
        light_texture.motion = 1;
        light_texture.texture = "cloudsYavin";
        light_texture.scale = 0.03f;
        if (part == 1) {
            frame_memory_size = 1300 * 1024;
            fifo_size = 1400 * 1024;
            vm_page_count = 116;
        } else {
            frame_memory_size = 1300 * 1024;
            fifo_size = 1350 * 1024;
            vm_page_count = 116;
        }
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
        break;
    }
    case 3:
    case 4: {
        bloom.gauss_amplify = 8;
        bloom.gauss_tap_scale = 1.0f;
        bloom.illum_source = 1;
        bloom.is_filled_in = 1;
        bloom.color.r = 255;
        bloom.color.g = 255;
        bloom.color.b = 200;
        bloom.color.a = 255;
        portal_flags = 2;
        if (part == 4)
            far_distance = 3000.0f;
        else
            far_distance = 400.0f;
        sound.unk_6 = 1;
        sound.unk_0 = 0.5f;
        sound.surface = SURFACE_GRITTY;
        sound.ground_kind = 3;
        sound.unk_c = 1.0f;
        sound.unk_10 = 0.0f;
        sound.unk_18 = 0.9f;
        sound.unk_14 = 0.8f;
        sound.unk_2c = 1.5f;
        sound.unk_30 = 1;
        sound.unk_34 = 0.5f;
        sound.unk_1c = -5.0f;
        sound.unk_8 = 340.0f;
        sound.unk_20 = 0.0f;
        sound.unk_28 = 0.0f;
        sound.unk_24 = 0.0f;
        sound.unk_38 = 100000.0f;
        sound.unk_3c = 0;
        sound.reverb.is_on = 1;
        sound.reverb.time = 0.6f;
        sound.reverb.pre_delay = 0.01f;
        sound.reverb.damping = 0.8f;
        sound.reverb.coloration = 0.67f;
        sound.reverb.crosstalk = 1.0f;
        sound.reverb.mix = 1.0f;
        sound.unk_78 = 0;
        texture_counts[0] = 4;
        texture_counts[1] = 0;
        texture_counts[2] = 0;
        texture_counts[3] = 0;
        texture_counts[4] = 0;
        models.unk_10 = 1;
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
        RS_radarsSetRange(&radars_switch, 1000.0f);
        RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
        bots.never_run_away = 1;
        models.second_shade_count = 0;
        models.first_shade_count = 0;
        models.first_picture_count = 0;
        models.second_picture_count = 0;
        EffectSettings &effects = this->effects;
        effects.shockwave_count = 1;
        effects.shocksphere_count = 1;
        effects.RS_setWaterRippleCount(0, 0);
        effects.contrails.con_trail_count = 0;
        effects.blast_wave_count = 1;
        matrix_count = 1500;
        fifo_size = 300 * 1024;
        if (part == 3) {
            vm_page_count = 116;
            frame_memory_size = 430 * 1024;
        } else {
            frame_memory_size = 320 * 1024;
            vm_page_count = 266;
            has_players = 0;
            cutscene_memory = &yavin_last_cutscene_memory;
        }
        lightmap_block_count = 1100;
        flags |= GAME_COPIES_ALL_COLORS;
        break;
    }
    }
}

// Sets up the lights of the level on Yavin, and those of its first three parts: new colors for the shadow side and for the lights. The
// second light set gets a light of its own that belongs to the plants.
void LEVEL_L_01_Yavin::RS_setLights()
{
    GAME::RS_setLights();
    if (part <= 2) {
        RS_lightSetSetAmbientColor(light_set, &ambient_color);
        RS_lightSetSetAmbientColor(decoration_light_set, &ambient_color);

        Vec3 direction;

        for (unsigned int i = 0; i < 2; i++) {
            RS_lightAnglesToDirection(&direction, &light_angles[i]);
            RS_lightAddDirectional(light_set, i == 0, &light_colors[i], &direction, 255);
        }
        RS_lightAnglesToDirection(&direction, &light_angles[0]);
        RS_lightAddDirectional(decoration_light_set, 1, &light_colors[0], &direction, 255);
        RS_lightAnglesToDirection(&direction, &vegetation->tree_top_light_angles);
        RS_lightAddDirectional(decoration_light_set, 0, (const LightColor *)&vegetation->tree_top_light_color, &direction, 255);
    }
}

// One frame of the battle in the background of Yavin: laser shots of a random color every 0.02 seconds, explosions and smoke every 0.05 seconds, all at random
// places around the players.
void HARVEYSyavin::RS_updateBattle(float seconds)
{
    if (!is_on)
        return;
    laser_timer -= seconds;
    while (laser_timer <= 0.0f) {
        laser_timer += 0.02f;
        Transform place;
        RS_transformReset(&place);
        HARVEYS::RS_getRandomPlaceAroundCameras(&place.position, 2000.0f, 600.0f, 20.0f, 200.0f, 0);
        HARVEYS::RS_getRandomDirectionNear(&place.rotation[2], &y_vector, 0.125f * 3.1415927f, 0.375f * 3.1415927f);
        place.rotation[0].RS_setPerpendicular(place.rotation[2]);
        yavin_battle_laser.color = (RS_randInt() & 0xff) > 127;
        RS_laserShotCreate(&yavin_battle_laser, &place, -1, 0.0f, 0.0f, 0, -1, 0);
    }
    explosion_timer -= seconds;
    while (explosion_timer <= 0.0f) {
        explosion_timer += 0.05f;
        Vec3 position;
        HARVEYS::RS_getRandomPlaceAroundCameras(&position, 2000.0f, 600.0f, 100.0f, 370.0f, 0);
        RS_fxSpawnExploWithRotation(-1, &position, 40.0f, 30.0f, 1.0f, 1.0f, 12, 20, 0.0f, false, true, false);
    }
    smoke_timer -= seconds;
    while (smoke_timer <= 0.0f) {
        smoke_timer += 0.05f;
        Vec3 position;
        HARVEYS::RS_getRandomPlaceAroundCameras(&position, 2000.0f, 600.0f, 80.0f, 300.0f, 0);
        RS_fxSpawnSmokePuff(&position, 20.0f, 15.0f, 10.0f, 10.0f, 15.0f, 0.0f, 0.0f, 10.0f, 0, 0, 0, 0);
    }
}

// What a player starts as: an X-wing in the first three parts, then Luke on foot.
int LEVEL_L_01_Yavin::RS_getPartPlayerType(int part, int player)
{
    if (part <= 2)
        return PLAYER::PLAYER_TYPE_XWING;
    return PLAYER::PLAYER_TYPE_LUKE_YAVIN;
}

int LEVEL_L_01_Yavin::RS_keepsPlayerType(int part, int)
{
    return part <= 2;
}

// Loads the level on Yavin, with the light sets of its forest.
void LEVEL_L_01_Yavin::RS_levelStart()
{
    if (part <= 2) {
        LightSetOptions options;
        RS_memClear(&options, sizeof(options));
        options.flags = LIGHT_SET_SCALE_2;
        light_set = RS_lightSetCreate("Forest", &options);
        decoration_light_set = RS_lightSetCreate("Decoration", &options);
    }

    LEVELcamp::RS_levelStart();
    if (part == 3) {
        player_manager->flags |= PLAYERS_NEAR_CAMERA;
    } else {
        if (!RS_skyCreate(0, 0))
            RS_skyYavinSurfaceCreate(15, part <= 2);
    }
    if (part == 4)
        RS_captionsInit(&caption_queue);
    RS_resetBattle();
}

// The end of a part of the level on Yavin: removes the light sets of the forest, which the first three parts have, or the captions of the last part.
void LEVEL_L_01_Yavin::RS_free()
{
    GAMElevel::RS_free();
    if (part <= 2) {
        RS_lightSetFree(light_set);
        RS_lightSetFree(decoration_light_set);
        light_set = decoration_light_set = 0;
    }
    if (part == 4)
        RS_captionsFree(&caption_queue);
}

// Updates the level on Yavin: the battle in all parts but one, and the captions in the last one.
void LEVEL_L_01_Yavin::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (!is_paused) {
        if (part != 3)
            RS_updateBattle(seconds);
    }
    if (part == 4) {
        if (!is_paused)
            RS_captionsUpdate(&caption_queue, seconds);
    }
}

// Starts the background sound of the level on Yavin, for its second and third part.
void LEVEL_L_01_Yavin::RS_startAmbience()
{
    if (part == 1)
        RS_eventTurnOn("atmo_yavin_sub1");
    else if (part == 2)
        RS_eventTurnOn("atmo_yavin_sub2");
}

// Stops the background sound of the level on Yavin, for its second and third part.
void LEVEL_L_01_Yavin::RS_stopAmbience()
{
    if (part == 1)
        RS_eventTurnOff("atmo_yavin_sub1");
    else if (part == 2)
        RS_eventTurnOff("atmo_yavin_sub2");
}

void HARVEYSyavin::RS_resetBattle()
{
    laser_timer = 0.0f;
    explosion_timer = 0.0f;
    smoke_timer = 0.0f;
}
