// The classes PHYSICSspring1D and CAMERAfollow.

#define Transform ST

class type_info;
#pragma implementation "PHYSICSspring1D"
#pragma implementation "CAMERAfollow"

#include "ai/homing.h"
#include "animation/curve.h"
#include "camera/camera.h"
#include "characters/character.h"
#include "globals.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "physics/physics.h"
#include "player/ground.h"
#include "player/mml_misc.h"
#include "player/tag_point.h"
#include "tiles/tile_map.h"

// The copy constructor of CAMERAtrack.
CAMERAtrack::CAMERAtrack(const CAMERAtrack &other)
    : CAMERA(other),
      turns_to_target(other.turns_to_target),
      turn_mode(other.turn_mode),
      smooth_turn_mode(other.smooth_turn_mode),
      target(other.target),
      turn_rate(other.turn_rate),
      unk_2f8(other.unk_2f8),
      current_turn_rate(other.current_turn_rate),
      fixed_direction(other.fixed_direction),
      has_fixed_direction(other.has_fixed_direction),
      unfixed_transform(other.unfixed_transform),
      shortens_steep_offset(other.shortens_steep_offset),
      removes_roll(other.removes_roll),
      has_angle_limits(other.has_angle_limits),
      low_angles(other.low_angles),
      high_angles(other.high_angles),
      free_heading(other.free_heading),
      free_pitch(other.free_pitch)
{
}

// The copy constructor of TAGpoint.
TAGpoint::TAGpoint(const TAGpoint &other)
    : flags(other.flags),
      transform(other.transform),
      old_transform(other.old_transform),
      base_transform(other.base_transform),
      old_base_transform(other.old_base_transform),
      object_handle(other.object_handle),
      node(other.node),
      offset(other.offset),
      usual_offset(other.usual_offset),
      unk_1a4(other.unk_1a4)
{
    __builtin_memcpy(offset_matrix, other.offset_matrix, sizeof(offset_matrix));
    offset_angles = other.offset_angles;
    offset_angles_distance = other.offset_angles_distance;
    parent = other.parent;
    is_parent_owned = other.is_parent_owned;
    offset_centering = other.offset_centering;
    world_offset = other.world_offset;
}

CAMERAfollow::CAMERAfollow()
{
    is_ready = 0;
    type = CAMERA_TYPE_CHASE;
    collision_handler = 0;
}

// Sets the fields of a camera that follows to their first values.
void CAMERAfollow::RS_resetFollowing()
{
    full_follow_speed = 40.0f;
    follow_speed = 40.0f;
    unk_394 = 40.0f;
    follow_distance = 10.0f;
    distance_factor = 1.0f;
    distance_slack = 0.1f;
    spring_stiffness = 1.0f;
    spring_damping = 1.0f;
    follow_mode = FOLLOW_CHASE;
    is_time_smoothed = 0;
    is_distance_limited = 0;
    last_seconds = 0.0f;
    has_instant_speed = 0;
    follows_target_way = 0;
    orbits_oncoming_target = 0;
    orbit_direction = minus_z_vector;
    max_pitch = 10.0f;
    is_pitch_limited = 0;
    min_ground_distance = 1.0f;
    is_kept_over_ground = 0;
    is_height_fixed = 0;
    height_mode = FOLLOW_HEIGHT_FIXED;
    height = 0.0f;
    checks_target_sight = 0;
    unseen_time = 0.0f;
    RS_transformReset(&last_seen_target);
    follows_crumbs = 0;
    RS_resetCollisionHandler();
    oncoming_time = 0.0f;
    controller_offset_part = 1.0f;
    unk_720 = 0;
    line_mode = FOLLOW_LINE_AT_DISTANCE;
    line_start_choice = LINE_START_AT_PLACE;
    waits_when_ahead = 0;
    shortens_controller_offset = 0;
    varies_line_distance = 0;
}

// Where a camera belongs that follows something: that is where it goes at once, for example when it starts.
void CAMERAfollow::RS_getIdealTransform(const Transform *source, Transform *result)
{
    if (!RS_getController()) {
        CAMERAtrack::RS_getIdealTransform(source, result);
        return;
    }
    if (!source)
        *result = transform;
    else
        *result = *source;

    Transform target;

    RS_getControllerTransform(&target, 0);
    switch (follow_mode) {
    case FOLLOW_NOT:
        break;
    case FOLLOW_SPRING:
    case FOLLOW_BEHIND:
        result->position.RS_setAlong(target.position, target.rotation[2], -(follow_distance * RS_getDistanceFactor()));
        break;
    case FOLLOW_CHASE:
    case FOLLOW_CONTROLLER:
        result->position = target.position;
        break;
    case FOLLOW_LINE: {
        Vec3 place = target.position;

        switch (line_start_choice) {
        case LINE_START_AT_PLACE: {
            // The place on the line that is next to its target, or to a point up to follow_distance away from that, towards source.
            Vec3 way = zero_vector;

            if (source) {
                way.RS_setDifference(source->position, place);
                if (!RS_isNear(way, zero_vector)) {
                    float length = RS_vec3Normalize(&way);
                    float distance = follow_distance * RS_getDistanceFactor();

                    if (length < distance)
                        distance = length;
                    place.RS_addScaled(way, distance);
                }
            }

            float distance = RS_pathLineFindDistance(&line, &place);

            line.RS_setDistance(distance);
            RS_pathLineAdvance(&line, 0.0f, 0.0f);
            RS_pathLineGetPosition(&line, &result->position);

            Transform line_transform;

            RS_pathLineGetTransform(&line, &line_transform); // UNUSED
            follows_line_forward = distance < line.RS_getLength() * 0.5f;
            break;
        }
        case LINE_START_AT_NEARER_END: {
            // The end of the line that is nearer to its target.
            Vec3 line_place;

            line.RS_setDistance(0.0f);
            RS_pathLineAdvance(&line, 0.0f, 0.0f);
            RS_pathLineGetPosition(&line, &line_place);

            float start_distance = RS_distance(line_place, place);

            line.RS_setDistance(line.RS_getLength());
            RS_pathLineAdvance(&line, 0.0f, 0.0f);
            RS_pathLineGetPosition(&line, &line_place);
            if (start_distance < RS_distance(line_place, place)) {
                line.RS_setDistance(0.0f);
                follows_line_forward = 1;
            } else {
                line.RS_setDistance(line.RS_getLength());
                follows_line_forward = 0;
            }
            RS_pathLineAdvance(&line, 0.0f, 0.0f);
            RS_pathLineGetPosition(&line, &result->position);
            break;
        }
        }

        if (RS_getLineMode() == FOLLOW_LINE_TWO_POINTS || RS_getLineMode() == FOLLOW_LINE_THREE_POINTS) {
            // The points that nobody has put anywhere get their places from the line: its start, its end and its middle.
            if (!line_start_point.RS_isFixed() && line_start_point.RS_getTarget() == -1)
                RS_tagPointSetTransform(&line_start_point, &line.start);
            if (!line_end_point.RS_isFixed() && line_end_point.RS_getTarget() == -1)
                RS_tagPointSetTransform(&line_end_point, &line.end);
            if (!line_middle_point.RS_isFixed() && line_middle_point.RS_getTarget() == -1) {
                Transform middle;
                float old_distance = line.RS_getDistance();

                line.RS_setDistance(line.RS_getLength() * 0.5f);
                RS_pathLineAdvance(&line, 0.0f, 0.0f);
                RS_pathLineGetTransform(&line, &middle);
                RS_tagPointSetTransform(&line_middle_point, &middle);
                line.RS_setDistance(old_distance);
                RS_pathLineAdvance(&line, 0.0f, 0.0f);
            }

            if (RS_getLineMode() == FOLLOW_LINE_TWO_POINTS) {
                // It is as far along the line as its target is on the way from the first point to the second.
                distance_factor = 0.0f;
                RS_tagPointUpdate(&line_start_point, 0.0f, 0);
                RS_tagPointUpdate(&line_end_point, 0.0f, 0);

                Vec3 points_way;

                points_way.RS_setDifference(line_end_point.RS_getTransform().position, line_start_point.RS_getTransform().position);
                if (!RS_isNear(points_way, zero_vector)) {
                    Vec3 direction = points_way;
                    float length = RS_vec3Normalize(&direction);
                    Vec3 target_place = target.position;
                    Vec3 way;

                    way.RS_setDifference(target_place, line_start_point.RS_getTransform().position);
                    if (!RS_isNear(way, zero_vector)) {
                        float part = RS_clamp(way.RS_dot(direction) / length, 0.0f, 1.0f);

                        line.RS_setDistance(RS_lerp(0.0f, line.RS_getLength(), part));
                        RS_pathLineAdvance(&line, 0.0f, 0.0f);
                        RS_pathLineGetPosition(&line, &result->position);
                    }
                }
            }
        }
        break;
    }
    }

    RS_keepHighEnough(0.0f, result, &result->velocity, &target, &result->position, &result->velocity);
    CAMERAtrack::RS_getIdealTransform(result, result);
}

// Looks how far a camera can go from an object: first in this direction, and as long as something is in the way there, in the three others at
// right angles to it. result gets the way that is the longest one. Returns whether nothing is in that way.
int RS_cameraFindFreeWay(int object_handle, const Transform *transform, const Vec3 *direction, float distance, Vec3 *result)
{
    result->RS_setScaled(*direction, distance);
    if (RS_isNear(*direction, zero_vector) || RS_isNearZero(distance))
        return 1;

    Vec3 way = *direction;
    GroundHit hit;
    Vec3 best_way;
    float best_distance = 0.0f;

    for (unsigned int i = 0; i < 4; i++) {
        if (RS_collideSweepRef(transform->position, way, distance, 0.3f, RAY_USUAL, &hit, camera_hit_types, 1, &object_handle, object_handle != NO_HANDLE)) {
            float free_distance = distance * hit.fraction;

            if (free_distance > best_distance) {
                best_distance = free_distance;
                best_way = way;
            }
            RS_rotateAroundAxisDeg(way, way, y_vector, 90.0f);
        } else {
            best_distance = distance;
            best_way = way;
            break;
        }
    }
    result->RS_setScaled(best_way, best_distance);
    return best_distance == distance;
}

// Whether nothing is between a place and two others, within a metre around the lines. Of the objects, only those of GRP_DESTRUCTIBLE count.
int RS_cameraPlaceSeesBoth(const Vec3 *place, const Vec3 *target, const Vec3 *other_target, int hidden_handle)
{
    Vec3 way;

    way.RS_setDifference(*place, *target);

    float distance = RS_vec3Normalize(&way);
    GroundHit hit;
    int types[1] = {GRP_DESTRUCTIBLE};
    int hidden_handles[1] = {hidden_handle};

    if (RS_collideSweepRef(*target, way, distance, 1.0f, RAY_USUAL, &hit, types, 1, hidden_handles, 1))
        return 0;

    int is_clear;

    if (!RS_isNear(*target, *other_target)) {
        way.RS_setDifference(*place, *other_target);
        distance = RS_vec3Normalize(&way);
        is_clear = !RS_collideSweepRef(*other_target, way, distance, 1.0f, RAY_USUAL, &hit, types, 1, hidden_handles, 1);
    } else {
        is_clear = 1;
    }
    return is_clear;
}

// Looks for a place near target from which both place and target can be seen: up to ten random ones, at least 20 metres to the side and up to 20
// above it. Returns 0 if there is none.
int RS_cameraFindPlaceBeside(const Vec3 *place, const Vec3 *target, Vec3 *result, int hidden_handle)
{
    if (!RS_isNear(*place, *target)) {
        Transform spot;

        spot.position = *target;
        spot.rotation[2].RS_setDifference(*target, *place);

        float distance = RS_vec3Normalize(&spot.rotation[2]);

        if (RS_isNear(RS_abs(spot.rotation[2].RS_dot(y_vector)), 1.0f))
            return 0;
        spot.rotation[1] = y_vector;
        RS_transformStraighten(&spot);
        for (unsigned int i = 0; i < 10; i++) {
            float side;
            float ahead;

            spot.position = *target;
            side = RS_randRange(-50.0f, 50.0f);
            if (side < 0.0f)
                side -= 20.0f;
            else
                side += 20.0f;
            if (RS_abs(side) > 10.0f) // always
                ahead = RS_randRange(-distance * 0.5f, distance * 0.25f);
            else
                ahead = RS_randFloatMax(distance * 0.25f);

            float height = RS_randFloatMax(20.0f);

            spot.position.RS_addScaled(spot.rotation[0], side);
            spot.position.RS_addScaled(spot.rotation[2], ahead);
            spot.position.RS_addScaled(spot.rotation[1], height);
            if (RS_cameraPlaceSeesBoth(&spot.position, place, target, hidden_handle)) {
                *result = spot.position;
                return 1;
            }
        }
    }
    return 0;
}

// Pulls a place nearer to the target, if it is further away than a camera should be. It gets there smoothly.
void CAMERAfollow::RS_limitDistance(const Vec3 *target, Vec3 *place)
{
    if (!is_distance_limited)
        return;

    Vec3 way;

    way.RS_setDifference(*target, *place);

    float distance = RS_vec3Length(&way);
    float slack = follow_distance * RS_getDistanceFactor() * distance_slack;
    float longest = follow_distance * RS_getDistanceFactor() + slack;

    if (distance > longest) {
        float excess = distance - longest;
        float part;

        if (!RS_isNearZero(slack)) {
            part = excess / slack;
            part = RS_clamp(part, 0.0f, 1.0f);
        } else {
            part = 1.0f;
        }
        excess *= part;

        Vec3 move = way;

        RS_vec3Normalize(&move);
        move.RS_scale(excess);
        place->RS_setAlong(*place, move, 1.0f);
    }
}

// Moves what a camera follows, for one frame. With shortens_controller_offset that point comes nearer to its object when something is where the
// camera flies to, and goes back to its usual place within a second.
void CAMERAfollow::RS_updateController(float seconds)
{
    if (!RS_getController())
        return;
    if (shortens_controller_offset) {
        controller.RS_setOffset(controller.usual_offset.position);
        if (!RS_isNear(transform.velocity, zero_vector)) {
            Vec3 direction = transform.velocity;

            RS_vec3Normalize(&direction);

            float distance = RS_vec3Length(&controller.offset.position);
            float check = direction.RS_lengthSquared();

            if (fn_8003E6EC(check, 1.0f, 0.0001f) && !RS_floatIsInvalid(check)) {
                GroundHit hit;
                Vec3 offset;
                int types[3] = {GRP_CAM_COLLIDES, GRP_HANGAR, GRP_HANGAR_STUFF};
                int hidden_handles[1] = {RS_getController()->object_handle};

                if (RS_collideSweepRef(transform.position, direction, distance, 2.0f, RAY_USUAL, &hit, types, 3, hidden_handles, 1)) {
                    RS_hitRoundToZero(&hit);
                    controller_offset_part = RS_minPlain(hit.fraction, controller_offset_part);
                } else if (controller_offset_part < 1.0f) {
                    controller_offset_part += seconds;
                    if (controller_offset_part > 1.0f)
                        controller_offset_part = 1.0f;
                }

                offset.RS_setScaled(controller.offset.position, controller_offset_part);
                controller.RS_setOffset(offset);
            }
        }
    }
    RS_tagPointUpdate(RS_getController(), seconds, 0);
}

// Where the controller of a camera is, at the height that the camera keeps to.
void CAMERAfollow::RS_getControllerTransform(Transform *result, int unk_r5)
{
    TAGpoint *point = RS_getController();

    if (!point) {
        *result = transform;
    } else {
        *result = point->RS_getTransform();
        if (is_height_fixed)
            result->position.u.values[1] = RS_getFixedHeight(&transform, result);
    }
}

// Where the controller of a camera was before its last change, at the height that the camera keeps to.
void CAMERAfollow::RS_getOldControllerTransform(Transform *result)
{
    if (!RS_getController()) {
        *result = transform;
    } else {
        *result = RS_getController()->old_transform;
        if (is_height_fixed)
            result->position.u.values[1] = RS_getFixedHeight(&transform, result);
    }
}

// Turns a place around another one, for one frame, until it is in the wanted direction from there.
void CAMERAfollow::RS_orbit(float seconds, const Transform *place, const Transform *center, const Vec3 *direction, Vec3 *result, float speed)
{
    if (RS_isNearZero(seconds))
        return;
    *result = place->position;

    Matrix34 matrix;
    Matrix34 inverse;
    Vec3 way; // from center to the place, in the axes of center

    Mtx43ToMtxScaled(center, matrix);
    RS_mtxInverse(inverse, matrix);
    PSMTXMultVec(&way, inverse, &place->position);
    if (RS_isNear(way, zero_vector))
        return;

    float distance = RS_vec3Normalize(&way);

    if (RS_isNear(way.RS_dot(*direction), 1.0f))
        return;

    Quaternion rotation;
    Vec3 axis;

    RS_quatTurnBetween(&rotation, &way, direction);

    float angle = RS_toDegrees(RS_quatToAxisRad(&axis, &rotation));

    if (RS_isNearZero(angle))
        return;

    float step = speed * seconds;

    if (RS_abs(angle) > step) {
        if (angle < 0.0f)
            angle = -step;
        else
            angle = step;
    }
    RS_quatFromAxisDeg(&rotation, &axis, angle);
    RS_vec3RotateByQuat(result, &way, &rotation);
    result->RS_scale(distance);
    PSMTXMultVec(result, matrix, result);
}

// Turns a place around another one, for one frame, until it is in the wanted direction from there: only around one axis, so its height stays.
void CAMERAfollow::RS_orbitAroundAxis(float seconds, const Transform *place, const Transform *center, const Vec3 *direction, const Vec3 *up,
                                      float speed, Vec3 *result)
{
    if (RS_isNearZero(seconds))
        return;
    *result = place->position;

    Matrix34 matrix;
    Matrix34 inverse;
    Vec3 way; // from center to the place, in the axes of center

    Mtx43ToMtxScaled(center, matrix);
    RS_mtxInverse(inverse, matrix);
    PSMTXMultVec(&way, inverse, &place->position);
    if (RS_isNear(way, zero_vector))
        return;

    // Only the part at right angles to up is turned. The rest of it is added again at the end.
    float along = way.RS_dot(*up);

    way.RS_setBehind(way, *up, along);
    if (RS_isNear(way, zero_vector))
        return;

    float distance = RS_vec3Normalize(&way);

    if (RS_isNear(way.RS_dot(*direction), 1.0f))
        return;

    Vec3 wanted = *direction;

    RS_vec3Normalize(&wanted);
    if (RS_isNear(way.RS_dot(wanted), 1.0f))
        return;

    Quaternion rotation;
    Vec3 axis;
    float angle;

    if (!RS_isNear(way.RS_dot(wanted), -1.0f)) {
        RS_quatTurnBetween(&rotation, &way, &wanted);
        angle = RS_toDegrees(RS_quatToAxisRad(&axis, &rotation));
    } else {
        axis = *up;
        angle = 180.0f;
    }
    if (RS_isNearZero(angle))
        return;

    float step = speed * seconds;

    if (RS_abs(angle) > step) {
        if (angle < 0.0f)
            angle = -step;
        else
            angle = step;
    }
    RS_quatFromAxisDeg(&rotation, &axis, angle);
    RS_vec3RotateByQuat(result, &way, &rotation);
    result->RS_scale(distance);
    result->RS_addScaled(*up, along);
    PSMTXMultVec(result, matrix, result);
}

// Makes the change from the last frame time to a longer one smooth.
float CAMERAfollow::RS_smoothFrameTime(float seconds, const Vec3 *old_place, Vec3 *new_place)
{
    if (is_time_smoothed) {
        if (seconds > last_seconds && last_seconds != 0.0f) {
            float part = last_seconds / seconds;
            Vec3 way;

            way.RS_setDifference(*new_place, *old_place);
            way.RS_scale(1.0f - part);
            new_place->RS_setDifference(*new_place, way);

            float smooth_seconds = last_seconds + (seconds - last_seconds) * seconds * 0.2f;
            seconds = smooth_seconds > seconds ? seconds : smooth_seconds;
        }
        if (seconds > retrace_seconds * 0.5f)
            last_seconds = seconds;
    }
    return seconds;
}

// How a camera follows its target: it goes towards it, faster the further away it is, and speeds up and slows down smoothly.
void CAMERAfollow::RS_followChase(float seconds, const Transform *transform, const Transform *, const Transform *target, Vec3 *way)
{
    Vec3 place = transform->position;
    Vec3 target_place = target->position;
    Vec3 direction;
    float speed = transform->speed;

    direction.RS_setDifference(target_place, place);

    float distance = RS_vec3Length(&direction);

    if (distance > 0.01f) {
        float wanted_speed = distance / (follow_distance * RS_getDistanceFactor());

        if (wanted_speed > 1.0f)
            wanted_speed = 1.0f;
        wanted_speed *= follow_speed;
        if (!has_instant_speed) {
            float difference = wanted_speed - speed;
            float largest_step = RS_abs(difference) * RS_clamp(seconds, 0.0f, 1.0f);
            float step = follow_speed * seconds;

            if (step > largest_step)
                step = largest_step;
            if (step < 0.00001f)
                step = 0.0f;
            if (difference > 0.0f)
                speed += step;
            else
                speed -= step;
            if (speed > wanted_speed)
                speed = wanted_speed;
        } else {
            speed = wanted_speed;
        }
        RS_vec3Normalize(&direction);
        place.RS_addScaled(direction, speed * seconds);
    } else {
        way->RS_setAll(0.0f);
        return;
    }
    way->RS_setDifference(place, transform->position);
    way->RS_scale(1.0f / seconds);

    if (follows_target_way) {
        // It goes nearly the same way as its target: it does not move so much to the side, but forward instead.
        Vec3 way_direction = *way;
        Vec3 target_direction = target->velocity;

        // BUG: the same vector is tested twice, and target_direction not at all.
        if (!RS_isNear(way_direction, zero_vector) && !RS_isNear(way_direction, zero_vector)) {
            float length = RS_vec3Normalize(&way_direction);

            RS_vec3Normalize(&target_direction);

            float angle = RS_abs(RS_toDegrees(RS_acos(way_direction.RS_dot(target_direction))));

            if (angle <= 30.0f) {
                float part = RS_responseCurve(RESPONSE_LINEAR, angle, 0.0f, 30.0f, 0);
                float side_part = RS_lerp(0.2f, 1.0f, part);
                Vec3 along;
                Vec3 side;

                along.RS_setScaled(target_direction, way->RS_dot(target_direction));
                side.RS_setScaledDifference(*way, along, side_part);
                way->RS_setSum(along, side);
                way->RS_addScaled(target_direction, length - RS_vec3Length(way));
            }
        }
    }
}

// How a camera follows its target: like on a spring that is follow_distance times distance_factor long.
void CAMERAfollow::RS_followSpring(float seconds, const Transform *transform, const Transform *old_target, const Transform *target, Vec3 *way)
{
    Vec3 direction; // from the target to the camera

    direction.RS_setDifference(transform->position, target->position);

    float distance = RS_vec3Length(&direction);

    if (RS_isNearZero(distance) || RS_isNear(direction, zero_vector))
        return;

    Vec3 target_way;
    Vec3 target_velocity;
    float factor = RS_getDistanceFactor();

    target_way.RS_setDifference(old_target->position, target->position);
    target_velocity.RS_setScaled(target_way, seconds); // BUG: multiplied by the time, where the other ways to follow divide by it

    float speed = (follow_distance * factor - distance) * spring_stiffness + direction.RS_dot(target_velocity) / distance * spring_damping;

    RS_vec3Normalize(&direction);
    if (direction.RS_dot(target_velocity) > 0.0f)
        speed += direction.RS_dot(target_velocity) * 2.0f;
    direction.RS_scale(speed);
    *way = direction;
}

// How a camera follows its target: it stays behind it, and swings around slowly when that turns.
void CAMERAfollow::RS_followBehind(float seconds, const Transform *transform, const Transform *old_target, const Transform *target, Vec3 *way)
{
    if (RS_isNearZero(seconds)) {
        way->RS_setAll(0.0f);
        return;
    }

    Vec3 forward = target->rotation[2];

    RS_vec3Normalize(&forward);

    Vec3 direction; // from the camera to where the target was

    direction.RS_setDifference(old_target->position, transform->position);
    if (RS_isNear(direction, zero_vector)) {
        way->RS_setAll(0.0f);
        return;
    }
    RS_vec3Normalize(&direction);

    Vec3 place;
    float cosine = direction.RS_dot(forward);

    if (!RS_isNear(RS_abs(cosine), 1.0f)) {
        Vec3 axis;
        Quaternion rotation;
        float angle = RS_toDegrees(RS_acos(cosine));
        float speed = RS_lerp(1.0f, 10.0f, RS_clamp((RS_abs(angle) - 10.0f) * 0.05f, 0.0f, 1.0f)); // it turns quicker the further it has to turn

        angle *= RS_clamp(seconds * speed, 0.0f, 1.0f);
        RS_vec3Cross(&axis, &direction, &forward);
        RS_quatFromAxisDeg(&rotation, &axis, angle);
        RS_vec3RotateByQuat(&place, &direction, &rotation);
        place.RS_setAlong(target->position, place, -(follow_distance * RS_getDistanceFactor()));
    } else {
        place.RS_setAlong(target->position, forward, -(follow_distance * RS_getDistanceFactor()));
    }
    way->RS_setDifference(place, transform->position);
    way->RS_scale(1.0f / seconds);
}

// Moves a place so that it is not too far above or below another one.
void CAMERAfollow::RS_limitPitch(float seconds, const Vec3 *place, const Vec3 *center, Vec3 *result)
{
    *result = *place;
    if (!is_pitch_limited || RS_isNearZero(seconds))
        return;

    Vec3 way;

    way.RS_setDifference(*center, *place);
    if (RS_isNear(way, zero_vector))
        return;

    Vec3 direction = way;
    float distance = RS_vec3Normalize(&direction);

    if (RS_isNearZero(distance) || RS_isNear(RS_abs(direction.u.values[1]), 1.0f))
        return;

    Vec3 flat = direction;

    flat.u.values[1] = 0.0f;
    if (RS_isNear(flat, zero_vector))
        return;
    RS_vec3Normalize(&flat);

    float angle = RS_abs(RS_toDegrees(fn_8003D55C(direction.u.values[1])));

    float largest_angle = max_pitch;

    if (angle > largest_angle) {
        Vec3 side;

        RS_vec3Cross(&side, &direction, &flat);
        RS_rotateAroundAxisDeg(direction, direction, side, angle - largest_angle);
        result->RS_setBehind(*center, direction, distance);

        Transform moved = transform;

        moved.position = *result;
        if (!RS_canSeePlace(center, &moved, 0.0f, 0, 0, camera_hit_types, 1))
            *result = *place;
    }
}

// Looks whether a camera can see its target, and remembers where that was and for how long it has not seen it.
void CAMERAfollow::RS_updateTargetSight(float seconds, const Transform *transform, const Transform *target)
{
    if (!checks_target_sight) {
        unseen_time = 0.0f;
        last_seen_target = *target;
    } else if (RS_canSeePlace(&target->position, transform, 0.2f, 0, 0, camera_hit_types, 1)) {
        unseen_time = 0.0f;
        last_seen_target = *target;
    } else {
        unseen_time += seconds;
    }
}

// Lets a camera go the same way that its target has gone, for one frame. Returns 0 if it does not do that.
int CAMERAfollow::RS_followCrumbs(float seconds, const Transform *target)
{
    if (!follows_crumbs)
        return 0;

    BREADcrumbHandler *handler = &crumbs;

    // BUG: distance_factor counts twice: RS_getDistanceFactor gives the same.
    handler->RS_setDistance(follow_distance * RS_getDistanceFactor() * distance_factor);
    handler->BREADcrumbHandler::RS_update(&transform, target);
    if (!handler->crumbs.RS_getCount())
        return 0;

    Transform old_place;

    crumbs.RS_getFirst(&old_place);

    Transform place;

    place = Transform(old_place);

    float target_distance = RS_distance(place.position, target->position);
    float part = crumbs.RS_getDistance() - target_distance;

    if (part < 0.0f || RS_isNearZero(part))
        part = 0.0f;
    else
        part = RS_clamp(place.speed / part, 0.0f, 1.0f);
    if (crumbs.crumbs.RS_getCount() > 1)
        part = 0.0f;
    place.position.RS_addScaled(place.velocity, part);

    Vec3 way;

    RS_followTarget(seconds, &transform, target, target, &way); // UNUSED: way gets another value below

    Vec3 direction;
    Vec3 new_position;

    direction.RS_setDifference(place.position, transform.position);

    float distance = RS_vec3Normalize(&direction);

    RS_getDistanceFactor(); // UNUSED

    float speed = RS_clamp(distance / crumbs.RS_getRadius(), 0.0f, 1.0f) * 4.0f;
    float step = seconds * speed;

    way.RS_setScaled(direction, step);
    new_position.RS_setAlong(transform.position, way, 1.0f);

    Transform wanted;

    wanted.position = new_position;
    wanted.velocity = way; // the way of this frame, not that of a second
    if (!RS_isNear(way, zero_vector)) {
        wanted.speed = RS_vec3Length(&way);
    } else {
        wanted.velocity = zero_vector;
        wanted.speed = 0.0f;
    }

    Transform result = wanted;

    RS_moveWithCollision(seconds, &transform, &wanted, &result);
    RS_cameraSetPosition(this, &result.position);
    RS_cameraSetVelocity(this, &result.velocity);
    return 1;
}

// Lets a camera go around its target when that has moved towards it for a second and looks the way that it goes. Not if it comes straight at the camera,
// within 10 degrees. The camera gets faster for five seconds, up to 120 degrees per second.
void CAMERAfollow::RS_orbitOncomingTarget(float seconds, const Transform *transform, const Transform *target, Vec3 *place)
{
    if (!orbits_oncoming_target) {
        oncoming_time = 0.0f;
        return;
    }
    if (transform->rotation[2].RS_dot(target->velocity) >= 0.0f || target->rotation[2].RS_dot(target->velocity) < 0.0f) {
        oncoming_time = 0.0f;
        return;
    }
    if (RS_isNearZero(target->speed))
        return;
    oncoming_time += seconds;
    if (oncoming_time < 1.0f)
        return;

    Vec3 direction = target->velocity;

    direction.u.values[1] = 0.0f;
    if (RS_isNear(direction, zero_vector))
        return;
    RS_vec3Normalize(&direction);

    Vec3 forward = transform->rotation[2];

    forward.u.values[1] = 0.0f;
    if (RS_isNear(forward, zero_vector))
        return;
    RS_vec3Normalize(&forward);
    if (RS_abs(RS_toDegrees(RS_acos(forward.RS_dot(direction)))) > 170.0f) {
        oncoming_time = 0.0f;
        return;
    }

    float speed = RS_abs(RS_clamp((oncoming_time - 1.0f) * 0.2f, 0.0f, 1.0f) * 120.0f); // in degrees per second

    if (!RS_isNearZero(speed))
        RS_orbitAroundAxis(seconds, transform, target, &orbit_direction, &y_vector, speed, place);
}

// How a camera follows its target along a line, for one frame.
void CAMERAfollow::RS_followLine(float seconds, const Transform *transform, const Transform *, const Transform *target, Transform *result)
{
    *result = *transform;
    if (follow_mode != FOLLOW_LINE)
        return;

    if (line_mode == FOLLOW_LINE_TWO_POINTS) {
        // It is as far along the line as its target is on the way from the first point to the second.
        RS_tagPointUpdate(&line_start_point, seconds, 0);
        RS_tagPointUpdate(&line_end_point, seconds, 0);

        Vec3 points_way;

        points_way.RS_setDifference(line_end_point.RS_getTransform().position, line_start_point.RS_getTransform().position);
        if (RS_isNear(points_way, zero_vector))
            return;

        Vec3 direction = points_way;
        float length = RS_vec3Normalize(&direction);
        Vec3 target_place = target->position;
        Vec3 way;

        way.RS_setDifference(target_place, line_start_point.RS_getTransform().position);
        if (RS_isNear(way, zero_vector))
            return;

        // While its target looks back towards the first point, it moves back along the line, by up to follow_distance.
        float cosine = direction.RS_dot(target->rotation[2]);
        float new_distance_factor = distance_factor;
        float wanted = 0.0f;

        if (cosine < 0.0f)
            wanted = -RS_abs(cosine);
        RS_moveDistanceFactor(new_distance_factor, wanted, seconds);
        distance_factor = new_distance_factor;

        float along = way.RS_dot(direction);
        float part = RS_clamp((follow_distance * RS_getDistanceFactor() + along) / length, 0.0f, 1.0f);

        float step = RS_lerp(0.0f, line.RS_getLength(), part) - line.RS_getDistance();
        float speed = seconds * 10.0f;

        step *= speed;
        RS_pathLineAdvance(&line, step, 0.0f);
        RS_pathLineGetPosition(&line, &result->position);
    } else if (line_mode == FOLLOW_LINE_THREE_POINTS) {
        // The same with a third point between the two.
        RS_tagPointUpdate(&line_start_point, seconds, 0);
        RS_tagPointUpdate(&line_end_point, seconds, 0);
        RS_tagPointUpdate(&line_middle_point, seconds, 0);

        float middle = RS_clamp(RS_pathLineFindDistance(&line, &line_middle_point.RS_getTransform().position) / line.RS_getLength(), 0.0f, 1.0f);

        if (RS_isNear(middle, 1.0f))
            return;

        Vec3 first_way;

        first_way.RS_setDifference(line_middle_point.RS_getTransform().position, line_start_point.RS_getTransform().position);
        if (RS_isNear(first_way, zero_vector))
            return;

        Vec3 first_direction = first_way;
        float first_length = RS_vec3Normalize(&first_direction);
        Vec3 target_place = target->position;
        Vec3 way;

        way.RS_setDifference(target_place, line_start_point.RS_getTransform().position);
        if (RS_isNear(way, zero_vector))
            return;

        if (varies_line_distance) {
            // While its target looks back towards the first point, it stays up to one and a half times as far away.
            Vec3 direction = way;

            RS_vec3Normalize(&direction);

            float cosine = direction.RS_dot(target->rotation[2]);
            float new_distance_factor = distance_factor;
            float wanted = 1.0f;

            if (cosine < 0.0f)
                wanted += RS_abs(cosine) * 0.5f;
            RS_moveDistanceFactor(new_distance_factor, wanted, seconds);
            distance_factor = new_distance_factor;
        }

        float distance_behind = follow_distance * RS_getDistanceFactor();

        // UNUSED: this 0, the next line overwrites it.
        float first_part = 0.0f;

        first_part = way.RS_dot(first_direction) / first_length;
        Vec3 second_way;

        second_way.RS_setDifference(line_end_point.RS_getTransform().position, line_middle_point.RS_getTransform().position);
        if (RS_isNear(second_way, zero_vector))
            return;

        Vec3 second_direction = second_way;
        float second_length = RS_vec3Normalize(&second_direction);

        way.RS_setDifference(target_place, line_middle_point.RS_getTransform().position);
        if (RS_isNear(way, zero_vector))
            return;

        float half = middle * 0.5f;
        float second_part = way.RS_dot(second_direction) / second_length;
        float now = RS_clamp(line.RS_getDistance() / line.RS_getLength(), 0.0f, 1.0f);

        if (RS_isNear(half, middle) || RS_isNearZero(middle - half))
            return;

        // On the second half of its way to the third point, the second part of the way comes in more and more. After that point the first part goes to 1:
        // it counts as done.
        second_part = RS_lerp(0.0f, second_part, RS_clamp((now - half) / (middle - half), 0.0f, 1.0f));

        float rest = 1.0f - middle;
        float rest_half = rest * 0.5f + middle;

        first_part = RS_lerp(first_part, 1.0f, RS_clamp((now - middle) / (rest_half - middle), 0.0f, 1.0f));

        float part = RS_clamp(RS_clamp(first_part, 0.0f, 1.0f) * middle + RS_clamp(second_part, 0.0f, 1.0f) * rest, 0.0f, 1.0f);

        float speed = seconds * 10.0f;
        float step = RS_lerp(0.0f, line.RS_getLength(), part) - distance_behind - line.RS_getDistance();

        step *= speed;
        RS_pathLineAdvance(&line, step, 0.0f);
        RS_pathLineGetPosition(&line, &result->position);
    } else {
        // It keeps its distance from its target.
        float distance = RS_pathLineFindDistance(&line, &target->position);
        float old_distance = line.RS_getDistance();
        Vec3 target_place = target->position;
        Vec3 way;

        way.RS_setDifference(target_place, transform->position);
        if (RS_isNear(way, zero_vector))
            return;

        Vec3 direction = way;
        float length = RS_vec3Normalize(&direction);
        Transform old_transform; // of the line where the camera is, and where its target is
        Transform new_transform;

        RS_pathLineGetTransform(&line, &old_transform);
        line.RS_setDistance(distance);
        RS_pathLineAdvance(&line, 0.0f, 0.0f);
        RS_pathLineGetTransform(&line, &new_transform);
        line.RS_setDistance(old_distance);

        Vec3 line_direction = old_transform.rotation[2];
        float new_cosine = direction.RS_dot(new_transform.rotation[2]);
        float old_cosine = direction.RS_dot(line_direction);
        float along = old_cosine;

        if (RS_abs(new_cosine) > RS_abs(along))
            along = new_cosine;
        if (RS_abs(distance - old_distance) > 0.5f) {
            if (distance > old_distance)
                along = RS_abs(along);
            else
                along = -RS_abs(along);
        }

        along *= length;

        float extra = 0.0f;
        float wanted = follow_distance * RS_getDistanceFactor();

        if (along < 0.0f) {
            if (length < wanted) {
                extra = wanted - length;
                along = 0.0f;
            } else {
                along += wanted;
            }
        } else {
            if (length < wanted) {
                extra = length - wanted;
                along = 0.0f;
            } else {
                along -= wanted;
            }
        }

        float step = along * 2.0f * seconds + extra;

        if (step < 0.0f && step + line.RS_getDistance() < 0.0f)
            step = -line.RS_getDistance();
        if (step + line.RS_getDistance() > line.RS_getLength())
            step = line.RS_getLength() - line.RS_getDistance();
        RS_pathLineAdvance(&line, step, 0.0f);
        RS_pathLineGetPosition(&line, &result->position);
    }
}

// Moves a camera to where it wants to be, or as far as it gets if it runs into something.
void CAMERAfollow::RS_moveWithCollision(float, const Transform *old, const Transform *wanted, Transform *result)
{
    *result = *wanted;
    if (RS_getCollisionHandlerConst() && moves_with_collision) {
        Vec3 place;
        Vec3 velocity;
        Vec3 way;

        RS_getCollisionHandlerConst()->RS_prepareSearch();
        way.RS_setDifference(wanted->position, old->position);
        RS_getCollisionHandlerConst()->RS_move(old, &way, 1.0f, &place, &velocity);
        result->velocity = velocity;
        if (!RS_isNear(result->velocity, zero_vector)) {
            result->speed = RS_vec3Length(&result->velocity);
        } else {
            result->velocity = zero_vector;
            result->speed = 0.0f;
        }
        result->position = place;
    } else {
        *result = *wanted; // that is so already: it is copied twice
    }
}

// Lets a camera follow its target, for one frame.
void CAMERAfollow::RS_updatePosition(float seconds)
{
    Transform target;
    Transform old_target;

    RS_updateController(seconds);
    RS_getControllerTransform(&target, 0);
    RS_getOldControllerTransform(&old_target);
    if (RS_isAheadOfTarget(&transform, &target))
        return;
    if (follow_mode == FOLLOW_CONTROLLER) {
        RS_cameraTakePosition(this, &target);
        RS_cameraSetVelocity(this, &target.velocity);
        return;
    }
    if (follow_mode == FOLLOW_NOT)
        return;
    if (follow_mode == FOLLOW_LINE) {
        Transform moved;

        RS_followLine(seconds, &transform, &old_target, &target, &moved);
        RS_cameraTakePosition(this, &moved);
        return;
    }

    float smooth_seconds = RS_smoothFrameTime(seconds, &old_target.position, &target.position);
    Transform wanted = transform;

    if (RS_followCrumbs(seconds, &target))
        return;

    Vec3 velocity;

    RS_followTarget(smooth_seconds, &wanted, &old_target, &target, &velocity);
    RS_cameraSetVelocity(this, &velocity);

    Vec3 place;

    place.RS_setAlong(transform.position, velocity, seconds);
    wanted.position = place;

    Transform controller_transform = target;

    controller_transform = controller.base_transform;
    RS_orbitOncomingTarget(seconds, &wanted, &controller_transform, &place);
    RS_limitDistance(&target.position, &place);
    RS_limitPitch(seconds, &place, &target.position, &place);
    wanted.position = place;
    RS_keepHighEnough(seconds, &wanted, &velocity, &target, &place, &velocity);
    wanted.position = place;
    wanted.velocity = RS_getTransform().velocity;
    wanted.speed = RS_getTransform().speed;

    Transform result;

    RS_moveWithCollision(seconds, &transform, &wanted, &result);
    RS_cameraSetPosition(this, &result.position);
    RS_cameraSetVelocity(this, &result.velocity);
    RS_updateTargetSight(seconds, &result, &target);
    if (unseen_time >= 2.0f) {
        // It has not seen its target for too long: it jumps to where it belongs.
        Transform moved = result;

        RS_getIdealTransform(0, &moved);
        RS_cameraSetTransform(this, &moved);
    }
}

PHYSICSspring1D::~PHYSICSspring1D()
{
}

// The copy has no collision handler yet.
void CAMERAfollow::RS_onCloned()
{
    collision_handler = 0;
}

float CAMERAfollow::RS_getDistanceFactor()
{
    return distance_factor;
}

CLSNhandler *CAMERAfollow::RS_getCollisionHandler()
{
    return collision_handler;
}

CLSNhandler *CAMERAfollow::RS_getCollisionHandlerConst() const
{
    return collision_handler;
}

void CAMERAfollow::RS_setCollisionHandler(CLSNhandler *handler)
{
    collision_handler = handler;
}

CAMERAfollow::~CAMERAfollow()
{
}

CAMERA *CAMERAfollow::RS_clone()
{
    CAMERAfollow *copy = new CAMERAfollow(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

// Deletes a camera that follows, and its collision handler.
void CAMERAfollow::RS_delete()
{
    is_ready = 0;
    RS_freeCollisionHandler();
    delete this;
}

int CAMERAfollow::RS_init()
{
    is_ready = 1;
    RS_reset();
    return 1;
}

// Leaves a camera without a collision handler. It does not delete the one that it has.
void CAMERAfollow::RS_resetCollisionHandler()
{
    collision_handler = 0;
    moves_with_collision = 0;
}

// Deletes what finds out where a camera ends up when it runs into something.
void CAMERAfollow::RS_freeCollisionHandler()
{
    if (RS_getCollisionHandlerConst())
        delete collision_handler;
    collision_handler = 0;
}

// Puts a camera that follows something back to what it was at first.
void CAMERAfollow::RS_reset()
{
    CAMERAtrack::RS_reset();
    RS_resetFollowing();
}

// Whether something is in front of something else, by the way that this one moves, for a camera with waits_when_ahead.
int CAMERAfollow::RS_isAheadOfTarget(const Transform *transform, const Transform *other)
{
    if (!waits_when_ahead)
        return 0;

    Vec3 way;
    way.RS_setDifference(transform->position, other->position);
    return way.RS_dot(other->velocity) >= 0.0f;
}

// Lets a camera keep to the height that it has now: its height itself, over the ground or over its target.
void CAMERAfollow::RS_fixHeight(int new_mode, const Transform *transform, const Transform *target)
{
    switch (new_mode) {
    case FOLLOW_HEIGHT_FIXED:
        height = transform->position.u.values[1];
        break;
    case FOLLOW_HEIGHT_OVER_GROUND:
        height = transform->position.u.values[1] - RS_playerGetGroundHeightNear(&transform->position, 0, 0);
        break;
    case FOLLOW_HEIGHT_OVER_TARGET:
        height = transform->position.u.values[1] - target->position.u.values[1];
        break;
    }
    height_mode = new_mode;
}

// The height that a camera keeps to: a height itself, over the ground or over its target.
float CAMERAfollow::RS_getFixedHeight(const Transform *transform, const Transform *target)
{
    switch (height_mode) {
    case FOLLOW_HEIGHT_FIXED:
        return height;
    case FOLLOW_HEIGHT_OVER_GROUND: {
        float over_ground = height; // the height before the call
        return over_ground + RS_playerGetGroundHeightNear(&transform->position, 0, 0);
    }
    case FOLLOW_HEIGHT_OVER_TARGET:
        return height + target->position.u.values[1];
    default:
        return height;
    }
}

// How fast a camera that follows moves now, per second: way gets that. There are three ways to follow; with the others it is 0.
void CAMERAfollow::RS_followTarget(float seconds, const Transform *transform, const Transform *old_target, const Transform *target, Vec3 *way)
{
    way->RS_setAll(0.0f);
    if (seconds == 0.0f)
        return;

    switch (follow_mode) {
    case FOLLOW_NOT:
        break;
    case FOLLOW_CHASE:
        RS_followChase(seconds, transform, old_target, target, way);
        break;
    case FOLLOW_SPRING:
        RS_followSpring(seconds, transform, old_target, target, way);
        break;
    case FOLLOW_CONTROLLER:
        break;
    case FOLLOW_BEHIND:
        RS_followBehind(seconds, transform, old_target, target, way);
        break;
    }
}

// Keeps a place away from the ground: at least min_ground_distance over it.
void CAMERAfollow::RS_keepOverGround(const Vec3 *place, Vec3 *result)
{
    GroundHit ground;
    float ground_height = RS_playerGetGroundHeightNear(place, &ground, 0);

    *result = *place;

    Vec3 way;
    way.RS_setDifference(*place, ground.position);
    if (way.RS_dot(ground.normal) < min_ground_distance)
        result->u.values[1] = ground_height + min_ground_distance;
}

// Keeps the place of a camera high enough: over the height that it keeps to, and over the ground.
void CAMERAfollow::RS_keepHighEnough(float, const Transform *transform, const Vec3 *, const Transform *target, Vec3 *place, Vec3 *)
{
    Vec3 position = transform->position;

    if (is_height_fixed) {
        float lowest = RS_getFixedHeight(transform, target);

        if (transform->position.u.values[1] < lowest) {
            place->u.values[1] = lowest;
            position.u.values[1] = lowest;
        }
    }
    if (is_kept_over_ground)
        RS_keepOverGround(&position, place);
}

// The work of a camera that follows, for one frame.
void CAMERAfollow::RS_update(float seconds)
{
    RS_updatePosition(seconds);
    RS_updateRotation(seconds);
}

// The copy constructor of CAMERAfollow.
CAMERAfollow::CAMERAfollow(const CAMERAfollow &other)
    : CAMERAtrack(other),
      follow_mode(other.follow_mode),
      is_time_smoothed(other.is_time_smoothed),
      is_distance_limited(other.is_distance_limited),
      follow_speed(other.follow_speed),
      full_follow_speed(other.full_follow_speed),
      unk_394(other.unk_394),
      unk_398(other.unk_398),
      follow_distance(other.follow_distance),
      distance_factor(other.distance_factor),
      distance_slack(other.distance_slack),
      spring_stiffness(other.spring_stiffness),
      spring_damping(other.spring_damping),
      orbits_oncoming_target(other.orbits_oncoming_target),
      orbit_direction(other.orbit_direction),
      oncoming_time(other.oncoming_time),
      has_instant_speed(other.has_instant_speed),
      is_pitch_limited(other.is_pitch_limited),
      max_pitch(other.max_pitch),
      controller(other.controller),
      follows_target_way(other.follows_target_way),
      checks_target_sight(other.checks_target_sight),
      unseen_time(other.unseen_time),
      last_seen_target(other.last_seen_target),
      min_ground_distance(other.min_ground_distance),
      is_kept_over_ground(other.is_kept_over_ground),
      is_height_fixed(other.is_height_fixed),
      height_mode(other.height_mode),
      height(other.height),
      last_seconds(other.last_seconds),
      follows_crumbs(other.follows_crumbs),
      crumbs(other.crumbs),
      unk_720(other.unk_720),
      line_mode(other.line_mode),
      line(other.line),
      follows_line_forward(other.follows_line_forward),
      line_start_point(other.line_start_point),
      line_end_point(other.line_end_point),
      line_middle_point(other.line_middle_point),
      line_start_choice(other.line_start_choice),
      varies_line_distance(other.varies_line_distance),
      spring(other.spring),
      collision_handler(other.collision_handler),
      moves_with_collision(other.moves_with_collision),
      shortens_controller_offset(other.shortens_controller_offset),
      controller_offset_part(other.controller_offset_part),
      waits_when_ahead(other.waits_when_ahead)
{
}

// Copies everything of a camera that follows.
CAMERAfollow &CAMERAfollow::operator=(const CAMERAfollow &other)
{
    CAMERAtrack::operator=(other);
    follow_mode = other.follow_mode;
    is_time_smoothed = other.is_time_smoothed;
    is_distance_limited = other.is_distance_limited;
    follow_speed = other.follow_speed;
    full_follow_speed = other.full_follow_speed;
    unk_394 = other.unk_394;
    unk_398 = other.unk_398;
    follow_distance = other.follow_distance;
    distance_factor = other.distance_factor;
    distance_slack = other.distance_slack;
    spring_stiffness = other.spring_stiffness;
    spring_damping = other.spring_damping;
    orbits_oncoming_target = other.orbits_oncoming_target;
    orbit_direction = other.orbit_direction;
    oncoming_time = other.oncoming_time;
    has_instant_speed = other.has_instant_speed;
    is_pitch_limited = other.is_pitch_limited;
    max_pitch = other.max_pitch;
    controller = other.controller;
    follows_target_way = other.follows_target_way;
    checks_target_sight = other.checks_target_sight;
    unseen_time = other.unseen_time;
    last_seen_target = other.last_seen_target;
    min_ground_distance = other.min_ground_distance;
    is_kept_over_ground = other.is_kept_over_ground;
    is_height_fixed = other.is_height_fixed;
    height_mode = other.height_mode;
    height = other.height;
    last_seconds = other.last_seconds;
    follows_crumbs = other.follows_crumbs;
    crumbs = other.crumbs;
    unk_720 = other.unk_720;
    line_mode = other.line_mode;
    line = other.line;
    follows_line_forward = other.follows_line_forward;
    line_start_point = other.line_start_point;
    line_end_point = other.line_end_point;
    line_middle_point = other.line_middle_point;
    line_start_choice = other.line_start_choice;
    varies_line_distance = other.varies_line_distance;
    spring = other.spring;
    collision_handler = other.collision_handler;
    moves_with_collision = other.moves_with_collision;
    shortens_controller_offset = other.shortens_controller_offset;
    controller_offset_part = other.controller_offset_part;
    waits_when_ahead = other.waits_when_ahead;
    return *this;
}
