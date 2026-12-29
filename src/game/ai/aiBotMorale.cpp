#include "characters/character.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "math_asm.h"

extern "C" {

// Starts BOT_COMMAND_RUN_AWAY: the bot runs to the nearest waypoint for that. If something is in the way it takes a route along others. If there is no
// such waypoint it runs away from its target, or in any direction if it has none. Mostly it looks at its target for 4 to 10 seconds first, and only walks.
int RS_botStartRunAway(AIbot *bot)
{
    RS_botChangeState(bot, BOT_RUN_AWAY);
    bot->state_flags |= BOT_STATE_IGNORES_TARGETS;
    R3Object *object = bot->move->object;
    Transform *transform = &object->transform;
    int flags = RS_botGetWaypointFlags(bot);
    bot->state_data.run_away.waypoint = RS_waypointFindNearest(&object->transform.position, flags | WAYPOINT_DEFENCE | WAYPOINT_THIRD_KIND, 10000000.0f);
    if (bot->state_data.run_away.waypoint != NO_WAYPOINT) {
        bot->state_data.run_away.step = RUN_AWAY_STRAIGHT;
        Vec3 place;
        place = RS_waypointGetPosition(bot->state_data.run_away.waypoint);
        if (!RS_lineIsFree(&object->transform.position, &place, bot_way_height, bot_way_radius, 0, -1, 0, 0, 0, 0, 0, 0)) {
            bot->waypoint = RS_waypointFindNearest(&object->transform.position, flags, 10000000.0f);
            if (bot->waypoint != NO_WAYPOINT && RS_botFindRoute(bot, bot->state_data.run_away.waypoint, &bot->state_data.run_away.route, 0, 0) == 1)
                bot->state_data.run_away.step = RUN_AWAY_ROUTE;
        }
    } else {
        bot->state_data.run_away.step = RUN_AWAY_FROM_TARGET;
        R3Object *target = RS_handleToObject(bot->targets.target);
        if (target) {
            bot->state_data.run_away.way.RS_setDifference(object->transform.position, target->transform.position);
            RS_rotateAroundAxisDeg(bot->state_data.run_away.way, bot->state_data.run_away.way, y_vector, RS_randRange(-30.0f, 30.0f));
            RS_vec3Normalize(&bot->state_data.run_away.way);
        } else {
            float angle = RS_randFloatMax(6.2831855f);
            float cosine;
            float sine = RS_sinCos(&cosine, angle);
            bot->state_data.run_away.way.u.values[0] = sine;
            bot->state_data.run_away.way.u.values[1] = 0.0f;
            bot->state_data.run_away.way.u.values[2] = cosine;
        }
    }
    if ((RS_randInt() & 0xff) < 96)
        bot->state_data.run_away.look_time = 0.0f;
    else
        bot->state_data.run_away.look_time = RS_randRange(4.0f, 10.0f);
    bot->state_data.run_away.time = 0.0f;
    bot->state_data.run_away.last_place = transform->position;
    bot->state_data.run_away.distance = 0.0f;
    return 1;
}

// What a bot does in BOT_RUN_AWAY: it runs to its waypoint, along its route, or away from its target. In look_time it walks and looks at its target. When
// it is there it stands and looks at its target. Returns 0 when its courage is above 50 again, by more than a fifth of what max_courage has above that.
int RS_botUpdateRunAway(AIbot *bot, Transform *transform)
{
    int is_last = 1;
    Vec3 place;
    switch (bot->state_data.run_away.step) {
    case RUN_AWAY_STRAIGHT:
        place = RS_waypointGetPosition(bot->state_data.run_away.waypoint);
        break;
    case RUN_AWAY_ROUTE:
        RS_botWalkRoute(bot, transform, bot->state_data.run_away.waypoint, &bot->state_data.run_away.route, bot->run_speed, &place, 1, 0, 0);
        if (bot->state_data.run_away.route.waypoints[bot->state_data.run_away.route.place] != bot->state_data.run_away.waypoint)
            is_last = 0;
        break;
    case RUN_AWAY_FROM_TARGET: // it walks here already, and then once more below, like the others
        place.RS_setAlong(transform->position, bot->state_data.run_away.way, 30.0f);
        RS_botWalkTo(bot, transform, &place, bot->run_speed, -1.0f, 0);
        break;
    case RUN_AWAY_STANDS: {
        R3Object *target = RS_handleToObject(bot->targets.target);
        if (target)
            RS_botTurnTo(bot, transform, &target->transform.position, 0);
        RS_botWalk(bot, transform, 0.0f, 0);
        break;
    }
    }
    if (bot->state_data.run_away.step != RUN_AWAY_STANDS) {
        if (bot->state_data.run_away.look_time != 0.0f) {
            R3Object *target = RS_handleToObject(bot->targets.target);
            if (target)
                RS_botTurnTo(bot, transform, &target->transform.position, 0);
            else
                bot->state_data.run_away.look_time = 0.0f;
        }
        if (bot->state_data.run_away.look_time == 0.0f)
            RS_botWalkTo(bot, transform, &place, bot->run_speed, -1.0f, 0);
        else {
            Vec3 way;
            way.RS_setDifference(place, transform->position);
            RS_botWalk(bot, transform, bot->walk_speed, &way);
            bot->state_data.run_away.look_time -= frame_seconds;
            if (bot->state_data.run_away.look_time < 0.0f)
                bot->state_data.run_away.look_time = 0.0f;
            if (bot->move->RS_getCharacter()) {
                AIMOVEcharacter *move = bot->move->RS_getCharacterMove();
                if (move)
                    move->action_delay = 0.0f;
            }
        }
        if (RS_vec3DistanceFlat(&transform->position, &place) < 4.0f && is_last == 1)
            bot->state_data.run_away.step = RUN_AWAY_STANDS;
    }
    RS_transformSetLevel(transform);
    return bot->courage <= (bot->max_courage - 50.0f) * 0.2f + 50.0f;
}

// Takes some courage off a bot, for example when something has hit it. If it had more than 50 until now, it may run away again when little is left.
// With an amount below 0 it gets some back.
void RS_botLoseCourage(AIbot *bot, float amount)
{
    if (amount > 0.0f && bot->courage > 50.0f)
        bot->may_run_away = 1;
    bot->courage -= amount;
    if (amount > 0.0f) {
        if (bot->courage < 0.0f)
            bot->courage = 0.0f;
    } else if (bot->courage > bot->max_courage)
        bot->courage = bot->max_courage;
}

// How much courage the bots near an object lose when it is destroyed (RS_aiOnDestroyed): twice as much for the three kinds of Imperial officers.
float RS_objectGetCourageLoss(const L3Dobject *l3d_obj)
{
    switch (l3d_obj->object_class) {
    case L3D_CLASS_IMPERIAL_OFFICER_BLACK:
    case L3D_CLASS_IMPERIAL_OFFICER_TAN:
    case L3D_CLASS_IMPERIAL_OFFICER_SECURITY:
        return 10.0f;
    default:
        return 5.0f;
    }
}

// Gives a bot a BOT_COMMAND_RUN_AWAY. place and is_once: see RS_addBotCommand.
void RS_botAddRunAwayCommand(AIbot *bot, int place, int is_once)
{
    RS_botAddCommand(bot, place, is_once, BOT_COMMAND_RUN_AWAY);
}

// The part of BOT_RUN_AWAY that is not needed in every frame: every second it looks how far the bot is from where it started. When that
// has changed by less than 1, the bot gives up and stands.
void RS_botThinkRunAway(AIbot *bot, float seconds)
{
    if (seconds > 0.0f) {
        bot->state_data.run_away.time += seconds;
        if (bot->state_data.run_away.time > 1.0f) {
            float distance = RS_vec3Distance(&bot->state_data.run_away.last_place, &bot->move->object->transform.position);
            if (RS_abs(distance - bot->state_data.run_away.distance) < 1.0f)
                bot->state_data.run_away.step = RUN_AWAY_STANDS;
            else {
                bot->state_data.run_away.distance = distance;
                bot->state_data.run_away.time = 0.0f;
            }
        }
    }
}

}
