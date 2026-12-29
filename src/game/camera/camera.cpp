// The class CAMERA.

class type_info;
#pragma implementation "CAMERA"

#include "ai/homing.h"
#include "camera/camera.h"
#include "graphics/view.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "tiles/tile_map.h"

// What a camera has at first for its blends.
float default_blend_time = first_blend_time;

int default_blend_move_mode = first_blend_move_mode;
int default_blend_turn_mode = first_blend_turn_mode;

// Turns a transform, or the camera if that is 0, towards a place.
void CAMERA::RS_lookAt(const Vec3 *place, Transform *other, const Vec3 *up)
{
    Transform *turned;

    if (other)
        turned = other;
    else
        turned = &transform;

    const Vec3 *up_axis = &transform.rotation[1];

    if (up)
        up_axis = up;

    Vec3 way;

    way.RS_setDifference(*place, turned->position);
    float distance = RS_vec3Length(&way);
    if (distance > 0.000001f) {
        distance = 1.0f / distance;
        way.RS_scale(distance);
        float cosine = way.RS_dot(*up_axis);

        if (RS_abs(cosine) < 0.999999f) {
            turned->rotation[2] = way;
        } else {
            // It is almost parallel to the up axis: the axes turn by about 90 degrees first, so that their own up axis is not parallel to it, too.
            RS_vec3CrossNormalized(&turned->rotation[0], &way, &turned->rotation[2]);
            RS_transformRotateAxisDeg(turned, &turned->rotation[0], RS_toDegrees(fn_8003D55C(cosine)));
            turned->rotation[2] = way;
        }
        RS_transformStraightenClean(turned);
    }
}

// Turns a transform to a place, 99% of the way at once. Then it rolls around its new forward axis, until its up axis stands like that of target:
// with rolls_slowly only by the part of the angle that RS_getTurnPart gives for this frame.
void CAMERA::RS_lookAtSmoothly(const Transform *target, Transform *other, int rolls_slowly, float seconds)
{
    Transform *turned;

    if (other)
        turned = other;
    else
        turned = &transform;
    if (RS_isNear(turned->position, target->position, 0.01f)) {
        turned->rotation[2] = target->rotation[2];
        turned->rotation[1] = target->rotation[1];
        turned->rotation[0] = target->rotation[0];
        return;
    }

    MatrixValue matrix;
    MatrixValue target_matrix;
    Vec3 from;
    Vec3 to;
    Vec3 axis; // first the place itself
    Vec3 position;
    Quaternion start;
    Quaternion rotation;
    Matrix34 rotation_matrix;
    Quaternion part;
    Quaternion after;

    Mtx43ToMtxScaled(turned, matrix.matrix);
    Mtx43ToMtxScaled(target, target_matrix.matrix);
    position = turned->position;
    RS_quatFromMtx(&start, matrix.matrix);
    from = turned->rotation[2];
    axis = target->position;
    to.RS_setDifference(axis, position);
    if (RS_vec3Normalize(&to) <= 0.00001f)
        return;

    float angle = RS_toDegrees(RS_acos(from.RS_dot(to)));

    // The forward axis goes to the place.
    if (RS_abs(angle) > 0.01f) {
        RS_vec3Cross(&axis, &from, &to);
        RS_vec3Normalize(&axis);
        RS_quatFromAxisDeg(&rotation, &axis, angle);
        PSMTXQuat(rotation_matrix, &rotation);
        RS_setPosition(rotation_matrix, zero_vector);
        from = position;
        PSMTXConcat(matrix.matrix, rotation_matrix, matrix.matrix);
        RS_quatFromMtx(&rotation, matrix.matrix);
        RS_quatSlerp(&part, &start, &rotation, 0.99f);
        PSMTXQuat(matrix.matrix, &part);
        RS_setColumn(matrix, 3, from);
    } else {
        RS_setColumn(matrix, 2, to);
    }

    // from becomes its up axis, turned in the way that takes its forward axis to that of target. The angle from there to target's up axis is the roll.
    RS_mtxGetColumn(&from, 2, matrix.matrix);
    RS_vec3Normalize(&from);
    RS_mtxGetColumn(&to, 2, target_matrix.matrix);
    RS_vec3Normalize(&to);
    angle = RS_toDegrees(RS_acos(from.RS_dot(to)));
    if (RS_abs(angle) > 0.01f) {
        RS_vec3Cross(&axis, &to, &from);
        RS_vec3Normalize(&axis);
        RS_quatFromAxisDeg(&rotation, &axis, -angle);
        RS_mtxGetColumn(&to, 1, matrix.matrix);
        RS_vec3Normalize(&to);
        RS_vec3RotateByQuat(&from, &to, &rotation);
        RS_vec3Normalize(&from);
    } else {
        RS_mtxGetColumn(&from, 1, matrix.matrix);
    }

    RS_mtxGetColumn(&to, 1, target_matrix.matrix);
    RS_vec3Normalize(&to);
    angle = RS_toDegrees(RS_acos(from.RS_dot(to)));
    if (RS_abs(angle) >= 0.0001f) {
        RS_vec3Cross(&from, &from, &to);
        RS_mtxGetColumn(&to, 2, target_matrix.matrix);
        RS_vec3Normalize(&to);
        if (from.RS_dot(to) < 0.0f)
            angle = -angle;
        if (rolls_slowly)
            angle *= RS_getTurnPart(angle, seconds);
        if (RS_abs(angle) > 0.0001f) {
            RS_mtxGetColumn(&axis, 2, matrix.matrix);
            RS_vec3Normalize(&axis);
            RS_quatFromAxisDeg(&rotation, &axis, angle);
            PSMTXQuat(target_matrix.matrix, &rotation);
            RS_setPosition(target_matrix.matrix, zero_vector);
            RS_mtxGetColumn(&from, 3, matrix.matrix);
            RS_quatFromMtx(&part, matrix.matrix);
            PSMTXConcat(matrix.matrix, target_matrix.matrix, matrix.matrix);
            RS_quatFromMtx(&after, matrix.matrix);
            RS_quatSlerp(&rotation, &part, &after, 0.99f);
            PSMTXQuat(matrix.matrix, &rotation);
            RS_setColumn(matrix, 3, from);
        } else {
            matrix = target_matrix;
        }
    }
    RS_transformFromMtx(turned, matrix.matrix);
    RS_transformStraighten(turned);
    turned->position = position;
}

void CAMERA::RS_onCloned()
{
}

// Whether a camera is one of the player's of this kind: this one is not.
int CAMERA::RS_isKind(int kind)
{
    return 0;
}

// Whether a camera is enabled: a viewport only takes one that is.
int CAMERA::RS_isEnabled()
{
    if (flags & CAMERA_ENABLED)
        return 1;
    return 0;
}

void CAMERA::RS_setEnabled(int is_enabled)
{
    if (is_enabled)
        flags |= CAMERA_ENABLED;
    else
        flags &= ~CAMERA_ENABLED;
}

int CAMERA::RS_getPriority()
{
    return priority;
}

void CAMERA::RS_setPriority(int new_priority)
{
    priority = new_priority;
}

// Gives the priority that a camera has at first.
int CAMERA::RS_getDefaultPriority()
{
    return default_camera_priority;
}

float CAMERA::unk_58()
{
    return unk_14;
}

void CAMERA::unk_60(float unk_f1)
{
    unk_14 = unk_f1;
}

void CAMERA::unk_88()
{
    RS_resetBlendTimes();
}

// Which part of its roll a camera turns in one frame (RS_lookAtSmoothly): all of it.
float CAMERA::RS_getTurnPart(float angle, float seconds)
{
    return 1.0f;
}

// It becomes the active camera instead of previous, which may be 0. Nothing here: the classes that need it have their own.
void CAMERA::RS_onActivated(CAMERA *previous)
{
}

// Next becomes the active camera instead of it. Nothing here: the classes that need it have their own.
void CAMERA::RS_onDeactivated(CAMERA *next)
{
}

CAMERA::CAMERA()
{
    is_ready = 0;
    type = 0;
    RS_cameraRegister(this);
}

// Destructor of the base class of all cameras: takes the camera out of the lists of the manager and of its viewports.
CAMERA::~CAMERA()
{
    RS_cameraManagerForgetCamera(current_camera_manager, this);
}

CAMERA *CAMERA::RS_clone()
{
    CAMERA *copy = new CAMERA(*this);

    RS_cameraRegister(copy);
    RS_cameraGiveId(copy);
    copy->RS_onCloned();
    return copy;
}

void CAMERA::RS_delete()
{
    is_ready = 0;
    delete this;
}

int CAMERA::RS_init()
{
    is_ready = 1;
    RS_reset();
    return 1;
}

// Gives a camera the next id.
void RS_cameraGiveId(CAMERA *camera)
{
    int id = next_camera_id;

    int next_id;

    if (id == -1) {
        // BUG: the next camera gets 0 as well. It takes 4 billion cameras to get here.
        next_id = 0;
        id = 0;
    } else {
        next_id = id + 1;
    }
    next_camera_id = next_id;
    camera->id = id;
}

// Puts a new camera into the manager's list of all cameras.
void RS_cameraRegister(CAMERA *camera)
{
    camera->flags = 0;
    RS_cameraManagerAddCamera(current_camera_manager, camera);
}

// Moves a camera to a transform: its position and its axes.
void RS_cameraSetTransform(CAMERA *camera, const Transform *transform)
{
    camera->RS_setTransform(transform);
}

// Moves a camera to a place.
void RS_cameraSetPosition(CAMERA *camera, const Vec3 *position)
{
    camera->transform.position = *position;
}

// Moves a camera to the position of a transform.
void RS_cameraTakePosition(CAMERA *camera, const Transform *transform)
{
    camera->transform.position = transform->position;
}

// Turns a camera the way that a transform is turned.
void RS_cameraTakeRotation(CAMERA *camera, const Transform *transform)
{
    camera->transform.rotation[2] = transform->rotation[2];
    camera->transform.rotation[1] = transform->rotation[1];
    camera->transform.rotation[0] = transform->rotation[0];
    RS_transformStraighten(&camera->transform);
}

// Sets how fast a camera moves; next to nothing counts as nothing.
void RS_cameraSetVelocity(CAMERA *camera, const Vec3 *velocity)
{
    if (RS_isNear(*velocity, zero_vector)) {
        camera->transform.velocity.RS_clear();
        camera->transform.speed = 0.0f;
    } else {
        camera->transform.velocity = *velocity;
        camera->transform.speed = RS_vec3Length(velocity);
    }
}

// Puts a camera back to where it was at first, with its first priority.
void CAMERA::RS_resetTransform()
{
    RS_setPriority(RS_getDefaultPriority());
    unk_60(1.0f);
    RS_transformReset(&transform);
}

// Gives a camera its first settings for what it sees.
void CAMERA::RS_resetLens()
{
    lens.fov = default_camera_fov;
    lens.fov_factor = 1.0f;
    lens.aspect = 4.0f / 3.0f;
    lens.near_distance = 0.15f;
    lens.far_distance = 8000.0f;
    lens.is_letterboxed = 0;
    lens.motion_blur_scale = 0;
    lens.motion_blur_bias = 0;
    lens.is_shaken = 1;
}

// Gives a camera its first settings for the blends to it and away from it.
void CAMERA::RS_resetBlendTimes()
{
    blend.blend_time = default_blend_time;
    blend.field_80 = 0;
    blend.move_mode = default_blend_move_mode;
    blend.turn_mode = default_blend_turn_mode;
    is_blend_to = 0;
    is_blend_from = 0;
    blend.uses_velocity = 0;
    blend.blend_out_time = default_blend_time;
    blend.has_blend_out_time = 0;
}

// Gives everything in a camera its first value.
void CAMERA::RS_reset()
{
    RS_resetTransform();
    RS_resetLens();
    RS_resetBlendTimes();
}

float CAMERA::unk_90()
{
    unk_14 = 1.0f;
    return unk_14;
}

// Turns a transform, or the camera if that is 0, towards an object.
void CAMERA::RS_lookAtObject(int object_handle, Transform *transform, const Vec3 *up, const Vec3 *offset, int is_middle)
{
    WObject *object = RS_handleResolve(object_handle);
    Vec3 place;

    if (is_middle)
        place = object->RS_getSphere()->center;
    else
        place = object->transform.position;

    if (offset) {
        Matrix34 matrix;
        Vec3 distance;

        Mtx43ToMtxScaled(&object->transform, matrix);
        // BUG: this gives a place in the world and not only the way from the object, so that its position counts twice.
        PSMTXMultVec(&distance, matrix, offset);
        place.RS_add(distance);
    }
    RS_lookAt(&place, transform, up);
}

// Turns a transform, or the camera if that is 0, upright, so that it no longer leans to the side; it keeps the direction that it points in.
void CAMERA::RS_removeRoll(Transform *other)
{
    Transform *upright = &transform;

    if (other)
        upright = other;

    if (!RS_isNearZero(upright->rotation[0].u.values[1])) {
        Matrix34 matrix;
        Vec3 angles;
        Vec3 position;

        Mtx43ToMtxScaled(upright, matrix);
        RS_mtxGetPositionAndAngles(matrix, &position, &angles);
        RS_mtxSetAngles(matrix, angles.u.values[0], angles.u.values[1], 0.0f);
        RS_transformSetAxes(upright, matrix);
    }
}

// Whether nothing is between the camera, or another transform, and a place.
int CAMERA::RS_canSeePlace(const Vec3 *place, const Transform *other, float radius, const int *hidden_handles, int hidden_count, const int *types,
                           int type_count)
{
    const Transform *from = &transform;
    Vec3 way;

    if (other)
        from = other;
    way.RS_setDifference(*place, from->position);
    if (RS_isNear(way, zero_vector))
        return 1;

    float distance = RS_vec3Normalize(&way);
    GroundHit hit;

    if (RS_isNearZero(distance))
        return 1;
    return !RS_collideSweepRef(from->position, way, distance, radius, RAY_USUAL, &hit, types, type_count, hidden_handles, hidden_count);
}

// Whether nothing is between the camera, or another transform, and an object.
int CAMERA::RS_canSeeObject(int object_handle, const Transform *transform, const Vec3 *offset, float radius, int is_middle, const int *hidden_handles,
    int hidden_count, const int *types, int type_count)
{
    WObject *object = RS_handleResolve(object_handle);
    Vec3 place;

    if (is_middle)
        place = object->RS_getSphere()->center;
    else
        place = object->transform.position;

    if (offset) {
        Matrix34 matrix;
        Vec3 distance;

        Mtx43ToMtxScaled(&object->transform, matrix);
        // BUG: the object's position counts twice, as in CAMERA::RS_lookAtObject.
        PSMTXMultVec(&distance, matrix, offset);
        place.RS_add(distance);
    }
    return RS_canSeePlace(&place, transform, radius, hidden_handles, hidden_count, types, type_count);
}

// Copies a transform; without one it copies that of the camera.
void CAMERA::RS_getIdealTransform(const Transform *source, Transform *result)
{
    if (!source)
        *result = transform;
    else
        *result = *source;
}

// Moves a camera to the transform that its class works out for it (RS_getIdealTransform).
void CAMERA::RS_jumpToIdealTransform()
{
    Transform new_transform;

    RS_getIdealTransform(0, &new_transform);
    RS_setTransform(&new_transform);
}

// A blend between this camera and another one starts: notes whether it goes to this one or away from it.
void CAMERA::RS_onBlendStart(CAMERAblend *blend)
{
    is_blend_to = 0;
    is_blend_from = 0;
    if (blend->to_id == id)
        is_blend_to = 1;
    else
        is_blend_from = 1;
}

// The blend between this camera and another one ends.
void CAMERA::RS_onBlendEnd(CAMERAblend *blend)
{
    is_blend_to = 0;
    is_blend_from = 0;
}

void CAMERA::RS_update(float seconds)
{
}

// Sets the renderer's camera of a view to what this camera sees.
void CAMERA::RS_applyToView(ViewCamera *view_camera)
{
    Matrix34 matrix;

    RS_cameraSetFov(view_camera, lens.fov * lens.fov_factor);
    RS_cameraSetClip(view_camera, lens.near_distance, -1.0f);
    Mtx43ToMtxScaled(&transform, matrix);
    RS_cameraSetMatrix(view_camera, matrix);
    RS_cameraSetExtraMotionBlur(view_camera, lens.motion_blur_scale, lens.motion_blur_bias);
}

// Removes a camera, or marks it for that while it is locked.
void RS_cameraRemove(CAMERA *camera)
{
    if (camera)
        camera->RS_remove();
}

// Removes the camera with this id, if there still is one.
void RS_cameraRemoveById(int id)
{
    CAMERA *camera = RS_cameraManagerFindCamera(current_camera_manager, id);

    if (camera)
        camera->RS_remove();
}

// The copy constructor of CAMERA.
CAMERA::CAMERA(const CAMERA &other)
    : is_ready(other.is_ready),
      type(other.type),
      id(other.id),
      flags(other.flags),
      priority(other.priority),
      unk_14(other.unk_14),
      lens(other.lens),
      transform(other.transform),
      blend(other.blend),
      is_blend_to(other.is_blend_to),
      is_blend_from(other.is_blend_from)
{
}
