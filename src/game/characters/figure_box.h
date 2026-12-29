#ifndef FIGURE_BOX_H
#define FIGURE_BOX_H

#include "math/vector.h"

// How large a small figure (OBJbloke) is. The same for all kinds.
extern "C" {

extern Vec3 bloke_box_middle; // the middle, from its feet
extern Vec3 bloke_box_half_size; // from the middle to the sides
extern Sphere bloke_sphere; // what OBJbloke::RS_getSphere returns

}

#endif
