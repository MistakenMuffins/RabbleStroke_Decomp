#ifndef ANIM_PROGRAM_H
#define ANIM_PROGRAM_H

// The animations of models: each model brings a small program of its own for the processor (ModelNodeData::code), which works out what a clip does with its
// nodes.

#include "models/model.h"
#include "models/node_pose.h"

enum { ANIM_MAX_NODES = 256 };

// What the program gets. It writes the values of one track.
struct AnimProgramData {
    AnimNode *nodes;
    AnimJoint *joints;
    AnimCamera *cameras;
    AnimLight *lights;
    AnimCurveState *curves;
    unsigned char *values;
    const unsigned int *clip_curves; // AnimClip::curves
    void (*evaluate)(const AnimCurve *curve, AnimCurveState *state, float time); // AnimCurveEval
    void (*callback)(); // AnimLibCallback; is only set if unk_64 is not 0
    void **unk_64; // of ModelNodeData; if there is any, the program needs anim_program_nodes and what follows it
};

// The nodes that the program works on, for RS_animReachHandle, which it calls.
struct AnimProgramNodes {
    AnimNode *nodes;
    AnimJoint *joints;
    ModelRestNode *rest_nodes;
    ModelRestJoint *rest_joints;
};

// One step on the way from the model's root to a node, for RS_animReachHandle. The programs have lists of them with ANIM_PATH_END in node at the end.
struct AnimPathStep {
    u16 node; // the number of a node, or of a joint with ANIM_PATH_IS_JOINT
    u16 matrix; // which of anim_node_matrices it gets
};

enum { ANIM_PATH_IS_JOINT = 0x4000, ANIM_PATH_NUMBER = 0x3fff, ANIM_PATH_END = 0xffff };

extern "C" {

extern void *last_curve_states_end; // the end of those of the track's states that the clip has a curve for: AnimCurveEval leaves the others alone
extern AnimProgramNodes anim_program_nodes;
extern Matrix34 anim_node_matrices[ANIM_MAX_NODES]; // where the nodes are: those that anim_ready_matrices has a bit for
extern unsigned int anim_ready_matrices[ANIM_MAX_NODES / 32];

void AnimProgramCall(unsigned char *code, int code_size, AnimProgramData *data, float seconds, float time, float rate); // time: in frames
void AnimLibCallback(); // the program calls RS_animReachHandle with it
void AnimCurveEval(const AnimCurve *curve, AnimCurveState *state, float time); // works out the value of a curve at a time, in frames
void RS_mtxGetAnglesRad(Vec3 *angles, const MatrixValue *matrix, RotationOrder order); // the angles that a matrix turns by, in radians
// Bends two joints, such as an arm, so that their end reaches a handle.
void RS_animReachHandle(AnimJoint *start, const AnimPathStep *start_path, const Vec3 *start_angles, AnimJoint *middle, const AnimPathStep *middle_path,
                 const Vec3 *middle_angles, const AnimNode *effector, const AnimPathStep *effector_path, const AnimNode *handle, const AnimPathStep *handle_path,
                 const Vec3 *pole, float twist);
void RS_animForgetNodeMatrices(); // no matrix in anim_node_matrices is ready

}

#endif
