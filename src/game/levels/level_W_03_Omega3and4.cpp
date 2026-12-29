// The classes HARVEYSw03Water and LEVEL_W_03_Omega3and4.

class type_info;
#pragma implementation "HARVEYSw03Water"
#pragma implementation "LEVEL_W_03_Omega3and4"

#include "audio/audio.h"
#include "audio/events.h"
#include "effects/effect.h"
#include "hud/hud.h"
#include "levels/level.h"
#include "player/player.h"
#include "portals/portals.h"
#include "sky/sky.h"

// The settings of the level of Omega 3 and 4: first in space, then on the ground.
void LEVEL_W_03_Omega3and4::RS_overrideDefaults()
{
    LEVELcamp::RS_overrideDefaults();
    folder = "W_03_Omega3and4";
    sound.unk_6 = 2;
    switch (part) {
    case 0:
        in_space = 1;
        has_gravity = 0;
        far_distance = 5000.0f;
        RS_radarsSetCenterKind(&radars_switch, RADAR_AROUND_PLAYER_TILTED, 0.0f);
        RS_radarsSetRange(&radars_switch, 1000.0f);
        RS_radarsSetGoalFade(&radars_switch, 0.0f, 0.0001f);
        flags = GAME_NO_GROUND_SEARCH | GAME_DRAWS_SKY_FIRST;
        portal_flags = 52;
        portal_effect_kind = 1;
        bloom.illum_source = 1;
        bloom.gauss_amplify = 100;
        bloom.gauss_tap_scale = 1.11f;
        bloom.is_filled_in = 1;
        bloom.color.r = 255;
        bloom.color.g = 204;
        bloom.color.b = 143;
        bloom.color.a = 255;
        vm_page_count = 66;
        fifo_size = 1500 * 1024;
        frame_memory_size = 400 * 1024;
        texture_buffer_size = 6500 * 1024;
        break;
    case 1:
        in_space = 0;
        has_gravity = 1;
        far_distance = 8800.0f;
        vm_page_count = 116;
        frame_memory_size = 950 * 1024;
        texture_buffer_size = 3000 * 1024;
        effects.particle_kilobytes = 384;
        bots.has_ground_objects = 1;
        break;
    }
}

// One frame of the battle in the background of the water level: once a player has come within 4500 of its place, smoke rises there every 0.03 seconds. Only in
// part 1 of the level.
void HARVEYSw03Water::RS_updateBattle(float seconds)
{
    static const Vec3 center = {{values: {3800.0f, 0.0f, 4700.0f}}};

    if (!is_on || RS_levelGetPart(current_level) != 1)
        return;
    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        if (RS_distanceSquared(center, player_manager->RS_getPlayer(i)->RS_getObject()->transform.position) < 4500.0f * 4500.0f)
            seen_players |= 1 << i;
    }
    if (!seen_players)
        return;
    smoke_timer -= seconds;
    while (smoke_timer <= 0.0f) {
        smoke_timer += 0.03f;
        Vec3 position;
        HARVEYS::RS_getRandomPlaceBeyondCameras(&position, 0.0f, &center, 4000.0f, 400.0f, 650.0f, 0);
        RS_fxSpawnSmokePuff(&position, 20.0f, 50.0f, 25.0f, 10.0f, 20.0f, 0.0f, 0.0f, 1.0f, 0, 0, 0, 0);
    }
}

// What the player starts as in each part of the level of Omega 3 and 4: an A-wing, then a Y-wing, then Wedge on foot.
int LEVEL_W_03_Omega3and4::RS_getPartPlayerType(int part, int player)
{
    switch (part) {
    case 0:
        return PLAYER::PLAYER_TYPE_AWING;
    case 1:
        return PLAYER::PLAYER_TYPE_YWING;
    default:
        return PLAYER::PLAYER_TYPE_WEDGE;
    }
}

int LEVEL_W_03_Omega3and4::RS_keepsPlayerType(int part, int player)
{
    return 0;
}

// Loads the level of Omega 3 and 4: first in space, in a cloud of gas, then on the ground.
void LEVEL_W_03_Omega3and4::RS_levelStart()
{
    LEVELcamp::RS_levelStart();
    if (part == 0) {
        player_manager->flags |= PLAYERS_ONE_START_SHOT;
        RS_skyGasCreate(15, 1);
        last_room = -1;
        RS_omega3SetCorridorSounds(this, 1);
    } else {
        RS_skyCreate(0, 0);
    }
    RS_resetBattle();
}

// Turns the sounds of the corridors of Omega 3 on or off, one or two in each room that has any. The models are the ones that RS_omega3PlayFlybySounds asks about.
void RS_omega3SetCorridorSounds(LEVEL_W_03_Omega3and4 *, int is_on)
{
    Portals *portals = current_portals;

    for (unsigned int i = 0; i < portals->num_sectors; i++) {
        Room *room = &portals->rooms[i];

        if (room && !(room->flags & PORTAL_SF_IS_REFLECTIVE_GEOM)) {
            Transform place;

            RS_transformReset(&place);
            place.position = room->bounds.sphere.center;
            int model = room->model;

            if (model == 0 || model == 12) {
                if (is_on)
                    RS_eventTurnOnAtPlace(&place, "omega3_corridor_engine");
                else
                    RS_eventTurnOffAtPlace(&place, "omega3_corridor_engine");
            } else if (model != 1 && model != 2 && model != 9 && model != 10 && model != 11) {
                if (is_on) {
                    RS_eventTurnOnAtPlace(&place, "omega3_corridor_engine");
                    RS_eventTurnOnAtPlace(&place, "omega3_energybeam");
                } else {
                    RS_eventTurnOffAtPlace(&place, "omega3_corridor_engine");
                    RS_eventTurnOffAtPlace(&place, "omega3_energybeam");
                }
            }
        }
    }
}

// Updates the level of Omega 3 and 4.
void LEVEL_W_03_Omega3and4::RS_update(float seconds, int is_paused)
{
    GAMElevel::RS_update(seconds, is_paused);
    if (part == 0)
        RS_omega3PlayFlybySounds(this);
    if (!is_paused)
        RS_updateBattle(seconds);
}

void LEVEL_W_03_Omega3and4::RS_startAmbience()
{
    if (part == 0)
        RS_eventTurnOn("atmo_omega3");
}

void LEVEL_W_03_Omega3and4::RS_stopAmbience()
{
    if (part == 0)
        RS_eventTurnOff("atmo_omega3");
}

// Plays the sounds of flying through a corridor of Omega 3 when the first player comes into another room of it.
void RS_omega3PlayFlybySounds(LEVEL_W_03_Omega3and4 *level)
{
    Room *room = RS_portalsFindRoomWithoutGrid(current_portals, (const Vec3 *)&RS_listenersGet(0)->pos);

    if (room && level->last_room != room->index) {
        Transform place;

        level->last_room = room->index;
        RS_transformReset(&place);
        place.position = room->bounds.sphere.center;
        int model = room->model;

        if (model == 0 || model == 12) {
            RS_eventPlayAtPlace(&place, "omega3_corridor_flyby");
        } else if (model != 1 && model != 2 && model != 9 && model != 10 && model != 11) {
            RS_eventPlayAtPlace(&place, "omega3_corridor_engine_flyby");
            RS_eventPlayAtPlace(&place, "omega3_energybeam_flyby");
        }
    }
}

void HARVEYSw03Water::RS_resetBattle()
{
    seen_players = 0;
    unk_10 = 0.0f;
    smoke_timer = 0.0f;
}
