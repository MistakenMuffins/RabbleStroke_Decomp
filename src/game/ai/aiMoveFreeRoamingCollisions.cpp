#include "ai/homing.h"
#include "asteroids/asteroid_field.h"
#include "characters/character.h"
#include "collision/model_ray.h"
#include "globals.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_search.h"
#include "player/player.h"
#include "tiles/tile_map.h"

enum { LINE_COUNT = 9 }; // 3 rows with 3 lines each: at its right, in the middle and at its left

extern const int crash_object_types[1]; // the types of objects that it can fly into
extern const int character_crash_object_types[1]; // the types of objects that it can walk into
extern const int roam_ball_obstacle_types[1]; // the types of objects that it goes around
extern int avoid_line_hit_count; // how many of the lines have hit something in the last look
extern const int roam_line_obstacle_types[1]; // the types of objects that it goes around
extern const int roam_avoided_types[2]; // the type of these objects: GRP_AI_AVOID

inline int RS_sendMessage(Message &message, R3Object *object) { return RS_objectSendMessage(&message, object); }

// Looks whether a roaming object flies into something: the ground, or another object. The objects take turns with that, and look as far ahead as they fly
// until it is their turn again. One that has flown into something is told how much damage it takes, and perhaps glances off (OBJECT_GLANCES_OFF).
// direction: 0, or the one that it flies in if that is not where it points; normal: gets the direction that the thing faces, or 0. Returns 1 if it does, 2
// if the object is gone.
int RS_roamCheckCrash(AIMOVEfreeRoaming *roaming, Transform *transform, Vec3 *direction, Vec3 *normal)
{
    GroundHit hit;
    Vec3 new_direction;
    BoundingBox box;
    Message message;
    int hidden_handles[2]; // BUG: in ROAMING_DO_NOTHING a third handle is written behind its end

    if (ai_shared.RS_hasCrashTurns() && !(roaming->flags & ROAMING_HAS_CRASHED) && roaming->crash_time == 0.0f
        && roaming->crash_turn != ai_shared.crash_turn)
        return 0;

    float frames;
    if ((roaming->flags & ROAMING_HAS_CRASHED) || roaming->crash_time != 0.0f || frame_seconds < 0.0001f)
        frames = 1.0f;
    else
        frames = ai_shared.crash_turn_time / frame_seconds;
    roaming->flags &= ~ROAMING_HAS_CRASHED;
    if (roaming->crash_time > 0.0f) {
        roaming->crash_time -= frame_seconds;
        if (roaming->crash_time < 0.0f)
            roaming->crash_time = 0.0f;
    }

    R3Object *object = roaming->move->object;
    if (!object->model_handle)
        return 0;
    RS_modelInstanceGetBox(object->model_handle, &box);

    int *handles = hidden_handles;
    signed char hidden_count = 1;
    handles[0] = object->handle;
    if (roaming->state == ROAMING_DO_NOTHING) {
        handles[1] = roaming->state_data.ignored_handle;
        hidden_count = 2;
    }
    handles[hidden_count] = roaming->move->RS_getCargo();
    if (handles[hidden_count] != NO_HANDLE)
        hidden_count++;

    int is_forward;
    if (!direction) {
        is_forward = 1;
        direction = &transform->rotation[2];
    } else
        is_forward = 0;
    float length = transform->speed * frame_seconds;
    length *= frames;
    if (length <= 0.001f)
        length = 0.001f;
    int kinds = RAY_USUAL;
    if (roaming->flags & ROAMING_IGNORES_LANDSCAPE)
        kinds = RAY_OBJECTS | RAY_TREES | RAY_WATER;

    int is_hit = RS_collideSweep(&transform->position, direction, length, box.maximum.u.values[0], kinds, &hit, crash_object_types, 1,
        hidden_handles, hidden_count);
    if (is_hit) {
        const GroundHit *found = &hit;
        const Vec3 *place = &found->position;
        const Vec3 *facing = &found->normal;
        if (RS_floatIsInvalid(facing->u.values[0]) || RS_floatIsInvalid(facing->u.values[1]) || RS_floatIsInvalid(facing->u.values[2])
            || RS_floatIsInvalid(place->u.values[0]) || RS_floatIsInvalid(place->u.values[1]) || RS_floatIsInvalid(place->u.values[2]))
            is_hit = 0;
        if (is_hit) {
            RS_messageInit(&message);
            message.side = 0;
            message.shot_handle = NO_HANDLE;
            message.sender_handle = NO_HANDLE;
            message.type = 0;
            message.damage = roaming->move->RS_aiMoveGetCrashDamage();
            message.direction = 0;
            message.hit = &hit;
            if (object->object_flags & OBJECT_GLANCES_OFF) {
                RS_getGlanceDirection(&transform->position, direction, &hit, &new_direction);
                if (is_forward)
                    RS_transformAimAxis(transform, &new_direction, 2);
                else
                    *direction = new_direction;
            }
            if (message.damage && !RS_sendMessage(message, object))
                return 2;
            if (normal)
                *normal = hit.normal;
            roaming->flags |= ROAMING_HAS_CRASHED;
            roaming->crash_time = 0.1f;
        }
    }
    if (is_hit)
        return 1;
    return 0;
}

// Which way something goes on that has flown into something: it glances off like light off a mirror. A small object counts as round.
void RS_getGlanceDirection(const Vec3 *position, const Vec3 *direction, const GroundHit *hit, Vec3 *result)
{
    float amount;
    Vec3 vector;
    vector.RS_setNegative(hit->normal);
    float length = RS_vec3Length(&vector);
    float angle = length == 0.0f ? 0.0f : RS_acos(vector.RS_dot(*direction) / length);
    amount = RS_abs(cosf(angle));
    Vec3 normal;
    if (hit->kind != HIT_KIND_OBJECT || hit->object_volume > 3000.0f || hit->object_handle == NO_HANDLE) {
        if (RS_abs(angle) < 1.5707964f)
            normal = hit->normal;
        else { // it flies away from it already
            *result = *direction;
            return;
        }
    } else {
        normal.RS_setDifference(*position, RS_handleResolve(hit->object_handle)->transform.position);
        RS_vec3Normalize(&normal);
    }
    vector.RS_setScaled(normal, amount);
    result->RS_setSum(vector, *direction);
    result->RS_add(*result);
    result->RS_setDifference(*result, *direction);
    RS_vec3Normalize(result);
}

// Looks whether something stands in the way of a roaming character, and pushes it back from that. It looks on in the direction in which the character has
// moved since its last update, or ahead if it has not moved. It does no damage, and the ground of the landscape does not count.
void RS_roamCharacterCheckCrash(AIMOVEfreeRoaming *roaming, Transform *transform)
{
    GroundHit hit;
    BoundingBox box;
    Vec3 start;
    Vec3 way;
    Vec3 direction;
    int hidden_handle;

    R3Object *object = roaming->move->object;
    if (!object->model_handle)
        return;
    if (!(roaming->flags & ROAMING_HAS_CRASHED) && roaming->crash_time == 0.0f && roaming->crash_turn != ai_shared.crash_turn)
        return;
    roaming->flags &= ~ROAMING_HAS_CRASHED;
    if (roaming->crash_time > 0.0f) {
        roaming->crash_time -= frame_seconds;
        if (roaming->crash_time < 0.0f)
            roaming->crash_time = 0.0f;
    }

    RS_modelInstanceGetBox(object->model_handle, &box);
    hidden_handle = object->handle;
    // Only an AIMOVEcharacter gets here (AIMOVEcharacter::RS_checkCrash). Its object_place is where the character stood after its last update.
    way.RS_setDifference(transform->position, static_cast<AIMOVEcharacter *>(roaming->move)->object_place);
    float distance = VecNormalize(&direction, &way);
    if (distance < 0.00001f) {
        way = transform->rotation[2];
        direction = way;
    }

    float radius = 0.32f;
    float frames = ai_shared.crash_turn_time;
    if (frame_seconds > 0.0001f)
        frames /= frame_seconds;
    float length = distance * frames;
    if (length > 100.0f)
        length = 100.0f;
    if (length < 0.5f)
        length = 0.5f;
    if (length <= 0.001f)
        length = 0.001f;
    start.u.values[0] = transform->position.u.values[0];
    start.u.values[1] = transform->position.u.values[1] + box.maximum.u.values[1] * 0.5f;
    start.u.values[2] = transform->position.u.values[2];

    int is_hit = RS_collideSweep(&start, &direction, length, radius, RAY_USUAL, &hit, character_crash_object_types, 1, &hidden_handle, 1);
    if (is_hit) {
        const Vec3 *place = &hit.position;
        const Vec3 *facing = &hit.normal;
        if (RS_floatIsInvalid(facing->u.values[0]) || RS_floatIsInvalid(facing->u.values[1]) || RS_floatIsInvalid(facing->u.values[2])
            || RS_floatIsInvalid(place->u.values[0]) || RS_floatIsInvalid(place->u.values[1]) || RS_floatIsInvalid(place->u.values[2]))
            is_hit = 0;
        const GroundHit *found = &hit;
        if (found->kind == HIT_KIND_LANDSCAPE)
            is_hit = 0;
        if (is_hit) {
            float depth = distance - length * found->fraction; // how much farther it has moved than there is room ahead of it
            if (depth >= 0.0f) {
                float dot = direction.RS_dot(found->normal);
                if (dot < 0.0f)
                    transform->position.RS_addScaled(found->normal, -(dot * depth));
            }
            roaming->flags |= ROAMING_HAS_CRASHED;
            roaming->crash_time = 0.1f;
        }
    }
}

// Makes a roaming object go around what is in its way: changes the two turn speeds, and returns whether it does. The objects take turns with that,
// except for those that have just found something. avoid_way says how, see AVOID_...
int RS_roamAvoidObstacles(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, float width, unsigned char *obstacle)
{
    if (ai_shared.RS_hasCrashTurns() && !(roaming->flags & ROAMING_HAS_CRASHED) && roaming->crash_time == 0.0f
        && roaming->crash_turn != ai_shared.crash_turn)
        return 0;
    int result;
    switch (roaming->avoid_way) {
    case AVOID_WITH_BALL:
        result = RS_roamAvoidObstaclesWithBall(roaming, transform, turn, climb, width, obstacle, 0, 0);
        break;
    case AVOID_OR_STOP:
        result = RS_roamAvoidObstaclesWithBall(roaming, transform, turn, climb, width, obstacle, 0, 1);
        break;
    case AVOID_WITH_LINES:
        result = RS_roamAvoidObstaclesWithLines(roaming, transform, turn, climb, width, obstacle);
        break;
    case AVOID_ONLY_TURNING:
        result = RS_roamAvoidObstaclesWithBall(roaming, transform, turn, climb, width, obstacle, 1, 0);
        break;
    case AVOID_OFF:
        result = 0;
        break;
    case AVOID_NOTHING:
        result = RS_roamAvoidNothing(roaming, transform, turn, climb, width, obstacle);
        break;
    default:
        result = RS_roamAvoidObstaclesWithBall(roaming, transform, turn, climb, width, obstacle, 0, 0);
        break;
    }
    return result;
}

// Looks whether a roaming object is about to fly into something, and turns it so that it goes past that (or away from the players). Returns whether it is. How
// it goes past depends on the shape of what is there.
//
// turn and climb: how fast it turns now, in radians per frame; they get the new values. only_turns: it does not go up or down. stops_near_players: when it
// has found something it does not turn away from the players, but stops when one is very near.
int RS_roamAvoidObstaclesWithBall(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, float width, unsigned char *obstacle,
                                  int only_turns, int stops_near_players)
{
    GroundHit hit;
    Transform seen;
    BoundingBox box;
    Transform upright;
    int hidden_handle;

    R3Object *object = roaming->move->object;
    if (!object->model_handle)
        return 0;
    int kinds;
    if (roaming->flags & ROAMING_OBJECT_LEANS) {
        kinds = RAY_OBJECTS;
        Vec3 *lean = roaming->move->RS_getLean();
        if (lean)
            RS_hoverFollowGround(lean, transform);
    } else
        kinds = 0;
    RS_transformStraighten(transform);
    int all_kinds = kinds | RAY_USUAL | RAY_BOXES;
    seen = *transform;
    seen.position.u.values[1] += roaming->move->RS_getObstacleHeight();
    RS_modelInstanceGetBox(object->model_handle, &box);
    upright = *transform;
    upright.rotation[0].u.values[1] = 0.0f;
    RS_vec3Normalize(&upright.rotation[0]);
    RS_vec3CrossNormalized(&upright.rotation[1], &upright.rotation[2], &upright.rotation[0]);

    width += box.maximum.u.values[0] * 1.7f;
    hidden_handle = object->handle;
    int used_kinds = all_kinds;
    if (roaming->flags & ROAMING_IGNORES_LANDSCAPE)
        used_kinds &= ~RAY_LANDSCAPE;
    float length;
    if (roaming->flags & ROAMING_LOOKS_FAR)
        length = 150.0f;
    else
        length = transform->speed * 2.0f + 1.0f;
    int is_hit = RS_collideSweep(&seen.position, &transform->rotation[2], length, width, used_kinds, &hit, roam_ball_obstacle_types, 1, &hidden_handle, 1);
    if (is_hit) {
        // The result is not used if a number in it is not valid.
        const GroundHit *found = &hit;
        const Vec3 *place = &found->position;
        if (RS_floatIsInvalid(place->u.values[0]) || RS_floatIsInvalid(place->u.values[1]) || RS_floatIsInvalid(place->u.values[2]))
            is_hit = 0;
        else {
            const Vec3 *normal = &found->normal;
            if (RS_floatIsInvalid(normal->u.values[0]) || RS_floatIsInvalid(normal->u.values[1]) || RS_floatIsInvalid(normal->u.values[2]))
                is_hit = 0;
        }
        if (is_hit) {
            const GroundHit *found = &hit;
            roaming->flags |= ROAMING_HAS_CRASHED;
            roaming->crash_time = 0.1f;
            if (obstacle)
                *obstacle = found->kind;
            if (found->hit_part == HIT_PART_KEPT) {
                switch (last_hit_shape.shape) {
                case HIT_SHAPE_BOX:
                    RS_roamAvoidBox(roaming, transform, turn, climb, found, only_turns, width);
                    break;
                case HIT_SHAPE_NONE:
                    RS_debugPrint("hit aabb\n");
                    break;
                case HIT_SHAPE_SPHERE:
                    RS_roamAvoidSphere(roaming, transform, turn, climb, found, only_turns, width);
                    break;
                case HIT_SHAPE_POLYGON:
                    RS_roamAvoidSurface(roaming, transform, turn, climb, found, only_turns, width);
                    break;
                }
            } else
                RS_roamAvoidSurface(roaming, transform, turn, climb, found, only_turns, width);
        }
    }
    if (!(roaming->flags & ROAMING_IGNORES_PLAYERS)) {
        if (stops_near_players && is_hit)
            RS_roamStopNearPlayers(roaming, transform);
        else
            RS_roamAvoidPlayers(roaming, transform, &upright, turn, climb, only_turns);
    }
    return is_hit;
}

// Turns a roaming object away from the players that it is about to fly into.
//
// upright: the same transform without its lean. turn and climb: how fast it turns now, in radians per frame, climb above 0: down; they get the new values.
// only_turns: it does not go up or down.
void RS_roamAvoidPlayers(AIMOVEfreeRoaming *roaming, Transform *transform, const Transform *upright, float *turn, float *climb, int only_turns)
{
    if (roaming->avoid_way == AVOID_OFF)
        return;
    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        if (roaming->wingman && roaming->wingman->player == i)
            continue;
        PLAYER *player = player_manager->RS_getPlayer(i);
        if (player && RS_playerStateGet(&player->player_state) == PLAYER_FALLS)
            continue;
        R3Object *object = player_manager->RS_getObject(i);
        if (!object)
            continue;

        const Transform &object_transform = object->transform;
        Vec3 way;
        way.RS_setDifference(object_transform.position, transform->position);
        float distance = RS_vec3Normalize(&way);
        float room; // it is too near if the distance is less
        float time; // in seconds, until it is there
        Sphere sphere;
        if (roaming->move->RS_getCharacter())
            room = 5.0f;
        else if (object->RS_calcSphere(&sphere))
            room = sphere.radius * 2.0f;
        else
            room = 50.0f;
        if (distance >= 450.0f)
            continue;
        float closing_speed = way.RS_dot(transform->velocity) - way.RS_dot(object_transform.velocity);
        if (closing_speed <= 0.0f)
            continue;

        time = distance;
        if (current_game->has_no_landscape)
            time -= 20.0f;
        else
            time -= 1.0f;
        if (time <= 0.0f)
            time = 0.0f;
        else
            time /= closing_speed;
        if (time >= 0.5f && distance >= room)
            continue;

        Matrix34 matrix;
        Quaternion rotation;
        Vec3 local; // where the player is then, as the object sees it
        Vec3 place; // the same in the level
        Mtx43ToMtxScaled(upright, matrix);
        RS_quatFromMtx(&rotation, matrix);
        // Turned around: from the level to the object.
        rotation.x = -rotation.x;
        rotation.y = -rotation.y;
        rotation.z = -rotation.z;
        place.RS_setAlong(object_transform.position, object_transform.velocity, time);
        place.RS_subtract(transform->position);
        RS_vec3RotateByQuat(&local, &place, &rotation);
        if (local.u.values[2] <= -40.0f)
            continue;

        float most = RS_abs(*turn);
        if (roaming->turn_speed > most)
            most = roaming->turn_speed;
        if (local.u.values[0] > 0.0f)
            most = -most;
        RS_transformRotateAxisDeg(transform, &y_vector, RS_toDegrees((most - *turn) * frame_seconds) * game_frame_rate);
        *turn = most;
        if (RS_abs(local.u.values[1]) < 60.0f && !only_turns) {
            float most_climb = RS_abs(*climb);
            if (roaming->turn_speed > most_climb)
                most_climb = roaming->turn_speed;
            if (local.u.values[1] < 0.0f)
                most_climb = -most_climb;
            RS_transformRotateAxisDeg(transform, &upright->rotation[0], RS_toDegrees((most_climb - *climb) * frame_seconds) * game_frame_rate);
            *climb = most_climb;
        }
    }
}

// Makes a roaming object stop if a player is nearer than 12.
void RS_roamStopNearPlayers(AIMOVEfreeRoaming *roaming, const Transform *transform)
{
    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        PLAYER *player = player_manager->RS_getPlayer(i);
        if (player && RS_playerStateGet(&player->player_state) == PLAYER_FALLS)
            continue;
        R3Object *object = player_manager->RS_getObject(i);
        if (!object)
            continue;
        Vec3 way;
        way.RS_setDifference(object->transform.position, transform->position);
        if (RS_vec3Normalize(&way) < 12.0f)
            roaming->flags |= ROAMING_STOP;
    }
}

// Turns a roaming object past a box that it is about to fly into, for one frame, like RS_roamTurnPast.
//
// The box is the one that the search has left in last_hit_shape. width: how much room the object needs.
void RS_roamAvoidBox(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, const GroundHit *hit, int only_turns, float width)
{
    Vec3 local; // the way to the center of the box, as the object sees it when it does not lean
    Transform upright = *transform;
    Matrix34 matrix;
    Quaternion rotation;
    Vec3 corner;
    Vec3 corners[8]; // as the object sees them
    Matrix34 box_matrix;
    int side = 0; // the one that it goes past
    int top = 0; // the corner that it goes over
    upright.rotation[0].u.values[1] = 0.0f;
    RS_vec3Normalize(&upright.rotation[0]);
    RS_vec3CrossNormalized(&upright.rotation[1], &upright.rotation[2], &upright.rotation[0]);
    Mtx43ToMtxScaled(&upright, matrix);
    RS_quatFromMtx(&rotation, matrix);
    // Turned around: from the level to the object.
    rotation.x = -rotation.x;
    rotation.y = -rotation.y;
    rotation.z = -rotation.z;
    corner.RS_setDifference(last_hit_shape.center, transform->position);
    RS_vec3RotateByQuat(&local, &corner, &rotation);

    RS_mtxFromTransformScaled(last_hit_shape.axes, box_matrix, 1.0f);
    corner.u.values[0] = last_hit_shape.half_size.u.values[0];
    corner.u.values[1] = last_hit_shape.half_size.u.values[1];
    corner.u.values[2] = last_hit_shape.half_size.u.values[2];
    // BUG: the loop overwrites this at once.
    corners[0].u.values[0] = 0.0f;
    corners[0].u.values[1] = -999999.0f;
    corners[0].u.values[2] = 0.0f;
    for (int i = 0; i < 8; i++) {
        PSMTXMultVec(&corners[i], box_matrix, &corner);
        corners[i].RS_subtract(transform->position);
        RS_vec3RotateByQuat(&corners[i], &corners[i], &rotation);
        if (i != 0 && corners[i].u.values[2] > 0.0f) {
            // The nearest one on the side where the center is not.
            if (local.u.values[0] >= 0.0f) {
                if (corners[i].u.values[0] < corners[side].u.values[0])
                    side = i;
            } else {
                if (corners[i].u.values[0] > corners[side].u.values[0])
                    side = i;
            }
            // BUG (probably): it should look at the height of the corner, not of the center.
            if (local.u.values[1] > corners[top].u.values[1])
                top = i;
        }
        // BUG: this does not give all eight corners: one comes three times, one twice, and three are left out.
        if (i & 1)
            corner.u.values[0] = -corner.u.values[0];
        if (i & 2)
            corner.u.values[1] = -corner.u.values[1];
        if (i & 4)
            corner.u.values[2] = -corner.u.values[2];
    }

    if (local.u.values[0] >= 0.0f)
        corners[side].u.values[0] -= width;
    else
        corners[side].u.values[0] += width;
    float heading = RS_directionGetHeading(corners[side].u.values[0], corners[side].u.values[2]);
    if (heading > 3.14159265f)
        heading -= 6.28318531f;
    heading = -heading;
    float factor = roaming->avoid_turn_factor;
    float most; // it may turn by this much in this frame, in radians; less if the thing is still far away
    if ((heading < 0.0f && *turn >= 0.0f) || (heading >= 0.0f && *turn < 0.0f))
        most = roaming->turn_speed * factor + RS_abs(*turn);
    else
        most = roaming->turn_speed * factor - RS_abs(*turn);
    most *= frame_seconds * game_frame_rate;
    float distance = hit->fraction * 150.0f; // how far away it is, if ROAMING_LOOKS_FAR is set
    if (distance > 100.0f) {
        float share = (150.0f - distance) * 0.02f;
        most *= share;
    }
    float change = heading;
    if (change > most)
        change = most;
    else if (change < -most)
        change = -most;
    int is_ground = hit->kind == HIT_KIND_TILE;
    if (!is_ground) {
        if (frame_seconds != 0.0f)
            *turn += change / (frame_seconds * game_frame_rate);
        Vec3 up;
        up.u.values[0] = 0.0f;
        if (transform->rotation[1].u.values[1] >= 0.0f)
            up.u.values[1] = 1.0f;
        else
            up.u.values[1] = -1.0f;
        up.u.values[2] = 0.0f;
        RS_transformRotateAxisDeg(transform, &up, RS_toDegrees(change));
    }
    corners[top].u.values[1] += width;
    if (hit->kind == HIT_KIND_TILE && !only_turns) {
        float angle = RS_directionGetPitch(corners[top].u.values[0], corners[top].u.values[1], corners[top].u.values[2]);
        if (angle > 3.14159265f)
            angle -= 6.28318531f;
        // BUG: the second condition does not look at down, unlike that for the heading above.
        float down = -angle;
        float most_climb;
        if ((down < 0.0f && *climb >= 0.0f) || (angle >= 0.0f && *climb < 0.0f))
            most_climb = roaming->turn_speed * factor + RS_abs(*climb);
        else
            most_climb = roaming->turn_speed * factor - RS_abs(*climb);
        most_climb *= frame_seconds * game_frame_rate;
        float distance = hit->fraction * 150.0f; // how far away it is, if ROAMING_LOOKS_FAR is set
        if (distance > 100.0f) {
            float share = (150.0f - distance) * 0.02f;
            most_climb *= share;
        }
        if (down > most_climb)
            down = most_climb;
        else if (down < -most_climb)
            down = -most_climb;
        RS_transformRotateAxisDeg(transform, &upright.rotation[0], RS_toDegrees(down));
    }
}

// Should turn a roaming object past a sphere that it is about to fly into, for one frame (RS_roamTurnPast).
//
// The sphere is the one that the search has left in last_hit_shape. width: how much room the object needs.
void RS_roamAvoidSphere(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, const GroundHit *hit, int only_turns,
                        float width)
{
    Vec3 local; // the way to the center of the sphere, as the object sees it when it does not lean
    Transform upright = *transform;
    Matrix34 matrix;
    Quaternion rotation;
    Vec3 center;
    Vec3 way;
    upright.rotation[0].u.values[1] = 0.0f;
    RS_vec3Normalize(&upright.rotation[0]);
    RS_vec3CrossNormalized(&upright.rotation[1], &upright.rotation[2], &upright.rotation[0]);
    Mtx43ToMtxScaled(&upright, matrix);
    RS_quatFromMtx(&rotation, matrix);
    // Turned around: from the level to the object.
    rotation.x = -rotation.x;
    rotation.y = -rotation.y;
    rotation.z = -rotation.z;
    center.RS_setDifference(last_hit_shape.sphere.center, transform->position);
    RS_vec3RotateByQuat(&local, &center, &rotation);
    if (VecNormalize(&way, &local) < 0.9f) {
        way.u.values[0] = 1.0f;
        way.u.values[1] = 0.0f;
        way.u.values[2] = 0.0f;
    }
    // BUG (probably): if the center is farther away than width, this place is still on the way there: it turns towards the sphere, not past it.
    way.RS_setScaled(way, width);
    way.RS_setDifference(local, way);
    RS_roamTurnPast(roaming, transform, &way, &upright.rotation[0], turn, climb, hit, only_turns, width);
}

// Turns a roaming object so that it goes past what it is about to hit, for one frame: to the left or right, or up or down if that is probably the ground.
//
// way: where it should go, as the object sees it. axis: what it turns around to go up or down. turn: how fast it turns now, in radians per frame; gets the new
// value. climb: the same for up and down; it does not get the new one. width is not used.
void RS_roamTurnPast(AIMOVEfreeRoaming *roaming, Transform *transform, const Vec3 *way, const Vec3 *axis, float *turn, const float *climb,
    const GroundHit *hit, int only_turns, float width)
{
    float heading = RS_directionGetHeading(way->u.values[0], way->u.values[2]);
    if (heading > 3.14159265f)
        heading -= 6.28318531f;
    heading = -heading;
    float factor = roaming->avoid_turn_factor;
    float most; // it may turn by this much in this frame, in radians; less if the thing is still far away
    if ((heading < 0.0f && *turn >= 0.0f) || (heading >= 0.0f && *turn < 0.0f))
        most = roaming->turn_speed * factor + RS_abs(*turn);
    else
        most = roaming->turn_speed * factor - RS_abs(*turn);
    most *= frame_seconds * game_frame_rate;
    float distance = hit->fraction * 150.0f; // how far away it is, if ROAMING_LOOKS_FAR is set
    if (distance > 100.0f) {
        float share = (150.0f - distance) * 0.02f;
        most *= share;
    }
    float change = heading;
    if (change > most)
        change = most;
    else if (change < -most)
        change = -most;
    int is_ground = hit->kind == HIT_KIND_TILE;
    if (!is_ground) {
        if (frame_seconds != 0.0f)
            *turn += change / (frame_seconds * game_frame_rate);
        Vec3 up;
        up.u.values[0] = 0.0f;
        if (transform->rotation[1].u.values[1] >= 0.0f)
            up.u.values[1] = 1.0f;
        else
            up.u.values[1] = -1.0f;
        up.u.values[2] = 0.0f;
        RS_transformRotateAxisDeg(transform, &up, RS_toDegrees(change));
    }
    if (hit->kind == HIT_KIND_TILE && !only_turns) {
        float angle = RS_directionGetPitch(way->u.values[0], way->u.values[1], way->u.values[2]);
        if (angle > 3.14159265f)
            angle -= 6.28318531f;
        // BUG: the second condition does not look at down, unlike that for the heading above.
        float down = -angle;
        float most_climb;
        if ((down < 0.0f && *climb >= 0.0f) || (angle >= 0.0f && *climb < 0.0f))
            most_climb = roaming->turn_speed * factor + RS_abs(*climb);
        else
            most_climb = roaming->turn_speed * factor - RS_abs(*climb);
        most_climb *= frame_seconds * game_frame_rate;
        float distance = hit->fraction * 150.0f; // how far away it is, if ROAMING_LOOKS_FAR is set
        if (distance > 100.0f) {
            float share = (150.0f - distance) * 0.02f;
            most_climb *= share;
        }
        if (down > most_climb)
            down = most_climb;
        else if (down < -most_climb)
            down = -most_climb;
        RS_transformRotateAxisDeg(transform, axis, RS_toDegrees(down));
    }
}

// Turns a roaming object so that it flies along the surface that it is about to hit, for one frame.
//
// turn and climb: how fast it turns now, in radians per frame; they get the new values.
void RS_roamAvoidSurface(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, const GroundHit *hit, int only_turns,
                         float width)
{
    if (frame_seconds == 0.0f || transform->speed == 0.0f)
        return;
    Transform upright = *transform;
    Matrix34 matrix;
    Quaternion rotation;
    Vec3 side;
    Vec3 along; // the direction along the surface that is the nearest to its own one
    Vec3 local_along; // the same as the object sees it; not used
    Vec3 foot; // the point of the surface that is the nearest to the object
    Vec3 place; // where it should go
    Vec3 local; // the way there as the object sees it when it does not lean
    RS_transformSetUpright(&upright);
    Mtx43ToMtxScaled(&upright, matrix);
    RS_quatFromMtx(&rotation, matrix);
    // Turned around: from the level to the object.
    rotation.x = -rotation.x;
    rotation.y = -rotation.y;
    rotation.z = -rotation.z;
    RS_vec3Cross(&side, &hit->normal, &transform->rotation[2]);
    RS_vec3CrossNormalized(&along, &side, &hit->normal);
    if (along.RS_lengthSquared() < 0.9f)
        return;
    RS_vec3RotateByQuat(&local_along, &along, &rotation);

    RS_vec3ProjectOnPlane(&foot, &transform->position, &hit->normal, &hit->position);
    place.RS_setDifference(foot, transform->position);
    // How far along the surface it can see. Not used.
    float distance = RS_vec3Length(&place);
    if (distance < 150.0f)
        distance = RS_sqrt(22500.0f - distance * distance);
    if (hit->distance != 0.0f)
        place.RS_setAlong(hit->position_2, along, transform->speed);
    else
        place.RS_setAlong(hit->position_2, hit->normal, transform->speed);
    along.RS_setDifference(place, transform->position);
    RS_vec3RotateByQuat(&local, &along, &rotation);

    float heading = RS_directionGetHeading(local.u.values[0], local.u.values[2]);
    float angle;
    if (!only_turns)
        angle = RS_directionGetPitch(local.u.values[0], local.u.values[1], local.u.values[2]);
    else
        angle = 0.0f;
    if (heading > 3.14159265f)
        heading -= 6.28318531f;
    if (angle > 3.14159265f)
        angle -= 6.28318531f;
    heading = -heading;
    angle = -angle;

    float factor = roaming->avoid_turn_factor;
    float most; // it may turn by this much in this frame, in radians
    float most_climb;
    if ((heading < 0.0f && *turn >= 0.0f) || (heading >= 0.0f && *turn < 0.0f))
        most = roaming->turn_speed * factor + RS_abs(*turn);
    else
        most = roaming->turn_speed * factor - RS_abs(*turn);
    most *= frame_seconds * game_frame_rate;
    if ((angle < 0.0f && *climb >= 0.0f) || (angle >= 0.0f && *climb < 0.0f))
        most_climb = roaming->turn_speed * factor + RS_abs(*climb);
    else
        most_climb = roaming->turn_speed * factor - RS_abs(*climb);
    most_climb *= frame_seconds * game_frame_rate;
    if (most < 0.0f)
        most = 0.0f;
    if (most_climb < 0.0f)
        most_climb = 0.0f;
    float hit_distance = hit->fraction * 150.0f; // how far away it is, if ROAMING_LOOKS_FAR is set
    if (hit_distance > 100.0f) {
        float share = (150.0f - hit_distance) * 0.02f;
        most *= share;
        most_climb *= share;
    }

    if (heading > most)
        heading = most;
    else if (heading < -most)
        heading = -most;
    *turn += heading / (frame_seconds * game_frame_rate);
    Vec3 up;
    up.u.values[0] = 0.0f;
    if (transform->rotation[1].u.values[1] >= 0.0f)
        up.u.values[1] = 1.0f;
    else
        up.u.values[1] = -1.0f;
    up.u.values[2] = 0.0f;
    RS_transformRotateAxisDeg(transform, &up, RS_toDegrees(heading));

    if (angle > most_climb)
        angle = most_climb;
    else if (angle < -most_climb)
        angle = -most_climb;
    float degrees = RS_toDegrees(angle);
    *climb += angle / (frame_seconds * game_frame_rate);
    RS_transformRotateAxisDeg(transform, &upright.rotation[0], degrees);
    RS_transformStraighten(transform);
}

inline float RS_x(const Vec3 &v) { return v.u.values[0]; }

inline float RS_y(const Vec3 &v) { return v.u.values[1]; }

inline float RS_z(const Vec3 &v) { return v.u.values[2]; }

// Looks whether a roaming object is about to fly into something, and turns it so that it goes past that, and past players, asteroids and the objects of
// the type GRP_AI_AVOID too. Returns whether the last look has found something. Like RS_roamAvoidObstaclesWithBall, but it looks along 9 lines around the object.
int RS_roamAvoidObstaclesWithLines(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, float width, unsigned char *obstacle)
{
    GroundHit hit;
    Transform seen;
    BoundingBox box;
    Transform upright;
    Vec3 start;
    int hidden_handle;

    R3Object *object = roaming->move->object;
    if (!object->model_handle)
        return 0;
    int kinds;
    if (roaming->flags & ROAMING_OBJECT_LEANS) {
        kinds = RAY_OBJECTS;
        Vec3 *lean = roaming->move->RS_getLean();
        if (lean)
            RS_hoverFollowGround(lean, transform);
    } else
        kinds = 0;
    RS_transformStraighten(transform);
    seen = *transform;
    RS_modelInstanceGetBox(object->model_handle, &box);
    upright = *transform;
    upright.rotation[0].u.values[1] = 0.0f;
    RS_vec3Normalize(&upright.rotation[0]);
    RS_vec3CrossNormalized(&upright.rotation[1], &upright.rotation[2], &upright.rotation[0]);
    RS_roamAvoidAsteroids(roaming, transform, &upright, turn, climb);
    RS_roamAvoidObjects(roaming, transform, &upright, turn, climb);
    RS_transformStraighten(transform);

    hidden_handle = object->handle;
    float radius;
    if (box.maximum.u.values[0] > box.maximum.u.values[1])
        radius = box.maximum.u.values[0];
    else
        radius = box.maximum.u.values[1];
    radius = radius * 1.7f + width;
    int ball_kinds = kinds | RAY_OBJECTS | RAY_BOXES;
    int line_kinds = kinds | RAY_TILES | RAY_WATER | RAY_BOXES;
    const Vec3 *place = &seen.position;
    float length;
    if (roaming->flags & ROAMING_LOOKS_FAR)
        length = 150.0f;
    else
        length = transform->speed * 2.0f + 1.0f;

    int used_kinds = ball_kinds;
    if (roaming->flags & ROAMING_IGNORES_LANDSCAPE)
        used_kinds &= ~RAY_LANDSCAPE;
    int is_hit = RS_collideSweep(place, &transform->rotation[2], length, radius, used_kinds, &hit, roam_line_obstacle_types, 1, &hidden_handle, 1);
    used_kinds = line_kinds;
    if (roaming->flags & ROAMING_IGNORES_LANDSCAPE)
        used_kinds &= ~RAY_LANDSCAPE;
    if (is_hit) // what the ball hits only makes the lines shorter, it is not avoided itself
        length *= hit.fraction;
    first_avoid_way = 0;
    avoid_line_hit_count = 0;
    if (length > 0.0f) {
        for (int i = 0; i < LINE_COUNT; i++) {
            start = seen.position;
            if (i == 0 || i == 3 || i == 6)
                start.RS_addScaled(transform->rotation[0], -radius);
            else if (i == 2 || i == 5 || i == 8)
                start.RS_addScaled(transform->rotation[0], radius);
            if (i <= 2)
                start.RS_addScaled(transform->rotation[1], radius);
            else if (i > 5)
                start.RS_addScaled(transform->rotation[1], -radius);
            is_hit = RS_collideLine(&start, &transform->rotation[2], length, used_kinds, &hit, roam_line_obstacle_types, 0, &hidden_handle, 1);
            const GroundHit *found = &hit;
            if (RS_floatIsInvalid(RS_x(found->position)) || RS_floatIsInvalid(RS_y(found->position)) || RS_floatIsInvalid(RS_z(found->position))
                || RS_floatIsInvalid(RS_x(found->normal)) || RS_floatIsInvalid(RS_y(found->normal)) || RS_floatIsInvalid(RS_z(found->normal)))
                is_hit = 0;
            if (is_hit) {
                if (obstacle) {
                    unsigned char kind;
                    do {
                        kind = found->kind;
                    } while (0);
                    *obstacle = kind;
                }
                RS_roamAvoidSurfaceByWidth(roaming, transform, turn, climb, &hit, radius);
                avoid_line_hit_count++;
                roaming->flags |= ROAMING_HAS_CRASHED;
                roaming->crash_time = 0.1f;
            }
        }
    }
    if (!(roaming->flags & ROAMING_IGNORES_PLAYERS))
        RS_roamAvoidPlayers(roaming, transform, &upright, turn, climb, 0);
    return is_hit;
}

// Turns a roaming object so that it flies along the surface that it is about to hit, for one frame. Like RS_roamAvoidSurface, but it stays away from the
// surface by its width, always goes up or down as well, and does not turn less when the surface is still far away.
//
// turn and climb: how fast it turns now, in radians per frame; they get the new values.
void RS_roamAvoidSurfaceByWidth(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, const GroundHit *hit, float width)
{
    if (frame_seconds == 0.0f || transform->speed == 0.0f)
        return;
    Transform upright = *transform;
    Matrix34 matrix;
    Quaternion rotation;
    Vec3 side;
    Vec3 along; // the direction along the surface that is the nearest to its own one
    Vec3 forward; // where it points, but not down
    Vec3 local_along; // along as the object sees it; not used
    Vec3 place; // where it should go
    Vec3 local; // the way there as the object sees it when it does not lean
    RS_transformSetUpright(&upright);
    Mtx43ToMtxScaled(&upright, matrix);
    RS_quatFromMtx(&rotation, matrix);
    // Turned around: from the level to the object.
    rotation.x = -rotation.x;
    rotation.y = -rotation.y;
    rotation.z = -rotation.z;
    if (transform->rotation[2].u.values[1] < 0.0f) {
        forward = transform->rotation[2];
        forward.u.values[1] = 0.01f;
        RS_vec3Normalize(&forward);
    } else
        forward = transform->rotation[2];
    RS_vec3Cross(&side, &hit->normal, &forward);
    RS_vec3CrossNormalized(&along, &side, &hit->normal);
    if (along.RS_lengthSquared() < 0.9f)
        return;
    RS_vec3RotateByQuat(&local_along, &along, &rotation);

    if (hit->distance != 0.0f)
        place.RS_setAlong(hit->position, along, transform->speed);
    else
        place.RS_setAlong(hit->position, hit->normal, transform->speed);
    place.RS_addScaled(hit->normal, width);
    along.RS_setDifference(place, transform->position);
    RS_vec3RotateByQuat(&local, &along, &rotation);

    float heading = RS_directionGetHeading(local.u.values[0], local.u.values[2]);
    float angle = RS_directionGetPitch(local.u.values[0], local.u.values[1], local.u.values[2]);
    if (heading > 3.14159265f)
        heading -= 6.28318531f;
    if (angle > 3.14159265f)
        angle -= 6.28318531f;
    heading = -heading;
    angle = -angle;

    int way = 0;
    if (heading > 0.0f)
        way |= 1;
    else
        way |= 2;
    if (angle > 0.0f)
        way |= 4;
    else
        way |= 8;
    if (!first_avoid_way)
        first_avoid_way = way;

    float factor = roaming->avoid_turn_factor;
    float most; // it may turn by this much in this frame, in radians
    float most_climb;
    if ((heading < 0.0f && *turn >= 0.0f) || (heading >= 0.0f && *turn < 0.0f))
        most = roaming->turn_speed * factor + RS_abs(*turn);
    else
        most = roaming->turn_speed * factor - RS_abs(*turn);
    most *= frame_seconds * game_frame_rate;
    if ((angle < 0.0f && *climb >= 0.0f) || (angle >= 0.0f && *climb < 0.0f))
        most_climb = roaming->turn_speed * factor + RS_abs(*climb);
    else
        most_climb = roaming->turn_speed * factor - RS_abs(*climb);
    most_climb *= frame_seconds * game_frame_rate;
    if (most < 0.0f)
        most = 0.0f;
    if (most_climb < 0.0f)
        most_climb = 0.0f;
    if (heading > most)
        heading = most;
    else if (heading < -most)
        heading = -most;
    *turn += heading / (frame_seconds * game_frame_rate);
    Vec3 up; // not used
    up.u.values[0] = 0.0f;
    if (transform->rotation[1].u.values[1] >= 0.0f)
        up.u.values[1] = 1.0f;
    else
        up.u.values[1] = -1.0f;
    up.u.values[2] = 0.0f;
    RS_transformRotateAxisDeg(transform, &upright.rotation[1], RS_toDegrees(heading));

    if (angle > most_climb)
        angle = most_climb;
    else if (angle < -most_climb)
        angle = -most_climb;
    float degrees = RS_toDegrees(angle);
    *climb += angle / (frame_seconds * game_frame_rate);
    RS_transformRotateAxisDeg(transform, &upright.rotation[0], degrees);
    RS_transformStraighten(transform);
}

// Turns a roaming object away from other objects that it is about to fly into. The same as RS_roamAvoidPlayers, but for objects in a list instead of the
// players.
//
// upright: the same transform without its lean. turn and climb: how fast it turns now, in radians per frame; they get the new values.
void RS_roamAvoidObjects(AIMOVEfreeRoaming *roaming, Transform *transform, const Transform *upright, float *turn, float *climb)
{
    int handles[30];
    int count = RS_objectFindInRange(handles, 30, transform, 450.0f, roam_avoided_types);
    int own_handle = roaming->move->object->handle;
    for (int i = 0; i < count; i++) {
        if (handles[i] == own_handle)
            continue;
        R3Object *object = RS_handleToObject(handles[i]);
        if (!object)
            continue;

        const Transform &object_transform = object->transform;
        Vec3 way;
        way.RS_setDifference(object_transform.position, transform->position);
        float distance = RS_vec3Normalize(&way);
        float room; // it is too near if the distance is less
        float time; // in seconds, until it is there
        Sphere sphere;
        if (object->RS_calcSphere(&sphere))
            room = sphere.radius * 2.0f;
        else
            room = 50.0f;
        if (distance >= 450.0f)
            continue;
        float closing_speed = way.RS_dot(transform->velocity) - way.RS_dot(object_transform.velocity);
        if (closing_speed <= 0.0f)
            continue;

        time = distance;
        if (current_game->has_no_landscape)
            time -= 20.0f;
        else
            time -= 1.0f;
        if (time <= 0.0f)
            time = 0.0f;
        else
            time /= closing_speed;
        if (time >= 0.5f && distance >= room)
            continue;

        Matrix34 matrix;
        Quaternion rotation;
        Vec3 local; // where the object is then, as the roaming object sees it
        Vec3 place; // the same in the level
        Mtx43ToMtxScaled(upright, matrix);
        RS_quatFromMtx(&rotation, matrix);
        // Turned around: from the level to the object.
        rotation.x = -rotation.x;
        rotation.y = -rotation.y;
        rotation.z = -rotation.z;
        place.RS_setAlong(object_transform.position, object_transform.velocity, time);
        place.RS_subtract(transform->position);
        RS_vec3RotateByQuat(&local, &place, &rotation);
        if (local.u.values[2] <= -40.0f)
            continue;

        float most = RS_abs(*turn);
        if (roaming->turn_speed > most)
            most = roaming->turn_speed;
        if (local.u.values[0] > 0.0f)
            most = -most;
        RS_transformRotateAxisDeg(transform, &y_vector, RS_toDegrees((most - *turn) * frame_seconds) * game_frame_rate);
        *turn = most;
        if (RS_abs(local.u.values[1]) < 60.0f) {
            float most_climb = RS_abs(*climb);
            if (roaming->turn_speed > most_climb)
                most_climb = roaming->turn_speed;
            if (local.u.values[1] < 0.0f)
                most_climb = -most_climb;
            RS_transformRotateAxisDeg(transform, &upright->rotation[0], RS_toDegrees((most_climb - *climb) * frame_seconds) * game_frame_rate);
            *climb = most_climb;
        }
    }
}

// When something that flies straight on is inside a cylinder without ends: the first and the last distance along its way. Returns 0 if it never is.
//
// center and axis: a point on the axis of the cylinder, and the direction of that.
int RS_lineIntersectCylinder(const Vec3 *start, const Vec3 *direction, const Vec3 *center, const Vec3 *axis, float radius, float *first, float *last)
{
    // Only the parts at right angles to the axis count.
    Vec3 across;
    Vec3 way; // from the axis to the start
    across.RS_setBehind(*direction, *axis, direction->RS_dot(*axis) / axis->RS_lengthSquared());
    way.RS_setDifference(*start, *center);
    way.RS_setBehind(way, *axis, (start->RS_dot(*axis) - center->RS_dot(*axis)) / axis->RS_lengthSquared());

    // The square of the distance from the axis: a * t * t + b * t + c + radius * radius
    float a = across.RS_lengthSquared();
    float b = across.RS_dot(way) * 2.0f;
    float c = way.RS_lengthSquared() - radius * radius;
    if (a != 0.0f) {
        float square = b * b - 4.0f * a * c;
        if (square >= 0.0f) {
            square = RS_sqrt(square); // the root of it from here on
            float enters = (-b + square) / (2.0f * a);
            float leaves = (-b - square) / (2.0f * a);
            if (leaves < enters) {
                square = enters;
                enters = leaves;
                leaves = square;
            }
            *first = enters;
            *last = leaves;
            return 1;
        }
    }
    return 0;
}

// Turns a roaming object away from the large asteroids in a node of the octree that it is about to fly into.
//
// upright: the same transform without its lean. turn and climb: how fast it turns now, in radians per frame; they get the new values.
void RS_roamAvoidAsteroidsInNode(AIMOVEfreeRoaming *roaming, Transform *transform, const Transform *upright, float *turn, float *climb,
                                 const OctreeNode *node, const Vec3 *center, float half_size)
{
    if (!node)
        return;
    if (!node->has_children) {
        const int *asteroids = node->u.leaf.asteroids;
        for (int i = 0; i < node->u.leaf.count; i++) {
            Vec3 direction; // of the asteroid
            float first;
            float last;
            VecNormalize(&direction, &RS_getAsteroids()[asteroids[i]].velocity);
            if (!RS_lineIntersectCylinder(&transform->position, &transform->rotation[2], &RS_getAsteroids()[asteroids[i]].position, &direction,
                    asteroid_field->models[RS_getAsteroids()[asteroids[i]].model].radius * RS_getAsteroids()[asteroids[i]].scale + 50.0f,
                    &first, &last))
                continue;

            // When the object is where the asteroid flies along, in seconds.
            float enter_time;
            float leave_time;
            if (transform->speed > 0.01f) {
                enter_time = first / transform->speed;
                leave_time = last / transform->speed;
            } else {
                enter_time = 0.0f;
                leave_time = 100000.0f;
            }
            Vec3 enter_place;
            Vec3 leave_place;
            enter_place.RS_setAlong(transform->position, transform->rotation[2], first);
            leave_place.RS_setAlong(transform->position, transform->rotation[2], last);
            enter_place.RS_subtract(RS_getAsteroids()[asteroids[i]].position);
            leave_place.RS_subtract(RS_getAsteroids()[asteroids[i]].position);
            // And when the asteroid is there. (At first the way that it has to go.)
            float asteroid_enter_time = enter_place.RS_dot(direction);
            float asteroid_leave_time = leave_place.RS_dot(direction);
            if (RS_getAsteroids()[asteroids[i]].speed > 0.01f) {
                asteroid_enter_time /= RS_getAsteroids()[asteroids[i]].speed;
                asteroid_leave_time /= RS_getAsteroids()[asteroids[i]].speed;
            } else {
                asteroid_enter_time = 0.0f;
                asteroid_leave_time = 100000.0f;
            }
            if (leave_time < asteroid_enter_time || enter_time > asteroid_leave_time || leave_time < 0.0f || asteroid_leave_time < 0.0f
                || enter_time > 4.0f)
                continue;

            Matrix34 matrix;
            Quaternion rotation;
            Vec3 local; // where the asteroid is, as the object sees it
            Vec3 place;
            Mtx43ToMtxScaled(upright, matrix);
            RS_quatFromMtx(&rotation, matrix);
            // Turned around: from the level to the object.
            rotation.x = -rotation.x;
            rotation.y = -rotation.y;
            rotation.z = -rotation.z;
            place.RS_setAlong(RS_getAsteroids()[asteroids[i]].position, RS_getAsteroids()[asteroids[i]].velocity, 0.0f); // where it is now
            place.RS_subtract(transform->position);
            RS_vec3RotateByQuat(&local, &place, &rotation);

            float most = RS_abs(*turn);
            if (roaming->turn_speed > most)
                most = roaming->turn_speed;
            if (local.u.values[0] > 0.0f)
                most = -most;
            RS_transformRotateAxisDeg(transform, &y_vector, RS_toDegrees((most - *turn) * frame_seconds) * game_frame_rate);
            *turn = most;
            float most_climb = RS_abs(*climb);
            if (roaming->turn_speed > most_climb)
                most_climb = roaming->turn_speed;
            if (local.u.values[1] < 0.0f)
                most_climb = -most_climb;
            RS_transformRotateAxisDeg(transform, &upright->rotation[0], RS_toDegrees((most_climb - *climb) * frame_seconds) * game_frame_rate);
            *climb = most_climb;
        }
    } else {
        float child_size = half_size * 0.5f;
        Vec3 child_low;
        Vec3 child_high;
        Vec3 child_center;
        Vec3 low; // of the box around the object
        Vec3 high;
        OCTREE_SET(low, transform->position.u.values[0] - 2200.0f, transform->position.u.values[1] - 2200.0f,
                   transform->position.u.values[2] - 2200.0f)
        OCTREE_SET(high, transform->position.u.values[0] + 2200.0f, transform->position.u.values[1] + 2200.0f,
                   transform->position.u.values[2] + 2200.0f)
        for (int i = 0; i < OCTREE_CHILD_COUNT; i++) {
            OCTREE_CHILD_CENTER(child_center, *center, child_size, i)
            OCTREE_SET(child_low, child_center.u.values[0] - child_size, child_center.u.values[1] - child_size, child_center.u.values[2] - child_size)
            OCTREE_SET(child_high, child_center.u.values[0] + child_size, child_center.u.values[1] + child_size,
                       child_center.u.values[2] + child_size)
            // Only the nodes near the object.
            if (low.u.values[0] > child_high.u.values[0] || high.u.values[0] < child_low.u.values[0] || low.u.values[1] > child_high.u.values[1]
                || high.u.values[1] < child_low.u.values[1] || low.u.values[2] > child_high.u.values[2] || high.u.values[2] < child_low.u.values[2])
                continue;
            RS_roamAvoidAsteroidsInNode(roaming, transform, upright, turn, climb, node->u.children[i], &child_center, child_size);
        }
    }
}

// Turns a roaming object away from the players that it is about to fly into (see RS_roamAvoidPlayers).
void RS_roamAvoidPlayersOnly(AIMOVEfreeRoaming *roaming, Transform *transform, float *turn, float *climb, int only_turns)
{
    Transform upright = *transform;
    RS_transformSetUpright(&upright);
    RS_roamAvoidPlayers(roaming, transform, &upright, turn, climb, only_turns);
}

// Turns a roaming object away from the large asteroids that it is about to fly into.
void RS_roamAvoidAsteroids(AIMOVEfreeRoaming *roaming, Transform *transform, const Transform *upright, float *turn, float *climb)
{
    Vec3 center;

    OCTREE_SET(center, 0.0f, 0.0f, 0.0f)
    RS_roamAvoidAsteroidsInNode(roaming, transform, upright, turn, climb, octree_root, &center, OCTREE_HALF_SIZE);
}
