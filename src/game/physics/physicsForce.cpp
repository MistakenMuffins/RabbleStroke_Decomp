// The class PHYSICSforce.

class type_info;
#pragma implementation "PHYSICSforce"

#include "physics/physics.h"

PHYSICSforce::PHYSICSforce()
{
    constrains = 0;
    is_drawn = 1;
    is_enabled = 1;
}

PHYSICSforce::~PHYSICSforce()
{
}

void PHYSICSforce::RS_addToMatrix(PHYSICSsymmetricMatrix &matrix) const
{
}

void PHYSICSforce::RS_apply(float seconds, const PHYSICSlargeVector &masses, const PHYSICSlargeVector &positions,
                            const PHYSICSlargeVector &velocities, const PHYSICSlargeVector *normals, PHYSICSlargeVector &spring_forces, PHYSICSlargeVector &other_forces) const
{
}

int PHYSICSforce::RS_constrain(int keeps_positions, const PHYSICSlargeVector &inverse_masses, PHYSICSlargeVector &positions,
                               PHYSICSlargeVector &velocities) const
{
    return 0;
}

void PHYSICSforce::RS_draw(float seconds, const PHYSICSlargeVector &positions) const
{
}
