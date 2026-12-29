#include "characters/character.h"
#include "models/model.h"

extern "C" {

// Lets a bot walk along a route to a waypoint for one frame. Returns 1 when it is there. After the last waypoint of the route it looks for the rest of
// the way. The parameters: see character.h.
int RS_botWalkRoute(AIbot *bot, Transform *transform, int to, WaypointRoute *route, float speed, Vec3 *next_place, int is_standing, int *is_link,
                    Vec3 *link_place)
{
    Vec3 place;
    if (!next_place)
        next_place = &place;
    if (is_link)
        *is_link = 0;
    int waypoint = route->waypoints[route->place];
    *next_place = RS_waypointGetPosition(waypoint);
    float distance = RS_vec3DistanceFlat(&transform->position, next_place);
    if (!is_standing && bot->more_flags & BOT_BRAKES_AT_END && waypoint == to) {
        if (RS_brakingDistance(transform->speed, bot->acceleration) > distance - 0.1f)
            speed = 0.0f;
    }
    float near_distance = transform->speed * 0.1f;
    if (near_distance < 0.1f)
        near_distance = 0.1f;
    if (distance < near_distance) {
        bot->waypoint = waypoint;
        if (waypoint == to)
            return 1;
        route->place++;
        if (route->place == MAX_ROUTE_WAYPOINTS) {
            if (!RS_waypointFindRoute(waypoint, to, route->waypoints, MAX_ROUTE_WAYPOINTS, WAYPOINT_FOR_BOTS, 0.0f, 0, 0)) {
                RS_debugPrint("\x1b[31mLD Fixable: Error! No route from %d to %d!\n", waypoint, to);
                return 0;
            }
            route->place = 0;
        }
        if (is_link && RS_waypointHasLink(bot->waypoint, route->waypoints[route->place], WAYPOINT_LINK_JUMP)) {
            *is_link = 1;
            if (link_place)
                *link_place = RS_waypointGetPosition(route->waypoints[route->place]);
        }
        waypoint = route->waypoints[route->place];
    }
    *next_place = RS_waypointGetPosition(waypoint);
    if (!is_standing)
        RS_botWalkTo(bot, transform, next_place, speed, -1.0f, 0);
    return 0;
}

// Starts BOT_COMMAND_FOLLOW_ROUTE: the bot finds its way to the waypoint and reserves that. Returns 0 if there is no way.
int RS_botStartFollowRoute(AIbot *bot)
{
    RS_botChangeState(bot, BOT_FOLLOW_ROUTE);
    if (!RS_findBotRoute(bot, bot->commands[bot->command].waypoint, &bot->state_data.route, 0, 0)) {
        RS_debugPrint("\x1b[31mLD Fixable: Error! No route from %d to %d!\n", bot->waypoint, bot->commands[bot->command].waypoint);
        return 0;
    }
    bot->reserved_waypoint = bot->commands[bot->command].waypoint;
    RS_waypointReserve(bot->reserved_waypoint, 0);
    return 1;
}

// Starts BOT_COMMAND_FOLLOW_PATH: the bot walks along a path of waypoints. Returns 0 if there is no way to the first one.
int RS_botStartFollowPath(AIbot *bot)
{
    RS_botChangeState(bot, BOT_FOLLOW_PATH);
    bot->state_data.path.place = 0;
    if (!ai_waypoint_paths)
        RS_debugPrint("\x1b[31mLD Fixable: Error! No waypoint paths, but a cpunch command was given to follow a waypoint path!\n");
    else {
        if (RS_findBotRoute(bot, (u16)ai_waypoint_paths[bot->commands[bot->command].path.path].waypoints[0], &bot->state_data.path.route, 0, 0))
            return 1;
        RS_debugPrint("\x1b[31mLD Fixable: Error! No route from %d to %d!\n", bot->waypoint,
            ai_waypoint_paths[bot->commands[bot->command].path.path].waypoints[0]);
    }
    return 0;
}

// What a bot does in BOT_FOLLOW_PATH: it walks from one waypoint of the path to the next. At the end it stops, or goes back, or starts again with the first
// one. Returns 0 when it is done, or when there is no way to the next waypoint.
int RS_botUpdateFollowPath(AIbot *bot, Transform *transform)
{
    int index = bot->commands[bot->command].path.path;
    if (RS_botWalkRoute(bot, transform, (u16)ai_waypoint_paths[index].waypoints[bot->state_data.path.place], &bot->state_data.path.route,
                        bot->walk_speed, 0, 0, 0, 0)) {
        const WaypointPath *path = &ai_waypoint_paths[index];
        int end;
        if (bot->commands[bot->command].path.mode != WAYPOINT_PATH_GOES_BACK) {
            bot->state_data.path.place++;
            end = path->count;
        } else {
            bot->state_data.path.place--;
            end = -1;
        }
        if (bot->state_data.path.place == end) {
            switch (bot->commands[bot->command].path.mode) {
            case WAYPOINT_PATH_ONCE:
                RS_transformStraightenAround(transform, 1);
                return 0;
            case WAYPOINT_PATH_BACK:
                bot->commands[bot->command].path.mode = WAYPOINT_PATH_GOES_BACK;
                bot->state_data.path.place = path->count - 2;
                if (!RS_findBotRoute(bot, (u16)path->waypoints[bot->state_data.path.place], &bot->state_data.path.route, 0, 0)) {
                    RS_debugPrint("\x1b[31mLD Fixable: Error! No route from %d to %d!\n", bot->waypoint, path->waypoints[bot->state_data.path.place]);
                    return 0;
                }
                break;
            case WAYPOINT_PATH_ROUND:
                bot->state_data.path.place = 0;
                if (!RS_findBotRoute(bot, (u16)path->waypoints[bot->state_data.path.place], &bot->state_data.path.route, 0, 0)) {
                    RS_debugPrint("\x1b[31mLD Fixable: Error! No route from %d to %d!\n", bot->waypoint, path->waypoints[bot->state_data.path.place]);
                    return 0;
                }
                break;
            case WAYPOINT_PATH_GOES_BACK:
                bot->commands[bot->command].path.mode = WAYPOINT_PATH_BACK;
                bot->state_data.path.place = 1;
                if (!RS_findBotRoute(bot, (u16)path->waypoints[bot->state_data.path.place], &bot->state_data.path.route, 0, 0)) {
                    RS_debugPrint("\x1b[31mLD Fixable: Error! No route from %d to %d!\n", bot->waypoint, path->waypoints[bot->state_data.path.place]);
                    return 0;
                }
                break;
            }
        } else if (!RS_findBotRoute(bot, (u16)path->waypoints[bot->state_data.path.place], &bot->state_data.path.route, 0, 0))
            return 0;
    }
    RS_transformStraightenAround(transform, 1);
    return 1;
}

// The flags that a waypoint needs so that the bot may use it: the same for all bots.
int RS_botGetWaypointFlags(AIbot *bot)
{
    return WAYPOINT_FOR_BOTS;
}

// Finds a route from where a bot is to another waypoint; if there is none, the bot goes straight to that one. Returns whether there is one. is_link: may be
// 0, gets whether a WAYPOINT_LINK_JUMP leads to the first waypoint; link_place: may be 0, gets where that is then.
int RS_botFindRoute(AIbot *bot, int to, WaypointRoute *route, int *is_link, Vec3 *link_place)
{
    int is_found;
    if (is_link)
        *is_link = 0;
    if (bot->waypoint == NO_WAYPOINT)
        bot->waypoint = RS_waypointFindNearest(&bot->move->object->transform.position, WAYPOINT_FOR_BOTS, 10000000.0f);
    if (bot->waypoint != NO_WAYPOINT)
        is_found = RS_waypointFindRoute(bot->waypoint, to, route->waypoints, MAX_ROUTE_WAYPOINTS, WAYPOINT_FOR_BOTS, 0.0f, 0, 0);
    else
        is_found = 0;
    route->place = 0;
    if (!is_found) {
        route->waypoints[0] = to;
        return 0;
    }
    if (is_link) {
        if (RS_waypointHasLink(bot->waypoint, route->waypoints[route->place], WAYPOINT_LINK_JUMP)) {
            *is_link = 1;
            if (link_place)
                *link_place = RS_waypointGetPosition(route->waypoints[route->place]);
        }
    }
    return 1;
}

// Gives a bot a BOT_COMMAND_FOLLOW_ROUTE. place and is_once: see RS_addBotCommand.
void RS_botAddFollowRouteCommand(AIbot *bot, int place, int is_once, int waypoint)
{
    int index = RS_botAddCommand(bot, place, is_once, BOT_COMMAND_FOLLOW_ROUTE);
    bot->commands[index].waypoint = waypoint;
}

// What a bot does in BOT_FOLLOW_ROUTE: it walks along waypoints to the one of its command. Returns 0 when it is there.
int RS_botUpdateFollowRoute(AIbot *bot, Transform *transform)
{
    int is_there = RS_botWalkRoute(bot, transform, bot->commands[bot->command].waypoint, &bot->state_data.route, bot->walk_speed, 0, 0, 0, 0);
    RS_transformStraightenAround(transform, 1);
    return !is_there;
}

// Gives a bot a BOT_COMMAND_GO_TO_WAYPOINT. place and is_once: see RS_addBotCommand.
void RS_botAddGoToWaypointCommand(AIbot *bot, int place, int is_once, int waypoint)
{
    int index = RS_botAddCommand(bot, place, is_once, BOT_COMMAND_GO_TO_WAYPOINT);
    bot->commands[index].waypoint = waypoint;
}

// Starts BOT_COMMAND_GO_TO_WAYPOINT: the bot walks straight to a waypoint.
int RS_botStartGoToWaypoint(AIbot *bot)
{
    RS_botChangeState(bot, BOT_GO_TO_WAYPOINT);
    return 1;
}

// What a bot does in BOT_GO_TO_WAYPOINT: it walks straight to the waypoint of its command. Returns 0 when it is nearer than 2.
int RS_botUpdateGoToWaypoint(AIbot *bot, Transform *transform)
{
    Vec3 place;
    place = RS_waypointGetPosition(bot->commands[bot->command].waypoint);
    RS_botWalkTo(bot, transform, &place, bot->walk_speed, -1.0f, 0);
    RS_transformStraightenAround(transform, 1);
    return RS_vec3DistanceFlat(&place, &transform->position) >= 2.0f;
}

// Gives a bot a BOT_COMMAND_FOLLOW_PATH. place and is_once: see RS_addBotCommand.
// mode: see WAYPOINT_PATH_...
void RS_botAddFollowPathCommand(AIbot *bot, int place, int is_once, int path, int mode)
{
    int index = RS_botAddCommand(bot, place, is_once, BOT_COMMAND_FOLLOW_PATH);
    bot->commands[index].path.path = path;
    bot->commands[index].path.mode = mode;
}

}
