// The classes HARVEYSfondor and LEVEL_W_05_FondorShipyards.

class type_info;
#pragma implementation "HARVEYSfondor"
#pragma implementation "LEVEL_W_05_FondorShipyards"

#include "effects/effect.h"
#include "levels/harveys.h"
#include "levels/level.h"
#include "player/player.h"

// The settings of the attack on the shipyards of Fondor. The second part has more objects than usual.
void LEVEL_W_05_FondorShipyards::RS_overrideDefaults()
{
    LEVELcamp::RS_overrideDefaults();
    folder = "W_05_FondorShipyards";
    sound.unk_6 = 2;
    switch (part) {
    case 0:
        in_space = 1;
        has_gravity = 0;
        far_distance = 15500.0f;
        vm_page_count = 16;
        frame_memory_size = 400 * 1024;
        break;
    case 1:
        in_space = 1;
        has_gravity = 0;
        far_distance = 6000.0f;
        max_object_count = 1024;
        object_node_count = 10 * 1024;
        object_tree_depth = 12;
        object_tree_node_count = 600;
        vm_page_count = 316;
        frame_memory_size = 800 * 1024;
        fifo_size = 2200 * 1024;
        texture_buffer_size = 3600 * 1024;
        shadow_camera_distance = 350.0f;
        has_shadow_light = 1;
        uses_shadow_angles = 1;
        shadow_angles.x = 42.0f;
        shadow_angles.y = 90.0f;
        break;
    case 2:
        in_space = 1;
        has_gravity = 0;
        far_distance = 6000.0f;
        break;
    }
}

// One frame of the battle in the background of the Fondor shipyards. In part 1 of the level: laser shots and explosions every 0.01 seconds at random places in
// a box around the first player. Otherwise: around one place, once a player has come within 1200 of it.
void HARVEYSfondor::RS_updateBattle(float seconds)
{
    static const Vec3 center = {{values: {0.0f, 80.0f, 2140.0f}}};
    static const Vec3 laser_low = {{values: {-1500.0f, 0.0f, -1500.0f}}};
    static const Vec3 laser_high = {{values: {1500.0f, 700.0f, 1500.0f}}};
    static const Vec3 explosion_low = {{values: {-1500.0f, 0.0f, -1500.0f}}};
    static const Vec3 explosion_high = {{values: {1500.0f, 500.0f, 1500.0f}}};

    if (!is_on)
        return;
    bool is_around_player = RS_levelGetPart(current_level) == 1;
    if (!is_around_player) {
        near_players = 0;
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
            if (RS_vec3Distance(&center, &player_manager->RS_getPlayer(i)->RS_getObject()->transform.position) < 1200.0f)
                near_players |= 1 << i;
        }
        seen_players |= near_players;
    } else {
        seen_players = 3;
        near_players = 3;
    }
    if (!seen_players)
        return;
    laser_timer -= seconds;
    while (laser_timer <= 0.0f) {
        laser_timer += 0.01f;
        Transform place;
        RS_transformReset(&place);
        if (!is_around_player) {
            HARVEYS::RS_getRandomPlaceAround(&place.position, &center, 1500.0f, 3000.0f, 1.5f * 3.1415927f, 2.5f * 3.1415927f);
            HARVEYS::RS_getRandomDirectionNear(&place.rotation[2], &y_vector, 0.0f, 3.1415927f);
        } else {
            PLAYER *player = player_manager->RS_getPlayer(0);
            if (player) {
            Vec3 low;
            Vec3 high;
            Vec3 center = player->RS_getObject()->transform.position;
            center.u.values[1] = 600.0f;
            low.RS_setSum(laser_low, center);
            high.RS_setSum(laser_high, center);
            HARVEYS::RS_getRandomPlaceInBox(&place.position, low.u.values[0], low.u.values[1], low.u.values[2], high.u.values[0], high.u.values[1],
                                            high.u.values[2]);
                HARVEYS::RS_getRandomDirectionNear(&place.rotation[2], &y_vector, 0.0f, 3.1415927f);
            } else {
                break;
            }
        }
        place.rotation[0].RS_setPerpendicular(place.rotation[2]);
        RS_laserShotCreate(&fondor_battle_laser, &place, -1, 0.0f, 0.0f, 0, -1, 0);
    }
    explosion_timer -= seconds;
    while (explosion_timer <= 0.0f) {
        explosion_timer += 0.01f;
        Vec3 position;
        if (is_around_player) {
            PLAYER *player = player_manager->RS_getPlayer(0);
            if (player) {
            Vec3 low;
            Vec3 high;
            Vec3 center = player->RS_getObject()->transform.position;
            center.u.values[1] = 650.0f;
            low.RS_setSum(explosion_low, center);
            high.RS_setSum(explosion_high, center);
            HARVEYS::RS_getRandomPlaceInBox(&position, low.u.values[0], low.u.values[1], low.u.values[2], high.u.values[0], high.u.values[1],
                                            high.u.values[2]);
            } else {
                break;
            }
        } else {
            HARVEYS::RS_getRandomPlaceAround(&position, &center, 2000.0f, 300.0f, 1.5f * 3.1415927f, 2.5f * 3.1415927f);
        }
        RS_fxSpawnExplo(-1, &position, 30.0f, 90.0f, 1.0f, 1.2f, 0.0f, false, true);
    }
}

// What the player starts as at the shipyards of Fondor: a TIE Hunter in all parts.
int LEVEL_W_05_FondorShipyards::RS_getPartPlayerType(int part, int player)
{
    switch (part) {
    case 0:
        return PLAYER::PLAYER_TYPE_TIE_HUNTER;
    case 1:
        return PLAYER::PLAYER_TYPE_TIE_HUNTER;
    case 2:
        return PLAYER::PLAYER_TYPE_TIE_HUNTER;
    default:
        return PLAYER::PLAYER_TYPE_TIE_HUNTER;
    }
}

int LEVEL_W_05_FondorShipyards::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// Loads the attack on the shipyards of Fondor. Its last part is inside.
void LEVEL_W_05_FondorShipyards::RS_levelStart()
{
    LEVELcamp::RS_levelStart();
    RS_skyCreate(0, 0);
    if (part <= 1) {
        player_manager->flags |= PLAYERS_WITHOUT_GROUND;
        RS_resetBattle();
    }
}

// Updates the attack on the shipyards of Fondor, and its ships in the first two parts.
void LEVEL_W_05_FondorShipyards::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (part <= 1) {
        if (!is_paused)
            RS_updateBattle(seconds);
    }
}

void HARVEYSfondor::RS_resetBattle()
{
    near_players = 0;
    seen_players = 0;
    explosion_timer = 0.0f;
    laser_timer = 0.0f;
}
