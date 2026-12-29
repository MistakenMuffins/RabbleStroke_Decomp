#ifndef SKYHOPPER_LASER_H
#define SKYHOPPER_LASER_H

#include "objects/object.h"

extern "C" const int skyhopper_muzzles[3]; // {0, 1, 2}: which muzzle to use

// Fires the laser of a T-16 Skyhopper: one shot, or one from each of its three muzzles.
static inline int RS_fireSkyHopperLaser(OBJskyHopperLaser *laser)
{
    switch (laser->fire_mode) {
    case 0: // one shot, from one muzzle after the other
    case 1:
        RS_laserSetMuzzle(laser, skyhopper_muzzles[laser->next_muzzle]);
        laser->next_muzzle = (laser->next_muzzle + 1) % 3;
        return RS_projectileFire(laser);

    case 2: // all three muzzles; returns 0 even when all shots were fired
        for (unsigned int i = 0; i < 3; i++) {
            RS_laserSetMuzzle(laser, skyhopper_muzzles[i]);
            if (!RS_projectileFire(laser))
                return 0;
        }
        break;
    }
    return 0;
}

#endif
