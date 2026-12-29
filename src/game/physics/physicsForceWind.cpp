// The class PHYSICSforceWind.

class type_info;
#pragma implementation "PHYSICSforceWind"

#include "globals.h"
#include "physics/physics.h"

// The wind takes every particle along. If the system has normals, it blows against the surface instead, in gusts, the more the surface faces it.
void PHYSICSforceWind::RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions,
                                const PHYSICSlargeVector &velocities, const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const
{
    if (!is_enabled)
        return;
    float strength = this->strength;
    if (strength == 0.0f)
        return;
    if (RS_isNear(velocity, zero_vector))
        return;

    for (unsigned int i = 0; i < other_forces.count; i++) {
        Vec3 force;
        if (!normals) {
            force.RS_setDifference(velocity, velocities[i]);
            force.RS_scale(strength);
        } else if (!RS_isNear(velocity, zero_vector)) { // always true after the test above
            force.RS_setScaled((*normals)[i], strength * RS_vec3Length(&velocity) * velocity.RS_dot((*normals)[i]) * RS_randRange(0.0f, 1000.0f));
        }
        other_forces[i].RS_add(force);
    }
}

PHYSICSforceWind::PHYSICSforceWind(const Vec3 &velocity, float strength)
{
    this->velocity = velocity;
    this->strength = strength;
    constrains = 0;
}

PHYSICSforceWind::~PHYSICSforceWind()
{
}
