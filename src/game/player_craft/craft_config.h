#ifndef CRAFT_CONFIG_H
#define CRAFT_CONFIG_H

// What the settings of several craft have in common.
#include "player/player_config.h"
#include "math/vector.h"

// Most ships multiply their health by this.
inline float RS_craftHealth(float health)
{
    float ratio = 1.2f;
    return health * ratio;
}

// How the settings of a craft get their name.
inline void RS_setConfigName(PLAYERconfigEntry *config, const char *name)
{
    RS_gsysStrncpy(config->name, name, sizeof(config->name));
    config->name[sizeof(config->name) - 1] = 0;
}

#endif
