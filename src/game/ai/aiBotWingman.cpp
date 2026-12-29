#include "characters/character.h"
#include "collision/model_ray.h"
#include "globals.h"
#include "graphics/view.h"
#include "levels/level_numbers.h"
#include "models/model.h"
#include "player/player.h"
#include "tiles/tile_map.h"

// A place next to a player, seen from him.
struct CompanionPlace {
    float side;
    float ahead;
};

// A bot becomes the companion of a player and does what he wants: see BOT_ORDER_... If nobody sees it when it starts to stay with him, it is
// put on the way that leads from it to him: to the waypoint there that is nearest to him and out of view. Returns 0 if it goes on with something else.
int RS_botSetPlayerOrder(AIbot *bot, int player, int order)
{
    int i;
    for (i = 0; i < bot->command_count; i++) {
        if (bot->commands[i].kind == BOT_COMMAND_FOLLOW_PLAYER)
            break;
    }
    if (i != bot->command_count)
        bot->commands[i].companion.order = order;
    if (bot->player == -1) {
        RS_playerAddWingman(&ai_shared, bot->move, player);
        bot->player = player;
    }
    bot->player_order = order;
    if (order == BOT_ORDER_LOOK_AROUND)
        RS_botStartCompanionLookAround(bot);
    else if (order == BOT_ORDER_STAND)
        RS_botStartStand(bot);
    else if (order == BOT_ORDER_NONE)
        return 0;
    else {
        RS_botChangeState(bot, BOT_FOLLOW_PLAYER);
        bot->state_flags |= BOT_STATE_IGNORES_TARGETS;
        bot->flags &= ~BOT_TURNS_WALKING;
        bot->give_way_distance = 1.0f;
        bot->acceleration = 8.0f;
        int part;
        if ((RS_levelHistoryGet(&part, 0) != LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE || part) && !(bot->more_flags & BOT_NO_COMPANION_TARGETS))
            RS_botTargetsSetDefault(&bot->targets, bot);
        bot->state_data.companion.side = RS_playerGetWingmanIndex(&ai_shared, bot->move, bot->player);
        bot->state_data.companion.distances[1] = bot->state_data.companion.distances[0] = 0.0f;
        if (!RS_sphereInAnyView(&bot->move->object->transform.position, 2.0f)) {
            int flags = RS_botGetWaypointFlags(bot);
            if (bot->waypoint == NO_WAYPOINT)
                bot->waypoint = RS_waypointFindNearest(&bot->move->object->transform.position, flags, 10000000.0f);
            int to = ai_shared.RS_getPlayer(0)->side_2_waypoint;
            if (bot->waypoint != NO_WAYPOINT && to != NO_WAYPOINT) {
                u16 route[128];
                if (RS_waypointFindRoute(bot->waypoint, to, route, 128, flags, 0.0f, 0, 0)) {
                    for (i = 0; i < 128; i++) {
                        if (route[i] == to)
                            break;
                    }
                    for (; i >= 0; i--) {
                        Vec3 place;
                        place = RS_waypointGetPosition(route[i]);
                        if (!RS_sphereInAnyView(&place, 2.0f)) {
                            bot->move->object->RS_changeTransform().position = place;
                            bot->move->object->RS_applyTransform();
                            AIMOVEcharacter *move = bot->move->RS_getCharacterMove();
                            if (move)
                                move->RS_setPlace(place);
                            bot->last_place = place;
                            break;
                        }
                    }
                }
            }
        }
    }
    bot->state_data.companion.has_route = 0;
    bot->state_data.companion.unseen_time = 0.0f;
    return 1;
}

// How far something goes while its speed changes to another one. acceleration: below 0 if it gets slower.
inline float RS_changeDistance(float speed, float new_speed, float acceleration)
{
    float time = (new_speed - speed) / acceleration;
    return speed * time + 0.5f * acceleration * time * time;
}

extern "C" {

// What the companion of a player does in BOT_FOLLOW_PLAYER. It walks to its place next to him, straight or along waypoints, slows down in time and then goes as fast as
// he does. When it is near him, or not far in front of him, it stands and turns to its target, or to him.
int RS_botUpdateFollowPlayer(AIbot *bot, Transform *transform)
{
    R3Object *object = player_manager->RS_getObject(bot->player);
    if (!object)
        return 1;
    const Transform *player = &object->transform;
    float distance = RS_vec3DistanceFlat(&transform->position, &object->transform.position);
    {
        int first = 0;
        if (bot->more_flags & BOT_STAYS_CLOSE)
            first = 2;
        const CompanionPlace places[4] = {{1.0f, -1.0f}, {-1.0f, -1.0f}, {0.7f, -0.3f}, {-0.7f, -0.3f}};
        for (int i = 0; i < 2; i++) {
            Vec3 place;
            place.RS_setAlong(player->position, player->rotation[2], places[first + i].ahead);
            place.RS_addScaled(player->rotation[0], places[first + i].side);
            if (i == bot->state_data.companion.side)
                bot->state_data.companion.place = place;
            bot->state_data.companion.distances[i] = RS_vec3DistanceFlat(&transform->position, &place);
        }
    }
    int is_at_gun = 0;
    if (player_manager->RS_getPlayer(bot->player))
        is_at_gun = player_manager->RS_getPlayer(bot->player)->type == PLAYERcraft::PLAYER_TYPE_IMPERIAL_TRIPOD_GUN;
    if (bot->state_data.companion.has_route) {
        float near_distance = bot->more_flags & BOT_STAYS_CLOSE ? 0.3f : 4.0f;
        if (distance < near_distance && !is_at_gun) {
            if (transform->speed == 0.0f) {
                R3Object *target = RS_handleToObject(bot->targets.target);
                const Vec3 *look_at = &player->position;
                if (target)
                    look_at = &target->transform.position;
                RS_botTurnTo(bot, transform, look_at, 0);
                RS_transformSetLevel(transform);
            } else
                RS_botWalk(bot, transform, 0.0f, 0);
        } else if (RS_vec3DistanceFlat(&transform->position, &object->transform.position) > 3.0f || is_at_gun) {
            int is_link;
            Vec3 link_place;
            int is_there = RS_botWalkRoute(bot, transform, bot->state_data.companion.waypoint, &bot->state_data.companion.route, bot->run_speed, 0, 0,
                                           &is_link, &link_place);
            RS_transformSetLevel(transform);
            if (is_there)
                bot->state_data.companion.has_route = 0;
            else if (is_link)
                RS_botJumpTo(bot, transform, &link_place);
        } else {
            RS_botWalkTo(bot, transform, &object->transform.position, 0.0f, -1.0f, 0);
            RS_transformSetLevel(transform);
        }
    } else {
        OBJcharacter *character = bot->move->RS_getCharacter();
        if (character && character->action == CHARACTER_CROUCHES)
            return 1;
        Vec3 place;
        place = bot->state_data.companion.place;
        Vec3 way;
        way.RS_setDifference(player->position, transform->position);
        float ahead = way.RS_dot(player->rotation[2]);
        float place_distance = RS_vec3DistanceFlat(&transform->position, &place);
        if (distance > 4.0f)
            ahead = 0.0f;
        R3Object *target = 0;
        if (place_distance < 0.3f && player->speed == 0.0f)
            target = RS_handleToObject(bot->targets.target);
        float near_distance = bot->more_flags & BOT_STAYS_CLOSE ? 0.3f : 2.0f;
        if (target) {
            RS_botWalkTo(bot, transform, &target->transform.position, 0.0f, -1.0f, 0);
            RS_transformSetLevel(transform);
        } else if ((distance < near_distance || ahead < 0.0f) && !is_at_gun) {
            if (transform->speed == 0.0f) {
                target = RS_handleToObject(bot->targets.target);
                const Vec3 *look_at = &player->position;
                if (target)
                    look_at = &target->transform.position;
                RS_botTurnTo(bot, transform, look_at, 0);
                RS_transformSetLevel(transform);
            } else
                RS_botWalk(bot, transform, 0.0f, 0);
        } else {
            float end_speed = 0.0f;
            float stop_distance = RS_changeDistance(transform->speed, end_speed, -bot->acceleration) + 0.1f;
            float speed;
            if (place_distance < 0.1f || stop_distance >= place_distance)
                speed = end_speed;
            else {
                float rest = place_distance - stop_distance;
                float start = bot->more_flags & BOT_STAYS_CLOSE ? 0.3f : 1.0f;
                if (rest > 2.0f)
                    speed = bot->sprint_speed;
                else if (rest > start)
                    speed = (rest - start) * (1.0f / (2.0f - start)) * (bot->sprint_speed - player->speed) + player->speed;
                else
                    speed = player->speed;
            }
            if (transform->speed == 0.0f && speed == 0.0f)
                place = player->position;
            RS_botWalkTo(bot, transform, &place, speed, -1.0f, 0);
            RS_transformSetLevel(transform);
        }
    }
    return 1;
}

// Whether a sphere is out of the first player's view.
inline int RS_isOutOfView(const Vec3 &place, float radius) { return !RS_sphereInView(&place, radius, &RS_viewGet(0)->camera->planes); }

// What the companion of a player does not do in every frame. It looks whether it can walk straight to its place next to the player; if not, or if
// there is a place for jumping near it, it takes a route. It goes through doors in its way while the player does not look, and if it is stuck between
// the camera and something else and out of view for a second, it is put in front of the camera. BUG: the first call of RS_lineIsFree gets RAY_BOXES |
// RAY_DEFAULT_SHAPE as the number of hidden objects, not as its flags.
void RS_botThinkFollowPlayer(AIbot *bot, float seconds)
{
    R3Object *object = bot->move->object;
    const Transform *transform = &object->transform;
    GroundHit hit;
    if (RS_waypointDistanceToJump(&object->transform.position) < 6.0f || !RS_lineIsFree(&object->transform.position, &bot->state_data.companion.place,
        bot_way_height, bot_way_radius, &hit, 0, 0, 0, 0, RAY_BOXES | RAY_DEFAULT_SHAPE, 0, 0)) {
        int waypoint = RS_waypointFindNearest(&bot->state_data.companion.place, 0, 5.0f);
        if (waypoint != NO_WAYPOINT) {
            bot->state_data.companion.waypoint = waypoint;
            bot->waypoint = RS_waypointFindNearest(&object->transform.position, 0, 5.0f);
            if (bot->waypoint != NO_WAYPOINT) {
                int is_link;
                Vec3 link_place;
                if (RS_botFindRoute(bot, bot->state_data.companion.waypoint, &bot->state_data.companion.route, &is_link, &link_place) == 1) {
                    bot->state_data.companion.has_route = 1;
                    if (is_link) {
                        RS_botJumpTo(bot, &bot->move->object->RS_changeTransform(), &link_place);
                        bot->move->object->RS_applyTransform();
                    }
                }
            }
        } else
            bot->state_data.companion.has_route = 0;
    } else
        bot->state_data.companion.has_route = 0;

    GroundHit ahead_hit;
    if (RS_collideSweep(&transform->position, &transform->rotation[2], 1.0f, bot_way_radius, RAY_OBJECTS, &ahead_hit, companion_door_types, 1, 0, 0)) {
        Vec3 place;
        place.RS_setAlong(transform->position, transform->rotation[2], 1.0f);
        if (RS_isOutOfView(place, 1.0f)) {
            object->RS_changeTransform().position = place;
            object->RS_applyTransform();
            bot->last_place = place;
            AIMOVEcharacter *move = bot->move->RS_getCharacterMove();
            if (move)
                move->RS_setPlace(place);
        }
    }

    int is_free = 1;
    NearbyEntry *nearby = bot->move->RS_getNearby();
    if (nearby && nearby->touch_flags & NEARBY_TOUCHES_BLOCKER) {
        int visible_views = RS_modelInstanceGetVisibleViews(object->model_handle);
        if (!visible_views) {
            bot->state_data.companion.unseen_time += seconds;
            if (bot->state_data.companion.unseen_time < 1.0f)
                is_free = 0;
            else {
                const ViewCamera *camera = RS_viewGet(0)->camera;
                Vec3 place;
                place.RS_setAlong(camera->draw_position, camera->forward[0], 1.0f);
                place.u.values[1] = transform->position.u.values[1];
                object->RS_changeTransform().position = place;
                object->RS_applyTransform();
                bot->state_data.companion.has_route = 0;
            }
        }
    }
    if (is_free)
        bot->state_data.companion.unseen_time = 0.0f;
}

// A bot stops being the companion of its player, if it is one.
void RS_botLeavePlayer(AIbot *bot)
{
    if (bot->player != -1) {
        RS_playerLoseWingman(&ai_shared, bot->move, bot->player);
        bot->player = -1;
    }
}

// Gives a bot a BOT_COMMAND_FOLLOW_PLAYER. If it has one already, that and all commands before it are removed. place and is_once: see RS_addBotCommand;
// player: which one, or -1; order: see BOT_ORDER_...
void RS_botAddFollowPlayerCommand(AIbot *bot, int place, int is_once, signed char player, int order)
{
    int i = RS_findFollowCommand(bot);
    if (i != bot->command_count) {
        for (int j = i; j >= 0; j--)
            RS_botRemoveCommand(bot, j);
    }
    int index = RS_botAddCommand(bot, place, is_once, BOT_COMMAND_FOLLOW_PLAYER);
    bot->commands[index].companion.player = player;
    bot->commands[index].companion.order = order;
}

// The companion of a player gets new targets: from now on it only attacks objects of one type, and it looks around for them at first.
void RS_botAttackForPlayer(AIbot *bot, int player, int object_type)
{
    RS_botTargetsClear(&bot->targets);
    RS_botTargetsAddType(&bot->targets, object_type, 100);
    RS_botSetPlayerOrder(bot, player, BOT_ORDER_LOOK_AROUND);
}

// Starts BOT_COMMAND_FOLLOW_PLAYER: the bot becomes the companion of a player. Its shots do hardly any damage then. Returns 0 if there is no player.
int RS_botStartFollowPlayer(AIbot *bot)
{
    if (bot->commands[bot->command].companion.player == -1)
        return 0;
    RS_botSetDamage(bot, 1);
    bot->flags |= BOT_NEVER_RUNS_AWAY;
    bot->more_flags |= BOT_IGNORES_AIMING_TOO;
    return RS_botSetPlayerOrder(bot, bot->commands[bot->command].companion.player, bot->commands[bot->command].companion.order);
}

// The bot of a player starts to look around, from where it points now.
void RS_botStartCompanionLookAround(AIbot *bot)
{
    RS_botChangeState(bot, BOT_LOOK_AROUND);
    bot->state_data.turn.heading = bot->state_data.turn.start_heading = RS_transformGetHeading(&bot->move->object->transform);
    bot->state_data.turn.is_half = 0;
}

// What the bot of a player does in BOT_LOOK_AROUND: it turns to one side, until it has turned all the way round. Then it stays with the player again.
int RS_botUpdateCompanionLookAround(AIbot *bot, Transform *transform)
{
    float wanted = bot->state_data.turn.heading + 0.5235988f; // 30 degrees
    if (wanted > 6.2831855f)
        wanted -= 6.2831855f;
    float heading;
    RS_botWalkHeading(bot, transform, wanted, 0.0f, &heading, -1.0f);
    RS_transformSetLevel(transform);
    bot->state_data.turn.heading = heading;
    float turn = RS_angleDistance(heading, bot->state_data.turn.start_heading);
    if (turn > 0.0f)
        bot->state_data.turn.is_half = 1;
    else if (turn < 0.0f && bot->state_data.turn.is_half == 1)
        RS_botSetPlayerOrder(bot, bot->player, 0);
    return 1;
}

// The bot stands where it is, because the player has told it to.
void RS_botStartStand(AIbot *bot)
{
    RS_botChangeState(bot, BOT_STAND);
    bot->state_flags |= BOT_STATE_IGNORES_TARGETS;
}

// What a bot does in BOT_STAND: it stops and stands there.
int RS_botUpdateStand(AIbot *bot, Transform *transform)
{
    RS_botWalk(bot, transform, 0.0f, 0);
    return 1;
}

}

// How far a bot is away from the two places next to its player. With that, two companions share them out (RS_wingmenShareOutPlaces).
void RS_botGetCompanionDistances(AIbot *bot, float *distances)
{
    distances[0] = bot->state_data.companion.distances[0];
    distances[1] = bot->state_data.companion.distances[1];
}

// Says which of the two places next to its player a bot takes. Its caller has shared them out between two companions (RS_wingmenShareOutPlaces).
void RS_botSetCompanionSide(AIbot *bot, int side)
{
    bot->state_data.companion.side = side;
}
