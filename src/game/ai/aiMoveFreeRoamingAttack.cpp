#include "characters/character.h"
#include "globals.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_search.h"
#include "player/player.h"

extern "C" {

// ROAMING_FOLLOW_TARGET, for one frame: the object flies behind its target, at the distance from which it can shoot. The nearer it gets
// to that, the more it takes over the target's speed.
void RS_roamUpdateFollowTarget(AIMOVEfreeRoaming *roaming)
{
    float seconds = frame_seconds;
    Transform &transform = roaming->move->object->RS_changeTransform();
    R3Object *target = RS_handleToObject(roaming->state_data.attack.target.object_handle);
    if (!target) {
        int point = 0;
        if (roaming->target_players == 3) {
            int count = roaming->flock ? roaming->flock->member_count : 1;
            int player = RS_choosePlayerToAttack(&ai_shared, roaming->player_choice, count);
            if (player != -1)
                target = player_manager->RS_getObject(player);
        }
        if (!target) {
            WeaponTarget *found;
            target = RS_roamGetTarget(roaming, &found);
            if (!target) {
                if (roaming->flags & ROAMING_ON_GROUND)
                    RS_transformSetLevel(&transform);
                return;
            }
            point = found->point;
        }
        roaming->state_data.attack.target.object_handle = target->handle;
        roaming->state_data.attack.target.point = point;
    }

    RS_roamRemoveSway(roaming, &transform);
    float angle; // between the ways that the two point, in degrees
    RS_transformGetAngleTo(&transform, &angle, &target->transform.rotation[2], 2); // not used, it is worked out again below
    Vec3 place;
    Vec3 way;
    way.RS_setDifference(transform.position, target->transform.position);
    float distance = RS_vec3Length(&way);
    float range = RS_roamGetAttackDistance(roaming->move);
    if (RS_abs(range - distance) < range * 1.5f)
        RS_playerAddPursuer(&ai_shared, roaming->state_data.attack.target.object_handle);

    int is_player = RS_isPlayer(roaming->state_data.attack.target.object_handle);
    Sphere sphere; // not used
    if (!is_player)
        target->RS_calcSphere(&sphere);
    if (!target->RS_getAimPoint(roaming->state_data.attack.target.point, &place))
        place = target->transform.position;

    // This should make it notice only after its reaction time that the target turns: until then it goes on to where the target would be without that.
    // BUG: nothing sets lbl_800A2B14, so both rates are always 0 and it reacts at once.
    if (roaming->reaction_time != 0.0f) {
        float roll;
        float pitch;
        float heading;
        RS_transformGetAngles(&target->RS_seeTransform(), &roll, &pitch, &heading);
        float heading_rate;
        float pitch_rate;
        float last_seconds = lbl_800A2B14;
        if (last_seconds != 0.0f) {
            heading_rate = RS_angleDifference(heading, roaming->target_heading) / (last_seconds * game_frame_rate);
            pitch_rate = RS_angleDifference(pitch, roaming->target_pitch) / (last_seconds * game_frame_rate);
        } else {
            heading_rate = 0.0f;
            pitch_rate = 0.0f;
        }
        float heading_change = RS_abs(heading_rate - roaming->target_heading_rate);
        float pitch_change = RS_abs(pitch_rate - roaming->target_pitch_rate);
        if (roaming->reaction_time_left == 0.0f) {
            if (heading_change > 0.003f || pitch_change > 0.003f) {
                roaming->reaction_time_left = roaming->reaction_time;
                roaming->seen_target = target->RS_seeTransform();
                roaming->seen_target.position = place;
            }
        } else {
            roaming->seen_target.position.RS_addScaled(roaming->seen_target.velocity, seconds);
            roaming->reaction_time_left -= seconds;
            place = roaming->seen_target.position;
            if (roaming->reaction_time_left <= 0.0f)
                roaming->reaction_time_left = 0.0f;
        }
        roaming->target_pitch = pitch;
        roaming->target_heading = heading;
        roaming->target_pitch_rate = pitch_rate;
        roaming->target_heading_rate = heading_rate;
    }

    RS_transformGetAngleTo(&transform, &angle, &target->transform.rotation[2], 2);
    float turn_speed = RS_abs(angle) < 45.0f ? roaming->follow_turn_speed : ROAMING_OWN_TURN_SPEED;
    float ahead_distance;
    int is_avoiding;
    float ahead = RS_roamSteerTowards(roaming, &transform, &place, &ahead_distance, &is_avoiding, 0.0f, turn_speed, 1, 0, 1, 0.0f, 0);
    if (!(roaming->flags & ROAMING_ON_GROUND))
        RS_transformStraighten(&transform);
    else
        RS_transformSetLevel(&transform);

    Vec3 to_target;
    to_target.RS_setDifference(target->transform.position, transform.position);
    to_target.u.values[1] = 0.0f;
    int is_in_front = 1; // it could fire at the target from here, only to the left and right
    if (RS_vec3Normalize(&to_target) > 0.9f) {
        float cosine = to_target.RS_dot(transform.rotation[2]);
        AIfire *weapon = roaming->move->RS_getMainWeapon();
        if (weapon)
            is_in_front = cosine >= weapon->aim_cosine;
    }

    float speed;
    if (is_in_front) {
        float fastest = target->RS_seeTransform().speed + 100.0f;
        float most;
        if (roaming->l3d_part && roaming->l3d_part->far_distance != -1.0f && distance >= roaming->l3d_part->far_distance)
            most = roaming->l3d_part->far_speed;
        else
            most = roaming->high_speed;
        if (fastest > most)
            fastest = most;
        float slowest = target->RS_seeTransform().speed - 50.0f;
        if (slowest < roaming->low_speed)
            slowest = roaming->low_speed;
        else if (slowest > fastest)
            slowest = fastest;
        float target_speed = target->RS_seeTransform().speed;
        float near_distance = range * 0.8f; // it slows down over this distance
        float extra_speed = transform.speed - target_speed;
        float acceleration = roaming->acceleration * game_frame_rate;
        float time = extra_speed / acceleration;
        float braking_distance = target_speed * time + 0.5f * acceleration * time * time; // until it is as slow as the target
        if (ahead < 0.0f) {
            speed = roaming->speed;
        } else if (distance < range - near_distance) {
            speed = slowest;
        } else if (distance < range) {
            speed = (slowest - target_speed) * ((range - distance) / near_distance) + target_speed;
        } else {
            speed = fastest;
            if (distance < braking_distance)
                speed = target_speed;
        }
        if (is_avoiding)
            speed *= 0.5f;
        if (speed < slowest)
            speed = slowest;
        else if (speed > most)
            speed = most;
    } else if (roaming->flags & ROAMING_STANDS_TO_TURN) {
        speed = 0.0f;
    } else {
        speed = roaming->low_speed;
    }
    RS_roamApproachSpeedDefault(roaming, &transform, speed);
}

// ROAMING_ATTACK_TURNING, for one frame: the object stops and turns to its target. If that is too far away for the leader of a flock, the flock
// stops the attack; an object without a flock starts its attack again.
void RS_roamUpdateAttackTurning(AIMOVEfreeRoaming *roaming)
{
    R3Object *object = roaming->move->object;
    Transform &transform = object->RS_changeTransform();
    R3Object *target = 0;
    WeaponTarget *point = RS_aiGetWeaponTarget(roaming->move);
    if (point) {
        target = RS_handleToObject(point->object_handle);
        if (!target) {
            WeaponTarget found;
            if (RS_aiFindWeaponTarget(roaming->move, &found))
                target = RS_handleToObject(found.object_handle);
        }
    }
    if (!target)
        return;

    const Transform &target_transform = target->transform;
    float wanted = RS_directionGetHeading(target_transform.position.u.values[0] - transform.position.u.values[0],
        target_transform.position.u.values[2] - transform.position.u.values[2]);
    float heading = RS_transformGetHeading(&transform);
    float turn;
    RS_roamTurnToHeading(roaming, &transform, &turn, wanted, heading, frame_seconds, roaming->turn_speed);
    RS_roamApproachSpeedDefault(roaming, &transform, 0.0f);
    RS_transformSetLevel(&transform);
    object->RS_applyTransform();

    float distance = RS_vec3Distance(&transform.position, &target->transform.position);
    if (distance > RS_roamGetAttackDistance(roaming->move)) {
        if (roaming->flock) {
            if (roaming->move == roaming->flock->members[0])
                roaming->flock->free_roaming->RS_stopAttack();
        } else {
            roaming->RS_startAttack();
        }
    }
}

// Lets a roaming object attack from a waypoint (ROAMING_WAYPOINT): it goes to the nearest free one that is for that, and reserves it.
void RS_freeRoamPickOffenseWaypoint(AIMOVEfreeRoaming *roaming)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;
    RS_roamChangeState(roaming, ROAMING_WAYPOINT);
    int flags = RS_roamGetWaypointFlags(roaming);
    if ((u16)roaming->waypoint == NO_WAYPOINT)
        roaming->waypoint = RS_waypointFindNearest(&roaming->move->object->transform.position, flags, 10000000.0f);
    roaming->state_data.waypoint.waypoint = RS_waypointFindNearestByRoute((u16)roaming->waypoint, flags | WAYPOINT_OFFENSE | WAYPOINT_FREE, flags);
    // BUG: without a waypoint it goes on with NO_WAYPOINT, and RS_waypointReserve then changes memory far behind the list of waypoints.
    if (roaming->state_data.waypoint.waypoint == NO_WAYPOINT)
        RS_debugPrint("Error! No offense waypoints reachable from %d!\n", (u16)roaming->waypoint);
    else if (!RS_roamFindRoute(roaming, roaming->state_data.waypoint.waypoint, &roaming->state_data.waypoint.route, 0.0f, 0, 0))
        return;
    roaming->state_data.waypoint.is_there = 0;
    RS_waypointReserve(roaming->state_data.waypoint.waypoint, 0);
}

// ROAMING_WAYPOINT, for one frame: the object goes to the waypoint that it has reserved. There it stops and turns to its target. If the
// target is gone or too far away, the flock of the object stops the attack.
void RS_roamUpdateAttackWaypoint(AIMOVEfreeRoaming *roaming)
{
    Transform &transform = roaming->move->object->RS_changeTransform();
    if (roaming->state_data.waypoint.is_there) {
        R3Object *target = 0;
        WeaponTarget *point = RS_aiGetWeaponTarget(roaming->move);
        if (point) {
            target = RS_handleToObject(point->object_handle);
            if (!target) {
                WeaponTarget found;
                if (RS_aiFindWeaponTarget(roaming->move, &found))
                    target = RS_handleToObject(found.object_handle);
            }
        }
        RS_roamApproachSpeed(roaming, &transform, 0.0f, roaming->acceleration * 0.5f);
        if (target) {
            float ahead;
            int is_avoiding;
            RS_roamSteerTowards(roaming, &transform, &target->transform.position, &ahead, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 1, 0.0f, 0);
            if (roaming->flock && roaming->move == roaming->flock->members[0]) {
                float distance = RS_vec3Distance(&transform.position, &target->transform.position);
                if (distance > RS_roamGetAttackDistance(roaming->move))
                    roaming->flock->free_roaming->RS_stopAttack();
            }
        } else if (roaming->flock) {
            roaming->flock->free_roaming->RS_stopAttack();
        }
    } else {
        if (RS_roamFollowRoute(roaming, roaming->state_data.waypoint.waypoint, &roaming->state_data.waypoint.route))
            roaming->state_data.waypoint.is_there = 1;
        float speed = roaming->speed;
        if (speed > roaming->high_speed)
            speed = roaming->high_speed;
        RS_roamApproachSpeed(roaming, &transform, speed, roaming->acceleration * 0.5f);
    }
}

// Lets a roaming object go to its target by waypoints (ROAMING_ROUTE). If there is no route it stands still.
void RS_freeRoamRouteToTarget(AIMOVEfreeRoaming *roaming)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;
    R3Object *target = RS_roamGetTarget(roaming, 0);
    if (!target)
        return;
    RS_roamChangeState(roaming, ROAMING_ROUTE);
    int flags = RS_roamGetWaypointFlags(roaming);
    if ((u16)roaming->waypoint == NO_WAYPOINT)
        roaming->waypoint = RS_waypointFindNearest(&roaming->move->object->transform.position, flags, 10000000.0f);

    roaming->state_data.target_route.player = RS_playerIndexFromHandle(&ai_shared, target->handle);
    if (roaming->state_data.target_route.player != -1)
        roaming->state_data.target_route.waypoint = ai_shared.players[roaming->state_data.target_route.player]->side_2_waypoint;
    else
        roaming->state_data.target_route.waypoint = RS_waypointFindNearest(&target->transform.position, WAYPOINT_SIDE_2, 10000000.0f);
    roaming->state_data.target_route.target_waypoint = roaming->state_data.target_route.waypoint;
    roaming->state_data.target_route.unk_14 = 0.0f;
    if (roaming->state_data.target_route.waypoint == NO_WAYPOINT) {
        RS_debugPrint("Error! Target not reachable by waypoint!\n");
        return;
    }
    roaming->state_data.target_route.step = RS_roamFindRoute(roaming, roaming->state_data.target_route.waypoint,
        &roaming->state_data.target_route.route, 0.0f, 0, 0) ? TARGET_ROUTE_GOES : TARGET_ROUTE_NONE;
}

// ROAMING_ROUTE, for one frame: the object follows waypoints to its target. When the target is in range it reserves a free waypoint to
// attack from, goes there, and then stands still and turns to the target. An object that can't move only turns.
void RS_roamUpdateAttackRoute(AIMOVEfreeRoaming *roaming)
{
    R3Object *object = roaming->move->object;
    Transform &transform = object->RS_changeTransform();
    if (roaming->high_speed == 0.0f) {
        R3Object *target = RS_roamGetTarget(roaming, 0);
        if (target) {
            float ahead;
            int is_avoiding;
            RS_roamSteerTowards(roaming, &transform, &target->transform.position, &ahead, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 1, 0.0f, 0);
            RS_roamApproachSpeed(roaming, &transform, 0.0f, roaming->acceleration * 0.5f);
        }
        return;
    }

    switch (roaming->state_data.target_route.step) {
    case TARGET_ROUTE_NONE:
        RS_roamApproachSpeed(roaming, &transform, 0.0f, roaming->acceleration * 0.5f);
        break;
    case TARGET_ROUTE_GOES: {
        int is_there = RS_roamFollowRoute(roaming, roaming->state_data.target_route.waypoint, &roaming->state_data.target_route.route);
        if (is_there || RS_waypointDistance(&object->transform.position,
                                            roaming->state_data.target_route.waypoint) < RS_roamGetAttackDistance(roaming->move)) {
            int flags = RS_roamGetWaypointFlags(roaming);
            if (!is_there)
                roaming->waypoint = RS_waypointFindNearest(&roaming->move->object->transform.position, flags, 10000000.0f);
            roaming->state_data.target_route.waypoint = RS_waypointFindNearestByRoute((u16)roaming->waypoint,
                flags | WAYPOINT_OFFENSE | WAYPOINT_FREE, flags);
            if (roaming->state_data.target_route.waypoint == NO_WAYPOINT) {
                RS_debugPrint("\x1b[31mLD Fixable: Error! No offense waypoints reachable from %d!\n", (u16)roaming->waypoint);
                return;
            }
            if (!RS_roamFindRoute(roaming, roaming->state_data.target_route.waypoint, &roaming->state_data.target_route.route, 0.0f, 0, 0)) {
                RS_debugPrint("\x1b[31mLD Fixable: Error! No route from %d to %d!\n", (u16)roaming->waypoint,
                    roaming->state_data.target_route.waypoint);
                return;
            }
            roaming->state_data.target_route.step = TARGET_ROUTE_IN_RANGE;
            RS_waypointReserve(roaming->state_data.target_route.waypoint, 0);
        }
        float speed = roaming->speed;
        if (speed > roaming->high_speed)
            speed = roaming->high_speed;
        RS_roamApproachSpeed(roaming, &transform, speed, roaming->acceleration * 0.5f);
        break;
    }
    case TARGET_ROUTE_IN_RANGE: {
        if (RS_roamFollowRoute(roaming, roaming->state_data.target_route.waypoint, &roaming->state_data.target_route.route))
            roaming->state_data.target_route.step = TARGET_ROUTE_IS_THERE;
        float speed = roaming->speed;
        if (speed > roaming->high_speed)
            speed = roaming->high_speed;
        RS_roamApproachSpeed(roaming, &transform, speed, roaming->acceleration * 0.5f);
        break;
    }
    case TARGET_ROUTE_IS_THERE: {
        R3Object *target = RS_roamGetTarget(roaming, 0);
        RS_roamApproachSpeed(roaming, &transform, 0.0f, roaming->acceleration * 0.5f);
        if (target) {
            float ahead;
            int is_avoiding;
            RS_roamSteerTowards(roaming, &transform, &target->transform.position, &ahead, &is_avoiding, 0.0f, ROAMING_OWN_TURN_SPEED, 0, 0, 1, 0.0f, 0);
        }
        break;
    }
    }
}

// For ROAMING_ROUTE: looks where the target is now. If another waypoint is the nearest one to it, the object gets a new route there; one
// that stands and attacks already only leaves when that waypoint is out of range.
void RS_roamRefreshTargetRoute(AIMOVEfreeRoaming *roaming)
{
    u16 waypoint;
    if (roaming->state_data.target_route.player != -1) {
        waypoint = ai_shared.players[roaming->state_data.target_route.player]->side_2_waypoint;
    } else {
        R3Object *target = RS_roamGetTarget(roaming, 0);
        if (target) {
            roaming->state_data.target_route.player = RS_playerIndexFromHandle(&ai_shared, target->handle);
            if (roaming->state_data.target_route.player != -1)
                waypoint = ai_shared.players[roaming->state_data.target_route.player]->side_2_waypoint;
            else
                waypoint = RS_waypointFindNearest(&target->transform.position, WAYPOINT_SIDE_2, 10000000.0f);
            roaming->state_data.target_route.unk_14 = 0.0f;
        } else {
            waypoint = roaming->state_data.target_route.target_waypoint;
        }
    }
    if (waypoint == roaming->state_data.target_route.target_waypoint || waypoint == NO_WAYPOINT)
        return;

    roaming->state_data.target_route.target_waypoint = waypoint;
    switch (roaming->state_data.target_route.step) {
    case TARGET_ROUTE_NONE:
        roaming->state_data.target_route.step = TARGET_ROUTE_GOES;
        // and look for a route again
    case TARGET_ROUTE_GOES:
        roaming->state_data.target_route.waypoint = waypoint;
        if (!RS_roamFindRoute(roaming, roaming->state_data.target_route.waypoint, &roaming->state_data.target_route.route, 0.0f, 0, 0))
            roaming->state_data.target_route.step = TARGET_ROUTE_NONE;
        break;
    case TARGET_ROUTE_IN_RANGE:
        break;
    case TARGET_ROUTE_IS_THERE:
        if (RS_waypointDistance(&roaming->move->object->transform.position,
                                roaming->state_data.target_route.target_waypoint) > RS_roamGetAttackDistance(roaming->move)) {
            RS_waypointReserve(roaming->state_data.target_route.waypoint, 1);
            roaming->state_data.target_route.waypoint = roaming->state_data.target_route.target_waypoint;
            roaming->state_data.target_route.step = RS_roamFindRoute(roaming, roaming->state_data.target_route.waypoint,
                &roaming->state_data.target_route.route, 0.0f, 0, 0) ? TARGET_ROUTE_GOES : TARGET_ROUTE_NONE;
        }
        break;
    }
}

// ROAMING_HOVER, for one frame: the object hovers to the waypoint that it has reserved, turned to the player all the time. There it
// stops and waits; RS_roamChooseHoverWaypoint chooses the next waypoint.
void RS_roamUpdateHover(AIMOVEfreeRoaming *roaming)
{
    Transform &transform = roaming->move->object->RS_changeTransform();
    if (!roaming->state_data.hover.is_there) {
        int is_last = 1;
        Vec3 place;
        if (roaming->state_data.hover.waypoint == NO_WAYPOINT) {
            place = transform.position;
        } else if (!roaming->state_data.hover.is_using_routes) {
            place = RS_waypointGetPosition(roaming->state_data.hover.waypoint);
        } else {
            place = transform.position;
            is_last = RS_roamAdvanceRoute(roaming, roaming->state_data.hover.waypoint, &roaming->state_data.hover.route, &place);
        }
        RS_roamHoverTo(roaming, &transform, &place, roaming->speed, 0);
        R3Object *player = player_manager->RS_getObject(0);
        if (player)
            RS_roamHoverTurnTo(roaming, &transform, &player->transform.position);

        float distance = RS_vec3Distance(&place, &transform.position);
        float near_distance = current_game->has_no_landscape ? 5.0f : 1.0f;
        if (distance < near_distance && is_last) {
            roaming->state_data.hover.is_there = 1;
            roaming->state_data.hover.wait_time = current_game->has_no_landscape ? RS_randRange(2.0f, 5.0f) : 1.0f;
        }
    } else {
        if (roaming->state_data.hover.wait_time >= 0.0f)
            roaming->state_data.hover.wait_time -= frame_seconds;
        RS_roamHoverSetSpeed(roaming, &transform, 0.0f);
        R3Object *player = player_manager->RS_getObject(0);
        if (player)
            RS_roamHoverTurnTo(roaming, &transform, &player->transform.position);
    }
}

// ROAMING_HOVER: chooses the next waypoint, unless the object still waits at one. If there is no better one, it waits again.
void RS_roamChooseHoverWaypoint(AIMOVEfreeRoaming *roaming)
{
    if (roaming->state_data.hover.is_there && roaming->state_data.hover.wait_time > 0.0f)
        return;

    int waypoint = RS_waypointChooseNearPlayer(roaming->state_data.hover.net, roaming->state_data.hover.waypoint,
                                               roaming->state_data.hover.player_distance);
    if (waypoint != NO_WAYPOINT && waypoint != roaming->state_data.hover.waypoint) {
        if (roaming->state_data.hover.waypoint != NO_WAYPOINT)
            RS_waypointReserve(roaming->state_data.hover.waypoint, 1);
        roaming->state_data.hover.waypoint = waypoint;
        RS_waypointReserve(roaming->state_data.hover.waypoint, 0);
        roaming->state_data.hover.is_there = 0;
        if (roaming->state_data.hover.is_using_routes
            && !RS_roamFindRoute(roaming, roaming->state_data.hover.waypoint, &roaming->state_data.hover.route, 0.0f, 0, 0))
            roaming->state_data.hover.waypoint = NO_WAYPOINT;
    } else if (roaming->state_data.hover.is_there) {
        roaming->state_data.hover.wait_time = RS_randRange(2.0f, 5.0f);
    }
}

// ROAMING_HOVER_NEAR, for one frame, only for an OBJseekerBall: while the player is near, the object moves from one place to another around its center. At
// each of them it waits and turns to the player. It goes up and down a little all the time.
void RS_roamUpdateHoverNear(AIMOVEfreeRoaming *roaming)
{
    R3Object *object = roaming->move->object;
    Transform &transform = object->RS_changeTransform();
    transform.position.u.values[1] -= roaming->state_data.hover_near.bob;

    R3Object *player = player_manager->RS_getObject(0);
    const L3DseekerBall *l3d_obj = static_cast<L3DseekerBall *>(roaming->move->l3d_obj);
    float distance = player ? RS_vec3DistanceFlat(&player->transform.position, &object->transform.position) : 100000.0f;

    switch (roaming->state_data.hover_near.step) {
    case HOVER_NEAR_MOVES:
        RS_roamHoverTo(roaming, &transform, &roaming->state_data.hover_near.place, roaming->speed, 1);
        if (distance > l3d_obj->player_distance) {
            roaming->state_data.hover_near.step = HOVER_NEAR_NO_PLAYER;
        } else if (RS_vec3Distance(&transform.position, &roaming->state_data.hover_near.place) < 0.5f) {
            roaming->state_data.hover_near.step = HOVER_NEAR_WAITS;
            roaming->state_data.hover_near.wait_time = l3d_obj->wait_time + RS_randFloatMax(l3d_obj->extra_wait_time);
        }
        break;
    case HOVER_NEAR_WAITS:
        // BUG: there may be no player. HOVER_NEAR_NO_PLAYER only starts below.
        RS_roamHoverTurnTo(roaming, &transform, &player->transform.position);
        RS_roamHoverSetSpeed(roaming, &transform, 0.0f);
        if (distance > l3d_obj->player_distance) {
            roaming->state_data.hover_near.step = HOVER_NEAR_NO_PLAYER;
        } else {
            roaming->state_data.hover_near.wait_time -= frame_seconds;
            if (roaming->state_data.hover_near.wait_time <= 0.0f) {
                roaming->state_data.hover_near.step = HOVER_NEAR_MOVES;
                roaming->state_data.hover_near.place.u.values[0] = roaming->state_data.hover_near.center.u.values[0]
                    + RS_randRange(-l3d_obj->side_distance, l3d_obj->side_distance);
                roaming->state_data.hover_near.place.u.values[1] = roaming->state_data.hover_near.center.u.values[1]
                    + RS_randRange(-l3d_obj->height_distance, l3d_obj->height_distance);
                roaming->state_data.hover_near.place.u.values[2] = roaming->state_data.hover_near.center.u.values[2]
                    + RS_randRange(-l3d_obj->side_distance, l3d_obj->side_distance);
            }
        }
        break;
    case HOVER_NEAR_NO_PLAYER:
        RS_roamHoverSetSpeed(roaming, &transform, 0.0f);
        if (distance < l3d_obj->player_distance) {
            roaming->state_data.hover_near.step = HOVER_NEAR_WAITS;
            roaming->state_data.hover_near.wait_time = 0.0f;
        }
        break;
    }

    roaming->state_data.hover_near.bob_angle += frame_seconds;
    if (roaming->state_data.hover_near.bob_angle >= 6.2831855f)
        roaming->state_data.hover_near.bob_angle -= 6.2831855f;
    roaming->state_data.hover_near.bob = fn_8003E108(roaming->state_data.hover_near.bob_angle) * 0.05f;
    transform.position.u.values[1] += roaming->state_data.hover_near.bob;
}

// Looks which of the players a roaming object may attack: those that are targets of its first weapon.
void RS_roamFindTargetPlayers(AIMOVEfreeRoaming *roaming)
{
    AIfire *weapon = roaming->move->RS_getMainWeapon();
    roaming->target_players = 0;
    if (weapon)
        roaming->target_players = RS_targetFinderGetPlayers(weapon);
}

// Sets whether a roaming object chooses its target from all players.
void RS_roamSetPlayerChoice(AIMOVEfreeRoaming *roaming, int choice)
{
    roaming->player_choice = choice;
}

// Lets a roaming object attack, as attack_way says. For most ways it flies at its target first (ROAMING_CHASE); RS_roamAttackNearTarget goes on
// when that is in range.
void RS_roamStartAttack(AIMOVEfreeRoaming *roaming)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;
    if (roaming->l3d_part) {
        if (roaming->attack_way == ATTACK_ROUTE) {
            roaming->RS_routeToTarget();
            return;
        }
        if (roaming->attack_way == ATTACK_FOLLOW) {
            roaming->RS_startFollowTarget();
            return;
        }
    }
    roaming->flags |= ROAMING_AVOIDS_OBSTACLES;
    RS_roamChangeState(roaming, ROAMING_CHASE);
    roaming->state_data.attack.target.object_handle = NO_HANDLE;
}

// ROAMING_CHASE, for one frame: the object flies at its target, and attacks as attack_way says when that is in range. If it has no
// target, only the wingman of a player does something else.
void RS_roamUpdateChase(AIMOVEfreeRoaming *roaming)
{
    float distance;
    if (RS_roamChaseTarget(roaming, &roaming->move->object->RS_changeTransform(), 0.0f, &distance))
        RS_roamAttackNearTarget(roaming, roaming, distance, RS_roamGetAttackDistance(roaming->move));
    else if (roaming->wingman)
        roaming->RS_startWingman();
}

// Goes on with the attack of a roaming object when its target is in range: it stops and turns, or goes to a waypoint. leader: decides
// which of them.
void RS_roamAttackNearTarget(const AIMOVEfreeRoaming *leader, AIMOVEfreeRoaming *roaming, float distance, float range)
{
    if (distance > range || !leader->l3d_part)
        return;
    switch (leader->attack_way) {
    case ATTACK_TURNING:
        roaming->RS_startAttackTurning();
        break;
    case ATTACK_WAYPOINT:
        roaming->RS_pickOffenseWaypoint();
        break;
    }
}

// Lets a roaming object attack by staying behind its target (ROAMING_FOLLOW_TARGET). It chooses the target in that state.
void RS_roamStartFollowTarget(AIMOVEfreeRoaming *roaming)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;
    RS_roamChangeState(roaming, ROAMING_FOLLOW_TARGET);
    roaming->state_data.attack.target.object_handle = NO_HANDLE;
}

// Lets a roaming object attack from where it stands: it turns to its target (ROAMING_ATTACK_TURNING).
void RS_roamStartAttackTurning(AIMOVEfreeRoaming *roaming)
{
    if (roaming->state == ROAMING_UNK_35 || roaming->state == ROAMING_DESTROYED)
        return;
    RS_roamChangeState(roaming, ROAMING_ATTACK_TURNING);
}

// What RS_stopAttack does for something that is not a flock: nothing.
void RS_roamStopFlockAttack(AIMOVEfreeRoaming *roaming)
{
}

// Lets a roaming object hover from waypoint to waypoint (ROAMING_HOVER). Only two kinds of objects do that; what the level data says
// about it is in another place for each of them.
void RS_roamStartHover(AIMOVEfreeRoaming *roaming)
{
    RS_roamChangeState(roaming, ROAMING_HOVER);

    L3Dobject *l3d_obj = roaming->move->l3d_obj;
    int waypoint;
    if (l3d_obj->object_class == L3D_CLASS_IMPERIAL_DRONE) {
        L3DimperialDrone *drone = static_cast<L3DimperialDrone *>(l3d_obj);
        waypoint = drone->waypoint;
        roaming->state_data.hover.is_using_routes = drone->is_using_routes;
        roaming->state_data.hover.player_distance = drone->player_distance;
    } else if (l3d_obj->object_class == L3D_CLASS_INTERROGATOR_DROID_221 || l3d_obj->object_class == L3D_CLASS_INTERROGATOR_DROID) {
        L3DinterrogatorDroid *droid = static_cast<L3DinterrogatorDroid *>(l3d_obj);
        waypoint = droid->waypoint;
        roaming->state_data.hover.is_using_routes = droid->is_using_routes;
        roaming->state_data.hover.player_distance = -1.0f;
    } else
        return;

    roaming->state_data.hover.wait_time = 0.0f;
    roaming->state_data.hover.net = RS_waypointNetGet(waypoint);
    roaming->state_data.hover.waypoint = NO_WAYPOINT;
    roaming->state_data.hover.is_there = 0;
}

// Lets a roaming object hover near the place where it is now (ROAMING_HOVER_NEAR). Only the training ball (OBJseekerBall) does
// that.
void RS_roamStartHoverNear(AIMOVEfreeRoaming *roaming)
{
    RS_roamChangeState(roaming, ROAMING_HOVER_NEAR);
    roaming->state_data.hover_near.center = roaming->move->object->transform.position;
    roaming->state_data.hover_near.step = HOVER_NEAR_NO_PLAYER;
    roaming->state_data.hover_near.bob_angle = RS_randFloatMax(6.2831855f);
    roaming->state_data.hover_near.bob = 0.0f;
    roaming->sway_strength = 0.0f;
}

}
