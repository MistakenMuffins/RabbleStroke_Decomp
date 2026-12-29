#ifndef CHARACTER_ARMS_H
#define CHARACTER_ARMS_H

// What the functions of OBJcharacterType2 share for its arms and for the angles that move bit by bit.

#include "characters/character.h"

// Lets an arm (0 or 1) change to another ARM_... state, if it is not in that one.
template <int STATE>
inline void RS_changeArm(OBJcharacterType2 *character, int arm)
{
    if (character->arms[arm].state != STATE) {
        character->arms[arm].wanted_state = STATE;
        character->arms[arm].next_state = ARM_CHANGES;
    }
}

// These two move a value towards another one, by step at most. They only differ in which half comes first.
#define RS_MOVE_TOWARDS(value, wanted, step) \
    if (value > wanted) {                    \
        value -= step;                       \
        if (value < wanted)                  \
            value = wanted;                  \
    } else if (value < wanted) {             \
        value += step;                       \
        if (value > wanted)                  \
            value = wanted;                  \
    }

#define RS_RAISE_TOWARDS(value, wanted, step) \
    if (value < wanted) {                     \
        value += step;                        \
        if (value > wanted)                   \
            value = wanted;                   \
    } else if (value > wanted) {              \
        value -= step;                        \
        if (value < wanted)                   \
            value = wanted;                   \
    }

#endif
