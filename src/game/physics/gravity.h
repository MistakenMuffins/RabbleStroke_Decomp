#ifndef GRAVITY_H
#define GRAVITY_H

#include "math/vector.h"

// Vectors that point down.

extern "C" {

extern const Vec3 craft_debris_gravity; // how the speed of pieces of ships changes in a second
extern const Vec3 lbl_7F8228AC; // UNUSED: nothing reads it
extern const Vec3 tie_fall_gravity; // how the speed of TIE fighters that fall changes in a second
extern const Vec3 gravity_direction; // only the direction. RS_grenadeCalcThrow, which works out how to throw something, reads it

}

#endif
