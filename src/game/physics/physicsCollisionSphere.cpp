// The class PHYSICScollisionSphere.

class type_info;
#pragma implementation "PHYSICScollisionSphere"

#include "math_asm.h"
#include "models/model.h"
#include "physics/physics.h"

// Whether a point is inside the sphere, and if so which way is out and how far. always_sets: sets collision also if the point is outside.
int PHYSICScollisionSphere::RS_pointIntersects(const Vec3 &point, PHYSICScollision &collision, int always_sets) const
{
    Vec3 normal;
    normal.RS_setDifference(point, RS_getPosition());
    // A point less than 0.95 above or below the center is measured and pushed out only sideways. Any other point keeps its height, however far to the
    // side it is. BUG: normal is not 1 long yet, so 0.95 is a height in the world and not a part of the radius.
    if (RS_abs(normal.u.values[1]) < 0.95f)
        normal.u.values[1] = 0.0f;

    if (RS_isNear(normal, zero_vector)) {
        collision.normal = z_vector;
        collision.depth = 0.0f;
        collision.time = 0.0f;
        collision.index = 0;
        collision.object = this;
        return 1;
    }

    float distance = RS_vec3Normalize(&normal);
    if (distance <= radius) {
        collision.normal = normal;
        collision.depth = radius - distance;
        collision.time = 0.0f;
        collision.index = 0;
        collision.object = this;
        return 1;
    }
    if (always_sets) {
        collision.normal = normal;
        collision.depth = radius - distance;
        if (collision.depth < 0.0f)
            collision.depth = 0.0f;
        collision.time = 0.0f;
        collision.index = 0;
        collision.object = this;
    }
    return 0;
}

// Whether a line that goes towards the sphere runs into it, and if so where. If its start is inside already, that is where.
int PHYSICScollisionSphere::RS_lineIntersects(const Vec3 &start, const Vec3 &line, PHYSICScollision &collision) const
{
    Vec3 difference;
    difference.RS_setDifference(start, RS_getPosition());
    if (difference.RS_dot(line) > 0.0f)
        return 0;
    if (RS_isNear(line, zero_vector) || RS_isNear(difference, zero_vector)) {
        if (0)
            RS_debugPrint("lineIntersects() : p = %f %f %f, v = %f %f %f, pos = %f %f %f\n", start.u.values[0], start.u.values[1], start.u.values[2],
                          line.u.values[0], line.u.values[1], line.u.values[2], position.u.values[0], position.u.values[1], position.u.values[2]);
        return RS_pointIntersects(start, collision, 0);
    }

    float time;
    if (RS_sphereGetHitTime(time, start, line, RS_getPosition(), radius)) {
        time = RS_clamp(time, 0.0f, 1.0f);
        Vec3 point;
        point.RS_setAlong(start, line, time);
        RS_pointIntersects(point, collision, 1);
        collision.time = time;
        return 1;
    }
    return 0;
}

// Looks which particles run into the sphere in this time. Each one that does so earlier than what is in collisions gets a new entry there.
int PHYSICScollisionSphere::RS_findCollisions(float seconds, const PHYSICSlargeVector &inverse_masses, const PHYSICSlargeVector &positions,
                                              const PHYSICSlargeVector &velocities, PHYSICScollision *collisions) const
{
    if (!is_enabled)
        return 0;

    int has_hit = 0;
    for (unsigned int i = 0; i < positions.count; i++) {
        if (inverse_masses[i].u.values[0] == 0.0f)
            continue;
        if (collisions[i].time == 0.0f)
            continue;

        PHYSICScollision collision;
        Vec3 way;
        Vec3 position = positions[i];
        Vec3 velocity = velocities[i];
        way.RS_setScaled(velocity, seconds);
        if (RS_isNear(velocity, zero_vector)) {
            if (0)
                RS_debugPrint("findCollisions() : p = %f %f %f, v = %f %f %f, pos = %f %f %f\n", position.u.values[0], position.u.values[1],
                              position.u.values[2], velocity.u.values[0], velocity.u.values[1], velocity.u.values[2], this->position.u.values[0], this->position.u.values[1], this->position.u.values[2]);
        }

        Vec3 low; // UNUSED: the box is worked out, but nothing looks at it
        Vec3 high;
        Vec3 end;
        end.RS_setSum(position, way);
        RS_boxAround(low, high, position, end);
        if (RS_lineIntersects(position, way, collision)) {
            if (collision.time < collisions[i].time) {
                collision.index = i;
                collisions[i] = collision;
            }
            has_hit = 1;
        }
    }
    return has_hit;
}

// Lets the sphere push away the connections between particles that would go through it, by what it does to the particles at both ends. Returns
// whether there were any.
int PHYSICScollisionSphere::RS_collideEdges(float seconds, const Array<PHYSICSedge> &edges, const PHYSICSlargeVector &inverse_masses,
                                              const PHYSICSlargeVector &positions, PHYSICSlargeVector &velocities) const
{
    if (!is_enabled)
        return 0;

    int has_hit = 0;
    for (unsigned int i = 0; i < edges.RS_getCount(); i++) {
        unsigned int a = edges.RS_get(i).particle_a;
        unsigned int b = edges.RS_get(i).particle_b;
        if (inverse_masses[a].u.values[0] == 0.0f)
            continue;
        if (inverse_masses[b].u.values[0] == 0.0f)
            continue;

        Vec3 from = positions[a];
        Vec3 to = positions[b];
        Vec3 way;
        way.RS_setDifference(to, from);

        Vec3 low;
        Vec3 high;
        PHYSICScollision collision;
        Vec3 end;
        end.RS_setSum(from, way);
        RS_boxAround(low, high, from, end);
        if (!RS_boxIntersects(low, high))
            continue;

        if (!RS_lineIntersects(from, way, collision)) { // then where it will be
            from.RS_addScaled(velocities[a], seconds);
            to.RS_addScaled(velocities[b], seconds);
            way.RS_setDifference(to, from);
            end.RS_setSum(from, way);
            RS_boxAround(low, high, from, end);
            if (!RS_boxIntersects(low, high))
                continue;
            if (!RS_lineIntersects(from, way, collision))
                continue;
        }

        has_hit = 1;
        if (inverse_masses[a].u.values[0] != 0.0f)
            velocities[a].RS_addScaled(collision.normal, collision.depth + 1.0f);
        if (inverse_masses[b].u.values[0] != 0.0f)
            velocities[b].RS_addScaled(collision.normal, collision.depth + 1.0f);
    }
    return has_hit;
}

// Pushes the points of a particle system out of a collision sphere. Points without inverse mass stay.
int PHYSICScollisionSphere::RS_pushOut(float strength, const PHYSICSlargeVector &inverse_masses, PHYSICSlargeVector &points)
{
    if (!is_enabled)
        return 0;

    int has_moved = 0;
    float range = radius * 0.01f + 0.01f;
    float distance = 0.0f;
    float fraction = 1.0f;

    for (unsigned int i = 0; i < points.count; i++) {
        if (inverse_masses[i].u.values[0] == 0.0f)
            continue;

        PHYSICScollision collision;
        Vec3 point = points[i];

        if (RS_pointIntersects(point, collision, 0) && collision.depth > 0.01f) {
            distance = collision.depth;
            if (!RS_isNearZero(range)) {
                fraction = RS_clamp((collision.depth - 0.01f) / range, 0.0f, 1.0f);
                fraction *= fraction;
                distance *= fraction;
            }
            float push = distance * 4.0f;
            distance = push * strength;
            point.RS_addScaled(collision.normal, distance);
            points[i] = point;
            has_moved = 1;
        }
    }
    return has_moved;
}

PHYSICScollisionSphere::PHYSICScollisionSphere()
{
    position.RS_set(0.0f, 0.0f, 0.0f);
    Vec3 zero;
    zero.RS_set(0.0f, 0.0f, 0.0f);
    velocity = zero;
    radius = 1.0f;
}

PHYSICScollisionSphere::~PHYSICScollisionSphere()
{
}

// Whether a point is inside the sphere, or at most this far outside.
int PHYSICScollisionSphere::RS_isPointNear(const Vec3 &point, float margin) const
{
    if (!is_enabled)
        return 0;

    Vec3 difference;
    difference.RS_setDifference(point, RS_getPosition());
    return RS_vec3Length(&difference) <= margin + radius;
}

// Whether another box touches the one around the sphere. Without a box, it could.
int PHYSICScollisionSphere::RS_boxIntersects(const Vec3 &low, const Vec3 &high) const
{
    if (!is_enabled)
        return 0;
    if (!has_box)
        return 1;
    if (box_high.u.values[0] < low.u.values[0] || box_low.u.values[0] > high.u.values[0])
        return 0;
    if (box_high.u.values[1] < low.u.values[1] || box_low.u.values[1] > high.u.values[1])
        return 0;
    if (box_high.u.values[2] < low.u.values[2] || box_low.u.values[2] > high.u.values[2])
        return 0;
    return 1;
}

// Works out the box around the sphere.
void PHYSICScollisionSphere::RS_updateBox(float seconds)
{
    Vec3 half_size;
    half_size.RS_set(radius, radius, radius);
    box_low.RS_setDifference(RS_getPosition(), half_size);
    box_high.RS_setSum(RS_getPosition(), half_size);
    has_box = 1;
}

// Moves the sphere.
void PHYSICScollisionSphere::RS_move(const Vec3 &distance)
{
    RS_getPosition().RS_setSum(RS_getPosition(), distance);
}

void PHYSICScollisionSphere::RS_rotate(const Quaternion &rotation)
{
}

void PHYSICScollisionSphere::RS_draw(float seconds)
{
}
