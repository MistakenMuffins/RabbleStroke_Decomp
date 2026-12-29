// The classes HARVEYShoth and LEVEL_L_06_Hoth.

class type_info;
#pragma implementation "HARVEYShoth"
#pragma implementation "LEVEL_L_06_Hoth"

#include "audio/atmosphere.h"
#include "audio/events.h"
#include "common.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "levels/harveys.h"
#include "levels/level.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "objects/scroller.h"
#include "player/player.h"
#include "shading/layered_fog.h"
#include "sky/sky.h"

// The settings of Hoth: part 0 on foot in the base, the others outside.
void LEVEL_L_06_Hoth::RS_overrideDefaults()
{
    LEVELcamp::RS_overrideDefaults();
    folder = "L_06_Hoth";
    models.second_shade_count = 32;
    models.first_shade_count = 2;
    frame_memory_size = 400 * 1024;
    matrix_count = 2048;
    far_distance = part == 0 ? 4400.0f : 8800.0f;
    if (part == 0) {
        sound.unk_6 = 3;
        in_space = 0;
        has_gravity = 1;
        projected_shadow_alpha = 100;
        fifo_size = 1024 * 1024;
        frame_memory_size = 1200 * 1024;
        sound.unk_78 = 1;
        flags |= GAME_COPIES_ALL_COLORS;
        texture_buffer_size = 2850 * 1024;
        vm_page_count = 516;
        texture_counts[0] = 12;
        texture_counts[1] = 32;
        texture_counts[2] = 64;
        texture_counts[3] = 64;
        texture_counts[4] = 64;
        RS_playerSetStartWeapons(0, hoth_start_weapons);
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_CAMERA, 0.0f);
        RS_radarsSetRange(&radars_switch, 1000.0f);
        RS_radarsSetGoalFade(&radars_switch, 0.02f, 0.025f);
    } else {
        projected_shadow_alpha = 160;
        in_space = 0;
        has_gravity = 1;
        fifo_size = 896 * 1024;
        frame_memory_size = 900 * 1024;
        vm_page_count = 36;
        texture_buffer_size = 5000 * 1024;
        models.first_shade_count = 1;
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER, 0.0f);
        RS_radarsSetRange(&radars_switch, 8000.0f);
        sound.unk_6 = 2;
    }
    Color snow = {255, 255, 255, 128};
    effects.RS_setDirtColor(snow);
}

// Updates Hoth for one frame. In its first part also the fog and the battle in the background, unless is_paused is set. What the first player sees far
// away is out of focus while he shoots with the tripod gun.
void LEVEL_L_06_Hoth::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (part != 0 || is_paused)
        return;
    RS_hothUpdateSnowFog(this, seconds, 0);
    RS_updateBattle(seconds);
    if (player_manager) {
        PLAYER *player = player_manager->entries[0].player;
        ViewCamera *camera = RS_viewGet(0)->camera;
        float blur;
        if (player && player->type == PLAYER::PLAYER_TYPE_IMPERIAL_TRIPOD_GUN && !RS_playerStateGet(&player->player_state))
            blur = 1.0f;
        else
            blur = 0.0f;
        float distance = blur * 600.0f;
        RS_cameraSetDepthOfField(camera, blur != 0.0f ? 130 : 255, 0.0f, distance);
    }
}

// One frame of the battle in the background of Hoth: laser shots and explosions at random places below the height -220, which is where the plain is.
void HARVEYShoth::RS_updateBattle(float seconds)
{
    if (!is_on)
        return;
    laser_timer -= seconds;
    while (laser_timer <= 0.0f) {
        laser_timer += 0.015f;
        Transform place;
        RS_transformReset(&place);
        HARVEYS::RS_getRandomPlaceAroundCameras(&place.position, 600.0f, 200.0f, 0.0f, 10.0f, 1);
        if (place.position.u.values[1] <= -220.0f) {
            HARVEYS::RS_getRandomDirectionNear(&place.rotation[2], &y_vector, 0.4f * 3.1415927f, 0.495f * 3.1415927f);
            place.rotation[0].RS_setPerpendicular(place.rotation[2]);
            RS_laserShotCreate(&hoth_battle_laser, &place, -1, 0.0f, 0.0f, 0, -1, 0);
        }
    }
    explosion_timer -= seconds;
    while (explosion_timer <= 0.0f) {
        explosion_timer += 0.05f;
        Vec3 position;
        HARVEYS::RS_getRandomPlaceAroundCameras(&position, 600.0f, 200.0f, 0.0f, 10.0f, 1);
        if (position.u.values[1] <= -220.0f)
            RS_fxSpawnExploWithRotation(-1, &position, 2.0f, 8.0f, 1.0f, 1.0f, 12, 20, 0.0f, false, true, false);
    }
}

// The snow that the wind blows over the ground of Hoth: a layer of fog that gets thicker and faster in gusts, and follows the height of the ground
// below the player. If he rides a tauntaun it slowly becomes a blizzard around him.
void RS_hothUpdateSnowFog(LEVEL_L_06_Hoth *level, float seconds, int is_paused)
{
    LayeredFog *layered_fog = current_layered_fog;
    if (!layered_fog->flags)
        return;
    LayeredFogSettings *settings = &layered_fog->settings[0];
    HothFog *fog = &level->snow_fog;
    if (fog->is_new) {
        RS_memClear(fog, sizeof(HothFog));
        fog->move = settings->move;
        fog->max_intensity = settings->max_intensity;
        fog->strength_top_down = settings->strength_top_down;
        fog->top_level = settings->layers[0].top_level;
        fog->bottom_level = settings->layers[0].bottom_level;
        fog->pause = 1.0f;
        fog->gust_length = 6.0f;
        fog->gust_strength = 1.0f;
    }
    if (is_paused)
        seconds = 0.0f;
    fog->pause -= seconds;
    float time;
    if (fog->pause < 0.0f) {
        fog->gust_time += seconds;
        time = fog->gust_time / fog->gust_length;
        if (time > 1.0f) {
            fog->pause = RS_randFloat() * 2.5f + 0.8f;
            fog->gust_length = RS_randFloat() * 3.0f + 3.0f;
            fog->gust_strength = RS_randFloat() * 0.25f + 0.75f;
            fog->gust_time = 0.0f;
            time = 1.0f;
        }
    } else {
        time = 0.0f;
    }
    float strength;
    if (time < 0.5f)
        strength = time * 2.0f;
    else
        strength = 1.0f - (time - 0.5f) * 2.0f;
    strength = RS_smoothStep(strength) * fog->gust_strength;
    float wave = sinf(shading_state->time * 0.4f) * 0.05f + 0.05f;
    strength += wave;

    int is_riding = 0;
    if (player_manager && player_manager->entries[0].player) {
        Transform *place = player_manager->entries[0].player->RS_getTransform();
        PLAYER *player = player_manager->entries[0].player;
        is_riding = player->type == PLAYER::PLAYER_TYPE_TAUNTAUN;
        if (!RS_playerStateGet(&player->player_state) && !fog->is_new) {
            float height;
            if (RS_landscapeSampleHeight(place->position.u.values[0], place->position.u.values[2], &height, 0)) {
                height = RS_clamp(height, -233.0f, -224.0f) - wave;
                if (fog->is_new || fog->has_no_height) {
                    fog->has_no_height = 0;
                    fog->height_sum = height * 100.0f;
                    fog->height_count = 100.0f;
                } else {
                    fog->height_sum += height;
                    fog->height_count += 1.0f;
                    if (fog->height_count >= 200.0f) {
                        fog->height_count = 100.0f;
                        fog->height_sum *= 0.5f;
                    }
                }
                height = fog->height_sum / fog->height_count;
                settings->layers[0].top_level = height + 0.3f + strength * 0.3f;
                settings->layers[0].bottom_level = height - 0.3f;
            }
        } else {
            fog->has_no_height = 1;
        }
    }

    settings->move.x = fog->move.x + strength * (0.018f * 3.0f);
    settings->move.z = fog->move.z + strength * 0.018f;
    settings->max_intensity = (u8)(fog->max_intensity + strength * 15.0f);
    settings->strength_top_down = strength * 0.2f + 0.05f;
    if (is_riding) {
        fog->blizzard += seconds * 0.1f;
        if (fog->blizzard > 1.0f)
            fog->blizzard = 1.0f;
        float blizzard = fog->blizzard;
        float rest = 1.0f - blizzard;
        settings->layers[0].top_level = rest * settings->layers[0].top_level + (blizzard * fog->top_level - 1.0f);
        settings->layers[0].bottom_level = rest * settings->layers[0].bottom_level + (blizzard * fog->bottom_level - 2.0f);
        settings->max_intensity = (u8)(settings->max_intensity * (1.0f - blizzard * 0.4f));
    } else {
        fog->blizzard = 0.0f;
    }
    fog->is_new = 0;
}

int LEVEL_L_06_Hoth::RS_getPartPlayerType(int part, int player)
{
    if (part == 0)
        return PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER;
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_L_06_Hoth::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Loads the battle of Hoth.
void LEVEL_L_06_Hoth::RS_levelStart()
{
    LEVELcamp::RS_levelStart();
    if (!RS_skyCreate(0, 0))
        RS_skyHothCreate(15, part == 1);
    snow_fog.is_new = 1;
    RS_resetBattle();
}

void LEVEL_L_06_Hoth::RS_startAmbience()
{
    RS_eventTurnOn("atmo_hoth");
}

void LEVEL_L_06_Hoth::RS_stopAmbience()
{
    RS_eventTurnOff("atmo_hoth");
}

void HARVEYShoth::RS_resetBattle()
{
    laser_timer = 0.0f;
    explosion_timer = 0.0f;
}
