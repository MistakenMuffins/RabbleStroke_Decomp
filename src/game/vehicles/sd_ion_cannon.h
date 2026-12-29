#ifndef SD_ION_CANNON_H
#define SD_ION_CANNON_H

// The ion cannons of a star destroyer: what the ones with and without an AI share.

#include "audio/events.h"
#include "objects/object.h"

// Stops the sounds of the cannon, and releases its weapons and its model.
inline void RS_sdIonCannonRelease(OBJsdIonCannon *cannon)
{
    if (!cannon->is_destroyed) {
        // BUG: "stardestoryer", but OBJsdIonCannon::RS_init has started "stardestroyer_ion_gun_motor". So the motor's sound does not stop here, but
        // it does when the cannon is destroyed (OBJsdIonCannon::RS_destroyed).
        RS_eventTurnOffAtObject(*cannon, "stardestoryer_ion_gun_motor");
    } else {
        RS_eventTurnOffAtObject(*cannon, "stardestroyer_ion_gun_burning");
    }
    RS_weaponsRelease(*cannon);
    if (cannon->model_handle)
        RS_modelInstanceRemove(cannon->model_handle);
}

#endif
