#ifndef LEVEL_VERSUS_H
#define LEVEL_VERSUS_H

// The base class of the levels where the players fight each other.

#include "levels/level.h"

// The players against each other: dogfights (DOG), races (RAC), rampages (RAM) and capturing bases (TAG), flying (F), on speeders (S) or walkers (W).
struct LEVELversus : GAMElevel {
    virtual void RS_overrideDefaults() NAMED(LEVELversus__RS_overrideDefaults);
    virtual void RS_levelStart() NAMED(LEVELversus__RS_levelStart); // LEVELversus's
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_getFirstPlayerType(int player);
    // GAMElevel::RS_update, then probably the check for the end of a race
    virtual void RS_update(float seconds, int is_paused) NAMED(LEVELversus__RS_update);
    virtual void RS_playHitEffects(Message *message);
};

#endif
