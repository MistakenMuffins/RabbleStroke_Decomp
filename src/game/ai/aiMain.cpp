#include "ai/homing.h"
#include "ai/turret.h"
#include "characters/character.h"
#include "globals.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/multiplayer.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/input.h"
#include "player/player.h"

// What is new about a player in this frame, for the computer-controlled objects: whether he has just pressed BUTTON_L, and nobody follows him yet. Then
// what his wingmen do about him.
void RS_aiPlayerInfoUpdate(AIplayerInfo *info)
{
    PLAYER *player = player_manager->RS_getPlayer(info->player);
    info->has_pressed = 0;
    if (player) {
        if (player->RS_getInput()->RS_getButton(BUTTON_L) != 0.0f) {
            if (!info->is_pressed)
                info->has_pressed = 1;
            info->is_pressed = 1;
        } else
            info->is_pressed = 0;
    }
    info->is_followed = 0;
    for (int i = 0; i < 3; i++)
        info->chaser_counts[i] = 0;
    if (current_game->has_no_landscape)
        RS_wingmenFireAndCover(info);
    else
        RS_wingmenShareOutPlaces(info);
}

// What the wingmen of a player do in a frame: now and then, and sooner while he uses the second trigger, they look for an enemy in
// front of him, and fire if there is one. Then RS_wingmenUpdateCover decides whether one of them covers him.
void RS_wingmenFireAndCover(AIplayerInfo *info)
{
    PLAYERinfo *player_info = player_manager->RS_getInfo(info->player);
    PLAYER *player = player_info->player;
    if (!player)
        return;
    R3Object *object = player_info->object;

    int i;
    float burst_gap = 1.0f;
    for (i = 0; i < 2; i++) {
        if (info->wingmen[i]) {
            AIfire *weapon = info->wingmen[i]->RS_getMainWeapon();
            if (weapon)
                burst_gap = weapon->burst_gap;
        }
    }
    if (!object || !info->wingman_count)
        return;

    if (info->unk_1f == 7) {
        if (player->RS_getInput()->RS_getSecondTrigger() != 0.0f) {
            if (info->target_time > burst_gap * 0.5f)
                info->target_time = burst_gap * 0.5f;
        }
        info->target_time -= frame_seconds;
        if (info->target_time <= 0.0f) {
            info->target_time = burst_gap;

            const Transform *transform = &object->transform;
            Vec3 line;
            int imperial_types[4] = { GRP_AI_IMPERIAL_CRAFTS, GRP_AI_IMPERIAL_GROUND, GRP_AI_IMPERIAL_INSTALLATIONS, OBJECT_TYPE_COUNT };
            int rebel_types[4] = { GRP_AI_REBEL_CRAFTS, GRP_AI_REBEL_GROUND, GRP_AI_REBEL_INSTALLATIONS, OBJECT_TYPE_COUNT };
            ConeSearch cone;
            int team_1_types[1] = { OBJECT_TYPE_COUNT };
            int team_2_types[1] = { OBJECT_TYPE_COUNT };
            int team_3_types[1] = { OBJECT_TYPE_COUNT };
            int team_4_types[1] = { OBJECT_TYPE_COUNT };
            line.RS_setScaled(object->transform.rotation[2], 1500.0f);
            cone.flags = SEARCH_CONE;
            cone.min_distance = 0.0f;
            cone.max_cosine = 1.0f;
            cone.min_cosine = 0.95f;
            const int *types;
            if (object->affiliation == SIDE_IMPERIAL)
                types = rebel_types;
            else if (object->affiliation == SIDE_REBEL)
                types = imperial_types;
            else if (object->affiliation == SIDE_TEAM_1) // nothing is found for the teams: their lists are empty
                types = team_1_types;
            else if (object->affiliation == SIDE_TEAM_2)
                types = team_2_types;
            else if (object->affiliation == SIDE_TEAM_3)
                types = team_3_types;
            else
                types = team_4_types;
            int handle;
            if (RS_objectFindInShape(&handle, 1, transform, &line, &cone, types)) {
                for (i = 0; i < 2; i++) {
                    if (info->wingmen[i]) {
                        AIfire *weapon = info->wingmen[i]->RS_getMainWeapon();
                        if (weapon) {
                            weapon->wait_time = 0.0f;
                            weapon->shot_count = 1;
                        }
                    }
                }
                info->target_handle = handle;
            } else
                info->target_handle = NO_HANDLE;
        }
        RS_wingmenUpdateCover(info);
    } else if (info->cover_step != WINGMEN_REST) {
        info->cover_step = WINGMEN_WATCH;
        info->cover_time = 0.0f;
    }
}

// Decides, for one frame, whether one of a player's wingmen covers him: he falls back behind an enemy who has followed the player for half a
// second, and comes back when nobody has been behind the player for three seconds. In three of ten cases they let him down, for five seconds.
void RS_wingmenUpdateCover(AIplayerInfo *info)
{
    AIMOVE *wingman = info->wingmen[0];
    if (!wingman)
        wingman = info->wingmen[1];
    if (!wingman || !wingman->free_roaming)
        return;

    switch (info->cover_step) {
    case WINGMEN_COVER:
        wingman = info->wingmen[info->cover_wingman];
        if (!wingman) {
            info->cover_step = WINGMEN_WATCH;
            break;
        }
        if (!RS_isEnemyBehindPlayer(info)) {
            info->cover_time += frame_seconds;
            if (info->cover_time > 3.0f) {
                AIMOVEfreeRoaming *roaming = wingman->free_roaming;
                if (roaming->state == ROAMING_WINGMAN) {
                    roaming->state_data.wingman.is_covering = 0;
                    info->cover_step = WINGMEN_WATCH;
                    info->cover_time = 0.0f;
                }
            }
        } else
            info->cover_time = 0.0f;
        break;
    case WINGMEN_WATCH:
        if (RS_isEnemyBehindPlayer(info)) {
            info->cover_time += frame_seconds;
            if (info->cover_time > 0.5f) {
                if ((RS_randInt() & 0xff) < 178) {
                    info->cover_step = WINGMEN_COVER;
                    info->cover_time = 0.0f;
                    AIMOVE *cover;
                    if (info->wingman_count == 2) {
                        info->cover_wingman = RS_randIntMax(1);
                        cover = info->wingmen[info->cover_wingman];
                    } else if (info->wingmen[0]) {
                        info->cover_wingman = 0;
                        cover = info->wingmen[0];
                    } else {
                        info->cover_wingman = 1;
                        cover = info->wingmen[1];
                    }
                    AIMOVEfreeRoaming *roaming = cover->free_roaming;
                    if (roaming->state == ROAMING_WINGMAN)
                        roaming->state_data.wingman.is_covering = 1;
                } else {
                    info->cover_step = WINGMEN_REST;
                    info->cover_time = 0.0f;
                }
            }
        } else
            info->cover_time = 0.0f;
        break;
    case WINGMEN_REST:
    default:
        info->cover_time += frame_seconds;
        if (info->cover_time > 5.0f) {
            info->cover_step = WINGMEN_WATCH;
            info->cover_time = 0.0f;
        }
        break;
    }
}

// Whether an enemy is right behind the player: in a narrow cone, 100 long, that opens to the back. It only knows the craft of the type GRP_CHASE_CAM, and
// says no for a player on the side of the Empire.
int RS_isEnemyBehindPlayer(AIplayerInfo *info)
{
    int types[2] = { GRP_CHASE_CAM, OBJECT_TYPE_COUNT };
    R3Object *object = player_manager->RS_getObject(info->player);
    if (!object || object->affiliation == SIDE_IMPERIAL)
        return 0;
    Vec3 line;
    line.RS_setScaled(object->transform.rotation[2], -100.0f);
    ConeSearch cone;
    cone.flags = SEARCH_CONE;
    cone.min_distance = 0.0f;
    cone.max_cosine = 1.0f;
    cone.min_cosine = 0.9f;
    int handle;
    int count = RS_objectFindInShape(&handle, 1, &object->transform, &line, &cone, types);
    if (count) {
        R3Object *found = RS_handleToObject(handle);
        if (found) {
            if (found->affiliation == object->affiliation)
                return 0;
            return 1;
        }
    }
    return count ? 1 : 0;
}

// Shares out the two places next to a player between his companions, in each frame: the one that is nearest to one of the places takes it, and
// the other one gets the other place.
void RS_wingmenShareOutPlaces(AIplayerInfo *info)
{
    if (!player_manager->RS_getPlayer(info->player))
        return;

    AIbot *companions[2];
    int count = 0;
    int i;
    for (i = 0; i < 2; i++) {
        if (info->wingmen[i]) {
            AIbot *bot = info->wingmen[i]->bot;
            if (bot && bot->state == BOT_FOLLOW_PLAYER)
                companions[count++] = bot;
        }
    }

    if (count == 1) {
        float distances[2];
        RS_botGetCompanionDistances(companions[0], distances);
        RS_botSetCompanionSide(companions[0], distances[0] > distances[1]);
    } else if (count == 2) {
        float distances[4]; // two for each
        RS_botGetCompanionDistances(companions[0], &distances[0]);
        RS_botGetCompanionDistances(companions[1], &distances[2]);
        unsigned char nearest = 0;
        float nearest_distance = distances[0];
        for (i = 0; i < 4; i++) {
            if (distances[i] < nearest_distance) {
                nearest_distance = distances[i];
                nearest = i;
            }
        }
        if (nearest < 2) {
            RS_botSetCompanionSide(companions[0], nearest);
            RS_botSetCompanionSide(companions[1], nearest ^ 1);
        } else {
            nearest -= 2;
            RS_botSetCompanionSide(companions[1], nearest);
            RS_botSetCompanionSide(companions[0], nearest ^ 1);
        }
    }
}

// Makes an object a wingman of a player: it gets what controls a roaming object, a place next to the player, and is put there. The first one flies on his
// right, the second one on his left (x goes to the left). If he has two already it gets no place and is not counted.
void RS_wingmanInit(AIplayerInfo *info, AIMOVE *move)
{
    move->control = 1;
    if (!move->free_roaming)
        move->free_roaming = new AIMOVEfreeRoaming(move);
    AIMOVEfreeRoaming *roaming = move->free_roaming;
    roaming->turn_speed = 1.7f * 0.017453292f;
    roaming->lean = 1.0f;
    roaming->low_speed = 40.0f;
    roaming->high_speed = 100.0f;
    roaming->speed = 80.0f;
    roaming->acceleration = 3.0f;
    roaming->flags |= ROAMING_AVOIDS_OBSTACLES;
    if (!roaming->wingman)
        roaming->wingman = new RoamingWingman;
    RoamingWingman *wingman = roaming->wingman;
    wingman->player = info->player;
    wingman->ahead_change = wingman->height_change = wingman->side_factor = 0.0f;
    RS_roamChangeState(roaming, ROAMING_WINGMAN);

    float side;
    int type = player_manager->RS_getPlayer(wingman->player)->type;
    if (type == PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE)
        side = 50.0f;
    else if (type == PLAYER::PLAYER_TYPE_AWING)
        side = 11.0f;
    else if (type == PLAYER::PLAYER_TYPE_SNOW_SPEEDER)
        side = 9.0f;
    else
        side = 18.0f;
    float ahead = 52.0f;
    float height = 0.0f;
    if (!info->wingmen[0]) {
        wingman->place.u.values[1] = height;
        wingman->place.u.values[0] = -side;
        wingman->place.u.values[2] = ahead;
        info->wingmen[0] = move;
    } else if (!info->wingmen[1]) {
        wingman->place.u.values[0] = side;
        wingman->place.u.values[1] = height;
        wingman->place.u.values[2] = ahead;
        info->wingmen[1] = move;
    } else {
        return;
    }

    R3Object *player = player_manager->RS_getObject(wingman->player);
    R3Object *object = move->object;
    Transform &transform = object->RS_changeTransform();
    const Transform &player_transform = player->transform;
    transform.position = player_transform.position;
    transform.rotation[2] = player_transform.rotation[2];
    transform.rotation[1] = player_transform.rotation[1];
    transform.rotation[0] = player_transform.rotation[0];
    // It starts 60 behind its place.
    transform.position.RS_setBehind(transform.position, transform.rotation[2], 60.0f);
    Matrix34 matrix;
    Mtx43ToMtxScaled(&transform, matrix);
    matrix[0][3] = 0.0f;
    matrix[1][3] = 0.0f;
    matrix[2][3] = 0.0f;
    Vec3 offset;
    PSMTXMultVec(&offset, matrix, &wingman->place);
    transform.position.RS_add(offset);
    object->RS_applyTransform();
    RS_objectAddType(object, GRP_WINGMEN);
    info->wingman_count++;
    info->wingman_l3d_obj = move->l3d_obj;
}

// Replaces one of a player's wingmen by a new one, made from other level data, which starts right where the old one was.
void RS_wingmanReplace(AIplayerInfo *info, int l3d_handle, int wingman)
{
    L3Dobject *l3d_obj = RS_l3dObjectFromHandle(l3d_handle);
    if (!l3d_obj)
        return;
    AIMOVE *move = info->wingmen[wingman];
    if (!move)
        return;
    R3Object *object = move->object;
    if (!object)
        return;
    Transform transform = object->transform;
    RS_objectRemove(object);
    int handle = RS_objectCreateFromRecord(l3d_obj);
    if (handle == NO_HANDLE)
        return;
    object = static_cast<R3Object *>(RS_handleResolve(handle));
    object->RS_changeTransform() = transform;
    object->RS_applyTransform();
}

// The first values of what is known about a player, and which waypoints are near him.
inline void AIplayerInfo::RS_init(unsigned char number)
{
    int i;

    player = number;
    has_pressed = 0;
    is_pressed = 0;
    is_followed = 0;
    for (i = 0; i < 3; i++)
        chaser_counts[i] = 0;
    target_time = 0.0f;
    cover_time = 0.0f;
    for (i = 0; i < 2; i++)
        wingmen[i] = 0;
    wingman_count = 0;
    cover_step = WINGMEN_REST;
    unk_1f = 7;
    target_handle = NO_HANDLE;
    attacker_count = 0;
    rammer_handle = NO_HANDLE;
    wingman_l3d_obj = 0;
    craft_select = 0;
    RS_aiPlayerInfoFindWaypoints(this);
}

// Sets up what all computer-controlled objects share when a level starts: the flat grounds for small figures, what they know about each player,
// how many of them do something at a time, and the list of the things in the level that run a script in every frame.
void RS_aiSharedInit(AIshared *shared)
{
    int i;

    shared->next_update = 0;
    shared->max_figure_count = 40;
    shared->view_right_x = 1.0f;
    shared->time = 0.0f;
    shared->view_right_z = 0.0f;
    shared->unk_c = 0.0f;
    shared->update_time = 1.0f / game_frame_rate;
    shared->round_time = 1.0 / game_frame_rate;

    int plane_count = current_game->bloke_plane_count;
    shared->bloke_planes = plane_count ? (BlokePlane *)RS_memAlloc(plane_count * sizeof(BlokePlane), 0) : 0;
    for (i = 0; i < current_game->bloke_plane_count; i++) {
        shared->bloke_planes[i].normal = y_vector;
        shared->bloke_planes[i].position = zero_vector;
        shared->bloke_planes[i].object_handle = NO_HANDLE;
    }

    int player_count = player_manager->RS_getCount();
    for (i = 0; i < player_count; i++) {
        shared->players[i] = new AIplayerInfo;
        shared->players[i]->RS_init(i);
    }
    for (; i < 2; i++)
        shared->players[i] = 0;

    int view_count = RS_viewGetCount();
    if (current_game->has_no_landscape) {
        shared->picture_scale = 0.37f;
        shared->picture_max_distance_squared = 3000.0f * 3000.0f;
        if (view_count == 1)
            shared->RS_setDistances(120.0f, 30.0f);
        else
            shared->RS_setDistances(50.0f, 15.0f);
    } else {
        shared->picture_scale = 0.37f * 0.65f;
        shared->picture_max_distance_squared = 1000.0f * 1000.0f;
        // The same with one player and with two.
        if (view_count == 1)
            shared->RS_setDistances(110.0f, 25.0f);
        else
            shared->RS_setDistances(110.0f, 25.0f);

        // The computer-controlled objects don't walk through the camera.
        RS_collisionBlockerInit(OBJaiCollisionBlocker::RS_create(GRP_LASER_ION));
    }

    shared->player_choice = 0;
    shared->object_at_player = NO_HANDLE;
    shared->player_time = 0.0f;
    shared->grenade_wait = bot_grenade_gap;
    shared->chaser_gap = 0.0f;
    shared->move_limits.distance = 500.0f;
    shared->move_limits.max_count = 10;
    shared->move_limits.time = 1;
    shared->move_timer = 0.0f;
    shared->move_count = 0;
    shared->unk_6c = 0;
    shared->max_dead_count = 20;
    shared->dead_characters = 0;

    // Without has_no_landscape each object looks twice in a second whether it flies into something.
    if (current_game->has_no_landscape)
        shared->crash_turn_count = 4;
    else
        shared->crash_turn_count = (unsigned char)(game_frame_rate * 0.5f);
    shared->crash_turn = 0;
    shared->next_crash_turn = 0;
    shared->crash_turn_time = (float)shared->crash_turn_count / game_frame_rate;
    shared->crash_turn_timer = 0.0f;

    shared->enemy_behind_gap = 1.0f;
    shared->enemy_behind_extra_gap = 3.0f;
    shared->enemy_behind_wait = 1.0f;
    shared->enemy_behind_chance = 0;
    shared->enemy_behind_turns_fast = 1;
    shared->is_enemy_behind_wanted = 0;
    shared->is_enemy_behind = 0;
    shared->goal_waypoint = NO_WAYPOINT;
    shared->is_cutscene = 0;

    shared->frame_scripts = 0;
    shared->frame_script_count = 0;
    int handle;
    for (handle = RS_l3dFindByClass(L3D_CLASS_FRAME_SCRIPT, 0); handle != 0xffff; handle = RS_l3dFindByClass(L3D_CLASS_FRAME_SCRIPT, handle))
        shared->frame_script_count++;
    if (shared->frame_script_count) {
        shared->frame_scripts = (LevelScript *)RS_memAlloc(shared->frame_script_count * sizeof(LevelScript), 0);
        handle = RS_l3dFindByClass(L3D_CLASS_FRAME_SCRIPT, 0);
        for (int j = 0; j < shared->frame_script_count; j++) {
            L3Dobject *l3d_obj = RS_l3dFromHandle(handle);
            LevelScript *scripts = shared->frame_scripts;
            scripts[j].l3d_obj = static_cast<L3DframeScript *>(l3d_obj);
            scripts[j].is_on = 0;
            handle = RS_l3dFindByClass(L3D_CLASS_FRAME_SCRIPT, handle);
        }
    }
}

// Updates what all computer-controlled objects share, once in each frame: what is new about the players, whose turn it is, the timers, and the scripts of
// the level that run all the time.
void RS_aiSharedUpdate(AIshared *shared, float seconds)
{
    int i;
    for (i = 0; i < 2; i++) {
        if (shared->players[i])
            RS_aiPlayerInfoUpdate(shared->players[i]);
    }
    shared->player_time -= seconds;
    if (shared->player_time <= 0.0f) {
        shared->player_time = 0.5f;
        for (i = 0; i < 2; i++) {
            if (shared->players[i])
                RS_aiPlayerInfoUpdateEveryHalfSecond(shared->players[i]);
        }
    }
    if (shared->bots_miss_frames)
        shared->bots_miss_frames--;

    // So many objects have their turn that a round takes half a second.
    if (!shared->next_update) {
        shared->next_update = first_ai_move;
        shared->update_time = shared->round_time;
        shared->round_time = 0.0f;
    }
    if (shared->next_update) {
        int all = ai_move_count;
        int count = (int)(all * frame_seconds * 2.0f) + 1;
        for (i = 0; i < count; i++) {
            shared->next_update->RS_updateInTurn(shared->update_time);
            shared->next_update = shared->next_update->next;
            if (!shared->next_update)
                break;
        }
        shared->round_time += frame_seconds;
    }

    RS_botsUpdateWarnedTime(seconds);
    RS_attackWaveUpdateAll(seconds);
    if (shared->grenade_wait != 0.0f) {
        shared->grenade_wait -= seconds;
        if (shared->grenade_wait < 0.0f)
            shared->grenade_wait = 0.0f;
    }
    if (shared->move_count != 0.0f) {
        shared->move_timer += frame_seconds;
        if (shared->move_timer >= shared->move_limits.time) {
            shared->move_timer = 0.0f;
            shared->move_count = 0;
        }
    } else
        shared->move_timer = 0.0f;

    if (shared->enemy_behind_chance) {
        if (!shared->is_enemy_behind_wanted && !shared->is_enemy_behind) {
            PLAYER *player = player_manager->RS_getPlayer(0);
            if (player && !player->RS_getCameraManager()->RS_isInCockpitView()) {
                shared->enemy_behind_wait -= frame_seconds;
                if (shared->enemy_behind_wait <= 0.0f) {
                    shared->enemy_behind_wait = shared->enemy_behind_gap + RS_randFloatMax(shared->enemy_behind_extra_gap);
                    if (RS_randIntMax(100) <= shared->enemy_behind_chance)
                        shared->is_enemy_behind_wanted = 1;
                }
            }
        }
        if (shared->players[0])
            shared->is_enemy_behind = RS_isEnemyBehindPlayer(shared->players[0]);
    }

    // When too many dead characters are in view the first ones are taken out of the list, and what a hit has pushed them with ends.
    int count = 0;
    CharacterBlock *block;
    CharacterBlock *next;
    for (block = shared->dead_characters; block; block = next) {
        next = block->next;
        for (int j = 0; j < CHARACTERS_IN_BLOCK; j++) {
            if (block->characters[j]) {
                if (block->characters[j]->character_flags & CHARACTER_FLAG_DEAD_IN_VIEW)
                    count++;
            } else
                break;
        }
    }
    if (count > shared->max_dead_count) {
        int left = count - shared->max_dead_count;
        CharacterBlock *next_block;
        for (block = shared->dead_characters; block; block = next_block) {
            next_block = block->next;
            for (int j = 0; j < CHARACTERS_IN_BLOCK; j++) {
                if (block->characters[j] && left) {
                    RS_characterEndHitPush(block->characters[j]);
                    left--;
                    // BUG: this moves all later ones up by one place, so the one after it is left out.
                    RS_deadCharacterRemove(shared, block->characters[j]);
                }
            }
        }
    }

    // In the next frame the next ones look whether they fly into something.
    if (shared->crash_turn < shared->crash_turn_count - 1)
        shared->crash_turn++;
    else {
        shared->crash_turn = 0;
        shared->crash_turn_time = shared->crash_turn_timer;
        shared->crash_turn_timer = 0.0f;
    }
    shared->crash_turn_timer += seconds;

    for (i = 0; i < shared->frame_script_count; i++) {
        LevelScript *scripts = shared->frame_scripts;
        if (!scripts[i].is_on) {
            if (RS_l3dCanCreate(scripts[i].l3d_obj))
                scripts[i].is_on = 1;
        } else if (scripts[i].l3d_obj->script)
            RS_scriptRun(scripts[i].l3d_obj->RS_getAddress(scripts[i].l3d_obj->script), 0, scripts[i].l3d_obj, scripts[i].l3d_obj);
    }

    shared->time += seconds;
    if (shared->time > 864000.0f)
        shared->time = 0.0f;
}

// Finds the waypoints that are nearest to a player, and tells the bots where he is if they can hear him.
void RS_aiPlayerInfoUpdateEveryHalfSecond(AIplayerInfo *info)
{
    RS_aiPlayerInfoFindWaypoints(info);
    R3Object *object = player_manager->RS_getObject(info->player);
    if (object) {
        OBJcharacter *character = dynamic_cast<OBJcharacter *>(object);
        if (character && character->RS_canBeHeard()) {
            HitNews news;
            news.position = object->transform.position;
            news.flags = 0;
            RS_botsHearHit(&news);
        }
    }
}

// Frees what all computer-controlled objects share, when a level ends.
void RS_aiLevelEnd()
{
    RS_coverFreeLists();
    RS_characterCollisionEnd();

    int i;
    AIshared *shared = &ai_shared;
    if (shared->frame_scripts) {
        // Nothing is done for them.
        for (i = 0; i < shared->frame_script_count; i++)
            ;
        RS_memFree(shared->frame_scripts);
        shared->frame_scripts = 0;
        shared->frame_script_count = 0;
    }
    if (shared->bloke_planes) {
        RS_memFree(shared->bloke_planes);
        shared->bloke_planes = 0;
    }
    for (i = 0; i < 2; i++) {
        if (shared->players[i]) {
            delete shared->players[i];
            shared->players[i] = 0;
        }
    }
    while (shared->dead_characters) {
        CharacterBlock *next = shared->dead_characters->next;
        RS_memFree(shared->dead_characters);
        shared->dead_characters = next;
    }
    RS_attackWaveRemoveAll();
    RS_waypointsFree();
}

// Finds the waypoints that are nearest to a player, one for the objects of each side; none if he has no object.
void RS_aiPlayerInfoFindWaypoints(AIplayerInfo *info)
{
    R3Object *object = player_manager->RS_getObject(info->player);
    if (object) {
        info->side_1_waypoint = RS_waypointFindNearest(&object->transform.position, WAYPOINT_SIDE_1, 10000000.0f);
        info->side_2_waypoint = RS_waypointFindNearest(&object->transform.position, WAYPOINT_SIDE_2, 10000000.0f);
    } else {
        info->side_2_waypoint = info->side_1_waypoint = NO_WAYPOINT;
    }
}

// A cutscene starts: some of the distances for computer-controlled objects are larger until it is over (RS_aiSharedCutsceneEnd). distances_kind: gets what has to be
// done then.
void RS_aiSharedCutsceneBegin(AIshared *shared, int *distances_kind)
{
    shared->is_cutscene = 1;
    if (shared->picture_max_distance_squared >= 3000.0f * 3000.0f) {
        if (shared->model_max_distance >= 120.0f)
            *distances_kind = SHARED_DISTANCES_LARGE;
        else
            *distances_kind = SHARED_DISTANCES_CHANGED;
    } else
        *distances_kind = SHARED_DISTANCES_SMALL;
    // As with one player: see RS_aiSharedInit.
    if (*distances_kind == SHARED_DISTANCES_CHANGED)
        shared->RS_setDistances(120.0f, 30.0f);
}

// A cutscene is over: sets the distances back that RS_aiSharedCutsceneBegin has changed.
void RS_aiSharedCutsceneEnd(AIshared *shared, int distances_kind)
{
    if (distances_kind == SHARED_DISTANCES_CHANGED)
        shared->RS_setDistances(50.0f, 15.0f);
    shared->is_cutscene = 0;
}

// Before a view is drawn: works out which way is to the right in the picture, on flat ground.
void RS_aiSharedFindViewRight(AIshared *shared)
{
    Vec3 side;
    fn_8003E8E0(&side, current_view->camera->facing_matrix[0], &x_vector);
    side.u.values[1] = 0.0f;
    // The camera leans so far that its right points up or down.
    if (RS_vec3Normalize(&side) < 0.5f) {
        side.u.values[0] = 1.0f;
        side.u.values[2] = 0.0f;
    }
    shared->view_right_x = side.u.values[0];
    shared->view_right_z = side.u.values[2];
    shared->unk_6c = 0;
}

// Which player controls the object of a handle: his index, or -1.
int RS_playerIndexFromHandle(AIshared *shared, int handle)
{
    if (handle != NO_HANDLE && player_manager) {
        int count = player_manager->count;
        for (int i = 0; i < count; i++) {
            if (handle == player_manager->entries[i].object_handle)
                return i;
        }
    }
    return -1;
}

// Whether a sphere is in at least one of the views, so that somebody can see what is in it.
int RS_aiSharedIsSphereInAnyView(AIshared *shared, const Sphere *sphere)
{
    int count = RS_viewGetCount();
    for (int i = 0; i < count; i++) {
        if (RS_isSphereInView(*sphere, RS_viewGet(i)->camera->planes))
            return 1;
    }
    return 0;
}

// Counts one more small figure, unless there are as many as there may be. Returns whether there may be one more.
int RS_aiAddActiveBloke(AIshared *shared)
{
    if (shared->figure_count < shared->max_figure_count) {
        shared->figure_count++;
        return 1;
    }
    return 0;
}

// There is one small figure less.
void RS_aiRemoveActiveBloke(AIshared *shared)
{
    shared->figure_count--;
}

// Sets a bloke plane, a flat ground on an object, by three points. If they are nearly on a line or the plane would stand upright, it is level.
void RS_blokePlaneSet(AIshared *shared, int plane, const Vec3 *a, const Vec3 *b, const Vec3 *c, int object_handle)
{
    if (plane < 0 || plane >= current_game->bloke_plane_count) {
        RS_debugPrint("Too many bloke planes Tony %d!\n", plane);
        return;
    }
    Vec3 normal;
    Vec3 side;
    normal.RS_setDifference(*a, *b);
    side.RS_setDifference(*b, *c);
    RS_vec3Cross(&normal, &normal, &side);
    if (RS_vec3Normalize(&normal) < 0.9f || normal.u.values[1] == 0.0f) {
        normal.u.values[0] = 0.0f;
        normal.u.values[1] = 1.0f;
        normal.u.values[2] = 0.0f;
    }
    shared->bloke_planes[plane].position = *a;
    shared->bloke_planes[plane].normal = normal;
    shared->bloke_planes[plane].object_handle = object_handle;
}

// Gives a bloke plane: a point on it and its normal. If there is no such one it is the level plane through the origin.
void RS_blokePlaneGet(AIshared *shared, int plane, Vec3 *position, Vec3 *normal)
{
    if (plane >= current_game->bloke_plane_count || plane < 0) {
        position->u.values[0] = 0.0f;
        position->u.values[1] = 0.0f;
        position->u.values[2] = 0.0f;
        normal->u.values[0] = 0.0f;
        normal->u.values[1] = 1.0f;
        normal->u.values[2] = 0.0f;
        return;
    }
    *position = shared->bloke_planes[plane].position;
    *normal = shared->bloke_planes[plane].normal;
}

// Notes that an object flies behind a player. Returns 0 if another one did that already, else 1; also if handle is not a player's object.
int RS_playerAddPursuer(AIshared *shared, int handle)
{
    int player_count = player_manager->RS_getCount();
    int i;
    for (i = 0; i < player_count; i++) {
        if (shared->players[i] && handle == player_manager->RS_getObjectHandle(i))
            break;
    }
    if (i == player_count)
        return 1;
    return shared->players[i]->RS_follow();
}

// Counts one more object that chases a player along a line, and returns how many there were already: those that chase him in the same way keep apart by that.
int RS_playerAddChaser(AIshared *shared, int handle, int kind)
{
    int count = player_manager->RS_getCount();
    int player;
    for (player = 0; player < count; player++) {
        if (shared->players[player] && handle == player_manager->RS_getInfo(player)->object_handle)
            break;
    }
    if (player == count)
        return 0;
    return shared->players[player]->chaser_counts[kind]++;
}

// An object that chases the first player asks whether it may ram him: only if no other one does.
int RS_playerSetRammer(AIshared *shared, int handle)
{
    AIplayerInfo *info = shared->players[0];
    if (info->rammer_handle != NO_HANDLE)
        return 0;
    info->rammer_handle = handle;
    return 1;
}

// Counts the new attackers for the player who has the fewest, and returns his number.
inline int RS_addAttackers(AIshared *shared, int count)
{
    int player = 0;
    int fewest = 0xffff;
    int player_count = player_manager->RS_getCount();
    for (int i = 0; i < player_count; i++) {
        AIplayerInfo *info = shared->players[i];
        if (info && info->attacker_count < fewest) {
            fewest = info->attacker_count;
            player = i;
        }
    }
    shared->players[player]->attacker_count = fewest + count;
    return player;
}

// Chooses the player that objects attack: the one with the fewest attackers. choice: 0: nobody is chosen, 1: that player is, 2: AIshared::player_choice
// says which of the two. count: how many objects that are. Returns the player's number, or -1.
int RS_choosePlayerToAttack(AIshared *shared, int choice, int count)
{
    if (choice == 2)
        choice = shared->player_choice;
    int player;
    switch (choice) {
    case 1:
        player = RS_addAttackers(shared, count);
        break;
    case 0:
    default:
        return -1;
    }
    return player;
}

// Something has hit a player: for the next frames bots miss their targets (see bots_miss_frames). The object is not used.
void RS_aiOnPlayerHit(AIshared *shared, R3Object *)
{
    shared->bots_miss_frames = 2;
}

// Sets the gap between two grenades for this player: see RS_botsSetGrenadeGap.
void RS_aiSetPlayerGrenadeGap(AIshared *, const PLAYER *player)
{
    RS_botsSetGrenadeGap(player);
}

// For a script: sets how often an enemy is put behind the first player (RS_roamChaseTarget). Every now and then there is a chance for that, while he is seen
// from outside (RS_aiSharedUpdate).
void RS_aiSetEnemyBehindChance(AIshared *shared, int percent, int turns_fast, float time, float extra_time)
{
    shared->enemy_behind_gap = time;
    shared->enemy_behind_extra_gap = extra_time;
    shared->enemy_behind_chance = percent;
    shared->enemy_behind_turns_fast = turns_fast;
}

// Gives a player another wingman, if there is a place for one, and remembers what that was made from. He counts even without a place.
void RS_playerAddWingman(AIshared *shared, AIMOVE *wingman, int player)
{
    AIplayerInfo *info = shared->players[player];
    if (!info)
        return;
    if (!info->wingmen[0])
        info->wingmen[0] = wingman;
    else if (!info->wingmen[1])
        info->wingmen[1] = wingman;
    info->wingman_count++;
    info->wingman_l3d_obj = wingman->l3d_obj;
}

// Makes an object a wingman of a player, if there is such a player.
void RS_playerInitWingman(AIshared *shared, AIMOVE *move, int player)
{
    AIplayerInfo *info = shared->players[player];
    if (info)
        RS_wingmanInit(info, move);
}

// A player loses a wingman.
void RS_playerLoseWingman(AIshared *shared, AIMOVE *wingman, int player)
{
    AIplayerInfo *info = shared->players[player];
    for (int i = 0; i < 2; i++) {
        if (info->wingmen[i] == wingman) {
            info->wingmen[i] = 0;
            break;
        }
    }
    info->wingman_count--;
}

// Gives a player who has no wingman left another one, made from the same level data as his last one.
void RS_playerRenewWingman(AIshared *shared, int player)
{
    AIplayerInfo *info = shared->players[player];
    if (!info->wingman_count && info->wingman_l3d_obj)
        RS_objectCreateFromRecord(info->wingman_l3d_obj);
}

// Which of a player's wingmen an object is: 0 or 1, or -1 for none of them.
int RS_playerGetWingmanIndex(const AIshared *shared, const AIMOVE *move, int player)
{
    return shared->players[player]->RS_findWingman(move);
}

// Whose wingman an object is: the number of the player, or -1.
int RS_wingmanGetPlayer(AIshared *shared, int handle)
{
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(object);
        if (move) {
            for (int i = 0; i < 2; i++) {
                if (shared->players[i] && shared->players[i]->RS_findWingman(move) != -1)
                    return i;
            }
        }
    }
    return -1;
}

// Calls the wingmen of a player back to him.
void RS_wingmenFormUp(AIshared *shared, int player)
{
    AIplayerInfo *info = shared->players[player];
    info->cover_step = WINGMEN_REST;
    info->cover_time = 0.0f;
    for (int i = 0; i < 2; i++) {
        AIMOVE *wingman = info->wingmen[i];
        if (wingman) {
            if (wingman->free_roaming)
                wingman->free_roaming->RS_startWingman();
            else
                RS_botAddFollowPlayerCommand(wingman->bot, 1, 0, info->player, 0);
        }
    }
}

// Lets the wingmen of a player leave the fight.
void RS_wingmenFlee(AIshared *shared, int player)
{
    AIplayerInfo *info = shared->players[player];
    for (int i = 0; i < 2; i++) {
        AIMOVE *wingman = info->wingmen[i];
        if (wingman)
            wingman->free_roaming->RS_startLeaving();
    }
}

// Lets the wingmen of a player attack all objects of a type.
void RS_wingmenAttack(AIshared *shared, int player, int object_type)
{
    AIplayerInfo *info = shared->players[player];
    for (int i = 0; i < 2; i++) {
        AIMOVE *wingman = info->wingmen[i];
        if (wingman) {
            if (wingman->free_roaming) {
                wingman->free_roaming->RS_startAttack();
                wingman->RS_setTargetType(0, object_type);
            } else {
                RS_botAttackForPlayer(wingman->bot, info->player, object_type);
            }
        }
    }
}

// The wingmen of a player stay where they are.
void RS_wingmenStay(AIshared *shared, int player)
{
    AIplayerInfo *info = shared->players[player];
    for (int i = 0; i < 2; i++) {
        AIMOVE *wingman = info->wingmen[i];
        if (wingman)
            RS_botSetPlayerOrder(wingman->bot, info->player, BOT_ORDER_STAND);
    }
}

inline AIMOVE *RS_getWingman(const AIplayerInfo *info, int place) { return info->wingmen[place]; }

// Writes down the handles of all players' wingmen, at most max_count, and returns how many it has found. BUG: it misses the second wingman of the
// second player.
int RS_wingmenGetHandles(const AIshared *shared, int max_count, int *handles)
{
    int count = 0;
    int player = 0;
    int place = 0;
    while (count < max_count && shared->players[player]) {
        AIMOVE *wingman = RS_getWingman(shared->players[player], place);
        place++;
        if (place > 1) {
            place = 0;
            player++;
            if (player > 1)
                break;
        }
        if (wingman) {
            *handles++ = wingman->object->handle;
            count++;
        }
    }
    return count;
}

// Writes down the craft selection where a player changes his craft, for his wingmen.
void RS_playerSetCraftSelect(AIshared *shared, OBJcraftSelectAI *craft_select, int player)
{
    AIplayerInfo *info = shared->players[player];
    if (info)
        info->craft_select = craft_select;
}

// A player has changed his craft: his wingmen get theirs, as the level data says.
void RS_wingmenChangeCraft(AIshared *shared, int player)
{
    if (shared->players[player]) {
        RS_wingmanReplace(shared->players[player], shared->players[player]->craft_select->l3d_select->wingman_l3d_handle, 0);
        RS_wingmanReplace(shared->players[player], shared->players[player]->craft_select->l3d_select->wingman_l3d_handle, 1);
    }
}

// Changes one wingman of a level, for a script: 0 and 1 are the first player's, 2 and 3 the second player's.
void RS_wingmanReplaceByNumber(AIshared *shared, int l3d_handle, int wingman)
{
    int player;
    if (wingman > 1) {
        player = 1;
        wingman -= 2;
    } else
        player = 0;
    if (shared->players[player])
        RS_wingmanReplace(shared->players[player], l3d_handle, wingman);
}

// Forgets the handle of a roaming object that is gone wherever that is remembered.
void RS_aiForgetHandle(AIshared *shared, AIMOVEfreeRoaming *roaming)
{
    int handle = roaming->move->object->handle;
    if (shared->object_at_player == handle)
        shared->object_at_player = NO_HANDLE;
    if (!player_manager)
        return;
    int player_count = player_manager->RS_getCount();
    for (int i = 0; i < player_count; i++) {
        AIplayerInfo *info = shared->players[i];
        if (info && handle == info->rammer_handle)
            info->rammer_handle = NO_HANDLE;
    }
}

// A computer-controlled object is gone: if it is the one whose turn is next, the one after it takes its turn.
void RS_aiSharedRemoveMove(AIshared *shared, const AIMOVE *move)
{
    if (move == shared->next_update)
        shared->next_update = move->next;
}

// Takes a character out of the list of the dead ones. All that come after it move up by one place.
void RS_deadCharacterRemove(AIshared *shared, OBJcharacter *character)
{
    int is_found = 0;
    OBJcharacter **last = 0;
    for (CharacterBlock *block = shared->dead_characters; block; block = block->next) {
        for (int i = 0; i < CHARACTERS_IN_BLOCK; i++) {
            if (is_found) {
                *last = block->characters[i];
                last = &block->characters[i];
            }
            if (!block->characters[i])
                break;
            if (block->characters[i] == character) {
                last = &block->characters[i];
                is_found = 1;
            }
        }
    }
    if (last)
        *last = 0;
}

// Whether a computer-controlled character may throw a grenade now. If it may, the next one has to wait for a while, so that they don't all do it
// at once.
int RS_aiMayThrowGrenade(AIshared *shared)
{
    if (shared->grenade_wait == 0.0f) {
        shared->grenade_wait = bot_grenade_gap;
        return 1;
    }
    return 0;
}

// Whether one more object that is out of view may be moved to a place near the player now. If it may, it is counted: only a few may be moved in a
// short time (RS_aiSharedUpdate starts the count again).
int RS_aiMayMoveNearPlayer(AIshared *shared)
{
    if (shared->move_count < shared->move_limits.max_count) {
        shared->move_count++;
        return 1;
    }
    return 0;
}

// Adds a character to the list of the dead ones.
void RS_deadCharacterAdd(AIshared *shared, OBJcharacter *character)
{
    CharacterBlock **block = &shared->dead_characters;
    int place;
    for (;;) {
        if (*block) {
            for (place = 0; place < CHARACTERS_IN_BLOCK && (*block)->characters[place]; place++)
                ;
            if (place != CHARACTERS_IN_BLOCK)
                break;
            block = &(*block)->next;
        } else {
            *block = (CharacterBlock *)RS_memAlloc(sizeof(CharacterBlock), 0);
            if (!*block)
                return;
            for (int i = 0; i < CHARACTERS_IN_BLOCK; i++)
                (*block)->characters[i] = 0;
            (*block)->next = 0;
            place = 0;
            break;
        }
    }
    (*block)->characters[place] = character;
}

// Gives a new roaming object its turn for looking whether it flies into something (RS_roamCheckCrash): that is not done for all in the same frame.
int RS_aiNextCrashTurn(AIshared *shared)
{
    int turn = shared->next_crash_turn;
    if (turn < shared->crash_turn_count - 1)
        shared->next_crash_turn++;
    else
        shared->next_crash_turn = 0;
    return turn;
}

// Sets whether bots that are out of view may be moved to a place near the player (RS_botMoveNearPlayer): for all that there are, and for those that are made
// later. The game's scripts use it.
void RS_botsAllowMoveNearPlayer(AIshared *, int is_allowed)
{
    if (is_allowed)
        new_bot_more_flags &= ~BOT_STAYS;
    else
        new_bot_more_flags |= BOT_STAYS;
    for (AIMOVE *move = first_ai_move; move; move = move->next) {
        if (move->bot) {
            if (is_allowed)
                move->bot->more_flags &= ~BOT_STAYS;
            else
                move->bot->more_flags |= BOT_STAYS;
        }
    }
}

// Gives all bots the flag BOT_HELD_OUT_OF_VIEW, also those that are made later, or takes it away: then they do not walk while they are out of view.
void RS_botsSetStandOutOfView(AIshared *, int is_held)
{
    if (is_held)
        new_bot_more_flags |= BOT_HELD_OUT_OF_VIEW;
    else
        new_bot_more_flags &= ~BOT_HELD_OUT_OF_VIEW;
    for (AIMOVE *move = first_ai_move; move; move = move->next) {
        if (move->bot) {
            if (is_held)
                move->bot->more_flags |= BOT_HELD_OUT_OF_VIEW;
            else
                move->bot->more_flags &= ~BOT_HELD_OUT_OF_VIEW;
        }
    }
}

// The settings for bots in a level, before the level data changes them.
void RS_botSettingsInit(BotSettings *settings)
{
    settings->bloke_plane_count = 0;
    settings->unk_1 = 0;
    settings->unk_2 = 0;
    settings->never_run_away = 0;
    settings->has_ground_objects = 0;
}

// Sets up everything for computer-controlled objects when a level starts.
void RS_aiLevelStart()
{
    RS_waypointsInit();
    RS_aiSharedInit(&ai_shared);
    RS_targetFinderResetTurns();
    RS_aiFireResetTurns();
    RS_turretsForgetMiddles();
    RS_botsInit();
    RS_characterCollisionStart();
    has_crash_turns = 1;
}

// The level has been loaded: makes the players' wingmen.
void RS_aiLevelLoaded()
{
    RS_wingmenCreate();
}

// Makes the players' wingmen when a level starts: goes through all of their entries in the level data.
void RS_wingmenCreate()
{
    int handle = RS_l3dFindByClass(L3D_CLASS_WINGMAN, 0);
    while (handle != 0xffff) {
        L3Dobject *l3d_obj = RS_l3dFromHandle(handle);
        if (RS_l3dCanCreate(l3d_obj))
            RS_objectCreateFromRecord(l3d_obj);
        handle = RS_l3dFindByClass(L3D_CLASS_WINGMAN, handle);
    }
}

// Removes all wingmen that RS_wingmenCreate has made.
void RS_wingmenRemove()
{
    int handle = RS_l3dFindByClass(L3D_CLASS_WINGMAN, 0);
    while (handle != 0xffff) {
        int handles[20];
        int count = RS_l3dAddObjectHandles(handles, 20, handle, 0);
        for (int i = 0; i < count; i++)
            RS_objectRemoveByHandle(handles[i]);
        handle = RS_l3dFindByClass(L3D_CLASS_WINGMAN, handle);
    }
}

extern "C" {

// What all computer-controlled objects share, for one frame.
void RS_aiLevelUpdate(float seconds)
{
    RS_aiSharedUpdate(&ai_shared, seconds);
    RS_characterCollisionUpdate();
    RS_coverForgetLosses(seconds);
}

}
