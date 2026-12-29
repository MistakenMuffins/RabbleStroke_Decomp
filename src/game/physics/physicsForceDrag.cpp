// The class PHYSICSforceDrag.

class type_info;
#pragma implementation "PHYSICSforceDrag"

#include "physics/physics.h"

PHYSICSforceDrag::PHYSICSforceDrag(float drag)
{
    this->drag = drag;
    constrains = 0;
}

PHYSICSforceDrag::~PHYSICSforceDrag()
{
}

// The air holds back every particle, the more the faster it is.
void PHYSICSforceDrag::RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions,
                                const PHYSICSlargeVector &velocities, const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const
{
    if (!is_enabled)
        return;
    for (unsigned int i = 0; i < other_forces.count; i++) {
        if (masses[i].u.values[0] != 0.0f) {
            Vec3 force;
            force.RS_setScaled(velocities[i], -drag * masses[i].u.values[0]);
            other_forces[i].RS_add(force);
        }
    }
}
