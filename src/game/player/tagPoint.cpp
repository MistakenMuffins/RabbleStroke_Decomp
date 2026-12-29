
class type_info;
#pragma implementation "TAGpoint"

#include "characters/character.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/tag_point.h"

// Resets a point: it is attached to nothing. Deletes its parent if it owns that.
void RS_tagPointReset(TAGpoint *point)
{
    point->flags = 0;
    RS_transformReset(&point->transform);
    RS_transformReset(&point->old_transform);
    RS_transformReset(&point->base_transform);
    RS_transformReset(&point->old_base_transform);
    point->object_handle = NO_HANDLE;
    point->node = -1;
    RS_transformReset(&point->offset);
    RS_transformReset(&point->usual_offset);
    RS_transformReset(&point->unk_1a4);
    point->offset_angles.RS_clear();
    point->offset_angles_distance = 0.0f;
    point->offset_centering = 0.0f;
    if (point->parent && point->is_parent_owned)
        delete point->parent;
    point->parent = 0;
    RS_mtxIdentity(point->offset_matrix);
    point->world_offset.RS_clear();
}

// Moves a transform by the position of a point's offset, turned as the transform is.
void RS_tagPointApplyOffsetPosition(TAGpoint *point, Transform *result, const Vec3 *offset)
{
    Transform place;

    RS_transformReset(&place);
    place.position = *offset;
    if (point->flags & TAG_CENTERS_OFFSET && point->offset_centering != 0.0f) {
        // Takes a part of x and y out of it.
        Vec3 end = zero_vector;

        end.u.values[2] = place.position.u.values[2];
        place.position.RS_setLerp(place.position, end, point->offset_centering);
    }
    if (point->flags & TAGpoint::FLAG_HAS_MATRIX)
        RS_transformApplyMtx(&place, point->offset_matrix, 0);

    Matrix34 matrix;

    Mtx43ToMtxScaled(result, matrix);
    RS_transformApplyMtx(&place, matrix, 0);
    *result = place;
}

// Moves and turns a transform by the whole offset of a point.
void RS_tagPointApplyOffset(TAGpoint *point, Transform *result, const Transform *offset)
{
    Matrix34 matrix;

    Mtx43ToMtxScaled(result, matrix);

    Transform place = *offset;

    if (point->flags & TAG_CENTERS_OFFSET && point->offset_centering != 0.0f) {
        // Takes a part of x and y out of it.
        Vec3 end = zero_vector;

        end.u.values[2] = place.position.u.values[2];
        place.position.RS_setLerp(place.position, end, point->offset_centering);
    }
    if (point->flags & TAGpoint::FLAG_HAS_MATRIX)
        PSMTXMultVec(&place.position, point->offset_matrix, &place.position);
    if (point->flags & TAGpoint::FLAG_HAS_MATRIX)
        RS_transformApplyMtx(&place, point->offset_matrix, 0); // BUG: that moves the position a second time
    RS_transformApplyMtx(&place, matrix, 0);
    *result = place;
}

inline void RS_getMatrix(const Transform *transform, Matrix34 result) { Mtx43ToMtxScaled(transform, result); }

// Works out where a point is from what it is attached to: its offsets one after the other, by the point's flags.
void TAGpoint::RS_calcOffset(Transform *result)
{
    RS_transformReset(result);
    if (flags & TAG_HAS_OFFSET_POSITION)
        RS_tagPointApplyOffsetPosition(this, result, &offset.position);
    if (flags & TAG_HAS_OFFSET_TRANSFORM)
        RS_tagPointApplyOffset(this, result, &offset);
    if (flags & TAG_HAS_ANGLES) {
        float distance = offset_angles_distance;
        Transform place;
        Matrix34 matrix;
        const Vec3 &angles = offset_angles;

        RS_transformReset(&place);
        RS_transformFromAngles(&place, angles.u.values[0], angles.u.values[1], angles.u.values[2], 0);
        place.position.RS_setScaledBy(place.rotation[2], distance);
        if (flags & TAGpoint::FLAG_HAS_MATRIX)
            RS_transformApplyMtx(&place, offset_matrix, 0);
        RS_getMatrix(result, matrix);
        RS_transformApplyMtx(&place, matrix, 0);
        *result = place;
    }
}

// Works out how fast a point moves: from where it was before, or as fast as what it is attached to if no time has passed.
void TAGpoint::RS_updateVelocity(float seconds)
{
    if (RS_isNearZero(seconds)) {
        RS_setVelocity(base_transform.velocity, base_transform.speed);
    } else {
        Vec3 way;

        way.RS_setDifference(RS_getTransform().position, old_transform.position);
        if (RS_isNearZero(way)) {
            RS_setVelocity(zero_vector, 0.0f);
        } else {
            way.RS_scale(1.0f / seconds);
            RS_setVelocity(way, RS_vec3Length(&way));
        }
    }
}

// Finds out where what a point is attached to is now: another point, an object, or one of the nodes of the object's model.
void RS_tagPointUpdateBase(TAGpoint *point, float seconds)
{
    if (!point->RS_isValid() || point->flags & TAG_KEEPS_BASE_TRANSFORM)
        return;

    point->old_base_transform = point->base_transform;
    if (point->RS_isFixed()) {
        point->RS_setTargetPlace(point->RS_getTransform());
    } else if (point->parent) {
        RS_tagPointUpdate(point->parent, seconds, 0);
        point->RS_setTargetPlace(point->parent->RS_getTransform());
    } else {
        int handle = point->object_handle;

        if (handle != NO_HANDLE) {
        WObject *object = RS_handleResolve(handle);
            int node = point->node;
            const Transform *transform = &object->transform;
            Transform place;

            if (node != -1) {
                RS_modelGetNodeTransform(&place, object->model_handle, transform, node);
            } else {
                place = *transform;
                if (point->flags & TAG_FOLLOWS_MIDDLE) {
                    const Sphere *sphere = object->RS_getSphere();

                    if (sphere)
                        place.position = sphere->center;
                }
            }
            point->RS_setTargetPlace(place);
        }
    }
}

// Works out where a point is now. keeps_old_base: whether old_base_transform gets where its object was before.
void RS_tagPointUpdate(TAGpoint *point, float seconds, int keeps_old_base)
{
    if (!point->RS_isValid())
        return;
    if (point->RS_isFixed()) {
        point->RS_updateVelocity(seconds);
        return;
    }
    RS_tagPointUpdateBase(point, seconds); // sets base_transform
    if (keeps_old_base)
        point->old_base_transform = point->base_transform;

    Transform result;
    Matrix34 matrix;

    point->RS_calcOffset(&result);
    point->unk_20(seconds, &result);
    Mtx43ToMtxScaled(&point->base_transform, matrix);
    if (point->flags & TAG_MOVES_OFFSET_ONLY)
        result.position.RS_add(point->base_transform.position);
    else
        RS_transformApplyMtx(&result, matrix, 0);
    RS_transformStraighten(&result);
    if (point->flags & TAG_HAS_WORLD_OFFSET)
        result.position.RS_add(point->world_offset);
    point->unk_28(&result, seconds);
    point->old_transform = point->RS_getTransform();
    point->RS_setTransform(result);
    point->RS_updateVelocity(seconds);
}

void TAGpoint::unk_20(float seconds, Transform *result)
{
}

void TAGpoint::unk_28(Transform *result, float seconds)
{
}

TAGpoint::TAGpoint()
{
    parent = 0;
    RS_tagPointReset(this);
}

// Destructor of a point on an object: also deletes the point that it is attached to, if that belongs to it.
TAGpoint::~TAGpoint()
{
    if (parent && is_parent_owned)
        delete parent;
}

// Whether a point that is attached to an object still has it. A point without an object is always valid, one that is attached to
// another point is as valid as that one.
int RS_tagPointIsValid(TAGpoint *point)
{
    if (point->parent)
        return RS_tagPointIsValid(point->parent) != 0;
    if (point->object_handle != NO_HANDLE && !RS_handleResolve(point->object_handle))
        return 0;
    return 1;
}

// Puts a point at a place at once. It is not attached to anything then.
void RS_tagPointSetTransform(TAGpoint *part, Transform *transform)
{
    RS_tagPointReset(part);
    part->transform = *transform;
    part->old_transform = *transform;
    part->flags |= TAG_IS_FIXED;
}

// Attaches a point to an object, at an offset from it.
void TAGpoint::RS_setTarget(int target, int new_node, const Vec3 &new_offset)
{
    RS_tagPointReset(this);
    object_handle = target;
    node = new_node;
    offset.position = new_offset;
    flags &= ~TAG_HAS_OFFSET_TRANSFORM;
    flags |= TAG_HAS_OFFSET_POSITION;
    usual_offset.position = new_offset;
    RS_tagPointUpdate(this, 0.0f, 1);
}

// Attaches a point to an object, at an offset from it that also turns it.
void TAGpoint::RS_setTargetTransform(int target, int new_node, const Transform &new_offset)
{
    RS_tagPointReset(this);
    object_handle = target;
    node = new_node;
    offset = new_offset;
    flags &= ~TAG_HAS_OFFSET_POSITION;
    flags |= TAG_HAS_OFFSET_TRANSFORM;
    usual_offset = new_offset;
    RS_tagPointUpdate(this, 0.0f, 1);
}
