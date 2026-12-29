#include "characters/character.h"
#include "math_asm.h"
#include "objects/object_search.h"
#include "scripts/script.h"

extern "C" {

// What a bot does in BOT_GUARD: it stays near its object, or where it is if it has none. There it looks at its target, or else to the place that it has heard
// something from. When the object is farther away it goes there, at the same speed or faster.
int RS_botUpdateGuard(AIbot *bot, Transform *transform)
{
    const Vec3 *place;
    float speed;
    if (bot->commands[bot->command].object.object == -1) {
        place = &transform->position;
        speed = 0.0f;
    } else {
        R3Object *object = RS_handleToObject(bot->commands[bot->command].object.object);
        if (object) {
            place = &object->transform.position;
            speed = object->transform.speed;
        } else {
            place = &transform->position;
            speed = 0.0f;
        }
    }
    float distance = RS_vec3DistanceFlat(&transform->position, place);
    if (distance < 8.0f) {
        RS_botWalk(bot, transform, 0.0f, 0);
        R3Object *target = RS_handleToObject(bot->targets.target);
        if (target) {
            RS_botTurnTo(bot, transform, &target->transform.position, 0);
            RS_transformStraightenAround(transform, 1);
        } else if (bot->state_data.guard.is_looking == 1) {
            if (RS_abs(RS_botTurnTo(bot, transform, &bot->state_data.guard.place, 0)) < 0.08726646f) // 5 degrees
                bot->state_data.guard.is_looking = 0;
            RS_transformStraightenAround(transform, 1);
        }
    } else {
        float new_speed;
        if (distance < 10.0f)
            new_speed = speed;
        else if (speed < bot->run_speed)
            new_speed = bot->run_speed;
        else
            new_speed = bot->sprint_speed;
        bot->state_data.guard.is_looking = 0;
        RS_botWalkTo(bot, transform, place, new_speed, -1.0f, 0);
        RS_transformStraightenAround(transform, 1);
    }
    return 1;
}

// Gives a bot a BOT_COMMAND_GUARD. place and is_once: see RS_addBotCommand.
void RS_botAddGuardCommand(AIbot *bot, int place, int is_once, int object_id)
{
    int index = RS_botAddCommand(bot, place, is_once, BOT_COMMAND_GUARD);
    bot->commands[index].object.id = object_id;
}

// Starts BOT_COMMAND_GUARD: the bot stays near an object, or where it is if the command has none. Meanwhile it hears what
// happens near it, unless it is a bantha.
int RS_botStartGuard(AIbot *bot)
{
    RS_botChangeState(bot, BOT_GUARD);
    if (bot->kind != BOT_TYPE_BANTHA)
        RS_objectAddType(bot->move->object, GRP_BOT_HEARING);
    if (bot->commands[bot->command].object.id) {
        if (!RS_scriptResolveId(&bot->commands[bot->command].object.object, 1, bot->commands[bot->command].object.id, 0))
            bot->commands[bot->command].object.object = -1;
    } else
        bot->commands[bot->command].object.object = -1;
    bot->state_data.guard.is_looking = 0;
    return 1;
}

// The part of BOT_GUARD that is not needed in every frame: when the bot hears something near it, it looks there, or if that is a hit and the direction of
// the shot is known, to a place that the shot came from.
void RS_botThinkGuard(AIbot *bot)
{
    if (!bot->state_data.guard.is_looking) {
        HitNews news;
        if (RS_botGetHeardHit(&bot->hit_news, &news)) {
            bot->state_data.guard.is_looking = 1;
            bot->state_data.guard.place = news.position;
            if (news.flags & HIT_HAS_DIRECTION)
                bot->state_data.guard.place.RS_addScaled(news.direction, -30.0f);
        }
    }
}

// Gives a bot a BOT_COMMAND_STAND_AT_WAYPOINT. place and is_once: see RS_addBotCommand.
void RS_botAddStandAtWaypointCommand(AIbot *bot, int place, int is_once, int waypoint, int look_at)
{
    int index = RS_botAddCommand(bot, place, is_once, BOT_COMMAND_STAND_AT_WAYPOINT);
    bot->commands[index].stand.waypoint = waypoint;
    bot->commands[index].stand.look_at = look_at;
}

// Starts BOT_COMMAND_STAND_AT_WAYPOINT: the bot goes to a waypoint and stands there.
int RS_botStartStandAtWaypoint(AIbot *bot)
{
    RS_botChangeState(bot, BOT_STAND_AT_WAYPOINT);
    return 1;
}

// What a bot does in BOT_STAND_AT_WAYPOINT: it walks to the waypoint of its command. When it is nearer than 2 it stands and turns to the other
// waypoint.
int RS_botUpdateStandAtWaypoint(AIbot *bot, Transform *transform)
{
    Vec3 place;
    place = RS_waypointGetPosition(bot->commands[bot->command].stand.waypoint);
    if (RS_vec3DistanceFlat(&transform->position, &place) < 2.0f) {
        place = RS_waypointGetPosition(bot->commands[bot->command].stand.look_at);
        RS_botWalkTo(bot, transform, &place, 0.0f, -1.0f, 0);
    } else
        RS_botWalkTo(bot, transform, &place, bot->walk_speed, -1.0f, 0);
    RS_transformStraightenAround(transform, 1);
    return 1;
}

}

// Something can be heard: a hit, a shot or a player. Tells the bots that listen (GRP_BOT_HEARING) and are near enough, but at
// most the first 20 that it finds.
void RS_botsHearHit(const HitNews *news)
{
    int handles[20];
    Transform transform;
    const int types[2] = { GRP_BOT_HEARING, OBJECT_TYPE_COUNT };
    RS_transformReset(&transform);
    transform.position = news->position;

    int count = RS_objectFindInRange(handles, 20, &transform, max_hearing_distance, types);
    for (int i = 0; i < count; i++) {
        R3Object *object = RS_handleToObject(handles[i]);
        if (object) {
            AIMOVE *move = dynamic_cast<AIMOVE *>(object);
            if (move && move->bot) {
                float distance = RS_vec3Distance(&object->transform.position, &news->position);
                BotHitNews *hit_news = &move->bot->hit_news;
                if (distance < hit_news->hearing_distance)
                    RS_botHearHit(hit_news, news);
            }
        }
    }
}

// Constructor of what a bot has heard: nothing yet. At first it hears what is nearer than 20.
BotHitNews::BotHitNews()
{
    is_new = 0;
    hearing_distance = 20.0f;
}

// What a bot has heard last is not new any more: RS_botThink calls this at its end.
void RS_botForgetHit(BotHitNews *hit_news)
{
    hit_news->is_new = 0;
}

// A bot hears something near it.
void RS_botHearHit(BotHitNews *hit_news, const HitNews *news)
{
    hit_news->news = *news;
    hit_news->is_new = 1;
}

// Gets what a bot has just heard. Returns 0 if that is nothing.
int RS_botGetHeardHit(const BotHitNews *hit_news, HitNews *result)
{
    if (hit_news->is_new) {
        *result = hit_news->news;
        return 1;
    }
    return 0;
}
