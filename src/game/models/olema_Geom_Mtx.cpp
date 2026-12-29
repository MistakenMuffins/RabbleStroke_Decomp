#include "models/model.h"
#include "models/node_pose.h"

struct PoseCache {
    unsigned char tracks[MAX_MODEL_TRACKS]; // those with a weight
    Quaternion rotation; // of the three angles
    Quaternion turned; // the same after rotate_axis
    Quaternion oriented; // and with the orient of a joint
    Quaternion mixed;
    // What RS_nodeMatrixFromQuat and RS_jointMatrixFromQuat take. For a joint: scale, 1 / the parent's scale, place.
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 scale;
    Matrix34 matrix; // of the node in the space of its parent
};

#define POSE_CACHE ((PoseCache *)0xe0000000) // in the locked cache

#define RS_COPY(result, vector) \
    { \
        (result).u.parts.xy.pair = (vector).u.parts.xy.pair; \
        (result).u.parts.z = (vector).u.parts.z; \
    }

#define RS_NEGATE(result, vector) \
    { \
        (result).u.parts.xy.pair = -(vector).u.parts.xy.pair; \
        (result).u.parts.z = -(vector).u.parts.z; \
    }

#define RS_MIX_ADD_AND_SUBTRACT(vector, rest, a, b, c, weight) \
    { \
        (vector).u.parts.xy.pair = __builtin_ps_madds0((vector).u.parts.xy.pair, rest, \
            __builtin_ps_muls0((a).u.parts.xy.pair + (b).u.parts.xy.pair - (c).u.parts.xy.pair, weight)); \
        (vector).u.parts.z = rest * (vector).u.parts.z + weight * ((a).u.parts.z + (b).u.parts.z - (c).u.parts.z); \
    }

#define RS_MIX_ADD_THREE(vector, rest, a, b, c, weight) \
    { \
        (vector).u.parts.xy.pair = __builtin_ps_madds0((vector).u.parts.xy.pair, rest, \
            __builtin_ps_muls0((a).u.parts.xy.pair + (b).u.parts.xy.pair + (c).u.parts.xy.pair, weight)); \
        (vector).u.parts.z = rest * (vector).u.parts.z + weight * ((a).u.parts.z + (b).u.parts.z + (c).u.parts.z); \
    }

// Works out the matrix of a model's node in the space of its parent.
void RS_nodeMakeMatrix(Matrix34 result, const AnimNode *node, const ModelRestNode *rest)
{
    Vec3 before_scale;
    Vec3 before_rotation;
    Vec3 place;
    Quaternion turned;
    Quaternion rotation;

    before_scale.RS_setNegative(node->scale_pivot);
    RS_ADD_AND_SUBTRACT(before_rotation, node->scale_pivot, node->scale_pivot_move, node->rotate_pivot);
    RS_setFromAngles(&rotation, rest->rotation_order, node->angles);
    fn_8003E244(&turned, &rotation, &node->rotate_axis);
    RS_ADD_THREE(place, node->rotate_pivot, node->rotate_pivot_move, node->place);
    RS_nodeMatrixFromQuat(result, &before_scale, &node->scale, &before_rotation, &turned, &place);
}

// Works out the matrix of a skeleton's joint in the space of its parent.
void RS_jointMakeMatrix(Matrix34 result, const AnimJoint *joint, const ModelRestJoint *rest)
{
    Vec3 inverse_parent_scale;
    Quaternion oriented;
    Quaternion rotation;
    Quaternion turned;

    RS_setFromAngles(&rotation, rest->rotation_order, joint->angles);
    fn_8003E244(&turned, &rotation, &joint->rotate_axis);
    fn_8003E244(&oriented, &joint->orient, &turned);
    inverse_parent_scale.u.values[0] = 1.0f / joint->parent_scale.u.values[0];
    inverse_parent_scale.u.values[1] = 1.0f / joint->parent_scale.u.values[1];
    inverse_parent_scale.u.values[2] = 1.0f / joint->parent_scale.u.values[2];
    RS_jointMatrixFromQuat(result, &joint->scale, &oriented, &inverse_parent_scale, &joint->place);
}

// These mix a vector with another one, or with the sum of three: vector * rest + other * weight.
inline void RS_mix(Vec3 &vector, float rest, const Vec3 &other, float weight)
{
    vector.u.parts.xy.pair = __builtin_ps_madds0(vector.u.parts.xy.pair, rest, __builtin_ps_muls0(other.u.parts.xy.pair, weight));
    vector.u.parts.z = vector.u.parts.z * rest + other.u.parts.z * weight;
}

// How much a track counts for one node.
inline float RS_getWeight(const AnimTrack *track, const float *weights, const unsigned short *entry)
{
    if (!weights)
        return track->weight;
    if (track->has_inverse_weights)
        return track->weight * (1.0f - weights[*entry & MODEL_NODE_NUMBER]);
    return track->weight * weights[*entry & MODEL_NODE_NUMBER];
}

// Works out where the nodes of a model instance are: a matrix for each, made from what up to eight animations say about it.
//
// The nodes come in the order of ModelNodeData::nodes, parents before children. There are two kinds: AnimNode and, for skeletons, AnimJoint. If only one track
// has a weight, its values are used as they are; else those of all tracks are mixed, one after another. The instance's callbacks can change a matrix before and
// after that, or replace it. What is worked out on the way is in the processor's locked cache.
void RS_animUpdateNodeMatrices(AnimState *animation)
{
    PoseCache *cache = POSE_CACHE;
    unsigned int count = 0;
    unsigned int k; // a track; later the place of one in the cache
    int i; // the same, then the matrix that comes next

    LCQueueWait(0);
    for (i = 0; i < MAX_MODEL_TRACKS; i++) {
        if (animation->track_order)
            k = animation->track_order[i];
        else
            k = i;
        if (animation->used_tracks >> k & 1 && animation->tracks[k].weight != 0.0f)
            cache->tracks[count++] = k;
    }
    if (count == 0)
        cache->tracks[0] = 0;

    Matrix34 *parent = 0;
    int parent_flags = NODE_IS_SHOWN;

    i = 0;
    for (const unsigned short *entry = animation->nodes->data->nodes; *entry != MODEL_NODES_END; entry++) {
        if (*entry & MODEL_NODE_IS_PARENT) {
            int number = *entry & MODEL_NODE_NUMBER;

            if (number == 0) {
                parent = 0;
                parent_flags = NODE_IS_SHOWN;
            } else {
                parent = &animation->node_matrices[number - 1];
                parent_flags = animation->node_flags[number - 1];
            }
            continue;
        }

        Matrix34 *matrix;

        if (parent)
            matrix = &cache->matrix;
        else
            matrix = &animation->node_matrices[i];

        unsigned char *flags = &animation->node_flags[i];
        int is_done;

        if (count <= 1) {
            if (*entry & MODEL_NODE_IS_JOINT) {
                is_done = animation->joint_callbacks.before
                    ? animation->joint_callbacks.before(*matrix, *entry & MODEL_NODE_NUMBER, parent, animation->joint_callbacks.before_context) != 0
                    : 0;

                const AnimJoint *joint = &animation->tracks[cache->tracks[0]].joints[*entry & MODEL_NODE_NUMBER];

                *flags = parent_flags & (NODE_IS_SHOWN | NODE_IS_SCALED);
                if (joint->scale.u.values[0] != 1.0f)
                    *flags |= NODE_IS_SCALED;
                if (!is_done) {
                    RS_setFromAngles(&cache->rotation, animation->nodes->data->rest_joints[*entry & MODEL_NODE_NUMBER].rotation_order, joint->angles);
                    fn_8003E244(&cache->turned, &cache->rotation, &joint->rotate_axis);
                    fn_8003E244(&cache->oriented, &joint->orient, &cache->turned);
                    cache->a.u.values[0] = 1.0f / joint->parent_scale.u.values[0];
                    cache->a.u.values[1] = 1.0f / joint->parent_scale.u.values[1];
                    cache->a.u.values[2] = 1.0f / joint->parent_scale.u.values[2];
                    RS_jointMatrixFromQuat(*matrix, &joint->scale, &cache->oriented, &cache->a, &joint->place);
                    if (animation->joint_callbacks.after)
                        is_done = animation->joint_callbacks.after(*matrix, *entry & MODEL_NODE_NUMBER, parent,
                                                                   animation->joint_callbacks.after_context);
                }
            } else {
                is_done = animation->node_callbacks.before
                    ? animation->node_callbacks.before(*matrix, *entry & MODEL_NODE_NUMBER, parent, animation->node_callbacks.before_context) != 0
                    : 0;

                const AnimNode *node = &animation->tracks[cache->tracks[0]].nodes[*entry & MODEL_NODE_NUMBER];

                *flags = parent_flags & (NODE_IS_SHOWN | NODE_IS_SCALED);
                if (node->scale.u.values[0] != 1.0f)
                    *flags |= NODE_IS_SCALED;
                if (!node->is_shown)
                    *flags &= ~NODE_IS_SHOWN;
                if (!is_done) {
                    RS_NEGATE(cache->a, node->scale_pivot);
                    RS_ADD_AND_SUBTRACT(cache->b, node->scale_pivot, node->scale_pivot_move, node->rotate_pivot);
                    RS_setFromAngles(&cache->rotation, animation->nodes->data->rest_nodes[*entry & MODEL_NODE_NUMBER].rotation_order, node->angles);
                    fn_8003E244(&cache->turned, &cache->rotation, &node->rotate_axis);
                    RS_ADD_THREE(cache->c, node->rotate_pivot, node->rotate_pivot_move, node->place);
                    RS_nodeMatrixFromQuat(*matrix, &cache->a, &node->scale, &cache->b, &cache->turned, &cache->c);
                    if (animation->node_callbacks.after)
                        is_done = animation->node_callbacks.after(*matrix, *entry & MODEL_NODE_NUMBER, parent,
                                                                  animation->node_callbacks.after_context);
                }
            }
        } else if (*entry & MODEL_NODE_IS_JOINT) {
            is_done = animation->joint_callbacks.before
                ? animation->joint_callbacks.before(*matrix, *entry & MODEL_NODE_NUMBER, parent, animation->joint_callbacks.before_context) != 0
                : 0;
            *flags = parent_flags & (NODE_IS_SHOWN | NODE_IS_SCALED);
            if (!is_done) {
                const AnimTrack *track = &animation->tracks[cache->tracks[0]];
                const AnimJoint *joint = &track->joints[*entry & MODEL_NODE_NUMBER];

                RS_COPY(cache->a, joint->scale);
                RS_setFromAngles(&cache->rotation, animation->nodes->data->rest_joints[*entry & MODEL_NODE_NUMBER].rotation_order, joint->angles);
                fn_8003E244(&cache->turned, &cache->rotation, &joint->rotate_axis);
                fn_8003E244(&cache->mixed, &joint->orient, &cache->turned);
                cache->b.u.values[0] = 1.0f / joint->parent_scale.u.values[0];
                cache->b.u.values[1] = 1.0f / joint->parent_scale.u.values[1];
                cache->b.u.values[2] = 1.0f / joint->parent_scale.u.values[2];
                RS_COPY(cache->c, joint->place);
                for (k = 1; k < count; k++) {
                    track = &animation->tracks[cache->tracks[k]];
                    float weight = RS_getWeight(track, track->joint_weights, entry);

                    if (weight != 0.0f) {
                        float rest = 1.0f - weight;

                        joint = &track->joints[*entry & MODEL_NODE_NUMBER];
                        RS_mix(cache->a, rest, joint->scale, weight);
                        RS_setFromAngles(&cache->rotation, animation->nodes->data->rest_joints[*entry & MODEL_NODE_NUMBER].rotation_order,
                                         joint->angles);
                        fn_8003E244(&cache->turned, &cache->rotation, &joint->rotate_axis);
                        fn_8003E244(&cache->oriented, &joint->orient, &cache->turned);
                        fn_8003E33C(&cache->mixed, &cache->oriented, &cache->mixed, rest);
                        cache->b.u.values[0] = rest * cache->b.u.values[0] + weight / joint->parent_scale.u.values[0];
                        cache->b.u.values[1] = rest * cache->b.u.values[1] + weight / joint->parent_scale.u.values[1];
                        cache->b.u.values[2] = rest * cache->b.u.values[2] + weight / joint->parent_scale.u.values[2];
                        RS_mix(cache->c, rest, joint->place, weight);
                    }
                }
                if (cache->a.u.values[0] != 1.0f)
                    *flags |= NODE_IS_SCALED;
                RS_jointMatrixFromQuat(*matrix, &cache->a, &cache->mixed, &cache->b, &cache->c);
                if (animation->joint_callbacks.after)
                    is_done = animation->joint_callbacks.after(*matrix, *entry & MODEL_NODE_NUMBER, parent, animation->joint_callbacks.after_context);
            }
        } else {
            is_done = animation->node_callbacks.before
                ? animation->node_callbacks.before(*matrix, *entry & MODEL_NODE_NUMBER, parent, animation->node_callbacks.before_context) != 0
                : 0;
            *flags = parent_flags & (NODE_IS_SHOWN | NODE_IS_SCALED);
            if (!is_done) {
                const AnimTrack *track = &animation->tracks[cache->tracks[0]];
                const AnimNode *node = &track->nodes[*entry & MODEL_NODE_NUMBER];

                RS_NEGATE(cache->a, node->scale_pivot);
                RS_COPY(cache->scale, node->scale);
                RS_ADD_AND_SUBTRACT(cache->b, node->scale_pivot, node->scale_pivot_move, node->rotate_pivot);
                RS_setFromAngles(&cache->rotation, animation->nodes->data->rest_nodes[*entry & MODEL_NODE_NUMBER].rotation_order, node->angles);
                fn_8003E244(&cache->mixed, &cache->rotation, &node->rotate_axis);
                RS_ADD_THREE(cache->c, node->rotate_pivot, node->rotate_pivot_move, node->place);

                bool is_shown = node->is_shown;

                for (k = 1; k < count; k++) {
                    track = &animation->tracks[cache->tracks[k]];
                    float weight = RS_getWeight(track, track->node_weights, entry);

                    if (weight != 0.0f) {
                        float rest = 1.0f - weight;

                        node = &track->nodes[*entry & MODEL_NODE_NUMBER];
                        RS_mix(cache->a, rest, node->scale_pivot, -weight);
                        RS_mix(cache->scale, rest, node->scale, weight);
                        RS_MIX_ADD_AND_SUBTRACT(cache->b, rest, node->scale_pivot, node->scale_pivot_move, node->rotate_pivot, weight);
                        RS_setFromAngles(&cache->rotation, animation->nodes->data->rest_nodes[*entry & MODEL_NODE_NUMBER].rotation_order,
                                         node->angles);
                        fn_8003E244(&cache->turned, &cache->rotation, &node->rotate_axis);
                        fn_8003E33C(&cache->mixed, &cache->turned, &cache->mixed, rest);
                        RS_MIX_ADD_THREE(cache->c, rest, node->rotate_pivot, node->rotate_pivot_move, node->place, weight);
                        is_shown |= node->is_shown;
                    }
                }
                if (cache->scale.u.values[0] != 1.0f)
                    *flags |= NODE_IS_SCALED;
                if (!is_shown)
                    *flags &= ~NODE_IS_SHOWN;
                RS_nodeMatrixFromQuat(*matrix, &cache->a, &cache->scale, &cache->b, &cache->mixed, &cache->c);
                if (animation->node_callbacks.after)
                    is_done = animation->node_callbacks.after(*matrix, *entry & MODEL_NODE_NUMBER, parent, animation->node_callbacks.after_context);
            } else {
                // A callback has made the matrix. BUG (probably): this looks at the first track every time, probably tracks[k] was meant.
                const AnimTrack *track = &animation->tracks[cache->tracks[0]];
                bool is_shown = false;

                for (k = 0; k < count; k++) {
                    if (!track->node_weights ? track->weight != 0.0f
                                             : track->weight * track->node_weights[*entry & MODEL_NODE_NUMBER] != 0.0f)
                        is_shown |= track->nodes[*entry & MODEL_NODE_NUMBER].is_shown;
                }
                if (!is_shown)
                    *flags &= ~NODE_IS_SHOWN;
            }
        }

        if (parent && !is_done) {
            PSMTXConcat(animation->node_matrices[i++], *parent, *matrix);
        } else {
            if (parent)
                *(MatrixValue *)animation->node_matrices[i] = *(MatrixValue *)*matrix;
            i++;
        }
    }
}

// Makes the rotation of a node from its three angles, in radians, like RS_setFromAngles, which RS_nodeMakeMatrix and others use.
void RS_quatFromAnglesRad(Quaternion *result, RotationOrder order, const Vec3 *angles)
{
    Vec3 sines;
    Vec3 cosines;

    fn_8003D8A8(&sines, &cosines, angles->u.values[0] * 0.5f, angles->u.values[1] * 0.5f, angles->u.values[2] * 0.5f);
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

// Sets the order in which a model's tracks are mixed.
void RS_animSetTrackOrder(AnimState *animation, unsigned char *track_order)
{
    animation->track_order = track_order;
}

// Returns which node of a model is the first MODEL_NODE_IS_JOINT in the list of how they hang together, from 1; 0: none.
int RS_animFindFirstJoint(AnimState *animation)
{
    unsigned short number = 1;

    for (const unsigned short *node = animation->nodes->data->nodes; *node != 0xffff; node++) {
        if (*node & MODEL_NODE_IS_JOINT)
            return number;
        if (!(*node & MODEL_NODE_IS_PARENT))
            number++;
    }
    return 0;
}

// Finds the way from the top of a model to one of its nodes: the numbers of all nodes above it, from 1. Returns 0 if the node isn't there or there are more
// than count at the start.
int RS_animGetParentNodes(AnimState *animation, unsigned short *result, int *count, int node)
{
    unsigned int max_count = *count;
    unsigned short number = 1;
    const unsigned short *entry = animation->nodes->data->nodes;

    *count = 0;
    if (node == 0)
        return 1;
    for (; *entry != 0xffff; entry++) {
        if (*entry & MODEL_NODE_IS_PARENT) {
            // What follows hangs on this node.
            unsigned short parent = *entry & MODEL_NODE_NUMBER;
            unsigned short i;

            for (i = 0; i < (unsigned int)*count; i++) {
                if (result[i] == parent) {
                    *count = i + 1;
                    break;
                }
            }
            if (*count == i) {
                if (*count == max_count)
                    break;
                result[*count] = parent;
                (*count)++;
            }
        } else {
            if (number == node)
                return 1;
            number++;
        }
    }
    return 0;
}

// Forgets the bits that RS_animDirtyIdAllocate gave out.
void RS_animDirtyIdsFreeAll()
{
    anim_dirty_id_count = 0;
}

// Gives the number of a new bit for AnimState::changes. It does not use the name.
int RS_animDirtyIdAllocate(const char *name)
{
    return anim_dirty_id_count++;
}
