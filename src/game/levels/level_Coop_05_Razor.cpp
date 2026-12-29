// The classes HARVEYSrazor and LEVEL_coop_05_Razor.

class type_info;
#pragma implementation "HARVEYSrazor"
#pragma implementation "LEVEL_coop_05_Razor"

#include "effects/effect.h"
#include "level_data/level_data.h"
#include "levels/harveys.h"
#include "levels/level.h"
#include "objects/object.h"
#include "player/player.h"
#include "sky/sky.h"

// If the part was won, it is remembered which parts of the star destroyer are gone.
void LEVEL_coop_05_Razor::RS_free()
{
    if (end_state == LEVEL_END_WON) {
        int handle = RS_recordObjectIterFirst(RS_l3dFromHandle(RS_l3dFindByClass(L3D_CLASS_STAR_DESTROYER, 0)), 0);
        if (handle != -1) {
            R3Object *object = RS_handleToObject(handle);
            if (object) {
                OBJstarDestroyer *destroyer = dynamic_cast<OBJstarDestroyer *>(object);
                if (destroyer)
                    RS_starDestroyerSaveLosses(destroyer);
            }
        }
    }
    harveys_unk_10();
    GAMElevel::RS_free();
}

// One frame of the battle in the background of the Razor level: once a player has come within 200 of the star destroyer, explosions around it every 0.04
// seconds, and around the rebel cruiser (class 114) every 0.1 seconds.
void HARVEYSrazor::RS_updateBattle(float seconds)
{
    Vec3 center;
    Vec3 center_2;
    int has_center;
    int has_center_2;
    int handle;
    R3Object *object;

    if (!is_on)
        return;
    near_players = 0;
    if (RS_scriptResolveId(&handle, 1, RS_l3dFindByClass(L3D_CLASS_STAR_DESTROYER, 0), 0) > 0 && (object = RS_handleToObject(handle))) {
        center = object->transform.position;
        has_center = 1;
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
            if (RS_vec3Distance(&center, &player_manager->RS_getPlayer(i)->RS_getObject()->transform.position) < 200.0f)
                near_players |= 1 << i;
        }
    } else {
        has_center = 0;
    }
    near_players_2 = 0;
    if (RS_scriptResolveId(&handle, 1, RS_l3dFindByClass(114, 0), 0) > 0 && (object = RS_handleToObject(handle))) {
        center_2 = object->transform.position;
        has_center_2 = 1;
        for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
            if (RS_vec3Distance(&center_2, &player_manager->RS_getPlayer(i)->RS_getObject()->transform.position) < 200.0f)
                near_players_2 |= 1 << i;
        }
    } else {
        has_center_2 = 0;
    }
    seen_players |= near_players;
    if (!seen_players)
        return;
    if (has_center) {
        explosion_timer -= seconds;
        while (explosion_timer <= 0.0f) {
            explosion_timer += 0.04f;
            Vec3 position;
            HARVEYS::RS_getRandomPlaceAround(&position, &center, 700.0f, 80.0f, 0.0f, 2.0f * 3.1415927f);
            RS_fxSpawnExplo(-1, &position, 30.0f, 50.0f, 1.0f, 1.0f, 0.0f, false, true);
        }
    }
    if (has_center_2) {
        explosion_timer_2 -= seconds;
        while (explosion_timer_2 <= 0.0f) {
            explosion_timer_2 += 0.1f;
            Vec3 position;
            HARVEYS::RS_getRandomPlaceAround(&position, &center_2, 450.0f, 60.0f, 0.0f, 2.0f * 3.1415927f);
            RS_fxSpawnExplo(-1, &position, 40.0f, 30.0f, 1.0f, 1.0f, 0.0f, false, true);
        }
    }
}

int LEVEL_coop_05_Razor::RS_getPartPlayerType(int part, int player)
{
    if (player == 0)
        return PLAYER::PLAYER_TYPE_BWING;
    return PLAYER::PLAYER_TYPE_XWING;
}

int LEVEL_coop_05_Razor::RS_keepsPlayerType(int part, int player)
{
    return 1;
}

// The settings of the rescue of the Razor for two players together.
void LEVEL_coop_05_Razor::RS_overrideDefaults()
{
    LEVELcoop::RS_overrideDefaults();
    folder = "coop_05_Razor";
    models.first_shade_count = 4;
    models.second_shade_count = 64;
    models.first_shade_size = 256;
    models.second_shade_size = 48;
    vm_page_count = 116;
    fifo_size = 2000 * 1024;
    frame_memory_size = 1000 * 1024;
    far_distance = 8000.0f;
    in_space = 1;
    has_gravity = 0;
    effects.unk_10 = 180;
    player_manager_start_flags = PLAYERS_FIRST_AREA_IS_SMALLER;
}

// Loads the rescue of the Razor for two players together, with its ships.
void LEVEL_coop_05_Razor::RS_levelStart()
{
    LEVELcoop::RS_levelStart();
    if (!RS_skyCreate(0, 0))
        RS_skyKothlisCreate(15);
    player_manager->flags |= PLAYERS_WITHOUT_GROUND;
    RS_resetBattle();
}

void LEVEL_coop_05_Razor::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (!is_paused)
        RS_updateBattle(seconds);
}

void HARVEYSrazor::RS_resetBattle()
{
    near_players_2 = 0;
    near_players = 0;
    seen_players = 0;
    explosion_timer = 0.0f;
    explosion_timer_2 = 0.0f;
}
