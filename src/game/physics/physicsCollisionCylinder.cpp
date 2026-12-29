// The class PHYSICScollisionCylinder.

class type_info;
#pragma implementation "PHYSICScollisionCylinder"

#include "math_asm.h"
#include "physics/physics.h"
#include "system/array.h"
#include "system/array_code.h"

#define BOX_ENDLESS 1e37f

// Constructor of a cylinder that particles collide with. It stands upright at first.
PHYSICScollisionCylinder::PHYSICScollisionCylinder()
{
    Vec3 vector;
    vector.RS_set(0.0f, 0.0f, 0.0f);
    position.RS_set(0.0f, 0.0f, 0.0f);
    velocity = vector;
    radius = 1.0f;
    vector.u.values[1] = 1.0f;
    axis = vector;
}

// Works out the box around the cylinder, if it stands along one of the axes of the world. Else the box is as large as the world.
void PHYSICScollisionCylinder::RS_updateBox(float seconds)
{
    const Vec3 &direction = axis;

    has_box = 0;
    if (RS_abs(direction.u.values[0]) == 1.0f) {
        has_box = 1;
        box_low.u.values[0] = -BOX_ENDLESS;
        box_high.u.values[0] = BOX_ENDLESS;
        box_low.u.values[1] = RS_getPosition().u.values[1] - radius;
        box_high.u.values[1] = RS_getPosition().u.values[1] + radius;
        box_low.u.values[2] = RS_getPosition().u.values[2] - radius;
        box_high.u.values[2] = RS_getPosition().u.values[2] + radius;
    } else if (RS_abs(direction.u.values[1]) == 1.0f) {
        has_box = 1;
        box_low.u.values[1] = -BOX_ENDLESS;
        box_high.u.values[1] = BOX_ENDLESS;
        box_low.u.values[0] = RS_getPosition().u.values[0] - radius;
        box_high.u.values[0] = RS_getPosition().u.values[0] + radius;
        box_low.u.values[2] = RS_getPosition().u.values[2] - radius;
        box_high.u.values[2] = RS_getPosition().u.values[2] + radius;
    } else if (RS_abs(direction.u.values[2]) == 1.0f) {
        has_box = 1;
        box_low.u.values[2] = -BOX_ENDLESS;
        box_high.u.values[2] = BOX_ENDLESS;
        box_low.u.values[0] = RS_getPosition().u.values[0] - radius;
        box_high.u.values[0] = RS_getPosition().u.values[0] + radius;
        box_low.u.values[1] = RS_getPosition().u.values[1] - radius;
        box_high.u.values[1] = RS_getPosition().u.values[1] + radius;
    } else {
        box_low.u.values[0] = box_low.u.values[1] = box_low.u.values[2] = -BOX_ENDLESS;
        box_high.u.values[0] = box_high.u.values[1] = box_high.u.values[2] = BOX_ENDLESS;
    }
}

// Whether a point is inside the cylinder, and if so which way is out and how far. always_sets: sets collision also if the point is outside.
int PHYSICScollisionCylinder::RS_pointIntersects(const Vec3 &point, PHYSICScollision &collision, int always_sets) const
{
    float along;
    float distance = RS_physicsDistanceToLine(point, RS_getPosition(), axis, &along);
    if (distance <= radius) {
        Vec3 normal;
        normal.RS_setAlong(RS_getPosition(), axis, along);
        normal.RS_setDifference(point, normal);
        RS_vec3Normalize(&normal);
        collision.normal = normal;
        collision.depth = radius - distance;
        collision.time = 0.0f;
        collision.index = 0;
        collision.object = this;
        return 1;
    }
    if (always_sets) {
        Vec3 normal;
        normal.RS_setAlong(RS_getPosition(), axis, along);
        normal.RS_setDifference(point, normal);
        RS_vec3Normalize(&normal);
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

// Whether a line runs into the cylinder, and if so where. If its start is inside already, that is where.
int PHYSICScollisionCylinder::RS_lineIntersects(const Vec3 &start, const Vec3 &line, PHYSICScollision &collision) const
{
    if (!is_enabled)
        return 0;
    if (RS_pointIntersects(start, collision, 0))
        return 1;
    if (RS_isZero(line))
        return 0;

    Vec3 difference;
    Vec3 normal;
    Vec3 way_out;
    Vec3 cross;
    float distance;
    float way;
    int is_hit = 0;
    Vec3 direction;
    difference.RS_setDifference(start, RS_getPosition());
    direction = line;
    float line_length = RS_vec3Normalize(&direction);
    RS_vec3Cross(&normal, &direction, &axis);
    float length = RS_vec3Length(&normal);

    if (length == 0.0f) { // the line runs along the cylinder
        distance = difference.RS_dot(axis);
        way_out.RS_setBehind(difference, axis, distance);
        distance = RS_vec3Normalize(&way_out);
        if (distance > radius)
            return 0;
        collision.object = this;
        collision.depth = radius - distance;
        collision.normal = way_out;
        collision.index = 0;
        collision.time = 0.0f;
        return 1;
    }

    RS_vec3Normalize(&normal);
    distance = RS_abs(difference.RS_dot(normal));
    is_hit = distance <= radius;
    if (is_hit) {
        RS_vec3Cross(&cross, &difference, &axis);
        float middle = -cross.RS_dot(normal) / length;
        RS_vec3Cross(&cross, &normal, &axis);
        RS_vec3Normalize(&cross);
        float half = RS_abs(RS_sqrt(radius * radius - distance * distance) / direction.RS_dot(cross));
        way = middle - half;
        if (way <= 0.0f)
            return RS_pointIntersects(start, collision, 0);
        if (way > line_length)
            return 0;

        Vec3 point;
        point.RS_setAlong(start, direction, way);
        RS_pointIntersects(point, collision, 1);
        collision.time = way / line_length;
        return 1;
    }
    return is_hit;
}

// Looks which particles run into the cylinder in this time. Each one that does so earlier than what is in collisions gets a new entry there.
int PHYSICScollisionCylinder::RS_findCollisions(float seconds, const PHYSICSlargeVector &inverse_masses, const PHYSICSlargeVector &positions,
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

        Vec3 low;
        Vec3 high;
        Vec3 end;
        end.RS_setSum(position, way);
        RS_boxAround(low, high, position, end);
        if (RS_boxIntersects(low, high) && RS_lineIntersects(position, way, collision)) {
            if (collision.time < collisions[i].time) {
                collision.index = i;
                collisions[i] = collision;
            }
            has_hit = 1;
        }
    }
    return has_hit;
}

// Lets the cylinder push away the connections between particles that would go through it, by what it does to the particles at both ends. Returns
// whether there were any.
int PHYSICScollisionCylinder::RS_collideEdges(float seconds, const Array<PHYSICSedge> &edges, const PHYSICSlargeVector &inverse_masses,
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
        if (inverse_masses[a].u.values[0] != 0.0f) {
            collision.index = edges.RS_get(i).particle_a;
            RS_physicsBounceParticle(seconds, collision, inverse_masses, positions, velocities);
        }
        if (inverse_masses[b].u.values[0] != 0.0f) {
            collision.index = edges.RS_get(i).particle_b;
            RS_physicsBounceParticle(seconds, collision, inverse_masses, positions, velocities);
        }
    }
    return has_hit;
}

// Where a line goes into the cylinder and out of it, as times its direction, if it goes towards the middle.
int PHYSICScollisionCylinder::RS_findLineTimes(const Vec3 &start, const Vec3 &direction, float &enter_time, float &leave_time) const
{
    if (!is_enabled)
        return 0;

    const float never_out = 1e37f; // for a line along the cylinder
    const float never_in = -1e37f;
    Vec3 difference;
    difference.u.values[0] = start.u.values[0] - RS_getPosition().u.values[0];
    difference.u.values[1] = start.u.values[1] - RS_getPosition().u.values[1];
    difference.u.values[2] = start.u.values[2] - RS_getPosition().u.values[2];
    if (difference.RS_dot(direction) > 0.0f)
        return 0;

    Vec3 normal;
    Vec3 way_out;
    Vec3 cross;
    float distance;
    RS_vec3Cross(&normal, &direction, &axis);
    float length = RS_vec3Length(&normal);
    if (length == 0.0f) {
        const Vec3 &along = axis;
        distance = difference.RS_dot(axis);
        way_out.u.values[0] = difference.u.values[0] - distance * along.u.values[0];
        way_out.u.values[1] = difference.u.values[1] - distance * along.u.values[1];
        way_out.u.values[2] = difference.u.values[2] - distance * along.u.values[2];
        RS_vec3Length(&way_out); // UNUSED: nothing looks at the result
        enter_time = never_in; // whether the line is inside is not tested
        leave_time = never_out;
        return 0;
    }

    RS_vec3Normalize(&normal);
    distance = RS_abs(difference.RS_dot(normal));
    int is_hit = distance <= radius;
    if (is_hit) {
        RS_vec3Cross(&cross, &difference, &axis);
        float middle = -cross.RS_dot(normal) / length;
        RS_vec3Cross(&cross, &normal, &axis);
        RS_vec3Normalize(&cross);
        float half = RS_abs(RS_sqrt(radius * radius - distance * distance) / direction.RS_dot(cross));
        enter_time = middle - half;
        leave_time = middle + half;
    }
    return is_hit;
}

// Pushes the points of a particle system out of a collision cylinder. Points without inverse mass stay.
int PHYSICScollisionCylinder::RS_pushOut(float strength, const PHYSICSlargeVector &inverse_masses, PHYSICSlargeVector &points)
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

PHYSICScollisionCylinder::~PHYSICScollisionCylinder()
{
}

// Whether a point is inside the cylinder, or at most this far outside.
int PHYSICScollisionCylinder::RS_isPointNear(const Vec3 &point, float margin) const
{
    if (!is_enabled)
        return 0;
    return RS_physicsDistanceToLine(point, RS_getPosition(), axis, 0) <= margin + radius;
}

// Whether another box touches the one around the cylinder. Without a box, it could.
int PHYSICScollisionCylinder::RS_boxIntersects(const Vec3 &low, const Vec3 &high) const
{
    if (!is_enabled)
        return 0;
    if (has_box)
        return RS_boxesTouch(low, high, box_low, box_high);
    return 1;
}

// Moves the cylinder.
void PHYSICScollisionCylinder::RS_move(const Vec3 &distance)
{
    RS_getPosition().RS_setSum(RS_getPosition(), distance);
}

void PHYSICScollisionCylinder::RS_rotate(const Quaternion &rotation)
{
}

void PHYSICScollisionCylinder::RS_draw(float seconds)
{
}
