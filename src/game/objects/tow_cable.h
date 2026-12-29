#ifndef TOW_CABLE_H
#define TOW_CABLE_H

// What the functions of OBJtowCable share. The class itself is in object.h.

#include "objects/object.h"
#include "objects/object_table.h"
#include "physics/physics.h"

inline void OBJtowCable::RS_enableCollisions(int is_enabled)
{
    if (body)
        body->is_enabled = is_enabled;
    for (int i = 0; i < TOW_CABLE_LEGS; i++) {
        if (legs[i])
            legs[i]->is_enabled = is_enabled;
    }
}

// From the second one on, up to one that is not reeled out yet: they move again, and those at the ends are let go of with it.
inline void OBJtowCable::RS_freeParticles()
{
    unsigned int count = RS_getParticleCount() < RS_getMaxParticleCount() - 1 ? RS_getParticleCount() + 1 : RS_getParticleCount();

    for (unsigned int i = 1; i < count; i++)
        cloth->system.RS_freeParticle(i);
}

#endif
