// The classes HARVEYSbakura and LEVEL_W_01_Bakura.

class type_info;
#pragma implementation "HARVEYSbakura"
#pragma implementation "LEVEL_W_01_Bakura"

#include "audio/events.h"
#include "common.h"
#include "effects/effect.h"
#include "graphics/view.h"
#include "levels/harveys.h"
#include "levels/level.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/stats.h"
#include "sky/sky.h"

// The settings of the level at Bakura: in space first, then in the shipyard.
void LEVEL_W_01_Bakura::RS_overrideDefaults()
{
    LEVELcamp::RS_overrideDefaults();
    folder = "W_01_Bakura";
    sound.unk_6 = 2;
    switch (part) {
    case 0:
        in_space = 1;
        has_gravity = 0;
        far_distance = 10000.0f;
        frame_memory_size = 512 * 1024;
        texture_buffer_size = 6000 * 1024;
        matrix_count = 2048;
        effects.particle_kilobytes = 384;
        light_scale_4 = 1;
        normal_bending = 0.28f;
        break;
    case 1: {
        far_distance = 8800.0f;
        in_space = 1;
        has_gravity = 1;
        frame_memory_size = 512 * 1024;
        texture_buffer_size = 3200 * 1024;
        portal_flags |= 0xb00;
        uses_shadow_angles = 1;
        has_shadow_light = 1;
        shadow_angles.x = 60.0f;
        shadow_angles.y = 120.0f;
        matrix_count = 2048;
        LightSetOptions options;
        RS_memClear(&options, sizeof(options));
        options.flags = LIGHT_SET_HAS_MAPS | LIGHT_SET_SCALE_2;
        portal_light_set = RS_lightSetCreate("Portals", &options);
        level_light_sets |= portal_light_set;
        shadow_distance = 350.0f;
        break;
    }
    }
}

// One frame of the battle in the background of Bakura: once a player has come within 1400 of the space station (class 246), laser shots every 0.02 seconds and
// explosions every 0.04 seconds, at random places around it.
void HARVEYSbakura::RS_updateBattle(float seconds)
{
    Vec3 center;

    if (!is_on)
        return;
    int has_center;
    near_players = 0;
    int handle;
    R3Object *object;
    u16 l3d_handle = RS_l3dFindByClass(246, 0);
    if (RS_scriptResolveId(&handle, 1, l3d_handle, 0) > 0 && (object = RS_handleToObject(handle))) {
        center = object->transform.position;
        has_center = 1;
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
            if (RS_vec3Distance(&center, &player_manager->RS_getPlayer(i)->RS_getObject()->transform.position) < 1400.0f)
                near_players |= 1 << i;
        }
    } else {
        has_center = 0;
    }
    seen_players |= near_players;
    if (!seen_players || !has_center)
        return;
    laser_timer -= seconds;
    while (laser_timer <= 0.0f) {
        laser_timer += 0.02f;
        Transform place;
        RS_transformReset(&place);
        HARVEYS::RS_getRandomPlaceAround(&place.position, &center, 1500.0f, 3000.0f, 0.0f, 2.0f * 3.1415927f);
        HARVEYS::RS_getRandomDirectionNear(&place.rotation[2], &y_vector, 0.0f, 3.1415927f);
        place.rotation[0].RS_setPerpendicular(place.rotation[2]);
        RS_laserShotCreate(&bakura_battle_laser, &place, -1, 0.0f, 0.0f, 0, -1, 0);
    }
    explosion_timer -= seconds;
    while (explosion_timer <= 0.0f) {
        explosion_timer += 0.04f;
        Vec3 position;
        HARVEYS::RS_getRandomPlaceAround(&position, &center, 1300.0f, 200.0f, 0.0f, 2.0f * 3.1415927f);
        RS_fxSpawnExplo(-1, &position, 30.0f, 90.0f, 1.0f, 1.2f, 0.0f, false, true);
    }
}

int LEVEL_W_01_Bakura::RS_getPartPlayerType(int part, int player)
{
    if (part == 0)
        return PLAYER::PLAYER_TYPE_BWING;
    return PLAYER::PLAYER_TYPE_TIE_BOMBER;
}

int LEVEL_W_01_Bakura::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Sets up the lights. In the second part the light set of the portals gets a dark color and one light, the second one of the level.
void LEVEL_W_01_Bakura::RS_setLights()
{
    GAME::RS_setLights();
    if (part == 1) {
        LightColor ambient;
        Vec3 direction;

        ambient.red = 5;
        ambient.green = 5;
        ambient.blue = 5;
        RS_lightSetSetAmbientColor(portal_light_set, &ambient);
        RS_lightAnglesToDirection(&direction, &light_angles[1]);
        RS_lightAddDirectional(portal_light_set, 1, &light_colors[1], &direction, 255);
    }
}

// Loads a part of the level at Bakura: first in space, then in the shipyard.
void LEVEL_W_01_Bakura::RS_levelStart()
{
    LEVELcamp::RS_levelStart();
    if (part > 0)
        RS_statsIgnoreLostLives(&level_stats, 0);
    if (!RS_skyCreate(0, 0)) {
        switch (part) {
        case 0:
            RS_skyBakuraSpaceCreate(15);
            player_manager->flags |= PLAYERS_WITHOUT_GROUND;
            RS_resetBattle();
            break;
        case 1:
            RS_skyStarsCreate(15);
            break;
        }
    }
}

// Updates the level at Bakura. In its first part the battle in the background goes on, unless the game is paused.
void LEVEL_W_01_Bakura::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (part == 0 && !is_paused)
        RS_updateBattle(seconds);
}

// The end of a part of the level at Bakura. The second part removes the light set of its portals, and the effects use the shared one again.
void LEVEL_W_01_Bakura::RS_free()
{
    if (part == 1) {
        RS_lightSetFree(portal_light_set);
        level_light_sets = 1;
        portal_light_set = 1;
    }
    if (part == 0)
        harveys_unk_10();
    GAMElevel::RS_free();
}

void LEVEL_W_01_Bakura::RS_startAmbience()
{
    if (part == 1)
        RS_eventTurnOn("atmo_bakura_sub2");
}

void LEVEL_W_01_Bakura::RS_stopAmbience()
{
    if (part == 1)
        RS_eventTurnOff("atmo_bakura_sub2");
}

void HARVEYSbakura::RS_resetBattle()
{
    near_players = 0;
    seen_players = 0;
    explosion_timer = 0.0f;
    laser_timer = 0.0f;
}
