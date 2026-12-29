// The class PHYSICSforceSpring.

class type_info;
#pragma implementation "PHYSICSforceSpring"

#include "math_asm.h"
#include "models/model.h"
#include "physics/physics.h"

// Adds how the forces on the two particles of the spring depend on their places.
void PHYSICSforceSpring::RS_addToMatrix(PHYSICSsymmetricMatrix &matrix) const
{
    matrix.RS_get(RS_getParticle(0), RS_getParticle(1)) += stiffness;
    matrix.RS_get(RS_getParticle(0), RS_getParticle(0)) -= stiffness;
    matrix.RS_get(RS_getParticle(1), RS_getParticle(1)) -= stiffness;
}

// Pulls the two particles together if the spring is too long, pushes them apart if it is too short, and slows them down against each other.
void PHYSICSforceSpring::RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions,
                                  const PHYSICSlargeVector &velocities, const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const
{
    if (masses[RS_getParticle(0)].u.values[0] == 0.0f && masses[RS_getParticle(1)].u.values[0] == 0.0f)
        return;
    if (!is_enabled)
        return;

    Vec3 a = positions[RS_getParticle(0)];
    Vec3 b = positions[RS_getParticle(1)];
    Vec3 way;
    way.RS_setDifference(b, a);
    if (damps_along == 1) {
        float length = RS_vec3Length(&way);
        float stretch = length - rest_length;
        if (RS_abs(length) < 0.00001f) {
            RS_debugPrint("PHYSICSforceSpring::apply() : len ~= 0 !! (%d, %d)\n", RS_getParticle(0), RS_getParticle(1));
            return;
        }

        Vec3 directions[2];
        float scale = 1.0f / length;
        directions[0].RS_setScaled(way, -scale);
        directions[1].RS_setScaled(way, scale);
        float speed = directions[0].RS_dot(velocities[RS_getParticle(0)]) + directions[1].RS_dot(velocities[RS_getParticle(1)]);

        Vec3 force;
        force.u.values[0] = -stiffness * directions[0].u.values[0] * stretch - damping * directions[0].u.values[0] * speed;
        force.u.values[1] = -stiffness * directions[0].u.values[1] * stretch - damping * directions[0].u.values[1] * speed;
        force.u.values[2] = -stiffness * directions[0].u.values[2] * stretch - damping * directions[0].u.values[2] * speed;
        spring_forces[RS_getParticle(0)].RS_add(force);
        force.u.values[0] = -stiffness * directions[1].u.values[0] * stretch - damping * directions[1].u.values[0] * speed;
        force.u.values[1] = -stiffness * directions[1].u.values[1] * stretch - damping * directions[1].u.values[1] * speed;
        force.u.values[2] = -stiffness * directions[1].u.values[2] * stretch - damping * directions[1].u.values[2] * speed;
        spring_forces[RS_getParticle(1)].RS_add(force);
    } else {
        float length = RS_vec3Normalize(&way);
        if (RS_abs(length) < 0.00001f) {
            RS_debugPrint("PHYSICSforceSpring::apply() : len ~= 0 !! (%d, %d)\n", RS_getParticle(0), RS_getParticle(1));
            return;
        }

        Vec3 force;
        force.RS_setScaled(way, stiffness * (length - rest_length));
        spring_forces[RS_getParticle(0)].RS_add(force);
        spring_forces[RS_getParticle(1)].RS_subtract(force);
        const Vec3 &va = velocities[RS_getParticle(0)];
        const Vec3 &vb = velocities[RS_getParticle(1)];
        force.RS_setDifference(vb, va);
        force.RS_scale(damping);
        spring_forces[RS_getParticle(0)].RS_add(force);
        spring_forces[RS_getParticle(1)].RS_subtract(force);
    }
}

// Only the first number of a particle's vector is used here. 0: the particle cannot move.
inline float RS_getInverseMass(const PHYSICSlargeVector &inverse_masses, unsigned int particle)
{
    return inverse_masses[particle].u.values[0];
}

// Keeps a spring from getting longer than its longest length: brings its two particles closer together, or takes away what leads them further
// apart from their velocities. If one particle cannot move, the other one goes all the way instead of half. Returns whether something changed.
int PHYSICSforceSpring::RS_constrain(int keeps_positions, const PHYSICSlargeVector &inverse_masses, PHYSICSlargeVector &positions,
                                     PHYSICSlargeVector &velocities) const
{
    if (!is_enabled || !constrains)
        return 0;
    if (RS_getInverseMass(inverse_masses, RS_getParticle(0)) == 0.0f && RS_getInverseMass(inverse_masses, RS_getParticle(1)) == 0.0f)
        return 0;

    int has_changed = 0;
    Vec3 &a = positions[RS_getParticle(0)];
    Vec3 &b = positions[RS_getParticle(1)];
    Vec3 way;
    way.RS_setDifference(a, b);
    float length = RS_vec3Length(&way);
    if (length > max_length) {
        if (!keeps_positions) {
            float half = length - max_length;
            half *= 0.5f;
            Vec3 correction = way;
            RS_vec3Normalize(&correction);
            correction.RS_scaleBy(half);
            if (RS_getInverseMass(inverse_masses, RS_getParticle(0)) != 0.0f) {
                if (RS_getInverseMass(inverse_masses, RS_getParticle(1)) != 0.0f) {
                    a.RS_subtract(correction);
                    b.RS_add(correction);
                } else {
                    a.RS_subtractScaled(correction, 2.0f);
                }
                has_changed = 1;
            } else if (RS_getInverseMass(inverse_masses, RS_getParticle(1)) != 0.0f) {
                b.RS_setAlong(b, correction, 2.0f);
                has_changed = 1;
            }
        } else {
            Vec3 opposite;
            opposite.RS_setScaled(way, -1.0f);
            Vec3 direction = opposite; // from the first one to the second
            Vec3 part;
            RS_vec3Normalize(&direction);
            Vec3 &velocity_a = velocities[RS_getParticle(0)];
            Vec3 &velocity_b = velocities[RS_getParticle(1)];
            float speed; // along the spring
            if (RS_getInverseMass(inverse_masses, RS_getParticle(0)) != 0.0f) {
                speed = direction.RS_dot(velocity_a);
                if (speed < 0.0f) {
                    part.RS_setScaled(direction, speed);
                    velocity_a.RS_subtract(part);
                    has_changed = 1;
                }
            }
            if (RS_getInverseMass(inverse_masses, RS_getParticle(1)) != 0.0f) {
                speed = direction.RS_dot(velocity_b);
                if (speed > 0.0f) {
                    part.RS_setScaled(direction, speed);
                    velocity_b.RS_subtract(part);
                    has_changed = 1;
                }
            }
        }
    }
    return has_changed;
}

// How much longer the spring is than its rest length, as a part of that, if its particles are at a and b.
float PHYSICSforceSpring::RS_getStretch(const Vec3 &a, const Vec3 &b) const
{
    Vec3 way;
    way.RS_setDifference(a, b);
    if (RS_isNear(way, zero_vector) || fn_8003E6EC(rest_length, 0.0f, 0.000001f))
        return 0.0f;
    return (RS_vec3Length(&way) - rest_length) / rest_length;
}

// Draws nothing, it only works out the way from one particle to the other.
void PHYSICSforceSpring::RS_draw(float seconds, const PHYSICSlargeVector &positions) const
{
    if (!is_enabled)
        return;
    if (!is_drawn)
        return;
    const Vec3 &a = positions[particles[0]];
    const Vec3 &b = positions[particles[1]];
    Vec3 way;
    way.RS_setDifference(b, a);
}

PHYSICSforceSpring::PHYSICSforceSpring()
{
    stiffness = 100.0f;
    damping = 10.0f;
    rest_length = 1.0f;
    max_length = 1.05f;
    constrains = 0;
    particles[0] = 0;
    particles[1] = 0;
    kind = 0;
    damps_along = 1;
}

PHYSICSforceSpring::~PHYSICSforceSpring()
{
}
