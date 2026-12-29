#include "characters/character.h"
#include "collision/model_ray.h"
#include "models/model.h"
#include "scripts/script.h"

extern "C" {

// What a bot does in BOT_FOLLOW_OBJECT: it walks along its route if it has one, else to its place next to the object. When it is there it is as fast as the
// object, before that it runs as fast as it can. Returns 0 when the object is gone.
int RS_botUpdateFollowObject(AIbot *bot, Transform *transform)
{
    R3Object *object = RS_handleToObject(bot->commands[bot->command].object.object);
    if (!object)
        return 0;
    if (bot->state_data.follow.has_route) {
        int is_there = RS_botWalkRoute(bot, transform, bot->state_data.follow.waypoint, &bot->state_data.follow.route, bot->run_speed, 0, 0, 0, 0);
        RS_transformSetLevel(transform);
        if (is_there)
            bot->state_data.follow.has_route = 0;
    } else {
        const Transform *other = &object->transform;
        Vec3 place;
        place.RS_setAlong(other->position, other->rotation[2], bot->commands[bot->command].object.ahead);
        place.RS_addScaled(other->rotation[0], bot->commands[bot->command].object.side);
        float speed;
        if (RS_vec3DistanceFlat(&transform->position, &place) < transform->speed * 0.2f + 1.0f && other->speed < bot->sprint_speed)
            speed = other->speed;
        else
            speed = bot->sprint_speed;
        if (other->speed == 0.0f && speed == 0.0f)
            RS_botWalk(bot, transform, speed, 0);
        else {
            RS_botWalkTo(bot, transform, &place, speed, -1.0f, 0);
            RS_transformStraightenAround(transform, 1);
        }
    }
    return 1;
}

// The part of BOT_FOLLOW_OBJECT that is not needed in every frame: when something stands between the bot and the object, it takes a route along waypoints.
void RS_botThinkFollowObject(AIbot *bot)
{
    R3Object *object = RS_handleToObject(bot->commands[bot->command].object.object);
    if (object) {
        R3Object *own_object = bot->move->object;
        GroundHit hit;
        int hidden = own_object->handle;
        if (!RS_lineIsFree(&own_object->transform.position, &object->transform.position, bot_way_height, bot_way_radius, &hit,
                bot->commands[bot->command].object.object, 0, 0, &hidden, 1, RAY_BOXES | RAY_DEFAULT_SHAPE, 0)) {
            if (!bot->state_data.follow.has_route) {
                bot->state_data.follow.has_route = 0;
                int waypoint = RS_waypointFindNearest(&object->transform.position, 0, 5.0f);
                bot->state_data.follow.waypoint = waypoint;
                if (waypoint != NO_WAYPOINT) {
                    bot->waypoint = RS_waypointFindNearest(&own_object->transform.position, 0, 5.0f);
                    if (bot->waypoint != NO_WAYPOINT && RS_botFindRoute(bot, bot->state_data.follow.waypoint, &bot->state_data.follow.route, 0, 0) == 1)
                        bot->state_data.follow.has_route = 1;
                }
            }
        } else
            bot->state_data.follow.has_route = 0;
    }
}

// Gives a bot a BOT_COMMAND_FOLLOW_OBJECT. place and is_once: see RS_addBotCommand.
// side and ahead: the place next to the object where it goes.
void RS_botAddFollowObjectCommand(AIbot *bot, int place, int is_once, int object_id, float side, float ahead)
{
    int index = RS_botAddCommand(bot, place, is_once, BOT_COMMAND_FOLLOW_OBJECT);
    bot->commands[index].object.id = object_id;
    bot->commands[index].object.side = side;
    bot->commands[index].object.ahead = ahead;
}

// Starts BOT_COMMAND_FOLLOW_OBJECT: the bot goes with an object, at a place next to it.
int RS_botStartFollowObject(AIbot *bot)
{
    RS_botChangeState(bot, BOT_FOLLOW_OBJECT);
    if (bot->commands[bot->command].object.id) {
        if (!RS_scriptResolveId(&bot->commands[bot->command].object.object, 1, bot->commands[bot->command].object.id, 0))
            bot->commands[bot->command].object.object = -1;
    } else
        bot->commands[bot->command].object.object = -1;
    bot->state_data.follow.has_route = 0;
    bot->state_data.follow.waypoint = NO_WAYPOINT;
    if (!RS_handleToObject(bot->commands[bot->command].object.object))
        bot->state_data.follow.unk_14 = 0;
    return 1;
}

}
