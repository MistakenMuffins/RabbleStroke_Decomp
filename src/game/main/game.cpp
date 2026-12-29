// The classes GAME, GAMEAudioBase and CSGame.

class type_info;
#pragma implementation "GAME"
#pragma implementation "GAMEAudioBase"
#pragma implementation "CSGame"

#include "animation/animation.h"
#include "camera/camera.h"
#include "cutscene/cs_game.h"
#include "data/data_manager.h"
#include "data/registry.h"
#include "data/texture_streamer.h"
#include "effects/blinking_lights.h"
#include "globals.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "level_data/point_lights.h"
#include "levels/level.h"
#include "main/main_loop.h"
#include "main/memory_card.h"
#include "main/profile.h"
#include "models/model.h"
#include "objects/aim_nodes.h"
#include "objects/object_table.h"
#include "particles/effect_settings.h"
#include "player/player.h"
#include "scripts/script.h"
#include "shading/chip_lights.h"
#include "shading/layered_fog.h"
#include "shading/light_scattering.h"
#include "shading/light_set.h"
#include "shading/scattering.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "stdlib.h"
#include "system/disc_file.h"
#include "system/gba_link.h"
#include "system/memory_heap.h"
#include "vegetation/vegetation.h"

// Sets all settings of a level to their standard values, before the level's own RS_overrideDefaults.
void RS_gameSettingsInit(GAME *game)
{
    game->texture_buffer_size = 0x200000;
    game->fifo_size = 0x100000;
    game->max_object_count = 512;
    game->object_node_count = 5632;
    game->object_tree_depth = 10;
    game->object_tree_node_count = 200;
    game->ambient_color.red = 95;
    game->ambient_color.green = 95;
    game->ambient_color.blue = 105;
    game->light_colors[0].green = 245;
    game->light_colors[0].blue = 225;
    game->light_colors[1].green = 145;
    game->light_colors[1].blue = 25;
    game->light_angles[0].x = 125.0f;
    game->light_angles[0].y = 180.0f;
    game->light_angles[1].x = 225.0f;
    game->max_light_count = 128;
    game->light_angles[1].y = 20.0f;
    game->is_picture_hidden = 0;
    game->unk_4c = 0;
    game->unk_6d0 = 0;
    game->display_mode = 0;
    game->light_count = 1;
    game->ambient_color.alpha = 255;
    game->light_colors[0].red = 255;
    game->light_colors[0].alpha = 255;
    game->light_colors[1].red = 255;
    game->light_colors[1].alpha = 255;
    game->light_distance = 1500.0f;
    game->normal_bending = 1.0f;
    game->laser_light_size = -1.0f;
    game->light_map.anisotropic_angle = 70.0f;
    game->light_map.anisotropic_width = 0.2f;
    game->max_blinking_lights = 64;
    game->projected_shadow_alpha = 110;
    game->unk_84 = 64;
    game->shadow_distance = -1.0f;
    game->first_chip_light = 4;
    game->max_mini_shadow_casters = 32;
    game->light_map.rim_intensity = 128;
    game->light_map.anisotropic_diffuse_atten = 48;
    game->unk_88 = 64;
    game->light_scale_4 = 0;
    game->light_map.rim_angle = 30.0f;
    game->light_map.rim_diffuse_atten = 255;
    game->shadow_camera_distance = -1.0f;
    game->light_map.edge_boost = 0;
    game->has_shadow_light = 0;
    game->unk_6c = 0;
    game->volumetric_shadow_alpha = 75;
    game->uses_shadow_angles = 0;
    game->shadow_angles.x = 0.0f;
    game->shadow_angles.y = 0.0f;
    game->tiles.building_shadow_length = 150.0f; // has no effect: tiles is cleared below
    game->dither_strength = 30;
    int matrix_count = 512;
    game->matrix_count = matrix_count;
    game->frame_memory_size = 0x40000;
    game->player_count = 2;
    game->far_distance = 7000.0f;
    game->view_angle = 40.0f;
    game->uses_near_depth = 0;
    game->cockpit_view_angle = 55.0f;
    RS_memClear(&game->texture_lod_biases, sizeof(game->texture_lod_biases));
    game->texture_lod_biases.unk_8 = -0.75f;
    game->texture_lod_biases.color_bias = -0.5f;
    game->texture_lod_biases.unk_18 = -0.5f;
    game->texture_lod_biases.unk_10 = 0.0f;
    game->texture_lod_biases.unk_14 = -1.0f;
    RS_memClear(&game->fog, sizeof(game->fog));
    RS_memClear(&game->layered_fogs[0], sizeof(game->layered_fogs[0]));
    RS_memClear(&game->layered_fogs[1], sizeof(game->layered_fogs[1]));
    game->layered_fog_flags = 0;
    RS_memClear(&game->unk_2a8, sizeof(game->unk_2a8));
    RS_memClear(&game->post_effects, sizeof(game->post_effects));
    game->post_effects.depth_of_field_blurriness = 255;
    RS_memClear(&game->bloom, sizeof(game->bloom));
    RS_scatteringSetDefaults(&game->light_scattering);
    RS_memClear(game->texture_counts, sizeof(game->texture_counts));
    game->light_set = 0;
    game->decoration_light_set = 0;
    game->portal_light_set = LIGHT_SET_FIRST;
    RS_memClear(&game->models, sizeof(game->models));
    game->landscape = 0;
    RS_waterSettingsSetDefaults(&game->water);
    RS_memClear(&game->tiles, sizeof(game->tiles));
    game->vegetation = 0;
    game->rain = 0;
    RS_memClear(&game->grass, sizeof(game->grass));
    game->grass.draw_distance = 50.0f;
    game->grass.fade_distance = 30.0f;
    game->grass.fade_width = 5.0f;
    game->grass.height_culling_fade = 2.0f;
    RS_memClear(&game->pebbles, sizeof(game->pebbles));
    game->pebbles.draw_distance = 50.0f;
    game->pebbles.fade_distance = 30.0f;
    game->pebbles.fade_width = 5.0f;
    game->pebbles.write_z = 1;
    game->pebbles.height_culling_fade = 2.0f;
    game->pebbles.ambient_push.r = game->pebbles.ambient_push.g = game->pebbles.ambient_push.b = 4;
    game->sun_glow_size = 0.0f;
    game->sky_draw_mode = 0;
    game->pebbles.ambient_push.a = 255;
    RS_memClear(&game->light_texture, sizeof(game->light_texture));
    game->portal_flags = 0;
    game->portal_effect_kind = 0;
    game->lightmap_block_count = 1024;
    RS_memClear(&game->sound, sizeof(game->sound));
    RS_enemyWeaponSettingsInit(&game->enemy_weapons);
    RS_effectSettingsInit(&game->effects);
    game->frame = 0;
    game->player_counter_scale = 4.0f;
    game->unpaused_time = 0.0f;
    game->has_no_landscape = 0;
    game->in_space = 1;
    game->wingman_counter_scale = 4.0f;
    game->time = 0.0f;
    game->has_gravity = 0;
    game->is_on_speeder_bike = 0;
    game->flags = 0;
    RS_playerResetStartSettings();
    game->RS_reset();
    game->cutscene_memory = 0;
    RS_botSettingsInit(&game->bots);
    game_hud.is_hidden = 0;
    game->controllers = 1;
}

// Sets up everything that a part of a level needs, by its settings.
void RS_levelStart(GAME *game)
{
    char name[128];
    GAMElevel *level = dynamic_cast<GAMElevel *>(game);
    sprintf(name, "%s_%02ld", level->folder, RS_levelGetPart(level));
    level_registry = new Registry(name);

    RS_texturePrioritiesReset(texture_priorities);
    RS_texPoolSetBufferSize(game->texture_buffer_size);
    RS_registryLoadEnvironment(game);
    game->RS_setTimeOfDay();
    RS_gamehubReset();
    if (game->light_scattering.is_on) // it does what the fog does
        game->fog.type = 0;
    // the memory for copies of the picture: three bytes for each pixel, or one with this flag
    RS_postFxAllocCopyBuffer(512, RS_renderGetCopyHeight(), !(game->flags & GAME_COPIES_ALL_COLORS));
    sprintf(name, "game_nrm_%ldvp", game->player_count);
    RS_renderSetDisplayMode(main_renderer, game->display_mode ? game->display_mode : name, game->far_distance, game->view_angle, &game->fog,
                            &game->post_effects);
    RS_gfxFifoSetup(game->fifo_size);
    int max_light_count = game->max_light_count;
    float light_distance = game->light_distance;
    RS_lightsInit(max_light_count, 3, RS_viewGetCount(), light_distance);
    RS_chipLightsSetFirstReserved(game->first_chip_light);
    RS_keptLightsReserve();
    RS_scatteringInit(&game->light_scattering);
    projected_lights->lights = 0;
    RS_postInstancesClear();
    RS_volumetricFogsInit();
    shading_state->time = 0.0f;
    shading_state->frame_count = 1;
    shading_state->bump_scale = 1.0f;
    shading_state->dither_strength = game->dither_strength;
    RS_shadingSetLightSettings(shading_state, &game->light_map, game->light_scale_4, game->normal_bending);
    RS_meshDrawCreateMatrices(game->matrix_count);
    if (!RS_landscapeFileHasWater() || !game->water.reflection_enable) {
        game->models.first_picture_count = game->models.second_picture_count = 0;
        game->models.first_picture_size = game->models.second_picture_size = 0;
    }
    RS_modelsStartLevel(&game->models);
    RS_objectTableInit(game->max_object_count, game->object_node_count);
    RS_aimNodesClear();
    RS_collideInit(game->object_tree_depth, game->object_tree_node_count);
    RS_animDataInit();
    for (unsigned int view = 0; view < VIEW_COUNT; view++)
        RS_renderSetViewDarkness(main_renderer, view, 0);
    RS_shadingLoadShineTextures(shading_state);
    RS_shadingCreateEnvironmentMap(shading_state);
    RS_postFxReset();
    RS_screenSetBrightness(RS_screenGet(), 1.0f);

    // what the scripts of the last level left
    RS_memClear(&level_script_flags, sizeof(level_script_flags));
    RS_memClear(level_counters, sizeof(level_counters));
    RS_memClear(script_timers, sizeof(script_timers));
    finished_script_timers = 0;
    running_script_timers = 0;
    RS_scriptForgetAll();
    RS_pauseReset();
    RS_frameMemoryCreate(game->frame_memory_size);
    RS_textureStreamingSetPaused(0);
}

// Every frame of a level: counts its time and the timers of its scripts, and says when the players and the cockpits are drawn. The timers stand still while
// a cutscene plays.
void GAME::RS_update(float seconds, int is_paused)
{
    frame++;
    time += seconds;
    if (!is_paused) {
        unpaused_time += seconds;
        if (!RS_isPlaying()) {
            int timer = 0;
            for (unsigned long long timers = running_script_timers; timers != 0; timers >>= 1) {
                if ((timers & 1) == 1) {
                    script_timers[timer] -= seconds;
                    if (script_timers[timer] <= 0.0f) {
                        finished_script_timers |= 1ULL << timer;
                        running_script_timers &= ~(1ULL << timer);
                    }
                }
                timer++;
            }
        }
        RS_levelLightsUpdate(seconds);
    }
    RS_texMgrUpdateBlending(texture_manager, seconds);

    // While there are simple shapes (RS_postInstanceAdd) or a color lies over the picture, the players are drawn only after the shapes, and the cockpits at the
    // very end. The cockpit of a TIE craft is always drawn at the end.
    int draws_players_late = 0;
    int draws_cockpits_late = 0;
    if (player_manager) {
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
            PLAYER *player = player_manager->RS_getPlayer(i);
            if (player && player->RS_isInCockpitView() && player->type >= PLAYER::PLAYER_TYPE_TIE_FIGHTER && player->type <= PLAYER::PLAYER_TYPE_TIE_VADER)
                draws_cockpits_late = 1;
        }
    }
    if (RS_postInstancesWereDrawn()) {
        draws_players_late = 1;
        draws_cockpits_late = 1;
    }
    if (RS_screenTintsAreVisible()) {
        draws_players_late = 1;
        draws_cockpits_late = 1;
    }
    if (draws_cockpits_late)
        flags |= GAME_DRAWS_COCKPITS_LATE;
    else
        flags &= ~GAME_DRAWS_COCKPITS_LATE;
    if (draws_players_late)
        flags |= GAME_DRAWS_PLAYERS_LATE;
    else
        flags &= ~GAME_DRAWS_PLAYERS_LATE;
}

// Makes the settings of a level's forest, with standard values.
void RS_gameCreateVegetationSettings(GAME *game)
{
    game->vegetation = (VegetationSettings *)RS_memAlloc(sizeof(VegetationSettings), MEMORY_FLAG_CLEAR);
    game->vegetation->random_scale_count = 32;
    game->vegetation->min_rnd_y_scale = 0.85f;
    game->vegetation->max_rnd_y_scale = 1.15f;
}

// Makes the settings of a level's landscape, with standard values.
void RS_gameCreateLandscapeSettings(GAME *game)
{
    game->landscape = (LandscapeSettings *)RS_memAlloc(sizeof(LandscapeSettings), MEMORY_FLAG_CLEAR);
    game->landscape->texture_weight = 1.0f;
}

// Reads the settings of a level's surroundings from its registry: light, fog, ground, water, forest, rain and effects of the picture. What isn't there stays
// as the level itself has set it.
void RS_registryLoadEnvironment(GAME *game)
{
    RegistryKey *key;
    char name[80];
    unsigned int i;

    key = RS_regFind(level_registry, "light");
    if (key) {
        RS_regGetColor(key, "ambient/color", (Color *)&game->ambient_color);
        RS_regGetU32(key, "numDirectional", &game->light_count);
        RS_regGetColor(key, "dir_1st/color", (Color *)&game->light_colors[0]);
        RS_regGetFloat(key, "dir_1st/pitch", &game->light_angles[0].x);
        RS_regGetFloat(key, "dir_1st/yaw", &game->light_angles[0].y);
        RS_regGetColor(key, "dir_2nd/color", (Color *)&game->light_colors[1]);
        RS_regGetFloat(key, "dir_2nd/pitch", &game->light_angles[1].x);
        RS_regGetFloat(key, "dir_2nd/yaw", &game->light_angles[1].y);
        RS_regGetU8(key, "Projected Shadow Alpha", &game->projected_shadow_alpha);
        RS_regGetU8(key, "Volumetric Shadow Alpha", &game->volumetric_shadow_alpha);
        key = RS_regFind(level_registry, "light/fog");
        if (key) {
            RS_regGetColor(key, "color", &game->fog.color);
            RS_regGetU32(key, "type", &game->fog.type);
            RS_regGetFloat(key, "start", &game->fog.start);
            RS_regGetFloat(key, "end", &game->fog.end);
        }
    }

    key = RS_regFind(level_registry, "LightMap_Generation");
    if (key) {
        RS_regGetFloat(key, "Ansiotropic angle", &game->light_map.anisotropic_angle);
        RS_regGetFloat(key, "Ansiotropic width", &game->light_map.anisotropic_width);
        RS_regGetU8(key, "Ansiotropic diffuse atten", &game->light_map.anisotropic_diffuse_atten);
        RS_regGetFloat(key, "Rim angle", &game->light_map.rim_angle);
        RS_regGetU8(key, "Rim diffuse atten", &game->light_map.rim_diffuse_atten);
        RS_regGetU8(key, "Rim Intensity", &game->light_map.rim_intensity);
        RS_regGetU8(key, "Edge Boost", &game->light_map.edge_boost);
        RS_regGetFloat(key, "Normal Bending", &game->normal_bending);
        RS_regGetBool(key, "Light Scale 4", &game->light_scale_4);
    }

    key = RS_regFind(level_registry, "opkgSorted");
    if (key) {
        RS_regGetU32(key, "maxNumSortNodes", &game->models.queue_parts);
        RS_regGetU32(key, "maxNumSortMatrices", &game->models.queue_instances);
    }

    key = RS_regFind(level_registry, "grass");
    if (key) {
        RS_regGetU8(key, "planes", &game->grass.planes);
        RS_regGetFloat(key, "height", &game->grass.height);
        RS_regGetU8(key, "density threshold", &game->grass.density_threshold);
        RS_regGetU8(key, "write Z", &game->grass.write_z);
        RS_regGetU8(key, "use rnd offset", &game->grass.use_rnd_offset);
        RS_regGetColor(key, "base tint", &game->grass.base_tint);
        RS_regGetColor(key, "rnd tint", &game->grass.rnd_tint);
        RS_regGetU8(key, "blend alpha", &game->grass.blend_alpha);
        RS_regGetU8(key, "dark blades", &game->grass.dark_blades);
        RS_regGetU8(key, "light blades", &game->grass.light_blades);
        RS_regGetFloat(key, "horizontal scale", &game->grass.horizontal_scale);
        RS_regGetFloat(key, "x max bend", &game->grass.x_max_bend);
        RS_regGetFloat(key, "x bend speed", &game->grass.x_bend_speed);
        RS_regGetFloat(key, "z max bend", &game->grass.z_max_bend);
        RS_regGetFloat(key, "z bend speed", &game->grass.z_bend_speed);
        RS_regGetFloat(key, "draw distance", &game->grass.draw_distance);
        RS_regGetFloat(key, "fade distance", &game->grass.fade_distance);
        RS_regGetFloat(key, "fade width", &game->grass.fade_width);
        RS_regGetFloat(key, "height culling", &game->grass.height_culling);
        RS_regGetFloat(key, "height culling fade", &game->grass.height_culling_fade);
    }

    key = RS_regFind(level_registry, "pebbles");
    if (key) {
        RS_regGetU8(key, "planes", &game->pebbles.planes);
        RS_regGetFloat(key, "height", &game->pebbles.height);
        RS_regGetU8(key, "write Z", &game->pebbles.write_z);
        RS_regGetU8(key, "Z pre-pass", &game->pebbles.z_pre_pass);
        RS_regGetFloat(key, "draw distance", &game->pebbles.draw_distance);
        RS_regGetFloat(key, "fade distance", &game->pebbles.fade_distance);
        RS_regGetFloat(key, "fade width", &game->pebbles.fade_width);
        RS_regGetFloat(key, "height culling", &game->pebbles.height_culling);
        RS_regGetFloat(key, "height culling fade", &game->pebbles.height_culling_fade);
        if (!RS_regGetColor(key, "ambient push", &game->pebbles.ambient_push)) {
            game->pebbles.ambient_push.r = game->pebbles.ambient_push.g = game->pebbles.ambient_push.b = 4;
            game->pebbles.ambient_push.a = 255;
        }
    }

    key = RS_regFind(level_registry, "Water");
    if (key) {
        RS_regGetFloat(key, "BumpScale A", &game->water.bump_scale_a);
        RS_regGetFloat(key, "BumpScale B", &game->water.bump_scale_b);
        RS_regGetFloat(key, "Bump Strength 0", &game->water.bump_strength_0);
        RS_regGetFloat(key, "Bump Strength 1", &game->water.bump_strength_1);
        RS_regGetFloat(key, "Bump Counter Scale", &game->water.bump_counter_scale);
        RS_regGetColor(key, "Specular Color", &game->water.specular_color);
        RS_regGetU8(key, "Specular Strength", &game->water.specular_strength);
        RS_regGetFloat(key, "Specular Counter Scale", &game->water.specular_counter_scale);
        RS_regGetColor(key, "Cloud Sub Color", &game->water.cloud_sub_color);
        RS_regGetU8(key, "Max Alpha", &game->water.max_alpha);
        RS_regGetBool(key, "Enable Shadows", &game->water.enable_shadows);
        RS_regGetBool(key, "Force Solid", &game->water.force_solid);
        RS_regGetFloat(key, "Rotation Speed", &game->water.rotation_speed);
        RS_regGetU8(key, "Reflection Enable", &game->water.reflection_enable);
        RS_regGetU8(key, "Reflection Alpha", &game->water.reflection_alpha);
        key = RS_regFind(level_registry, "Water/Spot");
        if (key) {
            RS_regGetBool(key, "Enable Spot", &game->water.enable_spot);
            RS_regGetFloat(key, "Planar Scale X", &game->water.planar_scale_x);
            RS_regGetFloat(key, "Planar Scale Y", &game->water.planar_scale_y);
        }

        key = RS_regFind(level_registry, "Water/Vertex_Generation");
        if (key) {
            RS_regGetFloat(key, "Clearness", &game->water.clearness);
            RS_regGetFloat(key, "Normal Scale", &game->water.normal_scale);
        }

        key = RS_regFind(level_registry, "Water/Simulation");
        if (key) {
            RS_regGetFloat(key, "Update Dist Scale", &game->water.update_dist_scale);
            RS_regGetFloat(key, "Update Speed Scale", &game->water.update_speed_scale);
            RS_regGetU8(key, "Velocity", &game->water.velocity);
            RS_regGetU8(key, "Equal Force", &game->water.equal_force);
            RS_regGetU8(key, "Pull Force", &game->water.pull_force);
            RS_regGetU8(key, "Pos Filter", &game->water.pos_filter);
            RS_regGetU8(key, "Vel Filter", &game->water.vel_filter);
            RS_regGetFloat(key, "Seed Amount", &game->water.seed_amount);
            RS_regGetFloat(key, "Seed Size", &game->water.seed_size);
            RS_regGetBool(key, "Soft Seed", &game->water.soft_seed);
            // the rain uses the same unless it has values of its own
            game->water.seed_amount_rain = game->water.seed_amount;
            game->water.seed_size_rain = game->water.seed_size;
            RS_regGetFloat(key, "Seed Amount Rain", &game->water.seed_amount_rain);
            RS_regGetFloat(key, "Seed Size Rain", &game->water.seed_size_rain);
            key = RS_regFind(level_registry, "Water/Simulation/Wind");
            if (key) {
                RS_regGetU8(key, "Basic Force", &game->water.wind_basic_force);
                RS_regGetFloat(key, "Delay Time", &game->water.wind_delay_time);
                RS_regGetFloat(key, "On Time", &game->water.wind_on_time);
                RS_regGetU8(key, "On Strength", &game->water.wind_on_strength);
            }
        }

        key = RS_regFind(level_registry, "Water/Reflection_Map");
        if (key) {
            RS_regGetColor(key, "Color A", &game->water.reflection_map_color_a);
            RS_regGetColor(key, "Color B", &game->water.reflection_map_color_b);
            RS_regGetColor(key, "Color C", &game->water.reflection_map_color_c);
            RS_regGetColor(key, "Color D", &game->water.reflection_map_color_d);
            RS_regGetFloat(key, "Gradient Displace", &game->water.gradient_displace);
            RS_regGetColor(key, "Tint", &game->water.reflection_map_tint);
            RS_regGetFloat(key, "Pull In", &game->water.reflection_map_pull_in);
            key = RS_regFind(level_registry, "Water/Reflection_Map/Clouds");
            if (key) {
                RS_regGetU32(key, "Num", &game->water.cloud_count);
                RS_regGetFloat(key, "Len Bias", &game->water.cloud_len_bias);
                RS_regGetFloat(key, "Len Random", &game->water.cloud_len_random);
                RS_regGetFloat(key, "Alpha Bias", &game->water.cloud_alpha_bias);
                RS_regGetFloat(key, "Alpha Random", &game->water.cloud_alpha_random);
                RS_regGetFloat(key, "Thickness Bias", &game->water.cloud_thickness_bias);
                RS_regGetFloat(key, "Thickness Random", &game->water.cloud_thickness_random);
                RS_regGetFloat(key, "Dist Bias", &game->water.cloud_dist_bias);
                RS_regGetFloat(key, "Dist Random", &game->water.cloud_dist_random);
            }
        }

        key = RS_regFind(level_registry, "Water/Reflections");
        if (key) {
            RS_regGetU8(key, "Enable", &game->water.reflection_enable);
            RS_regGetU8(key, "Alpha", &game->water.reflection_alpha);
            RS_regGetFloat(key, "Bump Strength", &game->water.reflection_bump_strength);
            RS_regGetFloat(key, "Bump Scale", &game->water.reflection_bump_scale);
        }
    }

    if (RS_regFind(level_registry, "Tile")) {
        TileSettings *tiles = &game->tiles;
        key = RS_regFind(level_registry, "Tile/Flags");
        if (key) {
            RS_regGetBool(key, "Quad Horizon Morph", &tiles->quads_follow_landscape);
            RS_regGetBool(key, "Trench Culling", &tiles->culls_trench);
        }

        key = RS_regFind(level_registry, "Tile/Geom");
        if (key) {
            RS_regGetFloat(key, "Tile LOD Fade Start", &tiles->fade_start);
            RS_regGetFloat(key, "Tile LOD Fade End", &tiles->fade_end);
            RS_regGetFloat(key, "Emboss Depth Scale", &tiles->emboss_depth_scale);
            RS_regGetFloat(key, "Emboss Depth Scale Bias", &tiles->emboss_depth_scale_bias);
            RS_regGetFloat(key, "Emboss Off Distance", &tiles->emboss_off_distance);
            RS_regGetFloat(key, "Color LOD Bias", &tiles->color_lod_bias);
        }

        key = RS_regFind(level_registry, "Tile/Quads");
        if (key) {
            RS_regGetU16(key, "Max Quad Tiles", &tiles->max_quad_tiles);
            RS_regGetFloat(key, "Normal General bend", &tiles->normal_general_bend);
            RS_regGetFloat(key, "Normal Height bend", &tiles->normal_height_bend);
            RS_regGetFloat(key, "Normal bend bias", &tiles->normal_bend_bias);
        }

        key = RS_regFind(level_registry, "Tile/Buildings");
        if (key) {
            RS_regGetU8(key, "Max LOD", &tiles->building_details);
            for (i = 0; i < MAX_BUILDING_DETAILS; i++) {
                sprintf(name, "Fade LOD %ld Start", i);
                RS_regGetFloat(key, name, &tiles->building_fades[i].start);
                sprintf(name, "Fade LOD %ld End", i);
                RS_regGetFloat(key, name, &tiles->building_fades[i].end);
            }
        }
    }

    key = RS_regFind(level_registry, "Landscape2");
    if (key) {
        if (!game->landscape)
            RS_gameCreateLandscapeSettings(game);
        LandscapeSettings *landscape = game->landscape;

        RS_regGetFloat(key, "TextureWeight", &landscape->texture_weight);
        key = RS_regFind(level_registry, "Landscape2/Flags");
        if (key) {
            RS_regGetBool(key, "Horizon Morph", &landscape->horizon_morph);
            RS_regGetBool(key, "Elevation Morph", &landscape->elevation_morph);
            RS_regGetBool(key, "Replace Far Detail Map", &landscape->replace_far_detail_map);
            RS_regGetBool(key, "Draw Water Bottom", &landscape->draw_water_bottom);
        }

        key = RS_regFind(level_registry, "Landscape2/Vertices");
        if (key)
            RS_regGetU32(key, "Max Vertices", &landscape->max_vertices);

        key = RS_regFind(level_registry, "Landscape2/Distances");
        if (key) {
            RS_regGetFloat(key, "Transition Length", &landscape->transition_length);
            RS_regGetS16(key, "Trans Tweak Threshold", &landscape->trans_tweak_threshold);
            RS_regGetS16(key, "Trans Tweak Height", &landscape->trans_tweak_height);
            RS_regGetFloat(key, "LOD Scale", &landscape->lod_scale);
            RS_regGetFloat(key, "LOD Bias 0", &landscape->lod_bias[0]);
            RS_regGetFloat(key, "LOD Bias Height 0", &landscape->lod_bias_height[0]);
            RS_regGetFloat(key, "LOD Bias 1", &landscape->lod_bias[1]);
            RS_regGetFloat(key, "LOD Bias Height 1", &landscape->lod_bias_height[1]);
            for (i = 0; i < LANDSCAPE_LOD_COUNT; i++) {
                sprintf(name, "LOD/%ld", i);
                RS_regGetFloat(key, name, &landscape->lod[i]);
                sprintf(name, "extraLODlines/%ld", i);
                RS_regGetU8(key, name, &landscape->extra_lod_lines[i]);
                sprintf(name, "extraJumpLines/%ld", i);
                RS_regGetU8(key, name, &landscape->extra_jump_lines[i]);
            }
            for (i = 0; i < LANDSCAPE_LOD_COUNT + 1; i++) {
                sprintf(name, "Elevation/%ld", i);
                RS_regGetS16(key, name, &landscape->elevation[i]);
            }
        }

        key = RS_regFind(level_registry, "Landscape2/Water");
        if (key) {
            RS_regGetColor(key, "Bottom Color", &landscape->water_bottom_color);
            RS_regGetFloat(key, "Bottom Bias 0", &landscape->water_bottom_bias[0]);
            RS_regGetFloat(key, "Bottom Bias Height 0", &landscape->water_bottom_bias_height[0]);
            RS_regGetFloat(key, "Bottom Bias 1", &landscape->water_bottom_bias[1]);
            RS_regGetFloat(key, "Bottom Bias Height 1", &landscape->water_bottom_bias_height[1]);
        }

        key = RS_regFind(level_registry, "Landscape2/EffectMaps");
        if (key) {
            RS_regGetFloat(key, "Emboss Repeats", &landscape->details.emboss_repeats);
            RS_regGetFloat(key, "Emboss Depth", &landscape->details.emboss_depth);
            RS_regGetFloat(key, "Emboss Distance Depth Scale", &landscape->details.emboss_distance_depth_scale);
            RS_regGetFloat(key, "Far Detail Repeats", &landscape->details.far_detail_repeats);
            RS_regGetFloat(key, "Cloud Repeats", &landscape->details.cloud_repeats);
            RS_regGetFloat(key, "Cloud Aspect", &landscape->details.cloud_aspect);
            RS_regGetFloat(key, "Cloud SpeedX", &landscape->cloud_speed_x);
            RS_regGetFloat(key, "Cloud SpeedZ", &landscape->cloud_speed_z);
        }
    }

    key = RS_regFind(level_registry, "Vegetation");
    if (key) {
        if (!game->vegetation)
            RS_gameCreateVegetationSettings(game);
        VegetationSettings *vegetation = game->vegetation;

        RS_regGetU16(key, "Falling damage", &falling_tree_damage);
        key = RS_regFind(level_registry, "Vegetation/Flags");
        if (key) {
            RS_regGetBool(key, "Canopy", &vegetation->canopy);
            RS_regGetBool(key, "Fern Layer", &vegetation->fern_layer);
            RS_regGetBool(key, "Clamp Fern Heights", &vegetation->clamp_fern_heights);
            RS_regGetBool(key, "Fade Out Close Ferns", &vegetation->fade_out_close_ferns);
            RS_regGetBool(key, "Branch Occlusion", &vegetation->branch_occlusion);
            RS_regGetBool(key, "Dynamic Rim", &vegetation->dynamic_rim);
        }

        key = RS_regFind(level_registry, "Vegetation/Trees");
        if (key) {
            RS_regGetU16(key, "Distribution/Max trees in a meta-tile", &vegetation->max_trees_in_a_meta_tile);
            RS_regGetU16(key, "Max Drawn Geom Trees", &vegetation->max_drawn_geometry_trees);
            RS_regGetU16(key, "Max Drawn Sprite Trees", &vegetation->max_drawn_sprite_trees);
            RS_regGetFloat(key, "Clip Dist", &vegetation->clip_dist);
            RS_regGetFloat(key, "Clip Sprite Dist", &vegetation->clip_sprite_dist);
            RS_regGetU16(key, "Distribution/Max trees in a meta-tile", &vegetation->max_trees_in_a_meta_tile);
            RS_regGetFloat(key, "Fade_Distances/G->S start", &vegetation->tree_to_sprite.start);
            RS_regGetFloat(key, "Fade_Distances/G->S end", &vegetation->tree_to_sprite.end);
        }

        key = RS_regFind(level_registry, "Vegetation/Ferns");
        if (key) {
            RS_regGetU16(key, "Distribution/Max ferns in a meta-tile", &vegetation->max_ferns_in_a_meta_tile);
            RS_regGetU16(key, "Max Drawn Geom Ferns", &vegetation->max_drawn_geometry_ferns);
            RS_regGetU16(key, "Max Drawn Sprite Ferns", &vegetation->max_drawn_sprite_ferns);
            RS_regGetU16(key, "Max Num Drawn Ferns", &vegetation->max_num_drawn_ferns);
            RS_regGetFloat(key, "Min Fern Height", &vegetation->min_fern_height);
            RS_regGetFloat(key, "Max Fern Height", &vegetation->max_fern_height);
        }

        key = RS_regFind(level_registry, "Vegetation/Ferns/Fade_Distances");
        if (key) {
            RS_regGetFloat(key, "Fern_shader_0/G->S start", &vegetation->fern_to_sprite[0].start);
            RS_regGetFloat(key, "Fern_shader_0/G->S end", &vegetation->fern_to_sprite[0].end);
            RS_regGetFloat(key, "Fern_shader_0/S->0 start", &vegetation->fern_to_nothing[0].start);
            RS_regGetFloat(key, "Fern_shader_0/S->0 end", &vegetation->fern_to_nothing[0].end);
            RS_regGetFloat(key, "Fern_shader_1/G->S start", &vegetation->fern_to_sprite[1].start);
            RS_regGetFloat(key, "Fern_shader_1/G->S end", &vegetation->fern_to_sprite[1].end);
            RS_regGetFloat(key, "Fern_shader_1/S->0 start", &vegetation->fern_to_nothing[1].start);
            RS_regGetFloat(key, "Fern_shader_1/S->0 end", &vegetation->fern_to_nothing[1].end);
            RS_regGetFloat(key, "0->G start", &vegetation->fern_from_nothing.start);
            RS_regGetFloat(key, "0->G end", &vegetation->fern_from_nothing.end);
        }

        key = RS_regFind(level_registry, "Vegetation/Fern_Layer");
        if (key)
            RS_regGetU16(key, "Num pre-render ferns", &vegetation->num_pre_render_ferns);

        key = RS_regFind(level_registry, "Vegetation/Canopy");
        if (key) {
            RS_regGetFloat(key, "Height", &vegetation->canopy_height);
            RS_regGetFloat(key, "Spot Height", &vegetation->canopy_spot_height);
            RS_regGetFloat(key, "Spot Cutoff", &vegetation->canopy_spot_cutoff);
        }

        key = RS_regFind(level_registry, "Vegetation/Scales");
        if (key) {
            RS_regGetFloat(key, "MinRndYscale", &vegetation->min_rnd_y_scale);
            RS_regGetFloat(key, "MaxRndYscale", &vegetation->max_rnd_y_scale);
        }

        key = RS_regFind(level_registry, "Vegetation/Decoration");
        if (key) {
            RS_regGetU8(key, "TreeGeomAlpha", &vegetation->tree_geom_alpha);
            RS_regGetU8(key, "TreeSpriteAlpha", &vegetation->tree_sprite_alpha);
            RS_regGetFloat(key, "TreeTopLightPitch", &vegetation->tree_top_light_pitch);
            RS_regGetFloat(key, "TreeTopLightYaw", &vegetation->tree_top_light_yaw);
            RS_regGetColor(key, "TreeTopLightColor", &vegetation->tree_top_light_color);
        }
    }

    key = RS_regFind(level_registry, "Rain");
    if (key) {
        // BUG: makes new settings for the vegetation instead of the rain. A level with rain in its registry that has not called RS_gameCreateRainSettings
        // before would lose those of its forest, and write the rain to address 0.
        if (!game->rain)
            RS_gameCreateVegetationSettings(game);
        RainSettings *rain = game->rain;

        RS_regGetU32(key, "Min Drops", &rain->min_drops);
        RS_regGetU32(key, "Drops Per Box", &rain->drops_per_box);
        RS_regGetU32(key, "Rnd Factor", &rain->rnd_factor);
        RS_regGetU32(key, "Num Fade Frames", &rain->num_fade_frames);
        RS_regGetFloat(key, "Direction Pitch", &rain->direction_pitch);
        RS_regGetFloat(key, "Direction Yaw", &rain->direction_yaw);
        RS_regGetFloat(key, "Drop Length", &rain->drop_length);
        RS_regGetU32(key, "Drop Width", &rain->drop_width);
        RS_regGetFloat(key, "Horizontal Scale", &rain->horizontal_scale);
        RS_regGetFloat(key, "View Distance", &rain->view_distance);
        RS_regGetFloat(key, "Falling Speed", &rain->falling_speed);
        RS_regGetFloat(key, "Wind Factor", &rain->wind_factor);
        RS_regGetColor(key, "Tint Color", &rain->tint_color);
    }

    key = RS_regFind(level_registry, "LayeredFog");
    if (key) {
        char path[64];
        int enable, explicit_mode, second_layer, color_mode, density_mode, xy_mode, per_layer_near_far, old_fog_function;
        enable = explicit_mode = second_layer = color_mode = density_mode = xy_mode = per_layer_near_far = old_fog_function = 0;
        LayeredFogSettings *fog = &game->layered_fogs[0];

        RS_regGetBool(key, "Enable", &enable);
        RS_regGetBool(key, "Explicit Mode", &explicit_mode);
        RS_regGetBool(key, "Second Layer Enable", &second_layer);
        RS_regGetBool(key, "Enable Color Mode", &color_mode);
        RS_regGetBool(key, "Enable Density Mode", &density_mode);
        RS_regGetBool(key, "Enable XY Mode", &xy_mode);
        RS_regGetBool(key, "Enable Per Layer NearFar", &per_layer_near_far);
        RS_regGetBool(key, "Enable Old Fog Function", &old_fog_function);
        RS_regGetU8(key, "Max Intensity", &fog->max_intensity);
        RS_regGetFloat(key, "Near", &fog->near_distance);
        RS_regGetFloat(key, "Far", &fog->far_distance);

        for (unsigned int number = 0; number < 2; number++) {
            FogLayer *layer = &fog->layers[number];
            sprintf(path, "LayeredFog/Layer%ld", number + 1);
            key = RS_regFind(level_registry, path);
            if (key) {
                RS_regGetFloat(key, "Top Level", &layer->top_level);
                RS_regGetFloat(key, "Bottom Level", &layer->bottom_level);
                RS_regGetFloat(key, "Near", &layer->near_distance);
                RS_regGetFloat(key, "Far", &layer->far_distance);
                RS_regGetFloat(key, "In Offset", &layer->in_offset);
                RS_regGetColor(key, "Color Up Near", &layer->color_up_near);
                RS_regGetColor(key, "Color Up Medium", &layer->color_up_medium);
                RS_regGetColor(key, "Color Up Far", &layer->color_up_far);
                RS_regGetColor(key, "Color Medium Near", &layer->color_medium_near);
                RS_regGetColor(key, "Color Medium Medium", &layer->color_medium_medium);
                RS_regGetColor(key, "Color Medium Far", &layer->color_medium_far);
                RS_regGetColor(key, "Color Down Near", &layer->color_down_near);
                RS_regGetColor(key, "Color Down Medium", &layer->color_down_medium);
                RS_regGetColor(key, "Color Down Far", &layer->color_down_far);
            }
        }

        key = RS_regFind(level_registry, "LayeredFog/Density");
        if (key) {
            RS_regGetFloat(key, "Repeats", &fog->repeats);
            RS_regGetFloat(key, "AnimSpeed", &fog->anim_speed);
            RS_regGetFloat(key, "MoveX", &fog->move.x);
            RS_regGetFloat(key, "MoveZ", &fog->move.z);
            RS_regGetFloat(key, "Strength NearFar", &fog->strength_near_far);
            RS_regGetFloat(key, "Strength TopDown", &fog->strength_top_down);
            RS_regGetFloat(key, "ColorCenter NearFar", &fog->color_center_near_far);
            RS_regGetFloat(key, "ColorCenter TopDown", &fog->color_center_top_down);
        }

        if (enable) {
            game->layered_fog_flags = LAYERED_FOG_ON;
            if (explicit_mode)
                game->layered_fog_flags |= LAYERED_FOG_EXPLICIT;
            if (second_layer)
                game->layered_fog_flags |= LAYERED_FOG_SECOND_LAYER;
            if (color_mode)
                game->layered_fog_flags |= LAYERED_FOG_COLOR_MODE;
            if (density_mode)
                game->layered_fog_flags |= LAYERED_FOG_DENSITY_MODE;
            if (xy_mode)
                game->layered_fog_flags |= LAYERED_FOG_XY_MODE;
            if (per_layer_near_far)
                game->layered_fog_flags |= LAYERED_FOG_PER_LAYER_NEAR_FAR;
            if (old_fog_function)
                game->layered_fog_flags |= LAYERED_FOG_SQUARED;
        }
    }

    key = RS_regFind(level_registry, "Scattering");
    if (key) {
        RS_regGetBool(key, "Enable", &game->light_scattering.is_on);
        RS_regGetBool(key, "Enable Space Mode", &game->light_scattering.enable_space_mode);
        RS_regGetBool(key, "Enable Skydome Only", &game->light_scattering.enable_skydome_only);
        RS_regGetBool(key, "Enable Clouds Only", &game->light_scattering.enable_clouds_only);
        RS_regGetFloat(key, "Atmo Density", &game->light_scattering.atmo_density);
        RS_regGetFloat(key, "Haze Particles", &game->light_scattering.haze_particles);
        RS_regGetFloat(key, "Sun Size", &game->light_scattering.sun_size);
        RS_regGetFloat(key, "Atmo Haze Contribution", &game->light_scattering.atmo_haze_contribution);
        RS_regGetFloat(key, "Terrain ref R", &game->light_scattering.terrain_ref_r);
        RS_regGetFloat(key, "Terrain ref G", &game->light_scattering.terrain_ref_g);
        RS_regGetFloat(key, "Terrain ref B", &game->light_scattering.terrain_ref_b);
        RS_regGetFloat(key, "Terrain ref Intensity", &game->light_scattering.terrain_ref_intensity);
        RS_regGetFloat(key, "Sun Intensity", &game->light_scattering.sun_intensity);
        RS_regGetFloat(key, "Distance Offset", &game->light_scattering.distance_offset);
        RS_regGetFloat(key, "Distance Scale", &game->light_scattering.distance_scale);
        key = RS_regFind(level_registry, "Scattering/Tweaks");
        if (key) {
            RS_regGetFloat(key, "SunSizeTweak", &game->light_scattering.sun_size_tweak);
            RS_regGetFloat(key, "Sky Darkzone Pushout", &game->light_scattering.sky_darkzone_pushout);
            RS_regGetFloat(key, "Color Tweak R", &game->light_scattering.color_tweak_r);
            RS_regGetFloat(key, "Color Tweak G", &game->light_scattering.color_tweak_g);
            RS_regGetFloat(key, "Color Tweak B", &game->light_scattering.color_tweak_b);
            RS_regGetFloat(key, "Sun Color Tweak R", &game->light_scattering.sun_color_tweak_r);
            RS_regGetFloat(key, "Sun Color Tweak G", &game->light_scattering.sun_color_tweak_g);
            RS_regGetFloat(key, "Sun Color Tweak B", &game->light_scattering.sun_color_tweak_b);
            RS_regGetFloat(key, "Haze Tweak R", &game->light_scattering.haze_tweak_r);
            RS_regGetFloat(key, "Haze Tweak G", &game->light_scattering.haze_tweak_g);
            RS_regGetFloat(key, "Haze Tweak B", &game->light_scattering.haze_tweak_b);
            RS_regGetU8(key, "Direction Intensity", &game->light_scattering.direction_intensity);
        }

        key = RS_regFind(level_registry, "Scattering/Skyblending");
        if (key) {
            RS_regGetU8(key, "Mode", &game->light_scattering.skyblending_mode);
            RS_regGetFloat(key, "Bias", &game->light_scattering.skyblending_bias);
            RS_regGetFloat(key, "Scale", &game->light_scattering.skyblending_scale);
            RS_regGetFloat(key, "Clamp", &game->light_scattering.skyblending_clamp);
        }

        key = RS_regFind(level_registry, "Scattering/Clouds");
        if (key) {
            RS_regGetColor(key, "baseColor", &game->light_scattering.base_color);
            RS_regGetU8(key, "scatterColorStrength", &game->light_scattering.base_color.a);
            RS_regGetColor(key, "outLineColor", &game->light_scattering.outline_color);
            RS_regGetColor(key, "beforeSunColor", &game->light_scattering.before_sun_color);
            RS_regGetColor(key, "shineColor", &game->light_scattering.shine_color);
            RS_regGetS16(key, "edgeThickness", &game->light_scattering.edge_thickness);
            RS_regGetFloat(key, "beforeSunRadius", &game->light_scattering.before_sun_radius);
        }
    }

    key = RS_regFind(level_registry, "Contrails");
    if (key) {
        RS_regGetFloat(key, "lower altitude", &game->effects.contrails.lower_altitude);
        RS_regGetFloat(key, "lower humidity", &game->effects.contrails.lower_humidity);
        RS_regGetFloat(key, "lower temperature", &game->effects.contrails.lower_temperature);
        RS_regGetFloat(key, "upper altitude", &game->effects.contrails.upper_altitude);
        RS_regGetFloat(key, "upper humidity", &game->effects.contrails.upper_humidity);
        RS_regGetFloat(key, "upper temperature", &game->effects.contrails.upper_temperature);
    }

    if (RS_regFind(level_registry, "Post_Effects")) {
        CameraEffects *post_effects = &game->post_effects;
        key = RS_regFind(level_registry, "Post_Effects/Overexposure");
        if (key) {
            RS_regGetU8(key, "Red", &post_effects->overexposure.r);
            RS_regGetU8(key, "Green", &post_effects->overexposure.g);
            RS_regGetU8(key, "Blue", &post_effects->overexposure.b);
            RS_regGetU8(key, "Threshold", &post_effects->overexposure.a);
        }

        key = RS_regFind(level_registry, "Post_Effects/Motion_Blur");
        if (key) {
            RS_regGetU8(key, "Scale", &post_effects->motion_blur_scale);
            RS_regGetU8(key, "Bias", &post_effects->motion_blur_bias);
        }

        key = RS_regFind(level_registry, "Post_Effects/Depth_Of_Field");
        if (key) {
            RS_regGetFloat(key, "Distance", &post_effects->depth_of_field_distance);
            RS_regGetFloat(key, "Width", &post_effects->depth_of_field_width);
            RS_regGetU8(key, "Blurryness", &post_effects->depth_of_field_blurriness);
        }

        key = RS_regFind(level_registry, "Post_Effects/Color_Correction");
        if (key) {
            RS_regGetS16(key, "Red", &post_effects->color_correction[0]);
            RS_regGetS16(key, "Green", &post_effects->color_correction[1]);
            RS_regGetS16(key, "Blue", &post_effects->color_correction[2]);
        }
    }

    key = RS_regFind(level_registry, "Blooming");
    if (key) {
        RS_regGetBool(key, "Illum Source", &game->bloom.illum_source);
        RS_regGetBool(key, "Phong Source", &game->bloom.phong_source);
        RS_regGetColor(key, "Color", &game->bloom.color);
        RS_regGetFloat(key, "Gauss Tapscale", &game->bloom.gauss_tap_scale);
        RS_regGetU8(key, "Gauss Amplify", &game->bloom.gauss_amplify);
        game->bloom.is_filled_in = 1;
    }

    RS_wpnReadRegistry();
}

// Sets how many effects of each kind there can be to the standard values, before a level says what it needs.
void RS_effectSettingsInit(EffectSettings *settings)
{
    RS_resetParticleLimits(settings);
    settings->unk_10 = 0;
    settings->unk_14 = 0;
    settings->smoke_count = 0;
    settings->shockwave_count = 0;
    settings->shocksphere_count = 0;
    settings->water_ripple_count = 0;
    settings->water_splash_count = 0;
    settings->light_effect_count = 0;
    settings->contrails.RS_reset();
    settings->has_missile_trails = 0;
    settings->debris.max_particles = 0;
    settings->debris.gravity = 0.0f;
    settings->mark_count = 0;
    settings->blast_wave_count = 0;
    settings->has_dirt_color = 0;
    settings->unk_74 = 0;
    settings->unk_78 = 0;
    settings->leaf_count = 0;
}

extern "C" {

// Gets ready what the game keeps from its start to its end: the lights of the buildings, the shadows, the memory card, the saved game and the links to a GBA.
void RS_gameInitPermanent()
{
    RS_blinkingLightsLoad();
    RS_volumetricShadowsInit();
    RS_memCardSetup();
    RS_saveInit(&current_saved_game);
    RS_gbaLinksInit(&gba_links);
}

}

// Constructor of the base class of all levels.
GAME::GAME()
{
    vm_page_count = 0;
    vm_pages = 0;
}

// Makes the settings of a level's rain, with standard values.
void RS_gameCreateRainSettings(GAME *game)
{
    game->rain = (RainSettings *)RS_memAlloc(sizeof(RainSettings), MEMORY_FLAG_CLEAR);
    game->rain->min_drops = 100000;
    game->rain->drops_per_box = 100;
    game->rain->rnd_factor = 35;
    game->rain->num_fade_frames = 50;
    game->rain->drop_length = 0.125f;
    game->rain->drop_width = 6;
    game->rain->horizontal_scale = 2.0f;
    game->rain->view_distance = 40.0f;
    game->rain->falling_speed = 20.0f;
    game->rain->RS_setDirection(55.0f, 309.0f);
    game->rain->tint_color.r = 230;
    game->rain->tint_color.g = 240;
    game->rain->tint_color.b = 255;
    game->rain->tint_color.a = 40;
}

// Where a level changes the settings of RS_gameSettingsInit. Here there is nothing to change.
void GAME::RS_overrideDefaults()
{
}

// The end of a part of a level: removes its objects and frees its settings, textures and buffers. RS_end frees the rest.
void GAME::RS_free()
{
    RS_objectRemoveAll();
    RS_memFree(landscape);
    RS_memFree(vegetation);
    RS_memFree(rain);
    RS_shadingEmptyTextureCache(shading_state);
    RS_shadingFreeEnvironmentMap(shading_state);
    RS_shadingFreeShineTextures(shading_state);
    RS_volumetricFogsFree();
    RS_postFxFreeCopyBuffer();
    RS_frameMemoryFree();
    RS_texPoolSetBufferSize(0);
}

// The last step at the end of a part of a level: frees what RS_levelStart has made, and gives the level's pages of virtual memory back.
void GAME::RS_end()
{
    delete level_registry;
    RS_animDataFree();
    RS_collideFree();
    RS_objectTableFree();
    RS_modelsEndLevel();
    RS_meshDrawSetNormalMatrix(0);
    RS_meshDrawFreeMatrices();
    RS_preImpostorPoolShutdown();
    RS_scatteringFree();
    RS_keptLightsRelease();
    RS_lightsFree();
    RS_viewSetCount(0);
    RS_viewClearCurrent();
    RS_gfxFifoFree();
    if (unk_6d0) {
        RS_memFree(unk_6d0);
        unk_6d0 = 0;
    }
    RS_gameSetVmPages(this, 0);
}

// Moves the cameras, then tells each player where he is from his camera.
void GAME::RS_updateCameras(float seconds)
{
    if (current_camera_manager)
        RS_cameraManagerUpdate(current_camera_manager, seconds);
    if (player_manager)
        player_manager->RS_updateCameraOffsets();
}

// Gives the virtual memory the pages of this level, and moves the bundles that are moved away once more, in the order in which they were loaded.
void GAME::RS_loadFiles()
{
    RS_gameSetVmPages(this, vm_page_count);
    RS_bundlesMoveKept(&bundle_manager);
}

// Where a level frees the files that RS_loadFiles has loaded. Here there are none.
void GAME::RS_freeFiles()
{
}

// Where a level changes its settings by the time of the day. Here there is nothing to change.
void GAME::RS_setTimeOfDay()
{
}

// Sets up the lights of a frame by the level's settings: the ambient light and the suns, for the light sets of the world and of everything else, then the
// lights of the rooms' effects and those of the level. The first sun is the main light.
void GAME::RS_setLights()
{
    RS_lightSetSetAmbientColor(LIGHT_SET_FIRST, &ambient_color);
    RS_lightSetSetAmbientColor(global_light_set, &ambient_color);
    for (unsigned int i = 0; i < light_count; i++) {
        Vec3 direction;
        RS_lightAnglesToDirection(&direction, &light_angles[i]);
        RS_lightAddDirectional(scene_light_sets, i == 0, &light_colors[i], &direction, ALL_VIEWS);
    }
    RS_portalsAddFlashLights();
    RS_levelLightsApply();
}

// What comes after this part of the level: another level, if it doesn't say anything else.
int GAME::RS_getNextStep()
{
    return NEXT_STEP_LEVEL;
}

// Takes back the memory that a level gave to the virtual memory, and gives it so many pages; -1: as many as before. If the old ones can't be taken back,
// it only says so and leaves everything as it was.
void RS_gameSetVmPages(GAME *game, int page_count)
{
    if (page_count == -1)
        page_count = game->vm_page_count;
    if (game->vm_pages) {
        if (!RS_vmRemovePool(game->vm_pages)) {
            for (unsigned int i = 0; i < 10; i++)
                RS_debugPrint("\x1b[31mgsysVMRemovePhysicalMemory() failed - ARAM full or pages locked?\n\x1b[30m");
            return;
        }
        RS_memFree(game->vm_pages);
        game->vm_pages = 0;
    }
    game->vm_page_count = page_count;
    if (page_count) {
        game->vm_pages = RS_memAlloc(page_count * VIRTUAL_PAGE_SIZE, 6);
        RS_vmAddPool(game->vm_pages, game->vm_page_count * VIRTUAL_PAGE_SIZE);
    }
}

// Makes the settings for the effects of a level: how many of each kind there can be. It sets the standard values twice, here and once more
// with RS_effectSettingsInit, which leaves out only torpedo_trail_count.
EffectSettings::EffectSettings()
{
    RS_resetParticleLimits(this);
    unk_10 = 0;
    unk_14 = 0;
    smoke_count = 0;
    shockwave_count = 0;
    shocksphere_count = 0;
    water_ripple_count = 0;
    water_splash_count = 0;
    light_effect_count = 0;
    contrails.RS_reset();
    torpedo_trail_count = 0;
    has_missile_trails = 0;
    debris.max_particles = 0;
    debris.gravity = 0.0f;
    mark_count = 0;
    blast_wave_count = 0;
    has_dirt_color = 0;
    unk_74 = 0;
    unk_78 = 0;
    leaf_count = 0;
    RS_effectSettingsInit(this);
}
