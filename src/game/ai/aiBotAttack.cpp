#include "audio/events.h"
#include "characters/character.h"
#include "collision/model_ray.h"
#include "globals.h"
#include "models/model.h"
#include "objects/health.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "scripts/script.h"
#include "weapons/weapon.h"

extern "C" {

// What a bot does in BOT_WANDER: it turns all the way round once, then it walks to a place near it, straight or along waypoints, and when it is there to the
// next one.
int RS_botUpdateWander(AIbot *bot, Transform *transform)
{
    if (!bot->state_data.wander.is_walking) {
        float wanted = bot->state_data.wander.turn.heading + 0.5235988f; // 30 degrees further
        if (wanted > 6.2831855f)
            wanted -= 6.2831855f;
        float heading;
        RS_botWalkHeading(bot, transform, wanted, 0.0f, &heading, -1.0f);
        RS_transformSetLevel(transform);
        bot->state_data.wander.turn.heading = heading;
        float turn = RS_angleDistance(heading, bot->state_data.wander.turn.start_heading);
        if (turn > 0.0f)
            bot->state_data.wander.turn.is_half = 1;
        else if (turn < 0.0f && bot->state_data.wander.turn.is_half == 1) {
            bot->state_data.wander.is_walking = 1;
            RS_botPickWanderPlace(bot, transform);
        }
    } else if (bot->state_data.wander.is_walking == 1) {
        if (bot->state_data.wander.has_route) {
            int is_there = RS_botWalkRoute(bot, transform, bot->state_data.wander.waypoint, &bot->state_data.wander.route,
                                           bot->walk_speed, 0, 0, 0, 0);
            RS_transformSetLevel(transform);
            if (is_there)
                bot->state_data.wander.has_route = 0;
        } else {
            RS_botWalkTo(bot, transform, &bot->state_data.wander.place, bot->walk_speed, -1.0f, 0);
            RS_transformSetLevel(transform);
            if (RS_vec3DistanceFlat(&transform->position, &bot->state_data.wander.place) < 3.0f)
                RS_botPickWanderPlace(bot, transform);
        }
    }
    return 1;
}

// The part of BOT_WANDER that is not needed in every frame: when something near it is hit, the bot walks there, along waypoints if something is in its way. BUG
// (probably): the flags go in as the number of objects that do not count, not as flags; without a list of them it has no effect.
void RS_botThinkWander(AIbot *bot)
{
    if (bot->state_data.wander.is_walking == 1) {
        HitNews news;
        if (RS_botGetHeardHit(&bot->hit_news, &news)) {
            GroundHit hit;
            bot->state_data.wander.place = news.position;
            const Vec3 *position = &bot->move->object->transform.position;
            if (!RS_lineIsFree(position, &bot->state_data.wander.place, bot_way_height, bot_way_radius, &hit, 0, 0, 0, 0, RAY_BOXES | RAY_DEFAULT_SHAPE, 0, 0)) {
                int waypoint = RS_waypointFindNearest(&bot->state_data.wander.place, 0, 5.0f);
                if (waypoint != NO_WAYPOINT) {
                    bot->state_data.wander.waypoint = waypoint;
                    bot->waypoint = RS_waypointFindNearest(position, 0, 5.0f);
                    if (bot->waypoint != NO_WAYPOINT && RS_botFindRoute(bot, bot->state_data.wander.waypoint, &bot->state_data.wander.route, 0, 0) == 1)
                        bot->state_data.wander.has_route = 1;
                }
            }
        }
    }
}

// Finds a place where a bot walks to in BOT_WANDER: at random, up to 20 metres to each side. If something is in the way, it is a place 2 metres before that.
// BUG (probably): flags as the number of objects, as in RS_botThinkWander.
void RS_botPickWanderPlace(AIbot *bot, Transform *transform)
{
    bot->state_data.wander.place.u.values[0] = transform->position.u.values[0] + RS_randRange(-20.0f, 20.0f);
    bot->state_data.wander.place.u.values[1] = transform->position.u.values[1];
    bot->state_data.wander.place.u.values[2] = transform->position.u.values[2] + RS_randRange(-20.0f, 20.0f);
    float height = bot_way_height;
    bot->state_data.wander.has_route = 0;
    GroundHit hit;
    if (!RS_lineIsFree(&transform->position, &bot->state_data.wander.place, height, bot_way_radius, &hit, 0, 0, 0, 0, RAY_BOXES | RAY_DEFAULT_SHAPE, 0, 0)) {
        float distance = hit.distance;
        distance -= 2.0f;
        if (distance < 0.0f)
            distance = 0.0f;
        Vec3 &place = bot->state_data.wander.place;
        place.RS_setDifference(place, transform->position);
        RS_vec3Normalize(&place);
        place.RS_scale(distance);
        place.RS_add(transform->position);
    }
}

// Starts BOT_COMMAND_ATTACK: chooses how the bot attacks its target: from close by, from behind an object, from its attack waypoint, or in the usual way.
int RS_botStartAttack(AIbot *bot)
{
    if (bot->flags & BOT_FIGHTS_CLOSE)
        return RS_botStartAttackClose(bot);
    if (bot->flags & BOT_HIDES && !bot->squad && !(bot->flags & BOT_NEVER_HIDES))
        return RS_botStartAttackBehindObject(bot);
    if (bot->attack_waypoint != NO_WAYPOINT)
        return RS_botStartAttackFromWaypoint(bot);
    RS_botChangeState(bot, BOT_ATTACK);
    bot->state_flags |= BOT_STATE_IGNORES_TARGETS;
    bot->state_data.attack.time = 0.0f;
    bot->state_data.attack.has_route = 0;
    bot->state_data.attack.has_played = 0;
    if (!bot->wave || bot->flags & BOT_HAS_WAVE)
        bot->state_data.attack.has_joined = 1;
    else
        bot->state_data.attack.has_joined = 0;
    bot->state_data.attack.is_target_far = 0;
    const BotKind &kind = bot_kinds[bot->kind];
    if (kind.flags & BOT_KIND_FACES_TARGET)
        bot->state_flags |= BOT_STATE_FACES_TARGET;
    return 1;
}

// Whether the animation that a bot plays is over; if it has none, too.
inline int RS_isAnimationOver(AIMOVE *move)
{
    AstHandler *animation = move->RS_aiGetAnimation();
    return animation ? RS_astGetProgress(animation) >= 1.0f : 1;
}

// What a bot does in BOT_ATTACK. If it has to guard something and is too far away from that, it goes back there first. Then it joins its attack wave, or
// waits for the next one. If something stands between it and its target it walks along waypoints. Else it goes to a place near its target, and looks for
// another one every few seconds, or it plays an animation instead. With little health left it may go straight to its target. Always returns 1.
int RS_botUpdateAttack(AIbot *bot, Transform *transform)
{
    R3Object *target = RS_handleToObject(bot->targets.target);
    const BotKind &kind = bot_kinds[bot->kind];
    if (!target || bot->flags & BOT_NEVER_ATTACKS) {
        RS_botStartCommand(bot, bot->command);
    } else {
        Transform *target_transform = &target->transform;
        if (bot->state_flags & BOT_STATE_PLAYS) {
            OBJcharacter *character = bot->move->RS_getCharacter();
            Vec3 motion;
            motion = character->RS_getAnimationMotion();
            Vec3 way;
            way.RS_setScaled(transform->rotation[2], motion.u.values[2]);
            way.RS_addScaled(transform->rotation[0], motion.u.values[0]);
            transform->velocity = way;
            transform->speed = RS_vec3Length(&transform->velocity);
            if (!RS_isAnimationOver(bot->move))
                return 1;
            bot->state_flags &= ~BOT_STATE_PLAYS;
            RS_characterSetAction(character, CHARACTER_CROUCHES);
            character->object_flags &= ~OBJECT_NO_LOCK_ON;
        }
        if (!(bot->state_flags & BOT_STATE_CHARGES)) {
            if (RS_botRetreatFrom(bot, transform, target_transform, 0, bot->retreat_distance)) {
                RS_transformSetLevel(transform);
                return 1;
            }
        }

        int is_far_off = 0; // from what it guards
        float speed;
        if (!bot->state_data.attack.is_target_far)
            speed = bot->run_speed;
        else
            speed = bot->far_speed;
        int command_kind = bot->commands[bot->command].kind;
        if (command_kind == BOT_COMMAND_GUARD) {
            R3Object *object = RS_handleToObject(bot->commands[bot->command].object.object);
            if (object) {
                float distance = RS_vec3DistanceFlat(&transform->position, &object->transform.position);
                if (distance > bot_guard_distance + 2.0f) {
                    RS_botWalkTo(bot, transform, &object->transform.position, speed, -1.0f, 0);
                    RS_transformSetLevel(transform);
                    return 1;
                }
                if (distance > bot_guard_distance)
                    is_far_off = 1;
            }
        } else if (command_kind == BOT_COMMAND_STAND_AT_WAYPOINT) {
            Vec3 place;
            place = RS_waypointGetPosition(bot->commands[bot->command].stand.waypoint);
            float distance = RS_vec3DistanceFlat(&transform->position, &place);
            if (distance > bot_waypoint_guard_distance + 2.0f) {
                RS_botWalkTo(bot, transform, &place, speed, -1.0f, 0);
                RS_transformSetLevel(transform);
                return 1;
            }
            if (distance > bot_waypoint_guard_distance)
                is_far_off = 1;
        }

        if (!bot->state_data.attack.has_joined) {
            if (bot->wave && RS_attackWaveTryJoin(bot->wave)) {
                bot->state_data.attack.has_joined = 1;
                bot->flags |= BOT_IN_WAVE;
                if (bot->squad) {
                    // The members have to join as well.
                    for (int i = 1; i < bot->squad->size; i++) {
                        AIbot *member = bot->squad->members[i];
                        if (member) {
                            int index;
                            for (index = 0; index < member->command_count; index++) {
                                if (member->commands[index].kind == BOT_COMMAND_KEEP_FORMATION)
                                    break;
                            }
                            BotCommand *command = &member->commands[index];
                            if (!command->formation.has_no_wave) {
                                command->formation.has_joined = 0;
                                command->formation.has_no_wave = 1;
                            }
                        }
                    }
                }
            }
            RS_botWalkTo(bot, transform, &target_transform->position, 0.0f, -1.0f, 0);
            RS_transformSetLevel(transform);
            return 1;
        }

        int is_on_route = 0;
        if (!bot->targets.RS_isWayFree()) {
            if (bot->state_data.attack.has_route || (bot->state_data.attack.waypoint = bot->targets.RS_getTargetWaypoint()) != NO_WAYPOINT) {
                if (!bot->state_data.attack.has_route) {
                    if (RS_botFindRoute(bot, bot->state_data.attack.waypoint, &bot->state_data.attack.route, 0, 0) == 1) {
                        is_on_route = 1;
                        bot->state_data.attack.has_route = 1;
                    }
                } else
                    is_on_route = 1;
                if (is_on_route == 1) {
                    if (RS_botWalkRoute(bot, transform, bot->state_data.attack.waypoint, &bot->state_data.attack.route, speed, 0, 0, 0, 0)) {
                        bot->state_data.attack.waypoint = bot->targets.RS_getTargetWaypoint();
                        if (bot->state_data.attack.waypoint == NO_WAYPOINT)
                            is_on_route = 0;
                        else if (!RS_botFindRoute(bot, bot->state_data.attack.waypoint, &bot->state_data.attack.route, 0, 0))
                            is_on_route = 0;
                    }
                }
            }
        }

        if (!is_on_route) {
            Vec3 goal;
            if (!(bot->state_flags & BOT_STATE_CHARGES)) {
                if (bot->flags & BOT_CHARGES && RS_getHealthShare(bot->move->object) < bot_charge_health) {
                    bot->state_data.attack.place.u.values[0] = 0.0f;
                    bot->state_data.attack.place.u.values[1] = 0.0f;
                    bot->state_data.attack.place.u.values[2] = 0.0f;
                    bot->state_flags |= BOT_STATE_CHARGES;
                } else if ((bot->state_data.attack.time -= frame_seconds) <= 0.0f) {
                    int plays = 0;
                    if (bot->state_data.attack.has_played)
                        bot->state_data.attack.has_played = 0;
                    else if (bot->flags & BOT_PLAYS_IN_ATTACK && (RS_randInt() & 0xff) < 96) {
                        AIMOVEcharacter *move = bot->move->RS_getCharacterMove();
                        if (move) {
                            OBJcharacter *character = bot->move->RS_getCharacter();
                            RS_characterMovePlayAnimation(move, (RS_randInt() & 0xff) < 128 ? character->RS_getDodgeLeftAnimation()
                                                          : character->RS_getDodgeRightAnimation(), 1.0f);
                            plays = 1;
                            bot->state_data.attack.has_played = 1;
                            bot->state_flags |= BOT_STATE_PLAYS;
                            character->object_flags |= OBJECT_NO_LOCK_ON;
                        }
                    }
                    if (!plays) {
                        bot->state_data.attack.time = RS_randRange(3.0f, 5.0f);
                        if (kind.flags & BOT_KIND_FACES_TARGET_LATER)
                            bot->state_flags |= BOT_STATE_FACES_TARGET;

                        // A place around the target, at random: between nearest and nearest + range away.
                        float angle = RS_randFloatMax(6.2831855f);
                        float room; // for its squad
                        if (bot->info->formation == BOT_FORMATION_CROWD && bot->squad)
                            room = bot->squad->spacing * RS_sqrt(bot->squad->size) * 0.5f + 2.0f;
                        else
                            room = 2.0f;
                        float nearest = bot->attack_distance;
                        nearest += room;
                        float range = 10.0f;
                        if (bot->flags & BOT_NEVER_FALLS_BACK) {
                            float distance = RS_vec3DistanceFlat(&transform->position, &target_transform->position);
                            if (nearest + range > distance) {
                                range = distance - nearest;
                                if (range < 0.0f)
                                    range = 0.0f;
                            }
                        }
                        float distance = RS_randRange(nearest, nearest + range);
                        float cosine;
                        float sine = RS_sinCos(&cosine, angle);
                        bot->state_data.attack.place.u.values[0] = distance * sine + target_transform->position.u.values[0];
                        bot->state_data.attack.place.u.values[1] = target_transform->position.u.values[1];
                        bot->state_data.attack.place.u.values[2] = distance * cosine + target_transform->position.u.values[2];
                        goal = bot->state_data.attack.place;

                        // Where the way there meets the circle around the target with the radius nearest.
                        float from_x = transform->position.u.values[0];
                        float from_z = transform->position.u.values[2];
                        float way_z = goal.u.values[2] - from_z;
                        float way_x = goal.u.values[0] - from_x;
                        float a = way_x * way_x + way_z * way_z;
                        if (a != 0.0f) {
                            float center_x = target_transform->position.u.values[0];
                            float center_z = target_transform->position.u.values[2];
                            float b = 2.0f * (from_x * way_x + from_z * way_z - way_x * center_x - way_z * center_z);
                            float c = from_x * from_x + from_z * from_z + center_x * center_x + center_z * center_z
                                - 2.0f * (from_x * center_x + from_z * center_z) - nearest * nearest;
                            float discriminant = b * b - 4.0f * a * c;
                            if (discriminant >= 0.0f) {
                                float root = RS_sqrt(discriminant);
                                float first = (-b + root) / (2.0f * a);
                                float second = (-b - root) / (2.0f * a);
                                unsigned char count = first < 0.0f; // how many of the two are behind it
                                if (second < 0.0f)
                                    count++;
                                if (count == 1) {
                                    // It stands in the circle: it goes away from the target, straight on.
                                    way_x = transform->position.u.values[0] - target_transform->position.u.values[0];
                                    way_z = transform->position.u.values[2] - target_transform->position.u.values[2];
                                    float scale = 1.0f / RS_sqrt(way_x * way_x + way_z * way_z);
                                    way_x *= scale;
                                    way_z *= scale;
                                    sine = way_x;
                                    cosine = way_z;
                                    bot->state_data.attack.place.u.values[0] = sine * distance + target_transform->position.u.values[0];
                                    bot->state_data.attack.place.u.values[2] = cosine * distance + target_transform->position.u.values[2];
                                    goal = bot->state_data.attack.place;
                                } else {
                                    if (second < first && second >= 0.0f)
                                        first = second;
                                    if (first >= 0.0f && first < 1.0f) {
                                        // It would come too near to the target on its way: it stays on this side.
                                        goal.u.values[0] = way_x * first + transform->position.u.values[0];
                                        goal.u.values[2] = way_z * first + transform->position.u.values[2];
                                        way_x = goal.u.values[0] - target_transform->position.u.values[0];
                                        way_z = goal.u.values[2] - target_transform->position.u.values[2];
                                        float scale = 1.0f / RS_sqrt(way_x * way_x + way_z * way_z);
                                        sine = way_x * scale;
                                        cosine = way_z * scale;
                                        goal.u.values[0] = sine * (distance - nearest) + goal.u.values[0];
                                        goal.u.values[2] = cosine * (distance - nearest) + goal.u.values[2];
                                        bot->state_data.attack.place.u.values[0] = goal.u.values[0];
                                        bot->state_data.attack.place.u.values[2] = goal.u.values[2];
                                    }
                                }
                            }
                        }

                        GroundHit hit;
                        if (!RS_lineIsFree(&target_transform->position, &goal, bot_way_height, bot_way_radius, &hit, -1, 0, 0, 0, 0, 0, 1)) {
                            // Something is in between: it goes only as far as that, or stays where it is.
                            distance = hit.distance;
                            if (distance < bot->attack_distance)
                                bot->state_data.attack.place = transform->position;
                            else {
                                Vec3 way;
                                way.RS_setDifference(goal, target_transform->position);
                                way.u.values[1] = 0.0f;
                                RS_vec3Normalize(&way);
                                bot->state_data.attack.place.u.values[0] = distance * way.u.values[0] + target_transform->position.u.values[0];
                                bot->state_data.attack.place.u.values[2] = distance * way.u.values[2] + target_transform->position.u.values[2];
                            }
                            goal = bot->state_data.attack.place;
                        }
                    }
                }
            }
            bot->state_data.attack.has_route = 0;
            float walk_speed;
            if (!(bot->state_flags & BOT_STATE_CHARGES)) {
                goal = bot->state_data.attack.place;
                if (is_far_off)
                    walk_speed = 0.0f;
                else if (RS_vec3DistanceFlat(&goal, &transform->position) < 1.0f) {
                    if (!(kind.flags & BOT_KIND_KEEPS_MOVING))
                        walk_speed = 0.0f;
                    else {
                        walk_speed = speed;
                        bot->state_data.attack.time = 0.0f;
                    }
                } else
                    walk_speed = speed;
            } else {
                goal = target_transform->position;
                walk_speed = bot_charge_speed;
            }
            if (walk_speed == 0.0f)
                RS_botWalkTo(bot, transform, &target_transform->position, walk_speed, -1.0f, 0);
            else
                RS_botWalkTo(bot, transform, &goal, walk_speed, -1.0f, 0);
        }
        RS_transformSetLevel(transform);
    }
    return 1;
}

// What a bot does in BOT_ATTACK_BEHIND_OBJECT: it runs to its place (RS_botThinkAttackBehindObject chooses that), and there it stands and turns to its
// target. Without a target it goes back to its command.
int RS_botUpdateAttackBehindObject(AIbot *bot, Transform *transform)
{
    R3Object *target = RS_handleToObject(bot->targets.target);
    if (!target)
        RS_botStartCommand(bot, bot->command);
    else {
        if (RS_distanceSquared(transform->position, bot->state_data.hide.place) < 3.0f)
            RS_botWalkTo(bot, transform, &target->transform.position, 0.0f, -1.0f, 0);
        else
            RS_botWalkTo(bot, transform, &bot->state_data.hide.place, bot->run_speed, -1.0f, 0);
        RS_transformSetLevel(transform);
    }
    return 1;
}

// Chooses the place for BOT_ATTACK_BEHIND_OBJECT: behind the object that the bot has already, or behind the nearest character with
// NEARBY_ENEMY, 5 metres away from it on the side that is turned away from the target.
void RS_botThinkAttackBehindObject(AIbot *bot)
{
    R3Object *object = RS_handleToObject(bot->state_data.hide.object);
    if (!object) {
        NearbyEntry *nearby = bot->move->RS_getNearby();
        if (nearby) {
            object = RS_aiCollisionFindNearest(nearby, NEARBY_CHARACTER | NEARBY_ENEMY);
            if (!object)
                return;
            bot->state_data.hide.object = object->handle;
        }
    }
    if (!object)
        return;
    R3Object *target = RS_handleToObject(bot->targets.target);
    if (!target)
        return;
    AIMOVE *move = dynamic_cast<AIMOVE *>(object); // nothing looks at it
    float distance = 5.0f;
    Vec3 place = object->transform.position;
    Vec3 way;
    way.RS_setDifference(place, target->transform.position);
    Vec3 direction;
    VecNormalize(&direction, &way);
    bot->state_data.hide.place.RS_setAlong(place, direction, distance);
}

// A bot looks for a grenade near it. If it can hear it, and it is in its blast radius (and 1 metre more), it may run away from it: that is
// by chance, and likelier for a skilled bot. A bot with a skill of 90 or more always looks, the others not for 2 seconds after they have found one.
void RS_botLookForGrenades(AIbot *bot, float seconds)
{
    if (bot->flags & BOT_NEVER_FLEES)
        return;
    if (bot->info->skill < 90 && bot->flee_delay != 0.0f) {
        bot->flee_delay -= seconds;
        if (bot->flee_delay < 0.0f)
            bot->flee_delay = 0.0f;
        return;
    }
    int handles[20];
    const int types[2] = {GRP_BOMBS, OBJECT_TYPE_COUNT};
    const Transform *transform = &bot->move->object->transform;
    int count = RS_objectFindInRange(handles, 20, transform, bot->hit_news.hearing_distance, types);
    for (int i = 0; i < count; i++) {
        R3Object *object = RS_handleToObject(handles[i]);
        if (object) {
            float distance = 10.0f;
            WPNgrenade *grenade = dynamic_cast<WPNgrenade *>(object);
            if (grenade)
                distance = grenade->blast_radius + 1.0f;
            if (RS_vec3Distance(&object->transform.position, &transform->position) < distance) {
                bot->flee_delay = 2.0f;
                if (RS_randIntMax(bot_flee_skill_range) <= bot->info->skill)
                    RS_botStartFlee(bot, handles[i], distance);
                return;
            }
        }
    }
}

// What a bot does in BOT_FLEE: it runs straight away from the object. When it is far enough away it stands and looks at it. When something is in its
// way it stands too, and turns to its target if it has one. When the object is gone it goes back to its command.
int RS_botUpdateFlee(AIbot *bot, Transform *transform)
{
    R3Object *object = RS_handleToObject(bot->state_data.flee.object);
    if (object) {
        if (!(bot->flags & BOT_IS_BLOCKED)) {
            if (RS_vec3Distance(&object->transform.position, &transform->position) < bot->state_data.flee.distance) {
                Vec3 place;
                place.RS_setDifference(transform->position, object->transform.position);
                place.RS_setSum(transform->position, place);
                RS_botWalk(bot, transform, bot->sprint_speed, 0);
                RS_botTurnTo(bot, transform, &place, 0);
                RS_transformSetLevel(transform);
            } else {
                RS_botWalkTo(bot, transform, &object->transform.position, 0.0f, -1.0f, 0);
                RS_transformSetLevel(transform);
            }
        } else {
            R3Object *target = RS_handleToObject(bot->targets.target);
            RS_botWalkTo(bot, transform, target ? &target->transform.position : &object->transform.position, 0.0f, -1.0f, 0);
            RS_transformSetLevel(transform);
        }
    } else
        RS_botStartCommand(bot, bot->command);
    return 1;
}

// What a bot does in BOT_ATTACK_CLOSE: it runs to its target and hits it. The blow counts when the animation is half over, if the target is still near
// enough and in front of it. A sarlacc guard hits a second time right after that; a dagobah spider then waits for a second. Without a target it goes back
// to its command.
int RS_botUpdateAttackClose(AIbot *bot, Transform *transform)
{
    R3Object *target = RS_handleToObject(bot->targets.target);
    if (!target) {
        RS_botStartCommand(bot, bot->command);
        return 1;
    }
    Transform *target_transform = &target->transform;
    float distance = RS_vec3Distance(&transform->position, &target->transform.position);
    float reach = bot->kind == BOT_TYPE_DAGOBAH_SPIDER ? 1.3f : 1.7f;
    if (bot->state_data.close_attack.time != 0.0f) {
        bot->state_data.close_attack.time -= frame_seconds;
        if (bot->state_data.close_attack.time < 0.0f)
            bot->state_data.close_attack.time = 0.0f;
    }
    switch (bot->state_data.close_attack.step) {
    case 0:
        if (distance < reach) {
            Vec3 way;
            way.RS_setDifference(transform->position, target_transform->position);
            way.u.values[1] = 0.0f;
            RS_vec3Normalize(&way);
            if (way.RS_dot(transform->rotation[2]) < -0.95f && bot->state_data.close_attack.time == 0.0f) {
                bot->state_data.close_attack.step = 1;
                AIMOVEcharacter *move = bot->move->RS_getCharacterMove();
                if (move) {
                    OBJcharacter *character = bot->move->RS_getCharacter();
                    RS_characterMovePlayAnimation(move, character->RS_getMeleeAnimation(), 1.0f);
                    if (bot->kind == BOT_TYPE_DAGOBAH_SPIDER)
                        RS_eventPlayAtObject(*character, "dagobah_spider_attack");
                    if (bot->kind == BOT_TYPE_GAMORREAN_GUARD)
                        RS_eventPlayAtObject(*character, "sarlacc_guard_attack");
                }
            } else {
                RS_botWalkTo(bot, transform, &target->transform.position, 0.0f, -1.0f, 0);
                RS_transformSetLevel(transform);
            }
        } else {
            RS_botWalkTo(bot, transform, &target->transform.position, bot->run_speed, -1.0f, 0);
            RS_transformSetLevel(transform);
        }
        break;
    case 1:
    case 2: {
        float hit_place = bot->state_data.close_attack.step == 1 ? 0.5f : 0.3f;
        RS_botWalk(bot, transform, 0.0f, 0);
        float place = RS_astGetProgress(bot->move->RS_aiGetAnimation());
        if (place >= 1.0f) {
            bot->state_data.close_attack.step = 0;
            OBJcharacter *character = bot->move->RS_getCharacter();
            if (character)
                RS_characterSetAction(character, CHARACTER_STANDS);
        } else if (place > hit_place && distance < reach) {
            Vec3 way;
            way.RS_setDifference(transform->position, target_transform->position);
            way.u.values[1] = 0.0f;
            RS_vec3Normalize(&way);
            if (way.RS_dot(transform->rotation[2]) < -0.95f) {
                if (bot->state_data.close_attack.step == 1 && bot->kind == BOT_TYPE_GAMORREAN_GUARD) {
                    bot->state_data.close_attack.step = 2;
                    AIMOVEcharacter *move = bot->move->RS_getCharacterMove();
                    if (move) {
                        OBJcharacter *character = bot->move->RS_getCharacter();
                        RS_characterMovePlayAnimation(move, character->RS_getSecondMeleeAnimation(), 1.0f);
                        if (bot->kind == BOT_TYPE_DAGOBAH_SPIDER)
                            RS_eventPlayAtObject(*character, "dagobah_spider_attack");
                        if (bot->kind == BOT_TYPE_GAMORREAN_GUARD)
                            RS_eventPlayAtObject(*character, "sarlac_guard_attack");
                    }
                } else {
                    bot->state_data.close_attack.step = 0;
                    OBJcharacter *character = bot->move->RS_getCharacter();
                    if (character)
                        RS_characterSetAction(character, CHARACTER_STANDS);
                    if (bot->kind == BOT_TYPE_DAGOBAH_SPIDER)
                        bot->state_data.close_attack.time = 1.0f;
                }
                Message message;
                RS_initMessage(message);
                message.damage = bot->move->RS_getCloseDamage();
                message.shot_handle = bot->move->object->handle;
                message.type = MESSAGE_CLOSE_HIT;
                RS_objectSendMessage(&message, target);
            }
        }
        break;
    }
    }
    return 1;
}

// What a bot does in BOT_THROW_GRENADE: it stands, and in the middle of the animation it throws, at a place near its target: short of it by a
// fifth of the distance. The farther away the target is, the less exactly it throws. When the animation is over it goes back to its command.
int RS_botUpdateThrowGrenade(AIbot *bot, Transform *transform)
{
    RS_botWalk(bot, transform, 0.0f, 0);
    AstHandler *animation = bot->move->RS_aiGetAnimation();
    if (!bot->state_data.grenade.step && RS_astGetProgress(animation) >= 0.5f) {
        bot->state_data.grenade.step = 1;
        R3Object *target = RS_handleToObject(bot->targets.target);
        if (target) {
            const Vec3 &target_position = target->transform.position;
            Vec3 start = transform->position;
            start.u.values[1] += 2.0f;
            float distance = RS_vec3Distance(&target_position, &start);
            WPNbasic *weapons = dynamic_cast<WPNbasic *>(bot->move->object);
            if (weapons) {
                WPNCtrlGrenade *weapon = (WPNCtrlGrenade *)RS_ownerGetWeapon(weapons, 1);
                Transform result;
                float time = bot_grenade_flight_time;
                float range = distance * 0.1f + 1.0f;
                Vec3 place;
                place.u.values[0] = target_position.u.values[0] + RS_randRange(-range, range);
                place.u.values[1] = target_position.u.values[1];
                place.u.values[2] = target_position.u.values[2] + RS_randRange(-range, range);
                Vec3 way;
                way.RS_setDifference(target_position, start);
                RS_vec3Normalize(&way);
                place.RS_addScaled(way, distance * bot_grenade_aim_offset);
                RS_grenadeCalcThrow(&result, &start, &place, time, 360.0f);
                weapon->RS_setStart(&result);
                weapon->shot.life_time = bot_grenade_life_time;
                weapons->RS_fireWeapon(1);
            }
        }
    }
    if (RS_astGetProgress(animation) >= 1.0f) {
        RS_characterSetAction(bot->move->RS_getCharacter(), CHARACTER_STANDS);
        RS_botStartCommand(bot, bot->command);
    }
    return 1;
}

// Puts a waypoint into a list of places for taking cover, and makes the list longer if it has to. number: its place there, the first one is 1.
void RS_coverSetWaypoint(int waypoint, int list, int number)
{
    if (number > cover_lists[list].count) {
        CoverPlace *places = (CoverPlace *)RS_memAlloc(number * sizeof(CoverPlace), 0);
        int i;
        for (i = 0; i < cover_lists[list].count; i++)
            places[i] = cover_places[list][i];
        for (; i < number; i++) {
            places[i].waypoint = NO_WAYPOINT;
            places[i].losses = 0.0f;
        }
        if (cover_places[list])
            RS_memFree(cover_places[list]);
        cover_places[list] = places;
        cover_lists[list].count = number;
    }
    cover_places[list][number - 1].waypoint = waypoint;
}

// A bot starts to take cover when the flag of the level for that has the right value, and stops when it has not.
void RS_botCheckCover(AIbot *bot)
{
    if (bot->state_flags & BOT_STATE_NO_COVER)
        return;
    if (bot->cover_flag) {
        int is_needed = RS_isLevelFlagSet(bot->cover_flag);
        if (!bot->cover_flag_value)
            is_needed ^= 1;
        if (is_needed) {
            if (bot->state != BOT_TAKE_COVER)
                RS_botStartTakeCover(bot);
        } else if (bot->state == BOT_TAKE_COVER)
            RS_botStartCommand(bot, bot->command);
    }
}

// What a bot does in BOT_TAKE_COVER: it goes to its place, straight or along waypoints, and slows down in time. There it stands and looks at its target.
int RS_botUpdateTakeCover(AIbot *bot, Transform *transform)
{
    int waypoint = cover_places[bot->cover_list][bot->cover_place].waypoint;
    switch (bot->state_data.cover.is_there) {
    case 0:
        if (!bot->state_data.cover.has_route) {
            Vec3 place;
            place = RS_waypointGetPosition(waypoint);
            float distance = RS_vec3DistanceFlat(&place, &transform->position);
            float speed;
            if (RS_brakingDistance(transform->speed, bot->acceleration) > distance - 0.1f)
                speed = 0.0f;
            else
                speed = bot->run_speed;
            RS_botWalkTo(bot, transform, &place, speed, -1.0f, 0);
            RS_transformStraightenAround(transform, 1);
            if (distance < 0.2f)
                bot->state_data.cover.is_there = 1;
        } else if (RS_botWalkRoute(bot, transform, waypoint, &bot->state_data.cover.route, bot->run_speed, 0, 0, 0, 0))
            bot->state_data.cover.is_there = 1;
        break;
    case 1: {
        R3Object *target = RS_handleToObject(bot->targets.target);
        if (target) {
            RS_botTurnTo(bot, transform, &target->transform.position, 0);
            RS_transformStraightenAround(transform, 1);
        }
        RS_botWalk(bot, transform, 0.0f, 0);
        break;
    }
    }
    return 1;
}

// Chooses the best free place of a bot's cover list, if that is better than the one that it has: not too many bots may have been destroyed there. The bot
// reserves it. Then it looks for a route to its place, unless it has one.
void RS_botThinkTakeCover(AIbot *bot)
{
    int i = (bot->cover_place != NO_COVER_PLACE ? bot->cover_place : cover_lists[bot->cover_list].count) - 1;
    int best = -1;
    // From its own place, or from the last one, towards the better ones. The first one that is not free ends the search.
    for (; i >= 0 && RS_waypointGetFlags(cover_places[bot->cover_list][i].waypoint) & WAYPOINT_FREE; i--) {
        if (cover_places[bot->cover_list][i].losses < cover_lists[bot->cover_list].max_losses)
            best = i;
    }
    if (best >= 0) {
        if (bot->cover_place != NO_COVER_PLACE)
            RS_waypointReserve(cover_places[bot->cover_list][bot->cover_place].waypoint, 1);
        bot->cover_place = best;
        bot->state_data.cover.is_there = 0;
        RS_waypointReserve(cover_places[bot->cover_list][best].waypoint, 0);
        bot->state_data.cover.has_route = 0;
    }
    if (!bot->state_data.cover.has_route && bot->cover_place != NO_COVER_PLACE) {
        if (RS_botFindRoute(bot, cover_places[bot->cover_list][bot->cover_place].waypoint, &bot->state_data.cover.route, 0, 0))
            bot->state_data.cover.has_route = 1;
    }
}

// Gives a bot the command to wander. place and is_once: as for RS_botAddCommand.
void RS_botAddWanderCommand(AIbot *bot, int place, int is_once)
{
    RS_botAddCommand(bot, place, is_once, BOT_COMMAND_WANDER);
}

// Starts the command to wander (BOT_WANDER): the bot looks around first.
int RS_botStartWander(AIbot *bot)
{
    Transform *transform = &bot->move->object->transform;
    RS_botChangeState(bot, BOT_WANDER);
    RS_objectAddType(bot->move->object, GRP_BOT_HEARING);
    RS_botStartLookingAround(bot, transform);
    return 1;
}

// A bot that wanders stands and starts to look around, from where it points now.
void RS_botStartLookingAround(AIbot *bot, const Transform *transform)
{
    bot->state_data.wander.is_walking = 0;
    bot->state_data.wander.turn.heading = bot->state_data.wander.turn.start_heading = RS_transformGetHeading(transform);
    bot->state_data.wander.turn.is_half = 0;
}

// Looks how far away the target of a bot in BOT_ATTACK is: from far_distance on it uses another speed.
void RS_botThinkAttack(AIbot *bot)
{
    if (bot->far_distance >= 0.0f) {
        R3Object *target = (R3Object *)RS_handleToObject(bot->targets.target);
        if (target) {
            if (RS_vec3DistanceFlat(&bot->move->object->transform.position, &target->transform.position) < bot->far_distance)
                bot->state_data.attack.is_target_far = 0;
            else
                bot->state_data.attack.is_target_far = 1;
        }
    }
}

// A bot starts to attack from behind an object. At first it has none, and stays where it is.
int RS_botStartAttackBehindObject(AIbot *bot)
{
    RS_botChangeState(bot, BOT_ATTACK_BEHIND_OBJECT);
    bot->state_flags |= BOT_STATE_IGNORES_TARGETS;
    bot->state_data.hide.place = bot->move->object->transform.position;
    bot->state_data.hide.object = -1;
    return 1;
}

// A bot starts to get away from an object that it is afraid of (RS_botLookForGrenades finds that), until it is as far away as distance.
int RS_botStartFlee(AIbot *bot, int object, float distance)
{
    RS_botChangeState(bot, BOT_FLEE);
    bot->state_flags |= BOT_STATE_IGNORES_TARGETS;
    bot->state_data.flee.object = object;
    bot->state_data.flee.distance = distance;
    return 1;
}

// Gives a bot a BOT_COMMAND_SET_ATTACK_WAYPOINT, with one waypoint for each member of its squad. place and is_once: see RS_addBotCommand.
void RS_botAddSetAttackWaypointCommand(AIbot *bot, int place, int is_once, u16 waypoint_0, u16 waypoint_1, u16 waypoint_2, u16 waypoint_3,
                                       u16 waypoint_4, u16 waypoint_5, u16 waypoint_6, u16 waypoint_7, u16 waypoint_8, u16 waypoint_9)
{
    int index = RS_botAddCommand(bot, place, is_once, BOT_COMMAND_SET_ATTACK_WAYPOINT);
    bot->commands[index].waypoints[0] = waypoint_0;
    bot->commands[index].waypoints[1] = waypoint_1;
    bot->commands[index].waypoints[2] = waypoint_2;
    bot->commands[index].waypoints[3] = waypoint_3;
    bot->commands[index].waypoints[4] = waypoint_4;
    bot->commands[index].waypoints[5] = waypoint_5;
    bot->commands[index].waypoints[6] = waypoint_6;
    bot->commands[index].waypoints[7] = waypoint_7;
    bot->commands[index].waypoints[8] = waypoint_8;
    bot->commands[index].waypoints[9] = waypoint_9;
}

// Does BOT_COMMAND_SET_ATTACK_WAYPOINT: gives the bot a waypoint from which it attacks. If it leads a squad, every member gets one of its
// own, and may attack now.
int RS_botDoSetAttackWaypoint(AIbot *bot)
{
    bot->attack_waypoint = bot->commands[bot->command].waypoints[0];
    if (bot->squad) {
        for (int i = 1; i < bot->squad->size; i++) {
            if (bot->squad->members[i]) {
                bot->squad->members[i]->attack_waypoint = bot->commands[bot->command].waypoints[i];
                bot->squad->members[i]->state_flags &= ~BOT_STATE_IGNORES_TARGETS;
            }
        }
    }
    return 0;
}

// A bot starts to attack its target from attack_waypoint.
int RS_botStartAttackFromWaypoint(AIbot *bot)
{
    RS_botChangeState(bot, BOT_ATTACK_FROM_WAYPOINT);
    bot->state_flags |= BOT_STATE_IGNORES_TARGETS;
    return 1;
}

// What a bot does in BOT_ATTACK_FROM_WAYPOINT: it runs to attack_waypoint, and there it stands and turns to its target.
int RS_botUpdateAttackFromWaypoint(AIbot *bot, Transform *transform)
{
    Vec3 place;
    place = RS_waypointGetPosition(bot->attack_waypoint);
    if (RS_vec3DistanceFlat(&transform->position, &place) < transform->speed * 0.1f + 0.2f) {
        R3Object *target = RS_handleToObject(bot->targets.target);
        if (target)
            RS_botWalkTo(bot, transform, &target->transform.position, 0.0f, -1.0f, 0);
    } else
        RS_botWalkTo(bot, transform, &place, bot->run_speed, -1.0f, 0);
    RS_transformSetLevel(transform);
    return 1;
}

// A bot starts to attack from close by.
int RS_botStartAttackClose(AIbot *bot)
{
    RS_botChangeState(bot, BOT_ATTACK_CLOSE);
    bot->state_flags |= BOT_STATE_IGNORES_TARGETS | BOT_STATE_IGNORES_AIMING;
    bot->state_data.close_attack.step = 0;
    bot->state_data.close_attack.time = 0.0f;
    return 1;
}

// A bot throws a grenade: its character plays the animation for that, and it does nothing else meanwhile. Returns 0 if what it moves is not a
// character.
int RS_botStartThrowGrenade(AIbot *bot)
{
    AIMOVEcharacter *move = bot->move->RS_getCharacterMove();
    if (!move)
        return 0;
    RS_botChangeState(bot, BOT_THROW_GRENADE);
    bot->state_flags |= BOT_STATE_IGNORES_TARGETS | BOT_STATE_IGNORES_COMMANDS | BOT_STATE_IGNORES_AIMING | BOT_STATE_NO_COVER;
    RS_characterMovePlayAnimation(move, bot->move->RS_getCharacter()->RS_getGrenadeThrowAnimation(), 1.0f);
    bot->state_data.grenade.step = 0;
    return 1;
}

// Changes a list of places for taking cover. max_losses: no bot goes to a place where so many have been destroyed; recovery: how many losses are
// forgotten in a second.
void RS_coverSetLimits(int list, int max_losses, float recovery)
{
    cover_lists[list].max_losses = max_losses;
    cover_lists[list].recovery = recovery;
}

// Gives a bot a BOT_COMMAND_SET_COVER. place and is_once: see RS_addBotCommand.
// list: of places for taking cover; flag and is_set: it does so while this flag of the level has that value.
void RS_botAddSetCoverCommand(AIbot *bot, int place, int is_once, int list, int flag, int is_set)
{
    int index = RS_botAddCommand(bot, place, is_once, BOT_COMMAND_SET_COVER);
    bot->commands[index].cover.list = list;
    bot->commands[index].cover.flag = flag;
    bot->commands[index].cover.is_set = is_set;
}

// Does BOT_COMMAND_SET_COVER: the bot gets a list of places for taking cover, and the flag of the level that says when. It is done at once.
int RS_botDoSetCover(AIbot *bot)
{
    RS_botFreeCover(bot);
    bot->cover_flag = bot->commands[bot->command].cover.flag;
    bot->cover_flag_value = bot->commands[bot->command].cover.is_set;
    bot->cover_list = bot->commands[bot->command].cover.list;
    return 0;
}

}

// A bot starts to take cover. If it has no place for that it stays where it is until RS_botThinkTakeCover finds one.
void RS_botStartTakeCover(AIbot *bot)
{
    RS_botChangeState(bot, BOT_TAKE_COVER);
    bot->state_flags |= BOT_STATE_IGNORES_TARGETS;
    bot->more_flags |= BOT_BRAKES_AT_END;
    const BotKind &kind = bot_kinds[bot->kind];
    if (kind.flags & BOT_KIND_FACES_TARGET_LATER)
        bot->state_flags |= BOT_STATE_FACES_TARGET;
    if (bot->cover_place != NO_COVER_PLACE)
        bot->state_data.cover.is_there = 0;
    else
        bot->state_data.cover.is_there = 1;
    bot->state_data.cover.has_route = 0;
}
