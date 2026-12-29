#ifndef TAG_POINT_H
#define TAG_POINT_H

#include "objects/object_table.h"
#include "math/vector.h"

struct TAGpoint;

extern "C" {

int RS_tagPointIsValid(TAGpoint *point); // whether the object it is attached to still exists
void RS_tagPointSetTransform(TAGpoint *part, Transform *transform); // puts it at a place at once
void RS_tagPointReset(TAGpoint *point); // resets it; deletes its parent if it owns that
void RS_tagPointUpdate(TAGpoint *part, float seconds, int keeps_old_base); // works out the transform again
void RS_tagPointApplyOffsetPosition(TAGpoint *point, Transform *result, const Vec3 *offset); // these two move result by an offset of the point
void RS_tagPointApplyOffset(TAGpoint *point, Transform *result, const Transform *offset);
void RS_tagPointUpdateBase(TAGpoint *point, float seconds); // finds out where what it is attached to is now, for base_transform

}

// Bits of TAGpoint::flags.
enum {
    TAG_NEEDS_UPDATE = 1, // its transform must be worked out again before it is used
    TAG_HAS_OFFSET_POSITION = 2, // of its offset only the position counts
    TAG_HAS_ANGLES = 4,
    TAG_FOLLOWS_MIDDLE = 8, // of the sphere around its object, instead of its position
    TAG_HAS_OFFSET_TRANSFORM = 0x10, // all of its offset counts
    TAG_MOVES_OFFSET_ONLY = 0x20, // its offset is only added: it does not turn with what it is attached to
    TAG_IS_FIXED = 0x40, // it stays where it was put
    TAG_CENTERS_OFFSET = 0x80, // offset_centering takes x and y out of its offset
    TAG_KEEPS_BASE_TRANSFORM = 0x200, // RS_tagPointUpdateBase leaves base_transform as it is
                              // while it works with a base_transform of its own
    TAG_HAS_WORLD_OFFSET = 0x400 // world_offset is added at the end
};

// Follows a target at an offset.
struct TAGpoint {
    enum {
        FLAG_HAS_ANGLES = 4, // offset_angles is used
        FLAG_HAS_MATRIX = 0x100 // offset_matrix is used
    };

    int flags; // TAG_...
    Transform transform;
    Transform old_transform; // the transform before the last change
    Transform base_transform; // of what it is attached to
    Transform old_base_transform; // the same before the last change
    int object_handle; // the object it is attached to, or -1
    int node; // the part of the object that it is attached to, or -1
    Transform offset; // from what it is attached to
    Transform usual_offset; // the same at first
    Transform unk_1a4;
    Matrix34 offset_matrix; // turns what is attached; only used with FLAG_HAS_MATRIX
    Vec3 offset_angles; // only used with FLAG_HAS_ANGLES
    float offset_angles_distance;
    TAGpoint *parent; // the point it is attached to instead, or 0
    int is_parent_owned; // it deletes parent
    float offset_centering;
    Vec3 world_offset; // this is added to its place, see TAG_HAS_WORLD_OFFSET

    TAGpoint() NAMED(TAGpoint__ctor);
    TAGpoint(const TAGpoint &other) NAMED(TAGpoint__ctor2);
    virtual ~TAGpoint();
    // Three steps of RS_tagPointUpdate, which gives them the new transform before it is ready, and one after the last of them.
    virtual void RS_calcOffset(Transform *result) NAMED(TAGpoint__RS_calcOffset);
    virtual void RS_updateVelocity(float seconds) NAMED(TAGpoint__RS_updateVelocity); // works out how fast it moves
    virtual void unk_20(float seconds, Transform *result);
    virtual void unk_28(Transform *result, float seconds);

    // Both attach it to an object.
    void RS_setTarget(int target, int new_node, const Vec3 &new_offset) NAMED(TAGpoint__RS_setTarget);
    void RS_setTargetTransform(int target, int new_node, const Transform &new_offset) NAMED(TAGpoint__RS_setTargetTransform);

    // Whether the object that it is attached to still exists.
    int RS_isValid()
    {
        if (parent ? !RS_tagPointIsValid(parent) : object_handle != NO_HANDLE && !RS_handleResolve(object_handle))
            return 0;
        return 1;
    }
    int RS_isFixed() const { return flags & TAG_IS_FIXED; }
    void RS_setTransform(const Transform &new_transform) { transform = new_transform; }
    void RS_setTargetPlace(const Transform &place) { base_transform = place; }
    void RS_setVelocity(const Vec3 &velocity, float speed)
    {
        transform.velocity = velocity;
        transform.speed = speed;
    }
    void RS_copy(const TAGpoint &other) { *this = other; }
    // These change only how far away it is from what it follows.
    void RS_setOffset(const Vec3 &new_offset)
    {
        offset.position = new_offset;
        flags &= ~TAG_HAS_OFFSET_TRANSFORM;
        flags |= TAG_HAS_OFFSET_POSITION;
    }
    void RS_setWorldOffset(const Vec3 &new_offset) // the same, but in the axes of the level
    {
        world_offset = new_offset;
        flags |= TAG_HAS_WORLD_OFFSET;
    }
    void RS_setLastOffset(const Vec3 &new_offset) { usual_offset.position = new_offset; }
    void RS_setAngles(const Vec3 &new_angles)
    {
        offset_angles = new_angles;
        flags |= FLAG_HAS_ANGLES;
    }

    int RS_getTarget() const { return object_handle; }
    int RS_getTargetNode() const { return node; }

    const Transform &RS_getTransform()
    {
        if (flags & TAG_NEEDS_UPDATE)
            RS_tagPointUpdate(this, 0.0f, 0);
        return transform;
    }
};

#endif
