// The class PHYSICSforceGravity.

class type_info;
#pragma implementation "PHYSICSforceGravity"

#include "physics/physics.h"

PHYSICSforceGravity::PHYSICSforceGravity(const Vec3 &acceleration)
{
    this->acceleration = acceleration;
    constrains = 0;
}

PHYSICSforceGravity::~PHYSICSforceGravity()
{
}

// Pulls every particle down by its weight.
void PHYSICSforceGravity::RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions,
                                   const PHYSICSlargeVector &velocities, const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const
{
    if (!is_enabled)
        return;
    for (unsigned int i = 0; i < other_forces.count; i++) {
        float mass = masses[i].u.values[0];
        if (mass != 0.0f)
            other_forces[i].RS_addScaled(acceleration, mass);
    }
}
