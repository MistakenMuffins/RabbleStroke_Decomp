#ifndef GROUND_H
#define GROUND_H

#include "models/model.h"

extern "C" {

// The height of the ground below a place. hit: gets where that is; may be 0. walks: PLAYERconfigEntry::walks.
float RS_playerGetGroundHeight(const Vec3 *place, GroundHit *hit, bool walks);
float RS_playerGetGroundHeightNear(const Vec3 *place, GroundHit *hit, bool walks); // the same, but it also looks around the place

}

#endif
