// What a tech upgrade with an AI does in each frame, as OBJtechUpgrade::RS_update does it for one without. The class is in object.h.

#ifndef TECH_UPGRADE_H
#define TECH_UPGRADE_H

#include "globals.h"
#include "objects/object_table.h"

// It gets its sparks, and when its time runs, it shrinks and grows until it goes away.
inline void RS_techUpgradeUpdate(OBJtechUpgrade *upgrade)
{
    if (upgrade->sparks_handle == NO_HANDLE)
        upgrade->sparks_handle = RS_ionSparksAdd(upgrade->handle, 1, 0);

    if (upgrade->time_left > 0.0f) {
        upgrade->time_left -= frame_seconds * 2.0f;
        if (upgrade->time_left <= 0.0f)
            RS_objectRemove(upgrade);
        else
            upgrade->RS_changeTransform().scale = (1.0f - RS_cos(upgrade->time_left * 3.14159265f)) * 0.5f;
    }
}

#endif
