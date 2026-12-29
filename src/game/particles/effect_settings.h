#ifndef EFFECT_SETTINGS_H
#define EFFECT_SETTINGS_H

#include "levels/level.h"

// The limits that all particle systems share get their standard values.
inline void RS_resetParticleLimits(EffectSettings *settings)
{
    settings->particle_system_count = 128;
    settings->particle_kilobytes = 256;
    settings->particle_milliseconds = 8.0f;
    settings->unused_particle_limit = 160;
}

#endif
