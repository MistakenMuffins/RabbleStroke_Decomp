#include "characters/character.h"
#include "globals.h"
#include "models/model.h"

extern "C" {

// Goes on along a route: when the object is so near to a waypoint that it would be there in 20 frames, the next one is its turn. After
// the last one that the route has room for it looks for the rest of the way. result: gets the place of the waypoint that it goes to now. Returns 1 when it
// has reached the waypoint to, else 0; result is not set then.
int RS_roamAdvanceRoute(AIMOVEfreeRoaming *roaming, int to, WaypointRoute *route, Vec3 *result)
{
    R3Object *object = roaming->move->object;
    const Transform &transform = object->transform;
    int waypoint = route->waypoints[route->place];
    float distance = RS_waypointDistance(&object->transform.position, waypoint);
    float near_distance = transform.speed * 20.0f;
    if (distance < near_distance * frame_seconds) {
        roaming->waypoint = waypoint;
        if (waypoint == to)
            return 1;
        route->place++;
        if (route->place == MAX_ROUTE_WAYPOINTS) {
            int flags = roaming->RS_getWaypointFlags();
            if (!RS_waypointFindRoute(waypoint, to, route->waypoints, MAX_ROUTE_WAYPOINTS, flags, 0.0f, 0, 0)) {
                RS_debugPrint("\x1b[31mLD Fixable: Error! No route from %d to %d!\n", waypoint, to);
                return 0; // BUG: RS_roamFollowRoute turns towards result all the same, which is not set
            }
            route->place = 0;
        }
        waypoint = route->waypoints[route->place];
    }
    *result = RS_waypointGetPosition(waypoint);
    return 0;
}

// Lets a roaming object go to a waypoint (ROAMING_GO_TO_WAYPOINT): along a route, or straight ahead if there is none.
void RS_roamStartGoToWaypoint(AIMOVEfreeRoaming *roaming, int waypoint)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;
    RS_roamChangeState(roaming, ROAMING_GO_TO_WAYPOINT);
    roaming->state_data.waypoint.waypoint = waypoint;
    if (!RS_findRoute(roaming, waypoint, &roaming->state_data.waypoint.route, 0.0f, 0, 0)) {
        roaming->state_data.waypoint.route.place = 0;
        roaming->state_data.waypoint.route.waypoints[0] = waypoint;
    }
}

// ROAMING_GO_TO_WAYPOINT, for one frame: the object follows its route, and stands still when it is there.
void RS_roamUpdateGoToWaypoint(AIMOVEfreeRoaming *roaming)
{
    int is_there = RS_followRoute(roaming, roaming->state_data.waypoint.waypoint, &roaming->state_data.waypoint.route);
    Transform &transform = roaming->move->object->RS_changeTransform();
    float speed = roaming->speed;
    if (speed > roaming->high_speed)
        speed = roaming->high_speed;
    RS_roamApproachSpeedDefault(roaming, &transform, speed);
    if (is_there)
        roaming->RS_stand();
}

// Lets a roaming object go along a path of waypoints (ROAMING_WAYPOINT_PATH), first to its first waypoint. mode: what it does after the
// last one, see WAYPOINT_PATH_...
void RS_roamStartWaypointPath(AIMOVEfreeRoaming *roaming, int path, int mode)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;
    RS_roamChangeState(roaming, ROAMING_WAYPOINT_PATH);
    roaming->state_data.waypoint_path.mode = mode;
    roaming->state_data.waypoint_path.place = 0;
    roaming->state_data.waypoint_path.path = path;
    if (!ai_waypoint_paths) {
        RS_debugPrint("\x1b[31mLD Fixable: Error! No waypoint paths, but a cpunch command was given to follow a waypoint path!\n");
        return;
    }
    if (!RS_findRoute(roaming, (u16)ai_waypoint_paths[path].waypoints[0], &roaming->state_data.waypoint_path.route, 0.0f, 0, 0))
        RS_debugPrint("\x1b[31mLD Fixable: Error! No route from %d to %d!\n", (u16)roaming->waypoint,
            ai_waypoint_paths[roaming->state_data.waypoint_path.path].waypoints[0]);
}

// The waypoint that it goes to now.
inline u16 RS_getPathWaypoint(const AIMOVEfreeRoaming *roaming)
{
    return ai_waypoint_paths[roaming->state_data.waypoint_path.path].waypoints[roaming->state_data.waypoint_path.place];
}

// There is no route from where the object is to that waypoint.
inline void RS_reportNoRoute(const AIMOVEfreeRoaming *roaming)
{
    RS_debugPrint("\x1b[31mLD Fixable: Error! No route from %d to %d!\n", (u16)roaming->waypoint,
        ai_waypoint_paths[roaming->state_data.waypoint_path.path].waypoints[roaming->state_data.waypoint_path.place]);
}

// ROAMING_WAYPOINT_PATH, for one frame: the object follows its route to a waypoint of its path. There it goes on to the next one, and
// after the last one it does what mode says. It stands still if there is no route.
void RS_roamUpdateWaypointPath(AIMOVEfreeRoaming *roaming)
{
    if (RS_followRoute(roaming, RS_getPathWaypoint(roaming), &roaming->state_data.waypoint_path.route)) {
        const WaypointPath *path = &ai_waypoint_paths[roaming->state_data.waypoint_path.path];
        int end;
        if (roaming->state_data.waypoint_path.mode != WAYPOINT_PATH_GOES_BACK) {
            roaming->state_data.waypoint_path.place++;
            end = path->count;
        } else {
            roaming->state_data.waypoint_path.place--;
            end = -1;
        }
        if (roaming->state_data.waypoint_path.place == end) {
            switch (roaming->state_data.waypoint_path.mode) {
            case WAYPOINT_PATH_BACK:
                roaming->state_data.waypoint_path.mode = WAYPOINT_PATH_GOES_BACK;
                roaming->state_data.waypoint_path.place = path->count - 2;
                if (!RS_findRoute(roaming, RS_getPathWaypoint(roaming), &roaming->state_data.waypoint_path.route, 0.0f, 0, 0)) {
                    RS_reportNoRoute(roaming);
                    roaming->RS_stand();
                    return;
                }
                break;
            case WAYPOINT_PATH_ROUND:
                roaming->state_data.waypoint_path.place = 0;
                if (!RS_findRoute(roaming, RS_getPathWaypoint(roaming), &roaming->state_data.waypoint_path.route, 0.0f, 0, 0)) {
                    RS_reportNoRoute(roaming);
                    roaming->RS_stand();
                    return;
                }
                break;
            case WAYPOINT_PATH_GOES_BACK:
                roaming->state_data.waypoint_path.mode = WAYPOINT_PATH_BACK;
                roaming->state_data.waypoint_path.place = 1;
                if (!RS_findRoute(roaming, RS_getPathWaypoint(roaming), &roaming->state_data.waypoint_path.route, 0.0f, 0, 0)) {
                    RS_reportNoRoute(roaming);
                    roaming->RS_stand();
                    return;
                }
                break;
            case WAYPOINT_PATH_ONCE:
                roaming->RS_stand();
                return;
            }
        } else if (!RS_findRoute(roaming, RS_getPathWaypoint(roaming), &roaming->state_data.waypoint_path.route, 0.0f, 0, 0)) {
            roaming->RS_stand();
            return;
        }
    }
    Transform &transform = roaming->move->object->RS_changeTransform();
    float speed = roaming->speed;
    if (speed > roaming->high_speed)
        speed = roaming->high_speed;
    RS_roamApproachSpeedDefault(roaming, &transform, speed);
}

// The flags that a waypoint needs so that a roaming object may use it: they depend on the side that the object is on.
int RS_roamGetWaypointFlags(AIMOVEfreeRoaming *roaming)
{
    return roaming->RS_getWaypointFlags();
}

// Finds a route along waypoints from where a roaming object is to one of them. Only waypoints that its side may use are on it.
int RS_roamFindRoute(AIMOVEfreeRoaming *roaming, int to, WaypointRoute *route, float distance, u16 *place, float *rest)
{
    roaming->flags &= ~ROAMING_NOTICES_CIRCLES;
    int flags = roaming->RS_getWaypointFlags();
    if ((u16)roaming->waypoint == NO_WAYPOINT)
        roaming->waypoint = RS_waypointFindNearest(&roaming->move->object->transform.position, flags, 10000000.0f);
    if (!RS_waypointFindRoute((u16)roaming->waypoint, to, route->waypoints, MAX_ROUTE_WAYPOINTS, flags, distance, place, rest))
        return 0;
    route->place = 0;
    return 1;
}

// Turns a roaming object along a route, for one frame. Returns 1 when it has reached the last waypoint.
int RS_roamFollowRoute(AIMOVEfreeRoaming *roaming, int to, WaypointRoute *route)
{
    Vec3 place;
    if (RS_roamAdvanceRoute(roaming, to, route, &place))
        return 1;
    float ahead;
    int is_avoiding;
    RS_roamSteerTowards(roaming, &roaming->move->object->RS_changeTransform(), &place, &ahead, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 0, 0.0f, 0);
    return 0;
}

// Lets a roaming object go to the nearest waypoint with some flags, if it can get to one.
void RS_roamGoToNearestWaypoint(AIMOVEfreeRoaming *roaming, int flags)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;
    int side_flags = roaming->RS_getWaypointFlags();
    if ((u16)roaming->waypoint == NO_WAYPOINT)
        roaming->waypoint = RS_waypointFindNearest(&roaming->move->object->transform.position, side_flags, 10000000.0f);
    int waypoint = RS_waypointFindNearestByRoute((u16)roaming->waypoint, flags | side_flags, side_flags);
    if (waypoint != NO_WAYPOINT)
        roaming->RS_startGoToWaypoint(waypoint);
}

// How far a waypoint is away from a roaming object.
float RS_roamWaypointDistance(AIMOVEfreeRoaming *roaming, int waypoint)
{
    return RS_waypointDistance(&roaming->move->object->transform.position, waypoint);
}

}
