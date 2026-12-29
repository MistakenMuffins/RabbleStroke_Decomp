// The class CAMERAblend.

class type_info;
#pragma implementation "CAMERAblend"

#include "ai/homing.h"
#include "camera/camera.h"
#include "camera/camera_follow_actor.h"
#include "characters/character.h"
#include "level_data/level_data.h"
#include "math/path_line.h"
#include "math_asm.h"
#include "models/model.h"
#include "physics/physics.h"
#include "system/array_code.h"

// Sets the fields of a blend to their first values.
void CAMERAblend::RS_resetBlend()
{
    move_mode = BLEND_MOVE_STRAIGHT;
    turn_mode = BLEND_TURN_AXIS;
    duration = 1.0f;
    from_id = -1;
    time_left = 1.0f;
    to_id = -1;
    unk_f54 = 0;
    uses_velocity = 0;
    rotation.RS_reset();
}

// Sets up a blend for two cameras. Between two camera zones, the level data may have a time and a line for it.
void CAMERAblend::RS_setupForCameras(CAMERA *from, CAMERA *to)
{
    move_mode = to->blend.move_mode;
    turn_mode = to->blend.turn_mode;
    time_left = duration = from->blend.has_blend_out_time ? from->blend.blend_out_time : to->blend.blend_time;
    unk_f54 = to->blend.field_80;
    uses_velocity = to->blend.uses_velocity;
    if (from->RS_isKind(PLAYER_CAMERA_ZONE) && to->RS_isKind(PLAYER_CAMERA_FOLLOW)) {
        turn_mode = from->blend.turn_mode;
        time_left = duration = from->blend.blend_out_time;
    }
    if (from->RS_isKind(PLAYER_CAMERA_ZONE) && to->RS_isKind(PLAYER_CAMERA_ZONE)) {
        PLAYERcameraZone *from_zone = dynamic_cast<PLAYERcameraZone *>(from);
        PLAYERcameraZone *to_zone = dynamic_cast<PLAYERcameraZone *>(to);
        int index;
        float time = RS_cameraZonesGetBlendTime(&current_camera_manager->zones, from_zone->RS_getZone(), to_zone->RS_getZone(), &index);

        if (time != -1.0f) {
            time_left = duration = time;

            CAMERAzoneTransition *transition = current_camera_manager->zones.transitions[index];
            L3Dline *l3d_line = RS_l3dLineFromHandle(static_cast<L3DcameraZoneTransition *>(transition->RS_getL3dObject())->camera_line);

            if (l3d_line) {
                move_mode = BLEND_MOVE_LINE;
                RS_pathLineInit(&line, l3d_line);
                line.RS_setLoop(0);
                line_start_choice = LINE_START_AT_NEARER_END;
                if (!RS_cameraZoneTransitionStartsAtLineEnd(transition, from_zone->RS_getZone(), to_zone->RS_getZone())) {
                    follows_line_forward = 1;
                    line.RS_setDistance(0.0f);
                    RS_pathLineAdvance(&line, 0.0f, 0.0f);
                } else {
                    follows_line_forward = 0;
                    line.RS_setDistance(line.RS_getLength());
                    RS_pathLineAdvance(&line, 0.0f, 0.0f);
                }
            }
        }
    }
    if (move_mode == BLEND_MOVE_FOLLOW) {
        RS_tagPointSetTransform(&controller, &to->transform);
        follow_mode = FOLLOW_CHASE;
        follow_speed = full_follow_speed = RS_metresPerSecond(40.0f);
        unk_398 = 0.0f;
        follow_distance = 5.0f;
        is_pitch_limited = 1;
        max_pitch = 45.0f;
    }

    CAMERAtrack *from_track = dynamic_cast<CAMERAtrack *>(from);

    free_heading = from_track->free_heading;
    free_pitch = from_track->free_pitch;
    if (turn_mode == BLEND_TURN_TO_TARGET) {
        Transform target_transform;

        from_track->RS_getTargetTransform(&target_transform);
        RS_tagPointSetTransform(RS_getTarget(), &target_transform);
        turns_to_target = 1;
        CAMERAtrack::turn_mode = TRACK_TURN_TO_PLACE;
        // UNUSED: RS_turnToBlendedTarget sets the mode back to SMOOTH_TURN_NOT before it turns.
        smooth_turn_mode = SMOOTH_TURN_PART;
        turn_rate = 0.1f;
    }
    lens.fov = from->lens.fov;
    lens.near_distance = from->lens.near_distance;
    if (from_track->has_angle_limits) {
        low_angles = from_track->low_angles;
        high_angles = from_track->high_angles;
        has_angle_limits = 1;
    }
}

// Whether a blend has arrived. One that follows has when it is less than 1 away from what it follows.
int CAMERAblend::RS_hasArrived()
{
    if (move_mode == BLEND_MOVE_FOLLOW)
        return RS_distance(controller.transform.position, transform.position) < 1.0f;
    return time_left <= 0.0f;
}

// Gives where the two cameras of a blend are.
void CAMERAblend::RS_getCameraTransforms(Transform *from, Transform *to)
{
    CAMERA *from_camera = RS_cameraManagerFindCamera(current_camera_manager, from_id);
    CAMERA *to_camera = RS_cameraManagerFindCamera(current_camera_manager, to_id);

    *from = from_camera->transform;
    *to = to_camera->transform;
}

// Starts a blend and tells both cameras. It is where the camera before it was or, with BLEND_MOVE_LINE, where it is on its line now: RS_setupForCameras only
// sets the line up again after that.
void CAMERAblend::RS_start()
{
    Transform from_transform;

    time_left = duration;
    if (move_mode == BLEND_MOVE_LINE) {
        RS_pathLineGetTransform(&line, &from_transform);
        RS_cameraSetTransform(this, &from_transform);
        start_velocity.RS_clear();
    } else {
        Transform to_transform;

        RS_getCameraTransforms(&from_transform, &to_transform);
        RS_cameraSetTransform(this, &from_transform);
        start_velocity = from_transform.velocity;
    }
    rotation.RS_reset();

    CAMERA *to = RS_cameraManagerFindCamera(current_camera_manager, to_id);
    CAMERA *from = RS_cameraManagerFindCamera(current_camera_manager, from_id);

    RS_setPriority(to->RS_getPriority() + 1);
    RS_setupForCameras(from, to);
    to->RS_onBlendStart(this);
    from->RS_onBlendStart(this);
}

// Ends a blend that has arrived, or that has lost one of its cameras: the camera that it went to goes on from there. The blend itself is removed.
void CAMERAblend::RS_finish()
{
    CAMERA *from = RS_cameraManagerFindCamera(current_camera_manager, from_id);

    if (from) {
        from->RS_onBlendEnd(this);
        if (from->flags & CAMERA_REMOVE_AFTER_USE)
            RS_cameraRemove(from);
    }

    CAMERA *to = RS_cameraManagerFindCamera(current_camera_manager, to_id);

    if (to) {
        to->RS_setTransform(&transform);
        to->RS_onBlendEnd(this);
    }
    RS_cameraRemove(this);
}

// Ends a blend before it has arrived, and removes those of its cameras that are only there for one use.
void CAMERAblend::RS_cancel()
{
    CAMERA *from = RS_cameraManagerFindCamera(current_camera_manager, from_id);

    if (from)
        from->RS_onBlendEnd(this);

    CAMERA *to = RS_cameraManagerFindCamera(current_camera_manager, to_id);

    if (to)
        to->RS_onBlendEnd(this);
    if (from && from->flags & CAMERA_REMOVE_AFTER_USE)
        RS_cameraRemove(from);
    if (to && to->flags & CAMERA_REMOVE_AFTER_USE)
        RS_cameraRemove(to);
}

// Where a blend that goes straight is now.
void CAMERAblend::RS_moveStraight(float seconds, const Transform *from, const Transform *to, Transform *result)
{
    float part = RS_getPart();
    Vec3 position;
    Vec3 end;
    Vec3 start;

    if (uses_velocity) {
        end.RS_setAlong(to->position, to->velocity, seconds * part * part);
        // This moves nothing: start_velocity is multiplied by 0.
        start.RS_setAlong(from->position, start_velocity, 0.0f);
    } else {
        start = from->position;
        end = to->position;
    }
    position.RS_setLerp(start, end, part);
    result->position = position;
}

// Where a blend that follows the camera it goes to is now. It gets faster until RS_getPart is at a quarter.
void CAMERAblend::RS_moveFollowing(float seconds, const Transform *from, const Transform *to, Transform *result)
{
    follow_speed = full_follow_speed * RS_clamp(RS_getPart() * 4.0f, 0.0f, 1.0f);
    controller.old_transform = controller.RS_getTransform();
    controller.transform = *to;
    RS_updatePosition(seconds);
    *result = transform;
}

// Turns a blend towards a place between the targets of the two cameras.
void CAMERAblend::RS_turnToBlendedTarget(float seconds, const Transform *, const Transform *, Transform *result)
{
    CAMERAtrack *from_track = dynamic_cast<CAMERAtrack *>(RS_cameraManagerFindCamera(current_camera_manager, from_id));
    CAMERAtrack *to_track = dynamic_cast<CAMERAtrack *>(RS_cameraManagerFindCamera(current_camera_manager, to_id));
    Transform from_target;
    Transform to_target;

    from_track->RS_getTargetTransform(&from_target);
    to_track->RS_getTargetTransform(&to_target);

    float part = RS_getPart();

    smooth_turn_mode = SMOOTH_TURN_NOT;

    Transform new_target = to_target;
    Transform old_result = *result;

    new_target.position.RS_setLerp(from_target.position, to_target.position, part);
    RS_getTarget()->old_transform = RS_getTarget()->RS_getTransform();
    RS_getTarget()->transform = new_target;
    RS_updateRotation(seconds);
    *result = transform;
    RS_cameraTakeRotation(this, &old_result);
}

// Turns a blend, for one frame.
void CAMERAblend::RS_turn(float seconds)
{
    Transform from;
    Transform to;
    Transform result;

    RS_getCameraTransforms(&from, &to);
    result = transform;
    switch (turn_mode) {
    case BLEND_TURN_QUATERNION:
        RS_turnByQuaternion(seconds, &from, &to, &result);
        break;
    case BLEND_TURN_AXIS:
        RS_turnAroundAxis(seconds, &from, &to, &result);
        break;
    case BLEND_TURN_TO_TARGET:
        RS_turnToBlendedTarget(seconds, &from, &to, &result);
        break;
    }
    RS_cameraTakeRotation(this, &result);
}

// Moves a blend, for one frame, and works out its velocity from that.
void CAMERAblend::RS_move(float seconds)
{
    Transform from;
    Transform to;
    Transform result;
    Vec3 velocity;

    RS_getCameraTransforms(&from, &to);
    result = transform;
    switch (move_mode) {
    case BLEND_MOVE_STRAIGHT:
        RS_moveStraight(seconds, &from, &to, &result);
        break;
    case BLEND_MOVE_FOLLOW:
        RS_moveFollowing(seconds, &from, &to, &result);
        break;
    case BLEND_MOVE_LINE:
        RS_moveAlongLine(seconds, &from, &to, &result);
        break;
    }
    velocity.RS_setDifference(result.position, transform.position);
    velocity.RS_scale(1.0f / seconds);
    RS_cameraSetVelocity(this, &velocity);
    RS_cameraSetPosition(this, &result.position);
}

// Lets what a blend sees go over from one camera to the other. If only one of them has limits for its angles, the other one counts as if it could
// turn all around.
void CAMERAblend::RS_blendLens(float)
{
    float part = RS_getPart();
    CAMERA *from = RS_cameraManagerFindCamera(current_camera_manager, from_id);
    CAMERA *to = RS_cameraManagerFindCamera(current_camera_manager, to_id);

    if (!from || !to)
        return;

    lens.fov = RS_lerp(from->lens.fov, to->lens.fov, part);
    lens.near_distance = RS_lerp(from->lens.near_distance, to->lens.near_distance, part);

    CAMERAtrack *from_track = dynamic_cast<CAMERAtrack *>(from);
    CAMERAtrack *to_track = dynamic_cast<CAMERAtrack *>(to);

    if (from_track && to_track) {
        free_pitch = RS_lerp(from_track->free_pitch, to_track->free_pitch, part);
        free_heading = RS_lerp(from_track->free_heading, to_track->free_heading, part);
    }

    // BUG: from here on it does not check any more whether both are there.
    Vec3 from_low;
    Vec3 from_high;
    Vec3 to_low;
    Vec3 to_high;

    if (from_track->has_angle_limits) {
        from_low = from_track->low_angles;
        from_high = from_track->high_angles;
    } else if (to_track->has_angle_limits) {
        from_low.RS_set(-360.0f, -360.0f, -360.0f);
        from_high.RS_set(360.0f, 360.0f, 360.0f);
    } else {
        return;
    }
    if (to_track->has_angle_limits) {
        to_low = to_track->low_angles;
        to_high = to_track->high_angles;
    } else {
        to_low.RS_set(-360.0f, -360.0f, -360.0f);
        to_high.RS_set(360.0f, 360.0f, 360.0f);
    }

    Vec3 &low = low_angles;
    Vec3 &high = high_angles;

    low.RS_setLerp(from_low, to_low, part);
    high.RS_setLerp(from_high, to_high, part);
    has_angle_limits = 1;
}

CAMERAblend::~CAMERAblend()
{
}

// Makes a camera that goes from one camera to another.
CAMERAblend *RS_cameraBlendCreate()
{
    CAMERAblend *camera = new CAMERAblend;

    RS_cameraGiveId(camera);
    camera->RS_init();
    return camera;
}

CAMERA *CAMERAblend::RS_clone()
{
    CAMERAblend *copy = new CAMERAblend(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

void CAMERAblend::RS_delete()
{
    is_ready = 0;
    delete this;
}

// Sets a new blend up. It comes after the cameras that it goes between.
int CAMERAblend::RS_init()
{
    is_ready = 1;
    RS_reset();
    flags |= CAMERA_UPDATE_LAST;
    return 1;
}

// Puts a blend back to what it was at first.
void CAMERAblend::RS_reset()
{
    CAMERAfollow::RS_reset();
    CAMERAtrack::turn_mode = TRACK_TURN_TO_PLACE;
    RS_setRemovesRoll(1);
    RS_resetBlend();
}

// The priority of a blend: one more than that of the camera that it goes to.
int CAMERAblend::RS_getPriority()
{
    CAMERA *to = RS_cameraManagerFindCamera(current_camera_manager, to_id);

    return to ? to->RS_getPriority() + 1 : 0;
}

// Whether both cameras of a blend are still there.
int CAMERAblend::RS_hasBothCameras()
{
    return RS_cameraManagerHasCamera(current_camera_manager, from_id) && RS_cameraManagerHasCamera(current_camera_manager, to_id);
}

// How far a blend is, from 0 to 1. It starts and ends slowly.
float CAMERAblend::RS_getPart()
{
    if (RS_isNearZero(duration))
        return 1.0f;

    float part = RS_clamp(1.0f - time_left / duration, 0.0f, 1.0f);

    return (3.0f - 2.0f * part) * part * part;
}

// Counts the time of a blend down.
void CAMERAblend::RS_countDown(float seconds)
{
    float new_time_left = time_left - seconds;

    if (new_time_left < 0.0f)
        new_time_left = 0.0f;
    time_left = new_time_left;
}

// Where a blend along a line of the level is now. With follows_line_forward it goes from the beginning of the line to its end, else backwards from
// the end to the beginning.
void CAMERAblend::RS_moveAlongLine(float seconds, const Transform *from, const Transform *to, Transform *result)
{
    float part = RS_getPart();

    if (!follows_line_forward)
        part = 1.0f - part;

    PathLine *path = &line;

    part = RS_clamp(part, 0.0f, 1.0f);
    part *= path->RS_getLength();
    path->distance = part;
    RS_pathLineAdvance(path, 0.0f, 0.0f);
    RS_pathLineGetPosition(path, &result->position);
}

// Turns a blend with quaternions.
void CAMERAblend::RS_turnByQuaternion(float seconds, const Transform *from, const Transform *to, Transform *result)
{
    float part = RS_getPart();
    Matrix34 from_matrix;
    Matrix34 to_matrix;
    Quaternion from_rotation;
    Quaternion to_rotation;
    Quaternion rotation;
    Matrix34 matrix;

    Mtx43ToMtxScaled(from, from_matrix);
    Mtx43ToMtxScaled(to, to_matrix);
    RS_quatFromMtx(&from_rotation, from_matrix);
    RS_quatFromMtx(&to_rotation, to_matrix);
    RS_quatSlerp(&rotation, &from_rotation, &to_rotation, part);
    PSMTXQuat(matrix, &rotation);
    RS_transformSetAxes(result, matrix);
}

// Turns a blend around one axis, with RotationBlend.
void CAMERAblend::RS_turnAroundAxis(float seconds, const Transform *from, const Transform *to, Transform *result)
{
    float part = RS_getPart();

    RS_rotationBlendTurnPart(&rotation, from, to, result, part);
}

// The work of a blend for one frame: it moves, turns, and changes what it sees.
void CAMERAblend::RS_updateBlend(float seconds)
{
    RS_move(seconds);
    RS_turn(seconds);
    RS_blendLens(seconds);
    RS_countDown(seconds);
}

// Moves a blend, for one frame, and ends it once it has arrived or one of its cameras is gone.
void CAMERAblend::RS_update(float seconds)
{
    if (RS_isNearZero(seconds))
        return;

    if (!RS_hasBothCameras()) {
        RS_finish();
    } else {
        RS_updateBlend(seconds);
        if (RS_hasArrived())
            RS_finish();
    }
}
