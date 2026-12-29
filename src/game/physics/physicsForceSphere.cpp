// The class PHYSICSforceSphere.

class type_info;
#pragma implementation "PHYSICSforceSphere"

#include "math_asm.h"
#include "physics/physics.h"

// Pushes every particle within the radius away from the center, less the further away it is.
void PHYSICSforceSphere::RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions,
                                  const PHYSICSlargeVector &velocities, const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const
{
    for (unsigned int i = 0; i < other_forces.count; i++) {
        Vec3 direction;
        float distance = RS_distance(RS_getCenter(), positions[i]);
        float amount = 1.0f - RS_clamp(distance / radius, 0.0f, 1.0f);
        if (amount != 0.0f) {
            direction.RS_setDifference(positions[i], RS_getCenter());
            float force = strength * amount;
            RS_vec3Normalize(&direction);
            direction.RS_scale(force);
            other_forces[i].u.values[0] += direction.u.values[0] * masses[i].u.values[0];
            other_forces[i].u.values[1] += direction.u.values[1] * masses[i].u.values[1];
            other_forces[i].u.values[2] += direction.u.values[2] * masses[i].u.values[2];
        }
    }
}

PHYSICSforceSphere::~PHYSICSforceSphere()
{
}
