// The classes are in player.h and cable.h.

#ifndef SNOW_SPEEDER_H
#define SNOW_SPEEDER_H

#include "objects/cable.h"
#include "player/player.h"

// The first values of its two cables; what hangs on the one for bombs comes along. flags: see PLAYER::RS_resetValues.
inline void PLAYERcraftSnowSpeeder::RS_resetCables(int flags)
{
    if (flags & PLAYER_RESET_STATE) {
        if (tow_cable)
            tow_cable->RS_reset();
        hover_extra_part = 0.0f;
    }
    if (flags & (PLAYER_RESET_SPEED | PLAYER_RESET_STATE)) {
        if (bomb_cable) {
            bomb_cable->RS_moveTo(RS_getTransform()->position);

            R3Object *bomb = RS_handleToObject(bomb_handle);

            if (bomb) {
                bomb->RS_changeTransform().position = bomb_cable->RS_getEnd();
                bomb->RS_applyTransform();
            }
        }
    }
}

#endif
