#include "ai/homing.h"
#include "math/vector.h"
#include "math_asm.h"

// Makes the texture matrix for the round picture of a light's bright spot: from a normal to a place in the picture. size: how small the spot
// is, from 0 to 1. With the light straight behind there is none.
void RS_shineMakeTextureMatrix(Matrix34 result, const Vec3 *direction, float size)
{
    float scale = RS_clamp(size, 0.0f, 1.0f) * 1.9f + -0.65f;
    float cosine = -direction->u.values[2];

    if (cosine > -1.0f) {
        if (cosine >= 1.0f) {
            RS_mtxIdentity(result);
        } else {
            Vec3 axis;
            Vec3 half;
            Quaternion turn;

            // Halfway between the z axis and where the light comes from.
            half.RS_set(-direction->u.values[0], -direction->u.values[1], cosine + 1.0f);
            RS_vec3Normalize(&half);

            float angle = RS_acos(-half.u.values[2]);

            axis.RS_set(-half.u.values[1], half.u.values[0], 0.0f);
            RS_quatFromAxisRad(&turn, &axis, angle);
            PSMTXQuat(result, &turn);
        }
        fn_8003ED14(result, scale * 2.0f + 1.5f);
        result[1][3] = 0.5f;
        result[0][3] = 0.5f;
        result[2][2] = 0.0f;
        result[2][1] = 0.0f;
        result[2][0] = 0.0f;
        result[2][3] = 1.0f;
    } else {
        RS_mtxFromScale(result, 0.0f);
    }
}

// Makes a texture matrix from a direction to a place in a round picture of this size. at_corner: the direction (0, 0) is not in the middle but in the
// corner of the picture.
void RS_sphereMapMakeMatrix(Matrix34 result, int at_corner, float size)
{
    RS_mtxFromScale(result, size * 0.5f);
    result[1][1] = -result[1][1];
    if (at_corner)
        result[1][3] = 0.0f;
    else
        result[1][3] = 0.5f;
    result[0][3] = result[1][3];
    result[2][2] = 0.0f;
    result[2][3] = 1.0f;
}
