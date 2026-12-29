// The classes HARVEYSendor and LEVEL_coop_09_Endor.

class type_info;
#pragma implementation "HARVEYSendor"
#pragma implementation "LEVEL_coop_09_Endor"

#include "effects/effect.h"
#include "globals.h"
#include "levels/harveys.h"
#include "levels/level.h"
#include "objects/object_search.h"
#include "player/player.h"
#include "sky/sky.h"
#include "weapons/laser.h"

// One frame of the battle in the background of Endor. In part 1 of the level: laser shots every 0.02 seconds and groups of five explosions, around one place.
// In all parts: explosions every 0.05 seconds around the middle of all ships of the battle, if there are more than ten fighters. Explosions only glow if a
// camera is nearer than 2000 to the place.
void HARVEYSendor::RS_updateBattle(float seconds)
{
    static const Vec3 battle_center = {{values: {-3800.0f, 6700.0f, 11700.0f}}};
    Vec3 center;

    if (!is_on)
        return;
    if (RS_levelGetPart(current_level) == 1) {
        center = battle_center;
        bool create_glow = RS_camerasGetNearestDistance(&center) < 2000.0f;
        laser_timer -= seconds;
        while (laser_timer <= 0.0f) {
            laser_timer += 0.02f;
            Transform place;
            RS_transformReset(&place);
            center = battle_center;
            HARVEYS::RS_getRandomPlaceAround(&place.position, &center, 1500.0f, 3000.0f, 0.0f, 2.0f * 3.1415927f);
            HARVEYS::RS_getRandomDirectionNear(&place.rotation[2], &y_vector, 0.0f, 3.1415927f);
            place.rotation[0].RS_setPerpendicular(place.rotation[2]);
            RS_laserShotCreate(&endor_battle_laser, &place, -1, 0.0f, 0.0f, 0, -1, 0);
        }
        if (explosion_timer <= 0.0f) {
            for (unsigned int i = 0; i < 5; i++) {
                center.u.values[0] = (RS_randInt() & 0xffff) - 32768.0f;
                center.u.values[1] = (RS_randInt() & 0xffff) - 32768.0f;
                center.u.values[2] = (RS_randInt() & 0xffff) - 32768.0f;
                fn_8003EEF8(&center);
                center.RS_setAlong(battle_center, center, (RS_randInt() & 0xffff) * (4200.0f / 65535.0f) + 200.0f);
                RS_fxSpawnExplo(-1, &center, 40.0f, 160.0f, 1.2f, RS_randByte() * (1.4f / 255.0f), 0.0f, false, create_glow);
            }
            explosion_timer = (RS_randInt() & 0xffff) * (0.05f / 65535.0f) + 0.016f;
        }
        explosion_timer -= seconds;
    }

    center.RS_clear();
    int count = 0;
    int handle;
    for (unsigned int i = 0; i < 4; i++) {
        u16 l3d_handle = RS_l3dFindByClass(endor_battle_ship_classes[i], 0);
        R3Object *object;
        if (RS_scriptResolveId(&handle, 1, l3d_handle, 0) > 0 && (object = RS_handleToObject(handle))) {
            center.RS_add(object->transform.position);
            count++;
        }
    }
    if (!count)
        return;
    ObjectIterator iterator;
    unsigned int fighter_count = 0;
    for (int fighter = RS_objectIterFirst(GRP_DESTRUCTIBLE, &iterator); fighter != NO_HANDLE; fighter = RS_objectIterNext(&iterator)) {
        if (RS_handleGetSide(fighter) == SIDE_IMPERIAL) {
            R3Object *object = RS_handleToObject(fighter);
            if (object) {
                center.RS_add(object->transform.position);
                count++;
                fighter_count++;
            }
        }
    }
    center.RS_scale(1.0f / (unsigned int)count);
    if (fighter_count <= 10)
        return;
    ship_explosion_timer -= seconds;
    bool create_glow = RS_camerasGetNearestDistance(&center) < 2000.0f;
    while (ship_explosion_timer <= 0.0f) {
        ship_explosion_timer += 0.05f;
        Vec3 position;
        HARVEYS::RS_getRandomPlaceAround(&position, &center, 1500.0f, 3000.0f, 0.0f, 2.0f * 3.1415927f);
        RS_fxSpawnExplo(-1, &position, 40.0f, 30.0f, 1.0f, 1.0f, 0.0f, false, create_glow);
    }
}

// What the two players start as above Endor: an X-wing and a B-wing.
int LEVEL_coop_09_Endor::RS_getPartPlayerType(int part, int player)
{
    switch (player) {
    case 1:
        return PLAYER::PLAYER_TYPE_BWING;
    case 0:
        return PLAYER::PLAYER_TYPE_XWING;
    default:
        return PLAYER::PLAYER_TYPE_XWING;
    }
}

int LEVEL_coop_09_Endor::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the battle above Endor for two players together.
void LEVEL_coop_09_Endor::RS_overrideDefaults()
{
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_09_Endor";
    in_space = 1;
    has_gravity = 0;
    models.first_shade_count = 4;
    models.second_shade_count = 64;
    models.first_shade_size = 256;
    models.second_shade_size = 48;
    far_distance = 15000.0f;
    frame_memory_size = 1024 * 1024;
    player_manager_start_flags = PLAYERS_FIRST_AREA_IS_SMALLER;
}

// Loads the battle above Endor for two players together.
void LEVEL_coop_09_Endor::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    if (!RS_skyCreate(0, 0))
        RS_skyEndorSpaceCreate(15, part == 1);
    player_manager->flags |= PLAYERS_WITHOUT_GROUND;
    RS_resetBattle();
}

void LEVEL_coop_09_Endor::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (!is_paused)
        RS_updateBattle(seconds);
}

void HARVEYSendor::RS_resetBattle()
{
    ship_explosion_timer = 0.0f;
    explosion_timer = 0.0f;
    laser_timer = 0.0f;
}
