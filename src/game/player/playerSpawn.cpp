// The classes PLAYERmanager and PLAYERinfo.

class type_info;
#pragma implementation "PLAYERmanager"
#pragma implementation "PLAYERinfo"

#include "camera/camera.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "main/game_state.h"
#include "objects/multiplayer.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player/player_makers.h"
#include "player/player_manager.h"
#include "player/player_start.h"
#include "player/stats.h"
#include "portals/portals.h"
#include "stdlib.h"
#include "system/array.h"
#include "system/array_code.h"

// Swaps two numbers.
#define RS_SWAP_NUMBERS(a, b) \
    { \
        float old = a; \
        a = b; \
        b = old; \
    }

enum { PLAYER_PRIORITY = 14 };

// A player comes into the level: at a place, or if that is 0 at his usual one.
void PLAYERinfo::RS_start(const Transform *place)
{
    if (!is_out) {
        RS_setPlace(place, 0, 0, 0);

        int shows_start = 0;
        player->RS_resetValues(PLAYER_RESET_FOR_START, PLAYER_RESET_AGAIN);
        if (player->RS_getConfig()->shows_start && (!player_manager->RS_hasFlag(PLAYERS_ONE_START_SHOT) || is_first_life)) {
            shows_start = 1;
            RS_playerStateSet(&player->player_state, PLAYER_STARTS);
        }
        RS_setUpStart();
        player->RS_getCameraManager()->RS_restart(shows_start);
        player->RS_setInvulnerableTime(4.0f);
        player->RS_setPlayTime(0.0f);

        int number = player->player;
        RS_healthDisplayShowLives(&health_display_switch, number, RS_livesGet(&player_lives, number));
        is_restart_waiting = 0;
        restart_shows_start = 0;
        RS_aiSetPlayerGrenadeGap(&ai_shared, player);
        if (player_craft && player_has_r2_unit[player->player] != -1) {
            switch (player_has_r2_unit[player->player]) {
            case 0:
                player_craft->RS_setHasDroid(0);
                break;
            }
        }
    }
}

// Called at the end of the camera shot that shows how a player starts again: the camera goes back to him.
void RS_playerOnRestartShotEnd(int player)
{
    PLAYERinfo *info = player_manager->RS_getInfo(player);

    if (info) {
        info->is_start_shot_on = 0;
        if (info->player->shot_state == PLAYER_SHOT_START  && !player_manager->is_paused)
            info->player->RS_endCameraShot();
    }
}

// A player starts again, at the place that was set for it. If the game is paused this waits until it goes on. was_destroyed: he gets all of his
// health back, nothing can harm him for four seconds, and the start may be shown in a special way. shows_start_again: also if the level only wants
// that for his first start (PLAYERS_ONE_START_SHOT). shows_bike_start: a swoop bike gets the camera shot for it.
void PLAYERinfo::RS_restart(int was_destroyed, int shows_start_again, int shows_bike_start)
{
    if (is_out)
        return;
    if (player_manager->is_paused) {
        is_restart_waiting = 1;
        restart_shows_start = shows_start_again;
        return;
    }
    RS_setPlace(0, 0, 0, 1);

    int flags = PLAYER_RESET_FOR_START;

    if (was_destroyed)
        flags |= PLAYER_RESET_100;
    player->RS_resetValues(flags, was_destroyed ? PLAYER_RESET_AGAIN : PLAYER_RESET_IS_MOVED);

    int shows_start = 0;

    if (was_destroyed) {
        player->RS_setInvulnerableTime(4.0f);
        player->RS_setPlayTime(0.0f);
        if (player->RS_getConfig()->shows_start && (shows_start_again || !player_manager->RS_hasFlag(PLAYERS_ONE_START_SHOT) || is_first_life)) {
            shows_start = 1;
            RS_playerStateSet(&player->player_state, PLAYER_STARTS);
        } else {
            RS_playerStateSet(&player->player_state, PLAYER_PLAYS);
        }
    }
    RS_hudShow(&game_hud, 1, player->player);

    int number = player->player;

    RS_healthDisplayShowLives(&health_display_switch, number, RS_livesGet(&player_lives, number));
    if (was_destroyed) {
        L3DplayerStart *first_start = player_manager->start;

        if (first_start->restart_script)
            RS_scriptRun(first_start->RS_getAddress(first_start->restart_script), 1, first_start, first_start);
    }
    is_restart_waiting = 0;
    restart_shows_start = 0;
    player->RS_getCameraManager()->RS_restart(shows_start);
    if (player_craft && player_has_r2_unit[player->player] != -1) {
        switch (player_has_r2_unit[player->player]) {
        case 0:
            player_craft->RS_setHasDroid(0);
            break;
        }
    }
    if (shows_bike_start && player->type == PLAYER::PLAYER_TYPE_SWOOP_BIKE) {
        RS_cameraViewportChooseCamera(current_camera_manager->viewports[player->player]);
        RS_cameraViewportApplyCamera(current_camera_manager->viewports[player->player]);
        // The same as in RS_updateDestroyed.
        if (!player->RS_getPassenger() && !player->RS_getCarrier() && RS_landscapeCacheStartJump(player->player, RS_playerOnRestartShotEnd)) {
            is_start_shot_on = 1;
            player->RS_startCameraShot(PLAYER_SHOT_START, -1, 2.0f, 0);
        }
    }
}

// Goes on once a player is destroyed: he loses a life and starts again, and the script of the place where he started runs. If he has no life left he is out, and the
// level ends.
void PLAYERinfo::RS_updateDestroyed()
{
    if (RS_isDestroyed() && !is_out) {
        is_first_life = 0;
        if (!RS_livesGet(&player_lives, player->player)) {
            is_out = 1;
            if (!RS_gamehubWasEndRequested()) {
                int result = VERSUS_FIRST_OUT;

                current_level->RS_setResult(0, 0);
                if (player->player == 1)
                    result = VERSUS_SECOND_OUT;
                RS_frontendGetVersusGame()->result = result;
                RS_gamehubRequestEnd(0);
            }
        }
        if (!keeps_lives) {
            RS_livesTake(&player_lives, player->player);
            if (!player->RS_getCarrier())
                RS_statsCountLostLife(&level_stats, player->player);
        }
        if (start != player_manager->start && start->destroyed_script)
            RS_scriptRun(start->RS_getAddress(start->destroyed_script), 1, start, start);
        if (!RS_gamehubWasEndRequested() && !is_out) {
            if (player_actor)
                player_actor->RS_removeExtraGuns();
            RS_restart(1, 0, 0);
            RS_cameraViewportChooseCamera(current_camera_manager->viewports[player->player]);
            RS_cameraViewportApplyCamera(current_camera_manager->viewports[player->player]);
            // The camera shot of his start, if there is one and he sits on nothing.
            if (!player->RS_getPassenger() && !player->RS_getCarrier() && RS_landscapeCacheStartJump(player->player, RS_playerOnRestartShotEnd)) {
                is_start_shot_on = 1;
                player->RS_startCameraShot(PLAYER_SHOT_START, -1, 2.0f, 0);
            }
        }
    }
}

// Copies the names of the settings of all craft and characters into a table of their own.
void RS_playerConfigCopyNames()
{
    player_config_names = (char **)RS_memAlloc(PLAYER::PLAYER_TYPE_COUNT * sizeof(char *), 0);
    for (unsigned int type = 0; type < PLAYER::PLAYER_TYPE_COUNT; type++) {
        if (player_configs.entries[type]) {
            player_config_names[type] = (char *)RS_memAlloc(RS_gsysStrlen(player_configs.entries[type]->name) + 1, 0);
            RS_gsysStrcpy(player_config_names[type], player_configs.entries[type]->name);
        } else {
            player_config_names[type] = (char *)RS_memAlloc(RS_gsysStrlen("Not Done xx") + 1, 0);
            sprintf(player_config_names[type], "Not Done %u", type);
        }
    }
}

// Takes the areas of the level from the place where the first player starts: one that the players may fly in and a larger one around it. The place
// has one or two boxes. Without PLAYERS_FIRST_AREA_IS_SMALLER the larger area is the first box, and the other one is the last box, 600 smaller; with
// the flag the first box is the smaller area, and the larger one is the second box, or the first one 600 larger. Without a place it starts from boxes
// of 5000 in each direction.
void PLAYERmanager::RS_setAreas()
{
    Vec3 low;
    Vec3 high;
    low.RS_set(-5000.0f, -5000.0f, -5000.0f);
    high.RS_set(5000.0f, 5000.0f, 5000.0f);

    Vec3 first_low = low;
    Vec3 first_high = high;
    int has_one_area = 0;

    areas.are_set = 1;
    start = RS_findPlayerStartPosition();
    int is_first_larger = !RS_hasFlag(PLAYERS_FIRST_AREA_IS_SMALLER);
    if (start) {
        low.RS_set(start->area.minimum_x, start->area.maximum_y, start->area.maximum_z);
        RS_turnAxes(low);
        high.RS_set(start->area.maximum_x, start->area.minimum_y, start->area.minimum_z);
        RS_turnAxes(high);
        first_low = low;
        first_high = high;

        Vec3 second_low;
        Vec3 second_high;
        second_low.RS_set(start->outer_area.minimum_x, start->outer_area.maximum_y, start->outer_area.maximum_z);
        RS_turnAxes(second_low);
        second_high.RS_set(start->outer_area.maximum_x, start->outer_area.minimum_y, start->outer_area.minimum_z);
        RS_turnAxes(second_high);
        if (RS_isNear(second_low, zero_vector) && RS_isNear(second_high, zero_vector)) {
            has_one_area = 1;
        } else {
            low = second_low;
            high = second_high;
        }
    }
    if (is_first_larger) {
        RS_growArea(RS_isAreaHigh(), low, high, -600.0f);
        areas.area.minimum = low;
        areas.area.maximum = high;
        areas.outer_area.minimum = first_low;
        areas.outer_area.maximum = first_high;
    } else {
        if (has_one_area)
            RS_growArea(RS_isAreaHigh(), low, high, 600.0f);
        areas.area.minimum = first_low;
        areas.area.maximum = first_high;
        areas.outer_area.minimum = low;
        areas.outer_area.maximum = high;
    }
    areas.RS_setMargins(20.0f);
}

// Whether level data says nothing about a corner.
inline unsigned char RS_isCornerUnset(const Vec3 &corner) { return RS_isNear(corner, zero_vector); }

// Sets the area that the players may fly in and the larger one around it from their corners in level data. Without a second area it is 600 larger on each side; the
// height counts for that only in levels without ground.
void RS_playerManagerSetAreaCorners(PLAYERmanager *players, const Vec3 &corner_1, const Vec3 &corner_2, const Vec3 &outer_corner_1,
                                    const Vec3 &outer_corner_2)
{
    Vec3 low = corner_1;
    Vec3 high = corner_2;

    RS_SWAP_NUMBERS(low.u.values[1], high.u.values[1]);
    RS_SWAP_NUMBERS(low.u.values[2], high.u.values[2]);
    RS_turnAxes(low);
    RS_turnAxes(high);

    Vec3 area_low = low;
    Vec3 area_high = high;
    Vec3 outer_low = outer_corner_1;
    Vec3 outer_high = outer_corner_2;

    RS_SWAP_NUMBERS(outer_low.u.values[1], outer_high.u.values[1]);
    RS_SWAP_NUMBERS(outer_low.u.values[2], outer_high.u.values[2]);
    if (RS_isCornerUnset(outer_low) && RS_isCornerUnset(outer_high)) {
        outer_low = low;
        outer_high = high;
        RS_growArea(players->RS_isAreaHigh(), outer_low, outer_high, 600.0f);
    } else {
        RS_turnAxes(outer_low);
        RS_turnAxes(outer_high);
    }
    players->areas.area.minimum = area_low;
    players->areas.area.maximum = area_high;
    players->areas.outer_area.minimum = outer_low;
    players->areas.outer_area.maximum = outer_high;
}

// Keeps what the players have for the next part of the level.
void PLAYERmanager::RS_saveStates()
{
    unsigned int i;

    for (i = 0; i < 2; i++)
        saved_player_states[i].RS_reset();
    for (i = 0; i < count; i++) {
        entries[i].RS_saveState(&saved_player_states[i], 1, 1);
        saved_player_types[i] = RS_getStateType(entries[i].player->type);
    }
}

// Gives the players back what they had in the last part of the level, if they still are the same.
void PLAYERmanager::RS_restoreStates()
{
    for (unsigned int i = 0; i < count; i++) {
        if (saved_player_states[i].is_saved && saved_player_types[i] == RS_getStateType(entries[i].player->type))
            entries[i].RS_restoreState(&saved_player_states[i], PLAYER_STATE_WEAPONS);
    }
    for (unsigned int i = 0; i < 2; i++)
        saved_player_states[i].RS_reset();
}

// Gives the type of what a player starts as: what the level wants, or what he was in the last part of the level.
int RS_playerGetCraftType(int player)
{
    int last_type = saved_player_types[player];

    if (last_type != PLAYER::PLAYER_TYPE_COUNT) {
        if (player_keeps_last_type[player])
            return last_type;
        if (RS_getStateType(last_type) != RS_getStateType(player_start_types[player]))
            saved_player_states[player].RS_reset();
    }
    return player_start_types[player];
}

// Gives the part of the level data with the side, the AI mode and the radar color of a player: from the place where he starts.
L3DaiModePart *RS_playerGetAiModePart(int player)
{
    int handle = RS_l3dFindByClass(L3D_CLASS_PLAYER_START, 0);
    L3Dobject *l3d_obj;

    while ((l3d_obj = RS_l3dFromHandle(handle))) {
        if (static_cast<L3DplayerStart *>(l3d_obj)->player == player)
            break;
        handle = RS_l3dFindByClass(L3D_CLASS_PLAYER_START, handle);
    }
    if (!l3d_obj)
        l3d_obj = RS_findPlayerStartPosition();
    return l3d_obj->RS_getAiModePart();
}

// Whether the craft of a player has to turn back: it has left the area of the level, and does not fly towards its middle.
int RS_playerManagerMustTurnBack(PLAYERmanager *players, int player)
{
    PLAYERinfo *info = &players->entries[player];

    if (info->player && !info->player_actor && !players->entries[player].player->RS_getConfigConst()->walks
        && (!players->entries[player].player->RS_getCraftConfigConst() || !players->entries[player].player->RS_getCraftConfigConst()->keeps_to_ground
            || players->entries[player].player->RS_getCraftConfigConst()->hovers)) {
        Vec3 difference;
        Vec3 center;

        players->RS_getOuterAreaCenter(&center);
        const Vec3 &way = difference.RS_setDifference(center, players->entries[player].player->RS_getTransform()->position);
        if (way.RS_dot(players->entries[player].player->RS_getTransform()->rotation[2]) <= 0.1f)
            return players->RS_isOutOfArea(&players->entries[player].player->RS_getTransform()->position);
    }
    return 0;
}

// Finds the place where a player starts, or 0.
L3DplayerStart *RS_playerFindStart(int player)
{
    int handle = RS_l3dFindByClass(L3D_CLASS_PLAYER_START, 0);
    L3DplayerStart *start;

    while ((start = static_cast<L3DplayerStart *>(RS_l3dObjectFromHandle(handle)))) {
        if (start->player == player)
            return start;
        handle = RS_l3dFindByClass(L3D_CLASS_PLAYER_START, handle);
    }
    if (player)
        return 0;
    return RS_findPlayerStartPosition();
}

// Makes what a player is from now on, a craft or somebody on foot, sets it up for him and hands it over to him as the object that he controls; also returns it. What he
// was before is removed. If the second player would start at the same place as the first one, he starts above him.
R3Object *PLAYERmanager::RS_spawnCraft(int player, int type)
{
    R3Object *object = 0;

    RS_removePlayer(player);
    switch (type) {
    case PLAYER::PLAYER_TYPE_AWING: {
        OBJaWingPlayer *craft = OBJaWingPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_ATAT_GUN: {
        OBJaTATGunPlayer *craft = OBJaTATGunPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_ATPT: {
        OBJaTPTPlayer *craft = OBJaTPTPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_ATST: {
        OBJaTSTPlayer *craft = OBJaTSTPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_TIE_BOMBER: {
        OBJtieBomberPlayer *craft = OBJtieBomberPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_BWING: {
        OBJbWingPlayer *craft = OBJbWingPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_CLOUD_CAR: {
        OBJcloudCarPlayer *craft = OBJcloudCarPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_FALCON: {
        OBJmilleniumFalconPlayer *craft = OBJmilleniumFalconPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_FALCON_SMALL: {
        OBJmilleniumFalconSmallPlayer *craft = OBJmilleniumFalconSmallPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_FALCON_GUN: {
        OBJmilleniumFalconGunPlayer *craft = OBJmilleniumFalconGunPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_FALCON_MINI_GUN: {
        OBJmilleniumFalconMiniGunPlayer *craft = OBJmilleniumFalconMiniGunPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_TIE_HUNTER: {
        OBJtieHunterPlayer *craft = OBJtieHunterPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_TIE_INTERCEPTOR: {
        OBJtieInterceptorPlayer *craft = OBJtieInterceptorPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_JSF: {
        OBJjSFPlayer *craft = OBJjSFPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LAND_SPEEDER: {
        OBJlandSpeederPlayer *craft = OBJlandSpeederPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_NSF: {
        OBJnSFPlayer *craft = OBJnSFPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_RUDI: {
        OBJrudiPlayer *craft = OBJrudiPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE: {
        OBJimperialShuttlePlayer *craft = OBJimperialShuttlePlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE_GUN: {
        OBJimperialShuttleGunPlayer *craft = OBJimperialShuttleGunPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_SKY_HOPPER: {
        OBJskyHopperPlayer *craft = OBJskyHopperPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_SLAVE: {
        OBJslavePlayer *craft = OBJslavePlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_SLAVE_EP2: {
        OBJslaveEp2Player *craft = OBJslaveEp2Player::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_SNOW_SPEEDER: {
        OBJsnowSpeederPlayer *craft = OBJsnowSpeederPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_SPEEDER_BIKE: {
        LukeSpeederBikePlayer *craft = OBJspeederBikeBase__OBJlukeEndorJediRiderCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->unk_ad8(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_DANTOOINE_BIKE: {
        LukeDantooineSpeederBikePlayer *craft = OBJspeederBikeBase__OBJlukeDantooineRiderCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->unk_ad8(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_SWOOP_BIKE: {
        LukeSwoopBikePlayer *craft = OBJswoopBikeBase__RS_create(PLAYER_PRIORITY);
        craft->unk_ab8(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_TIE_FIGHTER: {
        OBJtieFighterPlayer *craft = OBJtieFighterPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_IMPERIAL_TRIPOD_GUN: {
        OBJimperialTripodGunPlayer *craft = OBJimperialTripodGunPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_TIE_VADER: {
        OBJtieVaderPlayer *craft = OBJtieVaderPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_XWING: {
        OBJxWingPlayer *craft = OBJxWingPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_YWING: {
        OBJyWingPlayer *craft = OBJyWingPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initCraft(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_DARTH_VADER: {
        OBJdarthVaderPlayer *craft = OBJdarthVaderPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_HAN_ENDOR: {
        HanEndorPlayer *craft = OBJlukePlayerBase__OBJhanEndorCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_HAN_EMPIRE: {
        HanEmpirePlayer *craft = OBJlukePlayerBase__OBJhanEmpireCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LEIA_BESPIN: {
        LeiaBespinPlayer *craft = OBJlukePlayerBase__OBJleiaBespinCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER: {
        LukeSnowSpeederPlayer *craft = OBJlukePlayerBase__OBJlukeSnowSpeederCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_DAGOBAH: {
        LukeDagobahPlayer *craft = OBJlukePlayerBase__OBJlukeDagobahCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_DANTOOINE: {
        LukeDantooinePlayer *craft = OBJlukePlayerBase__OBJlukeDantooineCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_ENDOR: {
        LukeEndorPlayer *craft = OBJlukePlayerBase__OBJlukeEndorCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI: {
        LukeEndorJediPlayer *craft = OBJlukePlayerBase__OBJlukeEndorJediCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_FARMBOY: {
        LukeFarmboyPlayer *craft = OBJlukePlayerBase__OBJlukeFarmboyCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_FARMBOY_REG_BELT: {
        LukeFarmboyRegBeltPlayer *craft = OBJlukePlayerBase__OBJlukeFarmboyRegBeltCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_JEDI: {
        LukeJediPlayer *craft = OBJlukePlayerBase__OBJlukeJediCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_PILOT: {
        LukePilotPlayer *craft = OBJlukePlayerBase__OBJlukePilotCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_RALLTIIR: {
        LukeRalltiirPlayer *craft = OBJlukePlayerBase__OBJlukeRalltiirCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER: {
        LukeStormTrooperPlayer *craft = OBJlukePlayerBase__OBJlukeStormTrooperCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER_NH: {
        LukeStormTrooperNHPlayer *craft = OBJlukePlayerBase__OBJlukeStormTrooperNHCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_LUKE_YAVIN: {
        LukeYavinPlayer *craft = OBJlukePlayerBase__OBJlukeYavinCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_TAUNTAUN: {
        OBJtaunTaunPlayer *craft = OBJtaunTaunPlayer::RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    case PLAYER::PLAYER_TYPE_WEDGE: {
        WedgePlayer *craft = OBJlukePlayerBase__OBJwedgeCharacterIK__RS_create(PLAYER_PRIORITY);
        craft->RS_initPlayer(player);
        object = craft;
        break;
    }
    }

    PLAYERinfo *info = &entries[player];
    info->RS_setObject(object);
    if (player && RS_isFirstStart(info->start)) {
        PLAYERinfo *first = RS_getInfo(player - 1);
        Transform place;

        info->RS_setRestart(first->restart_l3d_obj);
        RS_l3dGetTransform(&place, first->restart_l3d_obj);
        place.position.RS_addScaledBy(y_vector, first->object->RS_getSphere()->radius);
        info->RS_setRestartPlace(place);
    }
    count++;
    RS_healthDisplaySetModel(&health_display_switch, player);
    return object;
}

inline PlayerSavedState &RS_getSavedState(PlayerSavedState *states, int index)
{
    return states[index];
}

// Gives a player another craft. place: where he gets it, 0: where he is. He gets back what he had when he was in such a craft before,
// if forgets_state is 0.
void RS_playerManagerSwapCraft(PLAYERmanager *players, int player, int type, Transform *place, int forgets_state)
{
    PlayerSavedState state;
    int is_saved = 0;

    PLAYERinfo *current = &players->entries[player];
    if (current->player && !place)
        is_saved = current->RS_saveState(&state, 1, 1);

    PLAYERinfo *info = players->RS_getInfo(player);
    if (info && info->player)
        info->last_type = info->player->type;
    RS_removePlayer(players, player);
    RS_playerModelsLoad(player, type, 0);
    players->RS_spawnCraft(player, type);
    if (is_saved)
        players->entries[player].RS_restoreState(&state, PLAYER_STATE_PLACE | PLAYER_STATE_POSITION);

    const Transform *start = 0;
    if (place)
        start = place;
    else if (is_saved)
        start = players->entries[player].player->RS_getTransform();
    PLAYERinfo *entry = &players->entries[player];
    entry->RS_start(start);
    entry->RS_setPlace(place, 1, 1, 1);
    if (!forgets_state && RS_getSavedState(entry->states, RS_getStateType(entry->player->type)).is_saved)
        entry->RS_restoreState(&entry->states[RS_getStateType(entry->player->type)], PLAYER_STATE_WEAPONS);
    players->RS_notifyOthers(player);
}

// Stops the players with their cameras and controllers when the game is paused, and lets them go on after it.
void RS_playerManagerSetPaused(PLAYERmanager *players, int is_paused)
{
    if (is_paused ? !players->is_paused : players->is_paused) {
        rumble_manager.RS_setPaused(is_paused);
        players->is_paused = is_paused;
        RS_cameraManagerSetViewsHeld(current_camera_manager, is_paused);
        for (unsigned int i = 0; i < players->count; i++) {
            if (players->entries[i].player && !players->entries[i].is_start_shot_on) {
                if (is_paused) {
                    players->entries[i].player->RS_stopPlaying();
                } else {
                    if (RS_playerStateGet(&players->entries[i].player->player_state) == PLAYER_IN_SHOT && players->entries[i].player->shot_state == 3)
                        players->entries[i].player->RS_endCameraShot();
                    players->entries[i].player->RS_resumePlaying(0);
                }
            }
        }
    }
}

// Gives the players the craft that they were to change to in this update.
void PLAYERmanager::RS_swapWaiting()
{
    if (!is_paused && !RS_gameFlagsTest(GAME_FLAGS_STOPPED)) {
        unsigned int old_count = count;

        for (unsigned int i = 0; i < old_count; i++) {
            PLAYERinfo *info = RS_getInfo(i);

            if (info && !info->is_out && info->next_type != PLAYER::PLAYER_TYPE_COUNT
                && RS_playerStateGet(&info->player->player_state) != PLAYER_CHANGES_CRAFT) {
                // He gets off his tauntaun: he stands next to it then.
                if (info->player->type == PLAYER::PLAYER_TYPE_TAUNTAUN && info->next_type == PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER) {
                    Transform place;
                    RS_craftSelectCopyForPlayer(PLAYER::PLAYER_TYPE_TAUNTAUN, PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER, info->player->RS_getTransform(), &place);
                    info->RS_move(&place, 1, 1);
                }
                RS_playerManagerSwapCraft(this, i, info->next_type, 0, 0);
            }
        }
    }
}

// Which rumble goes with the size.
inline int RS_getShakeEffect(int size)
{
    switch (size) {
    case 0:
        return RUMBLE_CRASH_SMALL;
    case 1:
        return RUMBLE_CRASH_MEDIUM;
    case 2:
        return RUMBLE_CRASH_BIG;
    default:
        return RUMBLE_CRASH_MEDIUM;
    }
}

// Does it for one player, if he is near enough.
inline void RS_shakePlayer(PLAYERmanager *players, int player, int size, const Vec3 *place, float radius)
{
    if (place && radius >= 0.0f) {
        Vec3 way;

        way.RS_setDifference(players->entries[player].player->RS_getTransform()->position, *place);
        float distance;
        if (RS_isNear(way, zero_vector))
            distance = 0.0f;
        else
            distance = RS_vec3Length(&way);
        if (distance >= radius)
            return;
    }

    PLAYER *shaken = players->entries[player].player;
    RS_cameraViewportStartShake(current_camera_manager->viewports[shaken->RS_getCameraManager()->viewport_index], size);
    RS_rumbleStart(shaken->rumble, RS_getShakeEffect(size));
}

// Shakes the picture and the controller of one player or of all, for example at an explosion.
void RS_playerManagerShake(PLAYERmanager *players, int player, int size, const Vec3 *place, float radius)
{
    int used_size = 1;

    if (size >= 0)
        used_size = size;
    if (player < 0) {
        for (unsigned int i = 0; i < players->count; i++)
            RS_shakePlayer(players, i, used_size, place, radius);
    } else {
        RS_shakePlayer(players, player, used_size, place, radius);
    }
}

// Updates the players for one frame, and lets those start again who have been destroyed.
void PLAYERmanager::RS_update(float seconds)
{
    if (!is_paused && !RS_isNearZero(seconds) && !RS_gameFlagsTest(GAME_FLAGS_STOPPED)) {
        unsigned int i;

        time += seconds;
        RS_checkRooms();
        RS_swapWaiting();
        for (i = 0; i < count; i++) {
            PLAYERinfo *info = &entries[i];

            if (!info->is_out) {
                if (!is_paused && info->is_restart_waiting) {
                    if (RS_playerStateGet(&info->player->player_state) == PLAYER_FALLS || RS_playerStateGet(&info->player->player_state) == PLAYER_IS_DESTROYED) {
                        info->player->RS_endDeath();
                        info->RS_updateDestroyed();
                    } else {
                        PlayerSavedState state;
                        info->RS_saveState(&state, 1, 1);
                        info->RS_restart(info->restart_shows_start, 0, 0);
                        info->RS_restoreState(&state, PLAYER_STATE_WEAPONS);
                    }
                }
                info->RS_updateDestroyed();
                info->player->RS_syncHealth();
            }
        }
        RS_objectUpdateAllOfType(GRP_PLAYER, seconds);
        for (i = 0; i < count; i++) {
            PLAYERinfo *info = &entries[i];

            if (!info->is_out && info->object->added_frame != frame_number) {
                frame_seconds = seconds;
                info->object->RS_update();
                info->object->RS_applyTransform();
            }
        }
        RS_objectUpdateAllOfType(GRP_COCKPIT, seconds);
    }
}

// Destroys a player who has left the rooms of a level that has some.
void PLAYERmanager::RS_checkRooms()
{
    if (!(flags & PLAYERS_MAY_LEAVE_ROOMS) && !is_paused && !RS_gameFlagsTest(GAME_FLAGS_STOPPED) && !RS_pauseIsOpenOrOpening() && current_portals) {
        for (unsigned int i = 0; i < count; i++) {
            if (entries[i].player) {
                switch (RS_playerStateGet(&entries[i].player->player_state)) {
                case PLAYER_PLAYS:
                case PLAYER_FALLS:
                    if (entries[i].object->rooms.count == 0)
                        entries[i].player->RS_playerHandleMessage(0, 3, 1);
                    break;
                }
            }
        }
    }
}

// Sets where a player starts. He starts there again too when he was destroyed, until something else is set.
void PLAYERinfo::RS_setStart(L3DplayerStart *new_start)
{
    start = new_start;
    RS_setRestart(new_start);
}

// Forgets what is kept of a player for each type of craft.
void PLAYERinfo::RS_resetStates()
{
    for (unsigned int type = 0; type < PLAYER::PLAYER_TYPE_COUNT; type++)
        states[type].RS_reset();
}

// Puts a player to another place while he plays.
void PLAYERinfo::RS_moveTo(const Transform *place, int keeps_parts, int on_ground)
{
    RS_move(place, keeps_parts, on_ground);
}

// Makes the settings of all craft and characters, then the object that keeps the players.
void RS_playerManagerCreate(int player_count, int keeps_records)
{
    RS_playerConfigsCreate(&player_configs);
    RS_playerConfigCopyNames();
    if (!keeps_records)
        RS_playerForgetStates(1);
    player_manager = new PLAYERmanager(player_count);
}

// Removes the object that keeps the players, and the settings of all craft and characters with their names.
void RS_playerManagerFree()
{
    delete player_manager;
    player_manager = 0;
    if (player_config_names) {
        for (unsigned int type = 0; type < PLAYER::PLAYER_TYPE_COUNT; type++)
            RS_memFree(player_config_names[type]);
        RS_memFree(player_config_names);
        player_config_names = 0;
    }
    RS_playerConfigsFree(&player_configs);
}

// Gives what the players of the next level start with its usual values.
void RS_playerResetStartSettings()
{
    player_manager_start_flags = 0;
    for (unsigned int player = 0; player < 2; player++) {
        RS_playerSetConfig(player, PLAYER::PLAYER_TYPE_COUNT, 1);
        RS_playerSetDefaultSide(player, SIDE_REBEL);
        RS_playerSetUnusedValue(player, 0);
        RS_playerSetStartWeapons(player, default_start_weapons);
        player_lock_settings[player] = -1;
        player_has_r2_unit[player] = -1;
        player_health_shares[player] = 1.0f;
        player_grenade_counts[player] = -1;
    }
}

PLAYERmanager::PLAYERmanager(int player_count) : player_count(player_count), watched_l3d_objects(0), tables(2)
{
    RS_init();
}

// Destructor of what has the players: removes them first.
PLAYERmanager::~PLAYERmanager()
{
    RS_removePlayers();
}

// Gives the object that keeps the players its first values.
void PLAYERmanager::RS_init()
{
    is_paused = 0;
    areas.are_set = 0;
    start = 0;
    RS_resetPlayers();
    RS_rumbleManagerInit(&rumble_manager);
    turnback_model = 0;
    turnback_clip = 0;
    flags = player_manager_start_flags;
    RS_loadTurnback();
    time = 0.0f;
    RS_loadDamageScales();
}

// Forgets the players.
void PLAYERmanager::RS_resetPlayers()
{
    count = 0;
    for (unsigned int i = 0; i < 2; i++)
        entries[i].RS_reset();
}

// At the start of a level: finds the places where the players start, and the areas that they have to stay in.
void PLAYERmanager::RS_findStarts(int new_flags)
{
    flags |= new_flags;
    for (unsigned int i = 0; i < 2; i++) {
        PLAYERinfo *info = &entries[i];
        info->start = RS_playerFindStart(i);
        info->RS_setRestart(info->start);
    }
    RS_setAreas();
    RS_l3dArrayClear(&watched_l3d_objects);
}

// Loads the animation that moves a craft while it turns back at the edge of the level.
void PLAYERmanager::RS_loadTurnback()
{
    RS_makeTurnback(this);
}

// Removes all players, and the animation for turning back.
void PLAYERmanager::RS_removePlayers()
{
    unsigned int old_count = count;
    for (unsigned int i = 0; i < old_count; i++) {
        if (entries[i].player)
            RS_removePlayer(i);
    }
    if (turnback_model)
        RS_modelInstanceRemove(turnback_model);
    turnback_model = 0;
    turnback_clip = 0;
    RS_rumbleManagerSwitchOff(&rumble_manager);
}

// Forgets what is kept of the players for the next part of a level, and if forgets_types is set also what they were.
void RS_playerForgetStates(int forgets_types)
{
    for (unsigned int player = 0; player < 2; player++) {
        saved_player_states[player].RS_reset();
        if (forgets_types)
            saved_player_types[player] = PLAYER::PLAYER_TYPE_COUNT;
    }
}

// Sets what a player starts as. keeps_last: but if he comes from another part of the level, he stays what he was there.
void RS_playerSetConfig(int player, int type, int keeps_last)
{
    player_start_types[player] = type;
    player_keeps_last_type[player] = keeps_last;
}

// Sets the side that a player is on if the level data does not say it.
void RS_playerSetDefaultSide(int player, int side)
{
    player_default_sides[player] = side;
}

// UNUSED: nothing reads this number.
void RS_playerSetUnusedValue(int player, int value)
{
    unused_player_values[player] = value;
}

int RS_playerGetStartType(int player)
{
    return player_start_types[player];
}

// Gives the side that a player is on, from the level data of the place where he starts.
int PLAYERmanager::RS_getSide(int player)
{
    switch (RS_playerGetAiModePart(player)->side) {
    case L3D_SIDE_IMPERIAL:
        return SIDE_IMPERIAL;
    case L3D_SIDE_REBEL:
        return SIDE_REBEL;
    case L3D_SIDE_NEUTRAL:
        return SIDE_NEUTRAL;
    case L3D_SIDE_TEAM_1:
        return SIDE_TEAM_1;
    case L3D_SIDE_TEAM_2:
        return SIDE_TEAM_2;
    case L3D_SIDE_TEAM_3:
        return SIDE_TEAM_3;
    case L3D_SIDE_TEAM_4:
        return SIDE_TEAM_4;
    case L3D_SIDE_8:
        return SIDE_8;
    default:
        return player_default_sides[player];
    }
}

// Gives the AI mode of a player from the level data of the place where he starts, as RS_objectSetAiMode wants it. 0: the data has none.
int PLAYERmanager::RS_getAiMode(int player)
{
    // The same numbers as in RS_simpleObjectInit.
    switch (RS_playerGetAiModePart(player)->mode) {
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 8;
    case 6:
        return 9;
    case 7:
        return 10;
    case 8:
        return 11;
    case 9:
        return 12;
    default:
        return 0;
    }
}

// Gives the object type for the color that the radar shows a player in, from the level data of the place where he starts, or -1.
int PLAYERmanager::RS_getRadarType(int player)
{
    switch (RS_playerGetAiModePart(player)->radar_color) {
    case L3D_RADAR_RED:
        return GRP_RADAR_RED;
    case L3D_RADAR_GREEN:
        return GRP_RADAR_GREEN;
    case L3D_RADAR_BLUE:
        return GRP_RADAR_BLUE;
    case L3D_RADAR_SPECIAL:
        return GRP_RADAR_SPECIAL;
    default:
        return -1;
    }
}

// Sets the weapons that a player on foot starts with. The list ends with ACTOR_NO_WEAPON.
void RS_playerSetStartWeapons(int player, const OBJcharacterWeapon::WEAPON_TYPE *weapon_types)
{
    unsigned int i;

    for (i = 0; (int)weapon_types[i] != ACTOR_NO_WEAPON; i++)
        player_start_weapons[player][i] = weapon_types[i];
    player_start_weapons[player][i] = (OBJcharacterWeapon::WEAPON_TYPE)ACTOR_NO_WEAPON;
}

// Whether a place is outside of the area that the players may fly in. How high it is counts only in some levels.
int PLAYERmanager::RS_isOutOfArea(const Vec3 *place)
{
    if (!RS_hasFlag(PLAYERS_WITHOUT_GROUND) || RS_hasFlag(PLAYERS_FLAT_BORDER)) {
        const BoundingBox &box = areas.area;

        if (place->u.values[0] > box.minimum.u.values[0] && place->u.values[0] < box.maximum.u.values[0]
            && place->u.values[2] > box.minimum.u.values[2] && place->u.values[2] < box.maximum.u.values[2])
            return 0;
        return 1;
    }
    return !RS_pointInBox(place, &areas.area);
}

// Whether a place is outside of the outer area, at whose edge a craft turns back. How high it is counts only in some levels.
int PLAYERmanager::RS_isOutOfOuterArea(const Vec3 *place)
{
    if (!RS_hasFlag(PLAYERS_WITHOUT_GROUND) || RS_hasFlag(PLAYERS_FLAT_BORDER)) {
        const BoundingBox &box = areas.outer_area;

        if (place->u.values[0] > box.minimum.u.values[0] && place->u.values[0] < box.maximum.u.values[0]
            && place->u.values[2] > box.minimum.u.values[2] && place->u.values[2] < box.maximum.u.values[2])
            return 0;
        return 1;
    }
    return !RS_pointInBox(place, &areas.outer_area);
}

void PLAYERmanager::RS_getOuterAreaCenter(Vec3 *result)
{
    const Vec3 &minimum = areas.outer_area.minimum;
    const Vec3 &maximum = areas.outer_area.maximum;

    result->u.values[0] = minimum.u.values[0] + (maximum.u.values[0] - minimum.u.values[0]) * 0.5f;
    result->u.values[1] = minimum.u.values[1] + (maximum.u.values[1] - minimum.u.values[1]) * 0.5f;
    result->u.values[2] = minimum.u.values[2] + (maximum.u.values[2] - minimum.u.values[2]) * 0.5f;
}

L3DplayerStart *RS_findPlayerStartPosition()
{
    return RS_findFirstStart();
}

void PLAYERmanager::RS_removePlayer(int player)
{
    ::RS_removePlayer(this, player);
}

// Makes what each player starts as, and the parts of the screen that show it.
void PLAYERmanager::RS_spawnAll()
{
    int first_type = RS_playerGetCraftType(0);
    int second_type;
    if (count == 1)
        second_type = PLAYER::PLAYER_TYPE_COUNT;
    else
        second_type = RS_playerGetCraftType(1);

    RS_playerModelsLoadBoth(first_type, second_type);
    RS_cameraManagerForgetViewports(current_camera_manager);
    for (unsigned int player = 0; player < player_count; player++) {
        RS_cameraManagerAddViewport(current_camera_manager, RS_viewGet(player)->camera);
        RS_spawnCraft(player, RS_playerGetCraftType(player));
    }
}

// Lets all players come into the level.
void PLAYERmanager::RS_startAll()
{
    for (unsigned int i = 0; i < count; i++)
        entries[i].RS_start(0);
    RS_restoreStates();
}

// Puts all players to a place, or if that is 0 to where they start again. resets_restart: that is where they started first.
void PLAYERmanager::RS_placeAll(const Transform *place, int resets_restart)
{
    for (unsigned int i = 0; i < count; i++) {
        if (resets_restart) {
            PLAYERinfo *info = &entries[i];
            info->RS_setRestart(info->start);
        }
        entries[i].RS_setPlace(place, 1, 1, 1);
    }
}

// Puts a player to another place while he plays.
void RS_playerManagerMovePlayer(PLAYERmanager *players, int player, Transform *place, int keeps_parts, int on_ground)
{
    PLAYERinfo *info = &players->entries[player];
    info->RS_move(place, keeps_parts, on_ground);
}

int PLAYERmanager::RS_isPlayer(int handle)
{
    if (handle == -1)
        return 0;
    for (unsigned int i = 0; i < count; i++) {
        if (handle == entries[i].object->handle)
            return 1;
    }
    return 0;
}

// Gives the number of the player who controls this object, or -1.
int RS_playerManagerFindPlayerOfObject(PLAYERmanager *manager, int handle)
{
    if (handle == -1)
        return -1;
    for (unsigned int i = 0; i < manager->count; i++) {
        if (handle == manager->entries[i].object->handle)
            return manager->entries[i].player->player;
    }
    return -1;
}

// UNUSED: nothing reads this number.
void PLAYERmanager::RS_setUnusedValue(int player, int value)
{
    unused_player_values[player] = value;
}

// Updates the controls of both players and the controllers for one frame.
void PLAYERmanager::RS_playerManagerUpdateInput(float seconds)
{
    for (unsigned int player = 0; player < 2; player++)
        RS_playerInputGet(player)->RS_update(seconds);
    RS_rumbleManagerUpdate(&rumble_manager, seconds);
}

// Gives the matrix of a craft that turns back at the edge of the level, from the animation craftTurnback.
void PLAYERmanager::RS_getTurnback(float part, Matrix34 result, const Transform *start, int node)
{
    if (!turnback_model)
        RS_makeTurnback(this);
    RS_modelInstanceSetTrackFrame(turnback_model, 0, (turnback_range.last_frame - turnback_range.first_frame) * part);
    RS_modelInstanceUpdatePose(turnback_model);

    Transform none;
    const Transform *from;
    if (start) {
        from = start;
    } else {
        RS_transformReset(&none);
        from = &none;
    }
    int from_node = 0;
    if (node != -1)
        from_node = node;
    Transform place;
    RS_modelGetNodeTransform(&place, turnback_model, from, from_node);
    Mtx43ToMtxScaled(&place, result);
}

// Tells the other players that this one has another craft now.
void PLAYERmanager::RS_notifyOthers(int player)
{
    for (unsigned int i = 0; i < count; i++) {
        if (i != player && entries[i].player)
            entries[i].player->RS_joinPlayer(player);
    }
}

// Sets the buttons of a player that count as up. The hangar does that with A and B.
void PLAYERmanager::RS_playerManagerSetIgnoredButtons(int player, int buttons)
{
    entries[player].player->RS_getInput()->ignored_buttons = buttons;
}

// Fades the picture of the first player to a color and back. BUG: the number of the player is not used, so in a game for two the second one never
// gets it.
void PLAYERmanager::RS_playerManagerFadePicture(int, float out_time, float wait_time, float in_time)
{
    if (entries[0].player)
        RS_cameraViewportStartFade(current_camera_manager->viewports[entries[0].player->RS_getCameraManager()->viewport_index], out_time, wait_time, in_time);
}

// Moves the cameras of all players by their offset, while the game goes on.
void PLAYERmanager::RS_updateCameraOffsets()
{
    if (!is_paused && !RS_gameFlagsTest(GAME_FLAGS_STOPPED) && !RS_pauseIsOpenOrOpening()) {
        for (unsigned int i = 0; i < count; i++) {
            if (entries[i].player)
                entries[i].player->RS_updateCameraOffset();
        }
    }
}

// Reads from the registry how much damage players do to each other, and sets what a health pack gives.
void PLAYERmanager::RS_loadDamageScales()
{
    player_laser_damage_scale = 3.0f;
    health_pack_share = 0.33f;

    RegistryKey *key = RS_regFind(level_registry, "Player_Damage");
    if (key)
        RS_regGetFloat(key, "playerToPlayerLaserDamageScale", &player_laser_damage_scale);
}

// Destructor of what is known about a player: gives everything its first values once more.
PLAYERinfo::~PLAYERinfo()
{
    RS_init();
}

// Gives all that is known about a player its first values.
void PLAYERinfo::RS_init()
{
    RS_reset();
}

// Empties a list of models, and keeps its memory.
void RS_l3dArrayClear(Array<L3Dobject *> *l3d_objects)
{
    l3d_objects->count = 0;
}
