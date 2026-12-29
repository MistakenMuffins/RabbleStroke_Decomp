#ifndef NODE_POSE_H
#define NODE_POSE_H

// How the matrix of a model's node is made from its AnimNode or AnimJoint.

#include "models/model.h"
#include "math/quaternion.h"

extern "C" {

void fn_8003D8A8(Vec3 *sines, Vec3 *cosines, float x, float y, float z); // the sines and cosines of three angles

// Turns by three angles, one function for each order. They take the sines and cosines of half the angles.
void fn_80038C48(Quaternion *result, const Vec3 *sines, const Vec3 *cosines); // x, y, z
void fn_80038C9C(Quaternion *result, const Vec3 *sines, const Vec3 *cosines); // y, z, x
void fn_80038CF0(Quaternion *result, const Vec3 *sines, const Vec3 *cosines); // z, x, y
void fn_80038D34(Quaternion *result, const Vec3 *sines, const Vec3 *cosines); // x, z, y
void fn_80038D74(Quaternion *result, const Vec3 *sines, const Vec3 *cosines); // y, x, z. BUG: z and w are wrong, they come from the same products as x and y
void fn_80038DC8(Quaternion *result, const Vec3 *sines, const Vec3 *cosines); // z, y, x. BUG: all of it is wrong, two products overwrite others that are still needed

// The matrix of a joint, and that of a node, from the parts of it.
void RS_jointMatrixFromQuat(Matrix34 result, const Vec3 *scale, const Quaternion *rotation, const Vec3 *inverse_parent_scale, const Vec3 *place);
void RS_nodeMatrixFromQuat(Matrix34 result, const Vec3 *before_scale, const Vec3 *scale, const Vec3 *before_rotation, const Quaternion *rotation, const Vec3 *place);

void RS_quatFromAnglesRad(Quaternion *result, RotationOrder order, const Vec3 *angles); // all of that in one: the rotation by three angles, in radians
// The same from a node or joint itself; only the order of the angles comes from rest. A list of nodes that is not a model's uses them.
void RS_nodeMakeMatrix(Matrix34 result, const AnimNode *node, const ModelRestNode *rest);
void RS_jointMakeMatrix(Matrix34 result, const AnimJoint *joint, const ModelRestJoint *rest);

}

// The rotation by three angles.
inline void RS_setFromAngles(Quaternion *result, RotationOrder order, const Vec3 &angles)
{
    Vec3 sines;
    Vec3 cosines;

    fn_8003D8A8(&sines, &cosines, angles.u.values[0] * 0.5f, angles.u.values[1] * 0.5f, angles.u.values[2] * 0.5f);
    switch (order) {
    case ROTATION_ORDER_XYZ:
        fn_80038C48(result, &sines, &cosines);
        break;
    case ROTATION_ORDER_YZX:
        fn_80038C9C(result, &sines, &cosines);
        break;
    case ROTATION_ORDER_ZXY:
        fn_80038CF0(result, &sines, &cosines);
        break;
    case ROTATION_ORDER_XZY:
        fn_80038D34(result, &sines, &cosines);
        break;
    case ROTATION_ORDER_YXZ:
        fn_80038D74(result, &sines, &cosines);
        break;
    case ROTATION_ORDER_ZYX:
        fn_80038DC8(result, &sines, &cosines);
        break;
    }
}

// For the places before and after the turn of a node: a + b - c and a + b + c.
#define RS_ADD_AND_SUBTRACT(result, a, b, c) \
    { \
        (result).u.parts.xy.pair = (a).u.parts.xy.pair + (b).u.parts.xy.pair - (c).u.parts.xy.pair; \
        (result).u.parts.z = (a).u.parts.z + (b).u.parts.z - (c).u.parts.z; \
    }

#define RS_ADD_THREE(result, a, b, c) \
    { \
        (result).u.parts.xy.pair = (a).u.parts.xy.pair + (b).u.parts.xy.pair + (c).u.parts.xy.pair; \
        (result).u.parts.z = (a).u.parts.z + (b).u.parts.z + (c).u.parts.z; \
    }

#endif
