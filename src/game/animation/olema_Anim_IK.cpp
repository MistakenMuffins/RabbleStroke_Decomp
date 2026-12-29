#include "ai/homing.h"
#include "animation/anim_program.h"
#include "math_asm.h"
#include "objects/object_table.h"

// The axes for each RotationOrder, in one number: 0 for x to 2 for z. is_reversed: the order goes backwards, as z, y, x does, and all angles are the other
// way round.
#define AXIS_ORDER(is_reversed, first, second, third) ((is_reversed) << 24 | (first) << 16 | (second) << 8 | (third))

static const unsigned int axis_orders[] = {
    AXIS_ORDER(0, 0, 1, 2), // ROTATION_ORDER_XYZ
    AXIS_ORDER(1, 0, 2, 1), // ROTATION_ORDER_XZY
    AXIS_ORDER(1, 1, 0, 2), // ROTATION_ORDER_YXZ
    AXIS_ORDER(0, 1, 2, 0), // ROTATION_ORDER_YZX
    AXIS_ORDER(1, 2, 1, 0), // ROTATION_ORDER_ZYX
    AXIS_ORDER(0, 2, 0, 1), // ROTATION_ORDER_ZXY
};

extern "C" {

// Works out the three angles that a matrix turns by, in radians, for one order of the axes. angles gets the one around the first axis of the order in x,
// the second in y and the third in z.
//
// BUG (probably): RS_quatFromAnglesRad, which gets the angles back from RS_animReachHandle, always takes x as the angle around the x axis, and so on. Only for
// ROTATION_ORDER_XYZ that is the same.
void RS_mtxGetAnglesRad(Vec3 *angles, const MatrixValue *matrix, RotationOrder order)
{
    unsigned int axes = axis_orders[order];
    int is_reversed = axes >> 24;
    int first = axes >> 16 & 255;
    int second = axes >> 8 & 255;
    int third = axes & 255;
    float length = RS_sqrt(matrix->matrix[first][first] * matrix->matrix[first][first] + matrix->matrix[second][first] * matrix->matrix[second][first]);

    if (length > 16.0f * 0.00000011920929f) { // else only the sum or the difference of two angles can be known: one of them is 0 then
        angles->u.values[0] = atan2(matrix->matrix[third][second], matrix->matrix[third][third]);
        angles->u.values[1] = atan2(-matrix->matrix[third][first], length);
        angles->u.values[2] = atan2(matrix->matrix[second][first], matrix->matrix[first][first]);
    } else {
        angles->u.values[0] = atan2(-matrix->matrix[second][third], matrix->matrix[second][second]);
        angles->u.values[1] = atan2(-matrix->matrix[third][first], length);
        angles->u.values[2] = 0.0f;
    }
    if (is_reversed)
        angles->RS_setNegative(*angles);
}

}

// Whether a matrix of anim_node_matrices is ready, a bit for each; the next one says that it is.
static inline int RS_isReady(int index)
{
    return anim_ready_matrices[index >> 5] & 1 << (index & 31);
}

static inline void RS_setReady(int index)
{
    anim_ready_matrices[index >> 5] |= 1 << (index & 31);
}

static inline Matrix34 *RS_getMatrix(int index)
{
    return &anim_node_matrices[index];
}

// The parts of a step.
static inline int RS_getMatrixIndex(const AnimPathStep *step)
{
    return step->matrix;
}

static inline int RS_isJoint(const AnimPathStep *step)
{
    return step->node & ANIM_PATH_IS_JOINT;
}

static inline int RS_getNumber(const AnimPathStep *step)
{
    return step->node & ANIM_PATH_NUMBER;
}

// The matrix of a node, or of a joint, in the space of its parent.
static inline void RS_getNodeMatrix(Matrix34 result, int number, const AnimNode *nodes, const ModelRestNode *rest_nodes)
{
    RS_nodeMakeMatrix(result, &nodes[number], &rest_nodes[number]);
}

static inline void RS_getJointMatrix(Matrix34 result, int number, const AnimJoint *joints, const ModelRestJoint *rest_joints)
{
    RS_jointMakeMatrix(result, &joints[number], &rest_joints[number]);
}

// Works out the matrix of one step, if it is not ready.
static inline void RS_makeStep(const AnimPathStep *step, Matrix34 *parent, const AnimNode *nodes, const AnimJoint *joints, const ModelRestNode *rest_nodes,
                               const ModelRestJoint *rest_joints)
{
    int index = RS_getMatrixIndex(step);

    if (!RS_isReady(index)) {
        Matrix34 local;

        RS_setReady(index);
        if (!RS_isJoint(step))
            RS_getNodeMatrix(local, RS_getNumber(step), nodes, rest_nodes);
        else
            RS_getJointMatrix(local, RS_getNumber(step), joints, rest_joints);
        PSMTXConcat(*RS_getMatrix(index), *parent, local);
    }
}

// Follows a path to its last step, without that one, and returns the matrix there: that of the last node's parent. path stands at the last step then.
static inline Matrix34 *RS_followToParent(const AnimPathStep *&path, Matrix34 *matrix)
{
    const AnimNode *nodes = anim_program_nodes.nodes;
    const AnimJoint *joints = anim_program_nodes.joints;
    const ModelRestNode *rest_nodes = anim_program_nodes.rest_nodes;
    const ModelRestJoint *rest_joints = anim_program_nodes.rest_joints;

    while (path[1].node != ANIM_PATH_END) {
        int index = RS_getMatrixIndex(path);

        RS_makeStep(path, matrix, nodes, joints, rest_nodes, rest_joints);
        matrix = RS_getMatrix(index);
        path++;
    }
    return matrix;
}

// Follows a path to its end and returns the matrix there. path stands behind the last step then.
static inline Matrix34 *RS_followToEnd(const AnimPathStep *&path, Matrix34 *matrix)
{
    const AnimNode *nodes = anim_program_nodes.nodes;
    const AnimJoint *joints = anim_program_nodes.joints;
    const ModelRestNode *rest_nodes = anim_program_nodes.rest_nodes;
    const ModelRestJoint *rest_joints = anim_program_nodes.rest_joints;

    while (path->node != ANIM_PATH_END) {
        int index = RS_getMatrixIndex(path);

        RS_makeStep(path, matrix, nodes, joints, rest_nodes, rest_joints);
        matrix = RS_getMatrix(index);
        path++;
    }
    return matrix;
}

// Lets the matrix be worked out again when it is needed next.
static inline void RS_forgetMatrix(unsigned int index)
{
    anim_ready_matrices[index >> 5] &= ~(1 << (index & 31));
}

static inline void RS_getPosition(Vec3 &result, Matrix34 matrix)
{
    result.u.values[0] = matrix[0][3];
    result.u.values[1] = matrix[1][3];
    result.u.values[2] = matrix[2][3];
}

extern "C" {

// Bends two joints of a model, such as an arm or a leg, so that their end is where a handle is. The programs for animations call it (AnimLibCallback).
// First both joints get the angles that they have without it. Then the second one is bent until the end is as far away as the handle, the first one turns
// the end towards it, and the whole thing turns around the line to the handle until the middle points where the pole vector does. pole: in the space of
// the handle's parent. twist: how far it turns on around that line, in radians.
void RS_animReachHandle(AnimJoint *start, const AnimPathStep *start_path, const Vec3 *start_angles, AnimJoint *middle, const AnimPathStep *middle_path,
                 const Vec3 *middle_angles, const AnimNode *effector, const AnimPathStep *effector_path, const AnimNode *handle, const AnimPathStep *handle_path,
                 const Vec3 *pole, float twist)
{
    Matrix34 identity;
    RS_mtxIdentity(identity);

    start->angles = *start_angles;
    middle->angles = *middle_angles;

    Matrix34 *handle_parent = RS_followToParent(handle_path, &identity);
    Matrix34 *handle_matrix = RS_followToEnd(handle_path, handle_parent);
    Matrix34 *effector_matrix = RS_followToEnd(effector_path, &identity);
    unsigned int effector_index = effector_path[-1].matrix;
    Matrix34 *start_parent = RS_followToParent(start_path, &identity);
    Matrix34 *start_matrix = RS_followToEnd(start_path, start_parent);
    int start_joint = RS_getNumber(&start_path[-1]);
    unsigned int start_index = start_path[-1].matrix;
    Matrix34 *middle_parent = RS_followToParent(middle_path, &identity);
    Matrix34 *middle_matrix = RS_followToEnd(middle_path, middle_parent);
    int middle_joint = RS_getNumber(&middle_path[-1]);
    unsigned int middle_index = middle_path[-1].matrix;

    Vec3 handle_position;
    Vec3 effector_position;
    Vec3 middle_position;
    Vec3 start_position;
    Vec3 pole_direction;

    fn_8003E8E0(&pole_direction, *handle_parent, pole);
    PSMTXMultVec(&handle_position, *handle_matrix, &handle->rotate_pivot);
    PSMTXMultVec(&effector_position, *effector_matrix, &effector->rotate_pivot);
    RS_getPosition(middle_position, *middle_matrix);
    RS_getPosition(start_position, *start_matrix);

    Vec3 to_middle;
    Vec3 middle_to_effector;
    Vec3 to_handle;
    Vec3 to_effector;

    to_middle.RS_setDifference(middle_position, start_position);
    middle_to_effector.RS_setDifference(effector_position, middle_position);
    to_handle.RS_setDifference(handle_position, start_position);
    to_effector.RS_setDifference(effector_position, start_position);

    float start_length = RS_vec3Length(&to_middle);
    float middle_length = RS_vec3Length(&middle_to_effector);
    float handle_distance = RS_vec3Length(&to_handle);

    Vec3 bend_direction; // where the middle points away from the line between the ends
    bend_direction.RS_setDifference(to_middle, bend_direction.RS_setScaled(to_effector, to_middle.RS_dot(to_effector) / to_effector.RS_dot(to_effector)));

    float angle = RS_vec3AngleBetween(&to_middle, &middle_to_effector);
    float distance_squared = handle_distance * handle_distance;
    Vec3 axis;
    Quaternion bend;
    Quaternion aim;
    Quaternion pole_turn;

    // How much further the middle has to bend, from the lengths of the triangle's three sides; axis is what the second joint turns around
    RS_vec3Cross(&axis, &to_middle, &middle_to_effector);
    float cosine = (distance_squared - start_length * start_length - middle_length * middle_length) / (2.0f * start_length * middle_length);
    RS_quatFromAxisRad(&bend, &axis, RS_acos(RS_clamp(cosine, -1.0f, 1.0f)) - angle);
    RS_vec3RotateByQuat(&middle_to_effector, &middle_to_effector, &bend);
    to_effector.RS_setSum(to_middle, middle_to_effector);

    // Turns the end towards the handle
    RS_quatTurnBetweenHalfVector(&aim, &to_effector, &to_handle);
    RS_vec3RotateByQuat(&to_middle, &to_middle, &aim);
    if (RS_vec3IsParallel(&to_middle, &to_handle)) // it lies on the line to the handle and shows no side any more: takes the side that it had before
        RS_vec3RotateByQuat(&to_middle, &bend_direction, &aim);

    // Turns the middle to where the pole vector points
    if (!RS_vec3IsParallel(&pole_direction, &to_handle) && distance_squared != 0.0f) {
        Vec3 middle_side;
        Vec3 pole_side;

        middle_side.RS_setDifference(to_middle, middle_side.RS_setScaled(to_handle, to_middle.RS_dot(to_handle) / distance_squared));
        pole_side.RS_setDifference(pole_direction, pole_side.RS_setScaled(to_handle, pole_direction.RS_dot(to_handle) / distance_squared));

        float side_cosine = middle_side.RS_dot(pole_side) / (RS_vec3Length(&middle_side) * RS_vec3Length(&pole_side));
        if (RS_abs(side_cosine + 1.0f) < 0.00001f)
            RS_quatFromAxisRad(&pole_turn, &to_handle, 3.14159265f);
        else
            RS_quatTurnBetweenHalfVector(&pole_turn, &middle_side, &pole_side);
    } else {
        pole_turn.x = pole_turn.y = pole_turn.z = 0.0f;
        pole_turn.w = 1.0f;
    }

    Quaternion twist_turn;
    Quaternion turn;

    RS_quatFromAxisRad(&twist_turn, &to_handle, twist);
    RS_quatMult(&turn, &twist_turn, RS_quatMult(&turn, &pole_turn, &aim));

    // Both turns are in the model's space: brings them into that of the joints
    Matrix34 orient;
    Matrix34 start_space;
    Matrix34 middle_space;
    Matrix34 to_start_space;
    Matrix34 to_middle_space;

    PSMTXQuat(orient, &anim_program_nodes.joints[start_joint].orient);
    PSMTXConcat(start_space, *start_parent, orient);
    PSMTXQuat(orient, &anim_program_nodes.joints[middle_joint].orient);
    PSMTXConcat(middle_space, *middle_parent, orient);
    RS_mtxInverseNoScale(to_start_space, start_space);
    RS_mtxInverseNoScale(to_middle_space, middle_space);
    RS_mtxNormalizeAxes(to_start_space, to_start_space);
    RS_mtxNormalizeAxes(to_middle_space, to_middle_space);
    fn_8003E8E0(&turn.vector, to_start_space, &turn.vector);
    fn_8003E8E0(&bend.vector, to_middle_space, &bend.vector);

    Quaternion start_rotation;
    Quaternion middle_rotation;
    MatrixValue start_result;
    MatrixValue middle_result;

    RS_quatFromAnglesRad(&start_rotation, anim_program_nodes.rest_joints[start_joint].rotation_order, &start->angles);
    RS_quatFromAnglesRad(&middle_rotation, anim_program_nodes.rest_joints[middle_joint].rotation_order, &middle->angles);
    RS_quatMult(&start_rotation, &turn, &start_rotation);
    RS_quatMult(&middle_rotation, &bend, &middle_rotation);
    PSMTXQuat(start_result.matrix, &start_rotation);
    PSMTXQuat(middle_result.matrix, &middle_rotation);
    RS_mtxGetAnglesRad(&start->angles, &start_result, anim_program_nodes.rest_joints[start_joint].rotation_order);
    RS_mtxGetAnglesRad(&middle->angles, &middle_result, anim_program_nodes.rest_joints[middle_joint].rotation_order);

    // The matrices of these three are wrong now. Those of other nodes below the first joint stay as they are
    RS_forgetMatrix(start_index);
    RS_forgetMatrix(middle_index);
    RS_forgetMatrix(effector_index);
}

// Forgets all matrices that RS_animReachHandle has worked out.
void RS_animForgetNodeMatrices()
{
    RS_memSet(anim_ready_matrices, 0, sizeof(anim_ready_matrices));
}

}
