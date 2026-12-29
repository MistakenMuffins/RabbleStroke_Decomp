#ifndef ENVIRONMENT_MAP_H
#define ENVIRONMENT_MAP_H

// What shiny things reflect: a ball with the six pictures of what is around on it (EnvironmentMap). The materials read its picture by their normal.

#include "math/vector.h"

enum { ENVIRONMENT_PICTURE_TOP = 4, ENVIRONMENT_PICTURE_COUNT = 6 }; // the ones before the top stand around in a circle, the last one is the bottom

extern const char *environment_map_names[ENVIRONMENT_PICTURE_COUNT]; // "lft", "frt", "rgt", "bck", "top", "bot"
extern const float environment_map_angles[ENVIRONMENT_PICTURE_COUNT]; // how each of the pictures is turned, in degrees
extern const Vec3 environment_map_eye; // where the camera is: 6 in front of the ball

#endif
