// The class CAMERAtrack.

class type_info;
#pragma implementation "CAMERAtrack"

#include "ai/homing.h"
#include "animation/curve.h"
#include "camera/camera.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/mml_misc.h"
#include "player/player.h"

// Sets the fields of a camera with a target to their first values.
void CAMERAtrack::RS_resetTracking()
{
    turn_rate = 90.0f;
    unk_2f8 = 90.0f;
    turns_to_target = 0;
    turn_mode = TRACK_TURN_TO_PLACE;
    smooth_turn_mode = SMOOTH_TURN_NOT;
    RS_setShortensSteepOffset(0);
    RS_setRemovesRoll(0);
    fixed_direction = z_vector;
    has_fixed_direction = 0;
    current_turn_rate = 0.0f;
    RS_transformReset(&unfixed_transform);
    has_angle_limits = 0;
    low_angles.RS_set(-360.0f, -360.0f, -360.0f);
    high_angles.RS_set(360.0f, 360.0f, 360.0f);
    free_heading = 0.0f;
    free_pitch = 0.0f;
}

// Where a camera with a target belongs: turned towards the target in the way that turn_mode says, but without what RS_updateRotation does after that.
void CAMERAtrack::RS_getIdealTransform(const Transform *source, Transform *result)
{
    if (source)
        *result = *source;
    else
        *result = transform;

    if (RS_getTarget()) {
        Transform target_transform;

        RS_getTargetTransform(&target_transform);
        RS_turnToTarget(0.0f, &target_transform, result);
    }
}

// Where the camera's target is. Without a target, it is the place of the camera itself.
void CAMERAtrack::RS_getTargetTransform(Transform *result)
{
    if (!RS_getTargetConst())
        *result = transform;
    else
        *result = RS_getTargetConst()->transform;
}

// Turns a transform around an axis until it looks in one direction, but no further up or down than before. direction and up are in the axes of target.
void CAMERAtrack::RS_turnToDirection(const Transform *source, Transform *target, const Vec3 *direction, const Vec3 *up, Transform *result,
                                     float seconds, float unk_f2)
{
    if (RS_isNearZero(seconds))
        return;
    *result = *source;

    Matrix34 matrix;
    Matrix34 inverse;
    Vec3 forward; // the direction that source looks in, in the axes of target

    Mtx43ToMtxScaled(target, matrix);
    RS_mtxInverse(inverse, matrix);
    forward = source->rotation[2];
    fn_8003E8E0(&forward, inverse, &source->rotation[2]);
    if (RS_isNear(forward, zero_vector))
        return;

    // Only the part at right angles to up is turned. The rest of it is added again at the end.
    float along = forward.RS_dot(*up);

    forward.RS_setBehind(forward, *up, along);
    if (RS_isNear(forward, zero_vector))
        return;

    float length = RS_vec3Normalize(&forward);

    if (RS_isNear(forward.RS_dot(*direction), 1.0f))
        return;

    Vec3 wanted = *direction;

    RS_vec3Normalize(&wanted);
    if (RS_isNear(forward.RS_dot(wanted), 1.0f))
        return;

    Quaternion rotation;
    Vec3 axis;
    float angle;

    if (!RS_isNear(forward.RS_dot(wanted), -1.0f)) {
        RS_quatTurnBetween(&rotation, &forward, &wanted);
        angle = RS_toDegrees(RS_quatToAxisRad(&axis, &rotation));
    } else {
        axis = *up;
        angle = 180.0f;
    }
    if (RS_isNearZero(angle))
        return;

    // UNUSED: the whole way is allowed at once, so the angle always stays as it is.
    float step = angle;

    if (RS_abs(angle) > step) {
        if (angle < 0.0f)
            angle = -step;
        else
            angle = step;
    }
    RS_quatFromAxisDeg(&rotation, &axis, angle);

    Vec3 *turned = &result->rotation[2];

    RS_vec3RotateByQuat(turned, &forward, &rotation);
    turned->RS_scale(length);
    turned->RS_addScaled(*up, along);
    fn_8003E8E0(turned, matrix, turned);
    RS_vec3Normalize(turned);
    RS_transformStraighten(result);
}

// The way from the player that it looks at to the ground below him, straight down: at most 2.3, however far away the ground is. 0 if there is none.
void CAMERAtrack::RS_getGroundOffset(Vec3 *offset)
{
    offset->RS_setAll(0.0f);

    WObject *object = RS_handleResolve(RS_getTargetConst()->object_handle);

    if (!object)
        return;

    PLAYER *player = dynamic_cast<PLAYER *>(object); // BUG: it is not checked whether the object is a player

    if (!player->RS_getGround()->is_found)
        return;

    float distance = player->RS_getGround()->smooth_distance;

    if (distance > 1.8f)
        distance = 1.8f + RS_clamp((distance - 1.8f) * 2.0f, 0.0f, 1.0f) * 0.5f;
    offset->u.values[1] = -distance;
}

// Turns a transform around the axis that it looks along until it no longer leans to the side: at once if it looks up or down by less than 45 degrees,
// else slowly, and more slowly the steeper that is. If it looks almost straight up or down, nothing happens.
void CAMERAtrack::RS_removeRollSlowly(float seconds, Transform *transform)
{
    Quaternion rotation;
    Quaternion none;
    Quaternion whole;
    Vec3 side;
    Vec3 up = y_vector;
    const float min_length_squared = 0.02f;
    const float min_step = 10.0f; // in degrees, like the next two
    const float min_angle = 0.1f;
    const float max_angle = 90.0f;
    float speed = 45.0f;
    float steepness = RS_abs(transform->rotation[2].RS_dot(up));
    int is_upside_down = transform->rotation[1].RS_dot(up) < 0.0f;

    if (steepness < 0.70710677f) {
        RS_removeRoll(transform);
        return;
    }
    if (steepness <= 0.000001f) // UNUSED: never, after the test above
        return;

    RS_vec3Cross(&side, &transform->rotation[2], &up);

    // The square of the sine of the angle between forward and up: small if it looks steeply up or down.
    float length_squared = side.u.values[0] * side.u.values[0] + side.u.values[1] * side.u.values[1] + side.u.values[2] * side.u.values[2];

    if (length_squared < min_length_squared)
        return;
    RS_vec3CrossNormalized(&side, &transform->rotation[2], &side);

    float angle = RS_toDegrees(fn_8003D55C(transform->rotation[0].RS_dot(side)));

    if (is_upside_down && RS_abs(angle) < min_step)
        angle = angle < 0.0f ? -min_step : min_step;
    if (RS_abs(angle) >= min_angle) {
        if (RS_abs(angle) > max_angle)
            angle = angle < 0.0f ? -max_angle : max_angle;
        RS_quatFromAxisDeg(&none, &transform->rotation[2], 0.0f);
        RS_quatFromAxisDeg(&whole, &transform->rotation[2], angle);

        float factor = RS_clamp(RS_sqrt(RS_abs(angle)), 1.0f, max_angle);
        float side_factor = length_squared * 0.1f;

        RS_quatSlerp(&rotation, &none, &whole, speed * side_factor * factor * seconds);
        RS_vec3RotateByQuat(&transform->rotation[0], &transform->rotation[0], &rotation);
        RS_vec3RotateByQuat(&transform->rotation[1], &transform->rotation[1], &rotation);
    } else {
        if (!is_upside_down)
            RS_vec3Cross(&transform->rotation[0], &up, &transform->rotation[2]);
        else
            RS_vec3Cross(&transform->rotation[0], &transform->rotation[2], &up);
        RS_vec3Normalize(&transform->rotation[0]);
        RS_vec3Cross(&transform->rotation[1], &transform->rotation[2], &transform->rotation[0]);
    }
}

// Where a camera looks, as far away as its target. The target may move by free_heading degrees to the side and by free_pitch up or down in the picture
// before the camera follows: up to there it looks straight ahead, and after that it turns only by the rest.
void CAMERAtrack::RS_getLookPlace(float, const Transform *target, Transform *transform, Vec3 *place)
{
    if (free_heading == 0.0f && free_pitch == 0.0f) {
        *place = target->position;
        return;
    }

    Matrix34 matrix;
    Matrix34 inverse;
    Vec3 way; // to the target, in the camera's own axes

    Mtx43ToMtxScaled(transform, matrix);
    RS_mtxInverse(inverse, matrix);
    PSMTXMultVec(&way, inverse, &target->position);
    if (RS_isNear(way, zero_vector)) {
        *place = target->position;
        return;
    }

    Vec3 direction = way;
    float distance = RS_vec3Normalize(&direction);
    Vec3 angles = zero_vector;

    RS_vec3GetPitchAndHeading(&direction, &angles.u.values[0], &angles.u.values[1]);

    Vec3 result = z_vector;

    if (RS_abs(angles.u.values[1]) > free_heading) {
        angles.u.values[1] = angles.u.values[1] < 0.0f ? angles.u.values[1] + free_heading : angles.u.values[1] - free_heading;
        RS_rotateAroundAxisDeg(result, result, y_vector, angles.u.values[1]);
    }
    if (RS_abs(angles.u.values[0]) > free_pitch) {
        angles.u.values[0] = angles.u.values[0] < 0.0f ? angles.u.values[0] + free_pitch : angles.u.values[0] - free_pitch;
        RS_rotateAroundAxisDeg(result, result, x_vector, -angles.u.values[0]);
    }
    fn_8003E8E0(&result, matrix, &result);
    place->RS_setAlong(transform->position, result, distance);
}

// Turns a transform towards the target in the way that turn_mode says.
void CAMERAtrack::RS_turnToTarget(float seconds, const Transform *target, Transform *transform)
{
    Transform place = *target;

    RS_getLookPlace(seconds, target, transform, &place.position);
    switch (turn_mode) {
    case TRACK_TURN_TO_PLACE:
        RS_lookAt(&place.position, transform, &y_vector);
        break;
    case TRACK_TURN_SLOWLY:
        RS_lookAtSmoothly(&place, transform, 1, seconds);
        break;
    case TRACK_TURN_WITH_TARGET:
        transform->rotation[2] = place.rotation[2];
        transform->rotation[0] = place.rotation[0];
        transform->rotation[1] = place.rotation[1];
        break;
    }
}

// Smooths a turn that the camera has made in this frame: transform is where it has turned to, start where it was before. It gets a rotation between
// the two, in the way that smooth_turn_mode says.
void CAMERAtrack::RS_smoothTurn(float seconds, const Transform *start, Transform *transform)
{
    current_turn_rate = RS_getTurnRate(start, transform);
    switch (smooth_turn_mode) {
    case SMOOTH_TURN_NOT:
        break;
    case SMOOTH_TURN_DIRECTLY: { // from start by current_turn_rate degrees per second at most
        Transform turned = *start;

        RS_transformTurnLike(&turned, transform, RS_toRadians(current_turn_rate) * seconds);
        *transform = turned;
        break;
    }
    case SMOOTH_TURN_ROLL:
        RS_removeRollSlowly(seconds, transform);
        break;
    case SMOOTH_TURN_AXIS: { // the same, around the axis of a RotationBlend
        float angle = current_turn_rate * seconds;
        Transform turned = *start;
        RotationBlend blend;

        blend.RS_reset();
        RS_rotationBlendTurnTowards(&blend, &turned, transform, 0, angle);
        *transform = turned;
        break;
    }
    case SMOOTH_TURN_PART: { // by the part current_turn_rate of the way in every frame, however long that is
        Matrix34 start_matrix;
        Matrix34 matrix;
        Quaternion start_rotation;
        Quaternion end_rotation;
        Quaternion rotation;

        Mtx43ToMtxScaled(start, start_matrix);
        Mtx43ToMtxScaled(transform, matrix);
        RS_quatFromMtx(&start_rotation, start_matrix);
        RS_quatFromMtx(&end_rotation, matrix);
        RS_quatSlerp(&rotation, &start_rotation, &end_rotation, current_turn_rate);
        PSMTXQuat(matrix, &rotation);
        RS_transformSetAxes(transform, matrix);
        break;
    }
    }
}

// Turns a camera towards its target, for one frame: first as turn_mode says, then smoothed, upright and within its limits.
void CAMERAtrack::RS_updateRotation(float seconds)
{
    if (!turns_to_target) {
        unfixed_transform = transform;
        return;
    }

    Vec3 old_offset = RS_getTarget()->offset.position;

    if (RS_getShortensSteepOffset()) {
        // The offset gets less long along z the further up or down what the target is attached to points: only for this frame.
        float flatness = 1.0f - RS_abs(RS_getTarget()->base_transform.rotation[2].u.values[1]);
        float angle = RS_toDegrees(RS_acos(RS_clamp(flatness, -1.0f, 1.0f)));
        float factor = 1.0f - RS_responseCurve(RESPONSE_LINEAR, RS_abs(angle), 20.0f, 50.0f, 0);
        Vec3 offset = old_offset;

        offset.u.values[2] *= factor;
        RS_getTarget()->RS_setOffset(offset);
    }
    RS_updateTarget(seconds);
    if (RS_getShortensSteepOffset())
        RS_getTarget()->RS_setOffset(old_offset);

    Transform target_transform;

    RS_getTargetTransform(&target_transform);

    Transform turned = transform;

    RS_turnToTarget(seconds, &target_transform, &turned);
    unfixed_transform = turned;
    RS_turnToFixedDirection(seconds, &turned, &target_transform, &turned);
    RS_smoothTurn(seconds, &transform, &turned);
    if (RS_getRemovesRoll())
        RS_removeRollSlowly(seconds, &turned);
    if (has_angle_limits)
        RS_limitAngles(seconds, &transform, &turned);
    if (!has_fixed_direction)
        unfixed_transform = turned;
    RS_cameraTakeRotation(this, &turned);
}

// Gives what the camera looks at, or 0: here always the same as RS_getTarget.
TAGpoint *CAMERAtrack::RS_getTargetConst()
{
    return &target;
}

// Gives what the camera looks at.
TAGpoint *CAMERAtrack::RS_getTarget()
{
    return &target;
}

// Sets what the camera looks at.
void CAMERAtrack::RS_setTarget(const TAGpoint &point)
{
    target = point;
}

// Gives shortens_steep_offset: whether the offset of the target gets shorter while what it is attached to points up or down.
int CAMERAtrack::RS_getShortensSteepOffset()
{
    return shortens_steep_offset;
}

// Sets shortens_steep_offset: whether the offset of the target gets shorter while what it is attached to points up or down.
void CAMERAtrack::RS_setShortensSteepOffset(int is_on)
{
    shortens_steep_offset = is_on;
}

// Gives removes_roll: whether the camera turns back upright, slowly (RS_removeRollSlowly).
int CAMERAtrack::RS_getRemovesRoll()
{
    return removes_roll;
}

// Sets removes_roll: whether the camera turns back upright, slowly (RS_removeRollSlowly).
void CAMERAtrack::RS_setRemovesRoll(int is_on)
{
    removes_roll = is_on;
}

void CAMERAtrack::RS_setUsesSecondPoint(int is_on)
{
}

CAMERAtrack::CAMERAtrack()
{
    is_ready = 0;
    type = CAMERA_TYPE_TRACK;
}

CAMERAtrack::~CAMERAtrack()
{
}

CAMERA *CAMERAtrack::RS_clone()
{
    CAMERAtrack *copy = new CAMERAtrack(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

void CAMERAtrack::RS_delete()
{
    is_ready = 0;
    delete this;
}

int CAMERAtrack::RS_init()
{
    is_ready = 1;
    RS_reset();
    return 1;
}

// Puts a camera with a target back to what it was at first.
void CAMERAtrack::RS_reset()
{
    CAMERA::RS_reset();
    RS_resetTracking();
}

// Moves the point that the camera looks at, for one frame.
void CAMERAtrack::RS_updateTarget(float seconds)
{
    if (RS_getTarget())
        RS_tagPointUpdate(RS_getTarget(), seconds, 0);
}

float CAMERAtrack::RS_getTurnRate(const Transform *, const Transform *)
{
    return turn_rate;
}

// Keeps the angles of a transform within the limits of the camera, if it has any.
void CAMERAtrack::RS_limitAngles(float, const Transform *old_transform, Transform *transform)
{
    if (has_angle_limits) {
        Matrix34 matrix;
        Vec3 angles; // heading, pitch, roll; the limits begin with the pitch
        Vec3 position;

        Mtx43ToMtxScaled(transform, matrix);
        RS_mtxGetPositionAndAngles(matrix, &position, &angles);

        const Vec3 &low = low_angles;
        const Vec3 &high = high_angles;

        angles.u.values[0] = RS_clamp(angles.u.values[0], low.u.values[1], high.u.values[1]);
        angles.u.values[1] = RS_clamp(angles.u.values[1], low.u.values[0], high.u.values[0]);
        angles.u.values[2] = RS_clamp(angles.u.values[2], low.u.values[2], high.u.values[2]);
        RS_mtxSetAngles(matrix, angles.u.values[0], angles.u.values[1], angles.u.values[2]);
        RS_transformSetAxes(transform, matrix);
    }
}

// Makes the camera look in a direction that is fixed for its target: fixed_direction in the target's own axes. UNUSED: nothing sets
// has_fixed_direction.
void CAMERAtrack::RS_turnToFixedDirection(float seconds, const Transform *source, Transform *target, Transform *result)
{
    if (has_fixed_direction)
        RS_turnToDirection(source, target, &fixed_direction, &y_vector, result, seconds, 180.0f);
}

// The work of a camera that looks at a target, for one frame.
void CAMERAtrack::RS_update(float seconds)
{
    RS_updateRotation(seconds);
}
