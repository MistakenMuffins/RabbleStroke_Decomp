#ifndef MODEL_QUEUE_H
#define MODEL_QUEUE_H

// Models that are drawn at the end of a view, because they are transparent: the farthest one first.

#include "models/model.h"
#include "math/vector.h"

enum { MAX_QUEUED_MODELS = 256 };

struct QueuedModel {
    union {
        AnimState *animation;
        MiniInstance *instance;
    };
    int flags; // these, matrix, is_second, detail, shade, unlit_part, view and sphere are the arguments of RS_animDraw or RS_miniInstanceDraw
    MatrixValue matrix;
    unsigned char is_second;
    unsigned char is_mini; // which of the two it is
    int detail;
    int shade;
    float unlit_part; // how much of it looks as if it was fully lit
    unsigned char view;
    Sphere *sphere;
    unsigned char light_set; // how everything was set when it came into the queue
    float bump_scale; // ShadingState::bump_scale
    Color color; // of a mini instance
    int fog_flags;
    unsigned int light_numbers;
};

extern "C" {

extern unsigned short model_queue_count; // how many there are
extern QueuedModel model_queue[MAX_QUEUED_MODELS];
extern unsigned short model_queue_order[MAX_QUEUED_MODELS]; // in the order that they are drawn in
extern float model_queue_distances[MAX_QUEUED_MODELS]; // how far away each is

void RS_modelQueueDraw(); // draws all of them
void RS_modelQueueSort(int first, int last); // sorts a part of model_queue_order
void RS_modelQueueClear(); // forgets all of them
// Adds a model, or a mini instance. is_second: its second meshes. shade: as for RS_animDraw.
void RS_modelQueueAdd(AnimState *animation, Matrix34 matrix, int is_second, int flags, int detail, float distance, int shade, float unlit_part,
    unsigned char view, Sphere *sphere);
void RS_modelQueueAddMini(MiniInstance *instance, Matrix34 matrix, int is_second, int flags, int detail); // adds a mini instance
void RS_modelQueueSwap(int a, int b); // lets two of them change places

// The memory for the matrices of the instances of one frame.
extern int lbl_800A1E74; // 2 or 3, by the parameter of RS_meshDrawInit
extern int mesh_frame; // counts the frames
extern int is_mesh_frame_active; // 1: something may have been drawn since RS_meshDrawEndFrame, which then waits for the locked cache
extern float (*normal_scale_matrix)[4]; // a Matrix34 that RS_meshDrawSetNormalMatrix has set, or 0
extern Matrix34 *mixed_matrix_buffer;
extern int mixed_matrix_capacity; // how many there is room for
extern Matrix34 *next_mixed_matrix; // the next free one

}

// Lets two of them change places, like RS_modelQueueSwap.
inline void RS_swapQueued(int a, int b)
{
    unsigned short old = model_queue_order[a];
    model_queue_order[a] = model_queue_order[b];
    model_queue_order[b] = old;
}

#endif
