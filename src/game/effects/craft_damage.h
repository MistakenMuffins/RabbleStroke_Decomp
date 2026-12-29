#ifndef CRAFT_DAMAGE_H
#define CRAFT_DAMAGE_H

// The explosions and the debris of a large ship that has lost much of its health.

struct FXPARAM_EXPLO_CLUSTER;
struct FXPARAM_FinalDebris;

// What can happen where the ship breaks. Each of them may be 0.
struct CraftDamageEffect {
    const FXPARAM_EXPLO_CLUSTER *explosions;
    const FXPARAM_FinalDebris *debris;
    int unk_8;
};

struct CraftDamageSettings {
    float max_health; // the part of its health at which it starts, from 0 to 1
    float min_delay; // seconds between two effects
    float delay_range; // its square is added to that, less with less health
    unsigned int effect_count;
    const CraftDamageEffect *effects; // one of them is taken at random
};

// FXCraftDamage::state.
enum {
    CRAFT_DAMAGE_STARTS = 0,
    CRAFT_DAMAGE_BURST = 1, // an effect in each frame
    CRAFT_DAMAGE_SINGLE = 2 // some now and then, until the next burst
};

#endif
