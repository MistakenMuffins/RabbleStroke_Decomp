#include "ai/bot_targets.h"
#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "models/model.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "weapons/weapon.h"

enum {
    MAX_FOUND_TARGETS = 20
};

// Whether the shots of a bot always go exactly at the target, see BOT_IS_DEADLY.
inline int RS_isDeadly(const AIbot *bot)
{
    int result = 0;
    if (bot->more_flags & BOT_IS_DEADLY)
        result = 1;
    return result;
}

// Whether a character is in the air after a jump, or lands: a bot then aims at the height of its own gun.
inline int RS_isJumping(const OBJcharacter *character) { return character->jump_state ? 1 : 0; }

// Lets a bot fire at its target when it is time for that. It only does so when a player can see it, or when its object is a player's and the first
// player climbs. The farther away the target is the less exactly it aims; at first it also aims next to it, less and less. The bots near it hear the shot.
// is_quick: it waits less long until it fires again.
void RS_botFireAtTarget(BotTargets *targets, AIbot *bot, const Transform *transform, int is_quick)
{
    if (!targets->weapons || targets->is_off || bot->flags & BOT_HOLDS_FIRE || targets->target == -1)
        return;
    R3Object *target = RS_handleToObject(targets->target);
    if (targets->player_object != -1 && targets->objects[targets->player_object] == targets->target && !target) {
        targets->objects[targets->player_object] = player_manager->RS_getObjectHandle(0);
        target = RS_handleToObject(targets->objects[targets->player_object]);
        if (target) {
            targets->target = targets->objects[targets->player_object];
            targets->target_point = target->RS_chooseAimPoint(&transform->position, 0);
        }
    }
    if (!target) {
        targets->target = -1;
        return;
    }
    targets->fire_delay -= frame_seconds;
    targets->miss_distance -= frame_seconds * bot_miss_decrease;
    if (ai_shared.RS_doBotsMiss()) { // a player has just been hit: it aims next to its target again, mostly to the side
        targets->miss_distance = bot_first_miss_distance;
        targets->miss_direction.u.values[0] = RS_randRange(-1.0f, 1.0f);
        targets->miss_direction.u.values[1] = 0.0f;
        targets->miss_direction.u.values[2] = RS_randRange(-1.0f, 1.0f);
        RS_vec3Normalize(&targets->miss_direction);
        targets->miss_direction.u.values[1] = RS_randRange(-0.3f, 0.3f);
        RS_vec3Normalize(&targets->miss_direction);
    } else if (targets->miss_distance < 0.0f)
        targets->miss_distance = 0.0f;

    if (targets->fire_delay < 0.0f) {
        int may_fire = 1;
        int is_climbing_player = 0;
        if (RS_isPlayer(bot->move->object->handle) && player_manager && player_manager->entries[0].player_actor
            && player_manager->entries[0].player_actor->RS_getActorState() == ACTOR_CLIMBS)
            is_climbing_player = 1;
        Vec3 place;
        place.u.values[0] = transform->position.u.values[0];
        place.u.values[1] = transform->position.u.values[1] + 1.0f;
        place.u.values[2] = transform->position.u.values[2];
        int is_in_view = RS_sphereInAnyView(&place, 1.0f);
        if (!is_climbing_player && !is_in_view)
            may_fire = 0;
        if (targets->is_target_ahead && targets->is_shot_free && may_fire) {
            target->RS_getAimPoint(targets->target_point, &place);
            WPNCtrlBase *weapon = RS_ownerGetWeapon(targets->weapons, 0);
            if (bot->flags & BOT_USES_WEAPON_2 && RS_ownerGetWeapon(targets->weapons, 2))
                weapon = RS_ownerGetWeapon(targets->weapons, 2);
            weapon->RS_leadTarget(&place, &transform->position, &targets->weapon_target);
            float distance = RS_vec3Distance(&place, &transform->position);
            if (!RS_isDeadly(bot)) {
                float spread = (distance - bot_exact_distance) * bot_spread_per_meter;
                if (spread < 0.0f)
                    spread = 0.0f;
                if (bot->move->object->object_flags & OBJECT_ION_DISABLED)
                    spread += distance * 0.3f;
                place.u.values[0] += RS_randRange(-spread, spread);
                OBJcharacter *character = bot->move->RS_getCharacter();
                if (character) {
                    OBJcharacter *other = dynamic_cast<OBJcharacter *>(target);
                    if (other) {
                        if (RS_isJumping(other)) {
                            place.u.values[1] = transform->position.u.values[1];
                            if (character->action != CHARACTER_CROUCHES)
                                place.u.values[1] += bot_gun_height;
                            else
                                place.u.values[1] += bot_crouching_gun_height;
                        } else { // at most 0.26 up or down for each metre to the side, which is about 15 degrees
                            Vec3 way;
                            way.RS_setDifference(place, transform->position);
                            float flat_distance = RS_sqrt(way.u.values[0] * way.u.values[0] + way.u.values[2] * way.u.values[2]);
                            float slope = way.u.values[1] / flat_distance;
                            if (slope > 0.26f)
                                place.u.values[1] = transform->position.u.values[1] + flat_distance * 0.26f;
                            else if (slope < -0.26f)
                                place.u.values[1] = transform->position.u.values[1] - flat_distance * 0.26f;
                        }
                    }
                }
                if (bot->move->object->object_flags & OBJECT_ION_DISABLED)
                    place.u.values[1] += RS_randRange(-spread, spread);
                place.u.values[2] += RS_randRange(-spread, spread);
                if (!bots_ignore_miss_distance)
                    place.RS_addScaled(targets->miss_direction, targets->miss_distance);
            }
            weapon->RS_aimAtPosition(&place);
            if (distance <= near_shot_distance)
                trooper_shot_speed = near_shot_speed;
            else if (distance >= far_shot_distance)
                trooper_shot_speed = far_shot_speed;
            else
                trooper_shot_speed = (distance - near_shot_distance) / (far_shot_distance - near_shot_distance) * (far_shot_speed
                    - near_shot_speed) + near_shot_speed;
            weapon->RS_fire();
            if (targets->shot_count == targets->max_shot_count) {
                targets->fire_delay = RS_botGetFireDelay(bot);
                targets->shot_count = 0;
            } else {
                targets->shot_count++;
                targets->fire_delay = 0.15f;
            }
            HitNews news;
            news.position = transform->position;
            news.flags = 0;
            RS_botsHearHit(&news);
        } else
            targets->fire_delay = 0.0f;
    } else if (is_quick) {
        float delay = RS_botGetFireDelay(bot) * bot_quick_fire_factor;
        if (targets->fire_delay > delay)
            targets->fire_delay = delay;
    }
}

// Looks whether a bot sees its target, and whether it could walk to it and hit it. If it does not see it any more it remembers the waypoint next to it
// and looks for another target.
void RS_botCheckTarget(BotTargets *targets, AIbot *bot, const Transform *transform)
{
    AIMOVE *move = bot->move;
    R3Object *object = move->object;
    int own_handle = object->handle;
    if (targets->target != -1) {
        if (RS_isPlayer(targets->target))
            bots_warned_time = 1.0f;
        R3Object *target = RS_handleToObject(targets->target);
        if (!target) {
            targets->target = -1;
            return;
        }
        Vec3 point;
        target->RS_getAimPoint(targets->target_point, &point);
        Vec3 eyes;
        eyes.u.values[0] = transform->position.u.values[0];
        eyes.u.values[1] = transform->position.u.values[1] + bot_eye_height;
        eyes.u.values[2] = transform->position.u.values[2];
        if (RS_lineIsFree(&eyes, &point, 0.0f, bot_sight_radius, 0, target->handle, 0, 0, 0, 0, 0, 0)) {
            targets->is_target_in_sight = 1;
            if (RS_lineIsFree(&transform->position, &target->transform.position, bot_way_height, bot_way_radius, 0, target->handle, 0, 0, 0, 0, 0, 0))
                targets->is_way_free = 1;
            else
                targets->is_way_free = 0;
            const int *types;
            if (object->affiliation == SIDE_IMPERIAL)
                types = imperial_shot_blocker_types;
            else if (object->affiliation == SIDE_REBEL)
                types = rebel_shot_blocker_types;
            else
                types = team_shot_blocker_types;
            Transform muzzle;
            move->RS_aiGetMuzzleTransform(&muzzle);
            if (RS_lineIsFree(&muzzle.position, &point, 0.0f, bot_sight_radius, 0, target->handle, types, 2, &own_handle, 1, 0, 0))
                targets->is_shot_free = 1;
            else
                targets->is_shot_free = 0;
            float distance = bot->info->view_distance;
            Vec3 line;
            line.RS_setScaled(muzzle.rotation[2], distance);
            ConeSearch cone;
            cone.flags = SEARCH_CONE;
            cone.max_cosine = 1.0f;
            cone.min_cosine = targets->view_cosine;
            cone.min_distance = 0.0f;
            Vec3 way;
            way.RS_setDifference(point, transform->position);
            way.u.values[1] -= bot_gun_height;
            if (RS_isInCone(way, line, cone, distance * distance))
                targets->is_target_ahead = 1;
            else
                targets->is_target_ahead = 0;
        } else {
            targets->is_target_in_sight = 0;
            targets->is_way_free = 0;
            targets->target_waypoint = RS_waypointFindNearest(&target->transform.position, 0, 10.0f);
            targets->is_shot_free = 0;
            targets->is_target_ahead = 0;
            if (!(bot->more_flags & BOT_HUNTS_PLAYER) || !player_manager || RS_playerManagerFindPlayerOfObject(player_manager, targets->target) == -1)
                RS_botTargetsChoose(targets, bot, transform, own_handle);
        }
    } else
        RS_botTargetsChoose(targets, bot, transform, own_handle);
}

// Lets a bot attack all objects of one type, or changes the priority of that. It can have eight types; they are sorted by RS_botTargetsGetTypeRank, the
// smallest first. When it has eight already, the last one makes room for one that belongs before it.
void RS_botTargetsAddType(BotTargets *targets, int object_type, int priority)
{
    int rank = RS_botTargetsGetTypeRank(targets, object_type);
    for (int i = 0; i <= MAX_BOT_TARGET_TYPES - 2; i++) {
        if (targets->types[i] == OBJECT_TYPE_COUNT) {
            targets->types[i] = object_type;
            targets->type_priorities[i] = priority;
            targets->types[i + 1] = OBJECT_TYPE_COUNT;
            return;
        }
        if (object_type == targets->types[i]) {
            targets->type_priorities[i] = priority;
            return;
        }
        if (rank < RS_botTargetsGetTypeRank(targets, targets->types[i])) {
            for (int j = MAX_BOT_TARGET_TYPES - 2; j > i; j--) {
                targets->types[j] = targets->types[j - 1];
                targets->type_priorities[j] = targets->type_priorities[j - 1];
            }
            targets->types[i] = object_type;
            targets->type_priorities[i] = priority;
            return;
        }
    }
    RS_debugPrint("Too many target groups for bot ai!\n");
}

// A bot does not attack one object any more. If that is not on its list it is put there with the priority 0, so that the bot leaves it alone
// although it attacks all others of the same type.
void RS_botTargetsRemoveObject(BotTargets *targets, int object)
{
    for (int i = 0; i < targets->object_count; i++) {
        if (targets->objects[i] == object && targets->object_priorities[i] != 0) {
            if (i == targets->player_object)
                targets->player_object = -1;
            for (; i < targets->object_count; i++) {
                targets->objects[i] = targets->objects[i + 1];
                targets->object_priorities[i] = targets->object_priorities[i + 1];
                if (targets->player_object == i + 1)
                    targets->player_object = i;
            }
            targets->object_count--;
            return;
        }
    }
    RS_setBotTarget(targets, object, 0);
    if (targets->next_target == object)
        targets->next_target = -1;
    if (targets->target == object)
        targets->target = -1;
}

// Chooses a target for a bot: one that it can see, at random, but one with a higher priority more often. It takes a while until the bot reacts to it; then
// it is its target, and a trooper may say that he has seen the player. Returns its target, or the one that it has seen but does not react to yet, or -1.
int RS_botTargetsChoose(BotTargets *targets, AIbot *bot, const Transform *transform, int own_handle)
{
    int i;
    int j;
    float seconds = ai_shared.update_time;
    if (targets->next_target != -1) {
        targets->next_target_time -= seconds;
        if (targets->next_target_time <= 0.0f) {
            targets->target = targets->next_target;
            targets->next_target = -1;
            if (RS_isPlayer(targets->target)) {
                if (bots_warned_time == 0.0f) {
                    CharacterSpeech speech;
                    speech.kind = SPEECH_KIND_TROOPER;
                    speech.chance = 100;
                    speech.place = transform->position;
                    speech.max_distance = 600.0f;
                    speech.curve = 1.0f;
                    speech.min_volume = 60;
                    speech.max_volume = 127;
                    speech.unk_20 = 7;
                    speech.unk_24 = 2;
                    RS_speechPlayForCharacter(&speech, 1);
                }
                bots_warned_time = 1.0f;
            }
            R3Object *target = RS_handleToObject(targets->target);
            if (target) {
                targets->target_point = target->RS_chooseAimPoint(&transform->position, 0);
                targets->target_waypoint = NO_WAYPOINT;
                targets->is_target_in_sight = 1;
                targets->is_way_free = 1;
                targets->is_shot_free = 1;
                targets->is_target_ahead = 0;
                targets->miss_direction.u.values[0] = RS_randRange(-1.0f, 1.0f);
                targets->miss_direction.u.values[1] = 0.0f;
                targets->miss_direction.u.values[2] = RS_randRange(-1.0f, 1.0f);
                RS_vec3Normalize(&targets->miss_direction);
                targets->miss_direction.u.values[1] = RS_randRange(-0.3f, 0.3f);
                RS_vec3Normalize(&targets->miss_direction);
                targets->miss_distance = bot_first_miss_distance;
                return targets->target;
            }
        } else
            return targets->next_target;
    }

    if (bot->more_flags & BOT_HUNTS_PLAYER) {
        targets->next_target = player_manager->entries[0].object_handle;
        targets->next_target_time = targets->reaction_time;
        return targets->target;
    }
    Vec3 line;
    ConeSearch cone;
    cone.flags = SEARCH_CONE;
    cone.max_cosine = 1.0f;
    cone.min_cosine = -1.0f; // it looks all around
    cone.min_distance = 0.0f;
    float distance = bot->info->view_distance;
    line.RS_setScaled(transform->rotation[2], distance);
    float length_squared = distance * distance;
    int found[MAX_FOUND_TARGETS];
    int count = RS_objectFindInShape(found, MAX_FOUND_TARGETS - targets->object_count, transform, &line, &cone, targets->types);
    int type_count = count; // those that it has found by their types
    if (targets->object_count) {
        for (i = 0; i < targets->object_count; i++) {
            if (targets->player_object == i && player_manager->entries[0].object)
                targets->objects[i] = player_manager->entries[0].object->handle;
            for (j = 0; j < type_count; j++) {
                if (found[j] == targets->objects[i]) {
                    if (!targets->object_priorities[i]) { // it does not attack this one
                        // BUG: count stays as it is, so the last one is in found twice then, and more likely to be chosen.
                        for (; j < type_count - 1; j++)
                            found[j] = found[j + 1];
                        type_count--;
                    }
                    break;
                }
            }
            if (j == type_count && targets->object_priorities[i]) {
                if (RS_isObjectInCone(targets->objects[i], transform, line, cone, length_squared))
                    found[count++] = targets->objects[i];
            }
        }
    }
    for (i = count - 1; i >= 0; i--) { // it forgets those that it can't see
        j = 0; // first it says whether the bot sees it
        R3Object *target = RS_handleToObject(found[i]);
        if (target)
            j = RS_lineIsFree(&transform->position, &target->transform.position, bot_eye_height, bot_sight_radius, 0, target->handle, 0, 0,
                              &own_handle, 1, 0, 0);
        if (!j) {
            for (j = i; j < count - 1; j++)
                found[j] = found[j + 1];
            count--;
        }
    }
    if (!count)
        return -1;
    int priorities[MAX_FOUND_TARGETS];
    int sum = 0;
    for (i = 0; i < count; i++) {
        for (j = 0; j < targets->object_count; j++) {
            if (found[i] == targets->objects[j]) {
                priorities[i] = targets->object_priorities[j];
                break;
            }
        }
        if (j == targets->object_count) {
            priorities[i] = 0;
            R3Object *target = RS_handleToObject(found[i]);
            for (j = 0; j < MAX_BOT_TARGET_TYPES - 1 && targets->types[j] != OBJECT_TYPE_COUNT; j++) {
                if (RS_objectHasType(target, targets->types[j])) {
                    priorities[i] = targets->type_priorities[j];
                    break;
                }
            }
        }
        sum += priorities[i];
    }
    if (!sum)
        return -1;
    int number = RS_randIntMax(sum - 1);
    int limit = 0;
    for (i = 0; i < count - 1; i++) {
        limit += priorities[i];
        if (number < limit)
            break;
    }
    targets->next_target = found[i];
    targets->next_target_time = targets->reaction_time;
    return targets->target;
}

// Does nothing. RS_botsInit calls it when it sets up what all bots share.
void fn_7F4CAFD4()
{
}

// What a new bot shoots at: nothing yet.
BotTargets::BotTargets()
{
    RS_botTargetsClear(this);
    fire_delay = 0.0f;
    target_point = 0;
    is_off = 0;
    shot_count = 0;
    max_shot_count = 0;
}

// Sets up what a new bot shoots at: its weapons, the usual targets for its side, how fast it reacts, and how far to the side of its gun
// a target may be when it fires: about 30 degrees.
void RS_botTargetsInit(BotTargets *targets, AIbot *bot)
{
    targets->weapons = dynamic_cast<WPNbasic *>(bot->move->object);
    RS_botTargetsSetDefault(targets, bot);
    targets->reaction_time = bot->info->reaction_time;
    targets->view_cosine = 0.86f;
}

// Sets the usual targets of a bot, by the side that it is on.
void RS_botTargetsSetDefault(BotTargets *targets, AIbot *bot)
{
    RS_botTargetsClear(targets);
    int side = bot->move->object->affiliation;
    if (side == SIDE_REBEL) {
        RS_botTargetsAddType(targets, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT, 100);
        RS_botTargetsAddType(targets, GRP_TARGET_CLASS_TEAM1_GROUND_UNIT, 100);
        RS_botTargetsAddType(targets, GRP_TARGET_CLASS_IMPERIAL_WALKER, 100);
    } else if (side == SIDE_IMPERIAL) {
        RS_botTargetsAddType(targets, GRP_TARGET_CLASS_REBEL_GROUND_UNIT, 100);
        RS_botTargetsAddType(targets, GRP_TARGET_CLASS_TEAM1_GROUND_UNIT, 100);
        RS_botTargetsAddType(targets, GRP_TARGET_CLASS_REBEL_WALKER, 100);
    } else if (side == SIDE_TEAM_2) {
        RS_botTargetsAddType(targets, GRP_TARGET_CLASS_REBEL_GROUND_UNIT, 100);
        RS_botTargetsAddType(targets, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT, 100);
    }
}

// Removes all targets of a bot: it attacks nothing from now on.
void RS_botTargetsClear(BotTargets *targets)
{
    for (int i = 0; i < MAX_BOT_TARGET_TYPES; i++)
        targets->types[i] = OBJECT_TYPE_COUNT;
    targets->object_count = 0;
    targets->target = -1;
    targets->next_target = -1;
    targets->next_target_time = 0.0f;
    targets->is_target_in_sight = 1;
    targets->target_waypoint = NO_WAYPOINT;
    targets->is_way_free = 0;
    targets->is_target_ahead = 0;
    targets->is_shot_free = 0;
    targets->player_object = -1;
}

// A bot does not attack objects of one type any more. If it has just seen one, or shoots at one, it forgets that.
// BUG: the loops go one too far: the last priority is taken from what comes after them.
void RS_botTargetsRemoveType(BotTargets *targets, int object_type)
{
    for (int i = 0; i <= MAX_BOT_TARGET_TYPES - 2; i++) {
        if (targets->types[i] == object_type) {
            for (; i <= MAX_BOT_TARGET_TYPES - 2; i++) {
                targets->types[i] = targets->types[i + 1];
                targets->type_priorities[i] = targets->type_priorities[i + 1];
            }
        }
    }
    R3Object *object = RS_handleToObject(targets->next_target);
    if (object && RS_objectHasType(object, object_type))
        targets->next_target = -1;
    object = RS_handleToObject(targets->target);
    if (object && RS_objectHasType(object, object_type))
        targets->target = -1;
}

// Lets a bot attack one object, or changes the priority of that. It can have four of them.
void RS_botTargetsAddObject(BotTargets *targets, int object, int priority)
{
    RS_setBotTarget(targets, object, priority);
}

// Sets how much damage the shots of a bot's first weapon do.
void RS_botSetDamage(AIbot *bot, int damage)
{
    if (bot->targets.weapons)
        RS_ownerGetWeapon(bot->targets.weapons, 0)->RS_setDamage(damage);
}

// A bot forgets an object that is gone, if that is what it shoots at, or what it has just seen.
void RS_botTargetsForgetObject(BotTargets *targets, int handle)
{
    if (targets->target == handle)
        targets->target = -1;
    if (targets->next_target == handle)
        targets->next_target = -1;
}

// Where a type of objects stands among the types that a bot attacks (RS_botTargetsAddType): the smaller, the earlier. The players come first,
// then the troopers and officers, and the ground units of the first team.
int RS_botTargetsGetTypeRank(BotTargets *targets, int object_type)
{
    if (object_type == GRP_PLAYER)
        return 0;
    if (object_type == GRP_TARGET_CLASS_IMPERIAL_OFFICER || object_type == GRP_TARGET_CLASS_REBEL_OFFICER || object_type == GRP_TARGET_CLASS_IMPERIAL_TROOPER
        || object_type == GRP_TARGET_CLASS_REBEL_TROOPER || object_type == GRP_TARGET_CLASS_TEAM1_GROUND_UNIT)
        return 10;
    return 100;
}
