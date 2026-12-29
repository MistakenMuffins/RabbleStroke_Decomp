#ifndef CONFIG_REGISTRY_H
#define CONFIG_REGISTRY_H

// Where the settings of the player's craft and characters are in the registry.
#include "globals.h"
#include "stdlib.h"

// The folder of a craft or character, or 0.
inline RegistryKey *RS_findConfigKey(Registry *registry, char *path, const char *name)
{
    sprintf(path, "pl%s", name);
    return RS_regFind(registry, path);
}

#endif
