// The class PHYSICScollisionObject.

class type_info;
#pragma implementation "PHYSICScollisionObject"

#include "math_asm.h"
#include "physics/physics.h"

// Lets a particle bounce off what it has run into, and slows it down along the surface. Returns whether it was on its way into the object.
int RS_physicsBounceParticle(float seconds, const PHYSICScollision &collision, const PHYSICSlargeVector &inverse_masses,
                             const PHYSICSlargeVector &positions, PHYSICSlargeVector &velocities)
{
    int has_changed = 0;
    Vec3 normal = collision.normal;
    Vec3 object_velocity = collision.object->RS_getVelocity(); // UNUSED
    Vec3 velocity = velocities[collision.index];
    Vec3 relative = velocity;

    float speed = normal.RS_dot(relative);
    if (speed < 0.0001f) {
        float impulse = -speed * (collision.object->bounce + 1.0f);
        float inverse_mass = inverse_masses[collision.index].u.values[0];
        if (inverse_mass > 0.0f)
            impulse /= inverse_mass;
        velocity.RS_addScaled(normal, impulse * inverse_mass);

        if (collision.object->friction != 0.0f && !RS_isNear(relative, zero_vector)
            && !fn_8003E6EC(RS_abs(relative.RS_dot(normal)), 1.0f, 0.000001f)) {
            Vec3 slide;
            Vec3 along;
            RS_vec3Cross(&along, &normal, &relative);
            RS_vec3Cross(&along, &along, &normal);
            RS_vec3Normalize(&along);
            slide.RS_setScaled(along, impulse * collision.object->friction * inverse_mass);
            velocity.RS_add(slide);
        }
        velocities[collision.index] = velocity;
        has_changed = 1;
    }
    return has_changed;
}

// How far a point is from a line that goes from start to start + direction. along: gets where on the line the nearest place is, from 0 to 1,
// unless it is 0.
float RS_physicsDistanceToSegment(const Vec3 &point, const Vec3 &start, const Vec3 &direction, float *along)
{
    Vec3 difference;
    difference.RS_setDifference(point, start);
    float position = difference.RS_dot(direction);
    if (position <= 0.0f) {
        position = 0.0f;
    } else {
        float length_squared = direction.RS_lengthSquared();
        if (position >= length_squared) {
            position = 1.0f;
            difference.RS_setDifference(difference, direction);
        } else {
            position /= length_squared;
            difference.RS_setBehind(difference, direction, position);
        }
    }
    if (along)
        *along = position;
    return RS_vec3Length(&difference);
}

// Where the object is: a cylinder and a plane go on from there without an end.
const Vec3 &PHYSICScollisionObject::RS_getPosition() const
{
    return position;
}

// Where the object is, to change it.
Vec3 &PHYSICScollisionObject::RS_getPosition()
{
    return position;
}

// Puts the object somewhere else.
void PHYSICScollisionObject::RS_setPosition(const Vec3 &new_position)
{
    position = new_position;
}

// How fast the object moves.
const Vec3 &PHYSICScollisionObject::RS_getVelocity() const
{
    return velocity;
}

// Sets how fast the object moves.
void PHYSICScollisionObject::RS_setVelocity(const Vec3 &new_velocity)
{
    velocity = new_velocity;
}

PHYSICScollisionObject::PHYSICScollisionObject()
{
    bounce = 0.0f;
    is_enabled = 1;
    unk_44 = 0;
    unk_48 = 0;
    friction = -0.001f;
    unk_40 = 1;
    unk_4c = 0;
    velocity.RS_clear();
    position.RS_clear();
}

PHYSICScollisionObject::~PHYSICScollisionObject()
{
}

// Whether it is inside, or at most this far outside. Nothing here: the classes that need it have their own.
int PHYSICScollisionObject::RS_isPointNear(const Vec3 &point, float margin) const
{
    return 0;
}

// Whether another box touches the box around the object. Nothing here: the classes that need it have their own.
int PHYSICScollisionObject::RS_boxIntersects(const Vec3 &low, const Vec3 &high) const
{
    return 0;
}

void PHYSICScollisionObject::RS_updateBox(float seconds)
{
}

int PHYSICScollisionObject::RS_pointIntersects(const Vec3 &point, PHYSICScollision &collision, int always_sets) const
{
    return 0;
}

int PHYSICScollisionObject::RS_lineIntersects(const Vec3 &start, const Vec3 &line, PHYSICScollision &collision) const
{
    return 0;
}

int PHYSICScollisionObject::obj_unk_48() const
{
    return 0;
}

int PHYSICScollisionObject::RS_pushOut(float strength, const PHYSICSlargeVector &inverse_masses, PHYSICSlargeVector &points)
{
    return 0;
}

int PHYSICScollisionObject::RS_findCollisions(float seconds, const PHYSICSlargeVector &inverse_masses, const PHYSICSlargeVector &positions,
                                              const PHYSICSlargeVector &velocities, PHYSICScollision *collisions) const
{
    return 0;
}

int PHYSICScollisionObject::RS_collideEdges(float seconds, const Array<PHYSICSedge> &edges, const PHYSICSlargeVector &inverse_masses,
                                            const PHYSICSlargeVector &positions, PHYSICSlargeVector &velocities) const
{
    return 0;
}

int PHYSICScollisionObject::RS_findLineTimes(const Vec3 &start, const Vec3 &direction, float &enter_time, float &leave_time) const
{
    return 0;
}

// How far a point is from a line without ends. along: gets where on the line the nearest place is, as times its direction, unless it is 0.
float RS_physicsDistanceToLine(const Vec3 &point, const Vec3 &start, const Vec3 &direction, float *along)
{
    Vec3 difference;
    difference.RS_setDifference(point, start);
    float length_squared = direction.RS_lengthSquared();
    float position = difference.RS_dot(direction) / length_squared;
    difference.RS_setBehind(difference, direction, position);
    if (along)
        *along = position;
    return RS_vec3Length(&difference);
}

void PHYSICScollisionObject::RS_move(const Vec3 &distance)
{
}

void PHYSICScollisionObject::RS_rotate(const Quaternion &rotation)
{
}

void PHYSICScollisionObject::RS_draw(float seconds)
{
}
