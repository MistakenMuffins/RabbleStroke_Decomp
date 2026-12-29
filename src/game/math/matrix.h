#ifndef MATRIX_H
#define MATRIX_H

#include "math/angle.h"
#include "math/vector.h"

extern "C" {

void RS_mtx44SquarePerspective(float result[4][4], float scale, float near, float far); // a projection with perspective, as wide as it is high
float RS_vec3CornerCosine(const Vec3 *corner, const Vec3 *a, const Vec3 *b); // the cosine of the angle at a corner, between the ways to a and b

}

// What the functions that turn matrices share.

// Makes a matrix that turns around the x axis.
#define RS_SET_ROTATION_X(result, sine, cosine) \
    { \
        result[0][0] = 1.0f; \
        result[1][1] = cosine; \
        result[1][2] = -sine; \
        result[2][1] = sine; \
        result[2][2] = cosine; \
        result[1][0] = result[2][0] = result[0][1] = result[0][2] = 0.0f; \
        result[0][3] = result[1][3] = result[2][3] = 0.0f; \
    }

// The same around the y axis.
#define RS_SET_ROTATION_Y(result, sine, cosine) \
    { \
        result[0][0] = cosine; \
        result[0][2] = sine; \
        result[1][1] = 1.0f; \
        result[2][0] = -sine; \
        result[2][2] = cosine; \
        result[1][0] = result[0][1] = result[2][1] = result[1][2] = 0.0f; \
        result[0][3] = result[1][3] = result[2][3] = 0.0f; \
    }

// And around the z axis.
#define RS_SET_ROTATION_Z(result, sine, cosine) \
    { \
        result[0][0] = cosine; \
        result[0][1] = -sine; \
        result[1][0] = sine; \
        result[1][1] = cosine; \
        result[2][2] = 1.0f; \
        result[2][0] = result[2][1] = result[0][2] = result[1][2] = 0.0f; \
        result[0][3] = result[1][3] = result[2][3] = 0.0f; \
    }

#endif
