#include "animation/anim_program.h"
#include "animation/animation.h"
#include "cutscene/cutscene.h"
#include "models/model.h"
#include "models/model_file.h"

// A part of a color as a byte, between 0 and 255.
#define TO_BYTE(value) ((value) < 255.0f ? (value) > 0.0f ? (unsigned char)(value) : 0 : 255)

// Divides the memory for the values of a track: first those of the nodes, then of the joints, the cameras, the lights and the curves, and the others at
// the end.
static inline void RS_setTrackMemory(AnimState *animation, int track, float *values)
{
    animation->tracks[track].nodes = (AnimNode *)values;
    animation->tracks[track].joints = (AnimJoint *)&animation->tracks[track].nodes[animation->nodes->data->transform_count];
    animation->tracks[track].cameras = (AnimCamera *)&animation->tracks[track].joints[animation->nodes->data->joint_count];
    animation->tracks[track].lights = (AnimLight *)&animation->tracks[track].cameras[animation->nodes->data->camera_count];
    animation->tracks[track].curves = (AnimCurveState *)&animation->tracks[track].lights[animation->nodes->data->light_count];
    animation->tracks[track].values = (unsigned char *)&animation->tracks[track].curves[animation->nodes->data->curve_count];
}

extern "C" {

// Gives a track the model's own values: those that it has without an animation.
void RS_animSetTrackToRest(AnimState *animation, unsigned char track)
{
    unsigned int i;

    for (i = 0; i < animation->nodes->data->transform_count; i++)
        animation->tracks[track].nodes[i] = animation->nodes->data->rest_nodes[i].node;
    for (i = 0; i < animation->nodes->data->joint_count; i++)
        animation->tracks[track].joints[i] = animation->nodes->data->rest_joints[i].joint;
    for (i = 0; i < animation->nodes->data->camera_count; i++)
        animation->tracks[track].cameras[i] = animation->nodes->data->rest_cameras[i].camera;
    for (i = 0; i < animation->nodes->data->light_count; i++)
        animation->tracks[track].lights[i] = animation->nodes->data->rest_lights[i].light;
    if (animation->nodes->data->rest_values_size)
        RS_memCopy(animation->tracks[track].values, animation->nodes->data->rest_values, animation->nodes->data->rest_values_size);
}

// Works a track out for a time in its clip, in frames: runs the program that the model has for that. Whoever wants to know that the model has moved
// (AnimState::changes) is told, even if the track is not used.
void RS_animUpdateTrack(AnimState *animation, unsigned char track, float time)
{
    animation->changes = 255;
    if (animation->RS_isTrackUsed(track)) {
        AnimProgramData data;
        AnimClip *clip = animation->tracks[track].clip;

        data.evaluate = AnimCurveEval;
        data.nodes = animation->tracks[track].nodes;
        data.joints = animation->tracks[track].joints;
        data.cameras = animation->tracks[track].cameras;
        data.lights = animation->tracks[track].lights;
        data.curves = animation->tracks[track].curves;
        data.values = animation->tracks[track].values;
        data.clip_curves = clip->curves;
        *(AnimCurveState **)&last_curve_states_end = &data.curves[clip->curve_count];
        data.unk_64 = animation->nodes->data->unk_64;
        if (data.unk_64) {
            data.callback = AnimLibCallback;
            anim_program_nodes.joints = animation->tracks[track].joints;
            anim_program_nodes.nodes = animation->tracks[track].nodes;
            anim_program_nodes.rest_joints = animation->nodes->data->rest_joints;
            anim_program_nodes.rest_nodes = animation->nodes->data->rest_nodes;
            RS_animForgetNodeMatrices();
        }
        // The program has its own constants in r2 while it runs (AnimProgramCall); probably no interrupt may come then because of that.
        int were_enabled = OSDisableInterrupts() ? 1 : 0;
        AnimProgramCall(animation->nodes->data->code, animation->nodes->data->code_size, &data, time * (1.0f / FRAMES_PER_SECOND), time, FRAMES_PER_SECOND);
        OSRestoreInterrupts(were_enabled);
    }
}

// Puts a track at the start of one of the curves of its clip: finds the first key and the end of the keys, and the value there.
void RS_animCurveStart(AnimCurveState *state, const AnimCurve *curve)
{
    if (curve->flags & CURVE_IS_CONSTANT) {
        state->key = 0;
        state->time = 0.0f;
        state->end = 0;
        state->value = curve->scale;
        return;
    }

    const AnimCurveKey *key;
    int value_words; // how long a key is without its time, in 16 bits

    // Cubic keys have four floats. The others have the value and two factors of 24 bits, and a third one of 16 bits with CURVE_HAS_ALL_FACTORS. They all
    // start at the same place.
    if (curve->flags & CURVE_HAS_ALL_FACTORS) {
        key = &curve->keys;
        value_words = curve->flags & CURVE_IS_CUBIC ? 8 : 5;
    } else {
        key = &curve->keys;
        value_words = curve->flags & CURVE_IS_CUBIC ? 8 : 4;
    }
    state->key = key;
    if (curve->flags & (CURVE_FLOAT_TIMES | CURVE_IS_CUBIC)) {
        state->end = (const AnimCurveKey *)&key->words[(value_words + 2) * curve->key_count];
        state->time = key->timed.time;
        if (curve->flags & CURVE_IS_CUBIC)
            state->value = key->cubic.factors[3];
        else
            state->value = (float)key->timed.value * (1.0f / 16384.0f) * curve->scale;
    } else {
        state->end = (const AnimCurveKey *)&key->words[(value_words + 1) * curve->key_count];
        state->time = (float)key->packed.time * (1.0f / 128.0f);
        state->value = (float)key->packed.value * (1.0f / 16384.0f) * curve->scale;
    }
}

// Lets a track play a clip, from its start. values: memory for all that the track has, one part after the other, or 0 to keep the memory that it has. The
// curves that the clip doesn't have keep the value that the model has without an animation.
void RS_animStartTrack(AnimState *animation, unsigned char track, AnimClip *clip, float weight, float *values)
{
    unsigned int i;

    animation->tracks[track].clip = clip;
    animation->tracks[track].weight = weight;
    animation->tracks[track].joint_weights = 0;
    animation->tracks[track].node_weights = 0;
    if (!animation->RS_isTrackUsed(track)) {
        animation->used_tracks |= 1 << track;
        animation->used_track_count++;
    }
    if (values) {
        RS_setTrackMemory(animation, track, values);
    }
    for (i = 0; i < animation->tracks[track].clip->curve_count; i++)
        RS_animCurveStart(&animation->tracks[track].curves[i], (const AnimCurve *)animation->tracks[track].clip->curves[i]);
    for (; i < animation->nodes->data->curve_count; i++)
        animation->tracks[track].curves[i].value = animation->nodes->data->rest_curves[i];
}

// Gives how one of a model's lights is now. node: the number of the light, not of the node that it hangs on.
void RS_animGetLight(AnimState *animation, int track, CSLightValues *result, unsigned short node)
{
    AnimLight *light = &animation->tracks[track].lights[node];
    int hangs_on = animation->nodes->data->rest_lights[node].node;

    if (hangs_on)
        result->matrix = (const MatrixValue *)&animation->node_matrices[hangs_on - 1];
    else
        result->matrix = 0;
    result->type = animation->nodes->data->rest_lights[node].type;
    result->unk_14 = animation->nodes->data->rest_lights[node].unk_1b;
    result->unk_c = light->unk_10;
    result->unk_10 = light->unk_14;

    float red = light->color[0] * 128.0f;
    float green = light->color[1] * 128.0f;
    float blue = light->color[2] * 128.0f;
    result->r = TO_BYTE(red);
    result->g = TO_BYTE(green);
    result->b = TO_BYTE(blue);
    result->strength = light->strength;
}

// Stops a track.
void RS_animStopTrack(AnimState *animation, unsigned char track)
{
    if (animation->RS_isTrackUsed(track)) {
        animation->used_tracks &= ~(1 << track);
        animation->used_track_count--;
    }
}

// Sets how much a track counts when it is mixed with the others.
void RS_animSetTrackWeight(AnimState *animation, unsigned char track, float weight)
{
    animation->tracks[track].weight = weight;
}

// Sets how much each part of a model counts in a track: a weight for each joint, then one for each node; or 0: all the same. Returns those of the nodes.
float *RS_animSetTrackPartWeights(AnimState *animation, unsigned char track, float *weights, int has_inverse_weights)
{
    if (weights) {
        animation->tracks[track].joint_weights = weights;
        animation->tracks[track].node_weights = &weights[animation->nodes->data->joint_count];
        animation->tracks[track].has_inverse_weights = has_inverse_weights;
        return animation->tracks[track].node_weights;
    }
    animation->tracks[track].joint_weights = 0;
    animation->tracks[track].node_weights = 0;
    return 0;
}

// Sets what is called for each node while its matrix is worked out: before it is made (1) or after that (0).
void RS_animSetNodeCallback(AnimState *animation, AnimNodeCallback callback, int is_before, void *context)
{
    switch (is_before) {
    case 0:
        animation->node_callbacks.after = callback;
        animation->node_callbacks.after_context = context;
        break;
    case 1:
        animation->node_callbacks.before = callback;
        animation->node_callbacks.before_context = context;
        break;
    }
}

// Sets what is called for each joint while its matrix is worked out: before it is made (1) or after that (0).
void RS_animSetJointCallback(AnimState *animation, AnimNodeCallback callback, int is_before, void *context)
{
    switch (is_before) {
    case 0:
        animation->joint_callbacks.after = callback;
        animation->joint_callbacks.after_context = context;
        break;
    case 1:
        animation->joint_callbacks.before = callback;
        animation->joint_callbacks.before_context = context;
        break;
    }
}

// Gives how many bytes the weights of all joints and nodes take, see RS_animSetTrackPartWeights.
int RS_animGetPartWeightsSize(AnimState *animation)
{
    return (animation->nodes->data->joint_count + animation->nodes->data->transform_count) * sizeof(float);
}

// Gives which tracks play something: a bit for each.
int RS_animGetUsedTracks(AnimState *animation)
{
    return animation->used_tracks;
}

// Sets a number among the values of a track. offset: in bytes.
void RS_animSetTrackValue(AnimState *animation, unsigned char track, int offset, float value)
{
    *(float *)&animation->tracks[track].values[offset] = value;
}

// Sets a vector among the values of a track. offset: in bytes.
void RS_animSetTrackVector(AnimState *animation, unsigned char track, int offset, const Vec3 *value)
{
    *(Vec3 *)&animation->tracks[track].values[offset] = *value;
}

// Gives the values that a track has now.
const unsigned char *RS_animGetTrackValues(const AnimState *animation, int track)
{
    return animation->tracks[track].values;
}

// Gives a number among the values of a track. offset: in bytes.
float RS_animGetTrackValue(AnimState *animation, unsigned char track, int offset)
{
    return *(float *)&animation->tracks[track].values[offset];
}

// Gives the nodes of a track.
AnimNode *RS_animGetTrackNodes(AnimState *animation, unsigned char track)
{
    return animation->tracks[track].nodes;
}

// Gets the animation of a model instance ready. values: memory for the first track, one part after the other: see RS_modelNodesOffsetsToAddresses for how much.
void RS_animInit(AnimState *animation, float *values, Matrix34 *node_matrices, void *node_flags, ModelNodes *nodes)
{
    animation->nodes = nodes;
    animation->used_tracks = 0;
    animation->used_track_count = 0;
    animation->node_matrices = node_matrices;
    animation->node_flags = (unsigned char *)node_flags;
    animation->track_order = 0;
    animation->meshes = 0;
    animation->unk_17c = 0;
    animation->color.r = 255;
    animation->color.g = 255;
    animation->color.b = 255;
    animation->color.a = 255;
    animation->detail_bias = 0.0f;
    animation->node_callbacks.RS_clear();
    animation->joint_callbacks.RS_clear();
    RS_setTrackMemory(animation, 0, values);
    animation->root_joint = RS_animFindFirstJoint(animation);
}

// Turns the offsets in a clip's file into addresses, and gives its first and its last frame.
void RS_animClipPrepare(AnimClip *clip, float *first_frame, float *last_frame)
{
    unsigned int i;

    RS_FIX_OFFSET(clip->unk_4, clip);
    RS_FIX_OFFSET(clip->unk_8, clip);
    RS_FIX_OFFSET(clip->motion, clip);
    for (i = 0; i < clip->curve_count; i++)
        clip->curves[i] += (unsigned int)clip;
    *first_frame = clip->first_frame;
    *last_frame = clip->last_frame;
}

// Gives how one of a model's cameras is now.
void RS_animGetCamera(AnimState *animation, int track, ModelCamera *result, int camera)
{
    AnimCamera *values = &animation->tracks[track].cameras[camera];
    int node = animation->nodes->data->rest_cameras[camera].node;

    if (node)
        result->matrix = &animation->node_matrices[node - 1];
    else
        result->matrix = 0;
    // The lens from millimetres to inches, the angle to degrees.
    result->angle = atanf(values->film_height / (values->focal_length * (1.0f / 25.4f))) * (180.0f / 3.14159265f);
    result->near_distance = values->near_distance;
    result->far_distance = values->far_distance;
    result->unk_10 = values->unk_4;
    result->aspect = values->film_width / values->film_height;
    result->focus_distance = values->focus_distance;
}

// Gives the node that one of a model's cameras hangs on, from 1; 0: none.
int RS_animGetCameraNode(AnimState *animation, int camera)
{
    return animation->nodes->data->rest_cameras[camera].node;
}

// Finds where a node is. One that moves is a bone itself: it gives that and returns 0. One that stands still (RS_isStandingNode) hangs on a bone: it gives
// that one, from 1, or 0 for the model itself, and returns the node's place in its space.
Matrix34 *RS_modelNodesGetMatrix(ModelNodes *nodes, int node, int *bone)
{
    if (RS_isStandingNode(node)) {
        *bone = node & 0xffff;
        return &nodes->data->standing_matrices[nodes->data->standing_places[(node >> 16) & 0x7fff]];
    }
    *bone = node;
    return 0;
}

// Gives the matrix of one of the model's nodes, from 1, or of the whole for 0, with the transform applied. A number below 0 is one that stands still on a
// bone, see RS_modelNodesGetMatrix.
Matrix34 *RS_animGetPartMatrix(AnimState *animation, Matrix34 result, Matrix34 transform, int part)
{
    if (RS_isStandingNode(part)) {
        int bone = part & 0xffff;
        Matrix34 *place = &animation->nodes->data->standing_matrices[animation->nodes->data->standing_places[(part >> 16) & 0x7fff]];

        if (bone == 0) {
            PSMTXConcat(result, transform, *place);
        } else {
            Matrix34 matrix;
            PSMTXConcat(matrix, animation->node_matrices[bone - 1], *place);
            PSMTXConcat(result, transform, matrix);
        }
    } else if (part) {
        PSMTXConcat(result, transform, animation->node_matrices[part - 1]);
    } else {
        *(MatrixValue *)result = *(MatrixValue *)transform;
    }
    return (Matrix34 *)result;
}

// Gives the events in the file of a model, and how many there are. Cutscenes have them.
const CSEvent *RS_animGetEvents(AnimState *animation, unsigned int *count)
{
    *count = animation->nodes->data->event_count;
    return animation->nodes->data->events;
}

// Gives the texts in the file of a model: the names of its events, see CSEvent::name_offset.
const char *RS_animGetEventTexts(AnimState *animation)
{
    return animation->nodes->data->event_texts;
}

}
