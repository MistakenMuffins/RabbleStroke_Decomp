#ifndef MESH_DRAW_H
#define MESH_DRAW_H

// Drawing the meshes of models.

#include "graphics_library.h"
#include "graphics_numbers.h"
#include "math_asm.h"
#include "models/model.h"
#include "models/model_queue.h"
#include "shading/shadow.h"
#include "shading/tev.h"
#include "graphics/view.h"

// In ModelMeshBatch::attributes: what its vertices have.
enum {
    VERTEX_POSITION_INDEX16 = 1, // these four: the index has 16 bits, not 8
    VERTEX_NORMAL_INDEX16 = 2,
    VERTEX_COLOR_INDEX16 = 4,
    VERTEX_TEXTURE_INDEX16 = 8,
    VERTEX_NORMAL = 0x800,
    VERTEX_TANGENTS = 0x1000, // with VERTEX_NORMAL: a normal and two tangents, each with its own index
    VERTEX_COLOR = 0x4000,
    VERTEX_TEXTURE = 0x8000
};

// In the formats of a model's file.
enum { FORMAT_8_BITS = 0, FORMAT_16_BITS = 1, FORMAT_FLOAT = 2 };
enum { FORMAT_TANGENTS = 0x600000, FORMAT_MOVED = 0x800000 }; // moved: by the processor, see RS_meshMoveVertices

// In VertexFormats::skipped: what the vertices have but the drawing does not need.
enum { SKIP_TANGENTS = 1, SKIP_NORMALS = 2, SKIP_TEXTURE = 4, SKIP_COLORS = 8 };

// In flags of RS_meshDrawBatches and of what calls it, besides INSTANCE_FLAG_...; and in its detail flags.
enum { MESH_NO_LIGHTS = 1, MESH_NO_MATERIAL = 4, MESH_FARTHEST_DETAIL = 8, MESH_NEAREST_DETAIL = 0x10, // the parts that are for far away, or for near the camera
    MESH_DETAIL_BY_BIAS = 0x100, // the distance for that is AnimState::detail_bias
    MESH_UNK_200 = 0x200, MESH_ONE_NODE = 0x400, MESH_FARTHEST_FIRST = 0x800, MESH_ONLY_TANGENTS = 0x1000, MESH_UNK_2000 = 0x2000, MESH_PLAIN_NORMALS = 0x4000,
    MESH_ONLY_FADED = 0x10000, // only the batches that are faded in or out now; the others were drawn already
    MESH_IN_SPHERE = 0x20000, // only the batches that touch the sphere that is given
    MESH_ONLY_NORMALS = 0x40000, MESH_NORMALS_AND_TEXTURE = 0x80000, MESH_TANGENTS_AND_TEXTURE = 0x100000 // these and MESH_ONLY_TANGENTS: without the colors, and more
};
// With all of these a material is drawn as a simpler kind, for far away.
enum { DRAW_SIMPLER_KINDS = DRAW_WITHOUT_LIGHT_BUMPS | DRAW_WITHOUT_BUMPS | DRAW_WITHOUT_COLOR_BUMPS };
enum { DETAIL_UNK_40000000 = 0x40000000, DETAIL_UNK_80000000 = 0x80000000 };

// The parts of a model that are drawn at once.
enum { MAX_DRAWN_BATCHES = 128, MAX_LATE_BATCHES = 990, MAX_LATE_PARTS = 128 };

// The batches of one part that can be seen through.
struct LateBatches {
    ModelMesh *mesh;
    ModelMeshPart *part;
    ModelMeshBatchList **batches; // in late_batches
    unsigned char *alphas; // in late_batch_alphas
    unsigned int count;
};

// What the graphics chip reads for a node.
struct NodeDrawMatrices {
    Matrix34 matrix;
    float normal_matrix[3][3];
    float texture_matrix[19]; // the length is that of AnimState::matrix_size; only 12 are set, three rows of four
};

// What is in the locked cache while the matrices of the nodes are made and the batches are collected.
struct ModelDrawCache {
    Matrix34 matrix; // of the node
    Matrix34 bound_matrix; // the same for vertices that are placed in the model, not in the node
    Matrix34 normal_source; // what the matrix for the normals is made from, if it is another one
    unsigned char unk_90[0xa0 - 0x90];
    // These seven: the list of RS_drawMatricesStart. One half is filled while the other one is copied to main memory.
    unsigned char first_half[0x880 - 0xa0];
    unsigned char second_half[0x3070 - 0x880]; // its real length isn't known
    void *destination; // where the next half goes in main memory
    void *next_entry;
    int entries_left; // in this half
    int entries_of_half; // less one
    int half; // 0 or 1
    ModelMeshBatchList *batches[1]; // those that are solid; the real length isn't known
};

#define MODEL_DRAW_CACHE ((ModelDrawCache *)0xe0000000) // the processor's locked cache

extern "C" {

extern ModelMeshBatchList *solid_batches[MAX_DRAWN_BATCHES]; // what RS_miniInstanceDraw draws at once, and how solid each is
extern unsigned char solid_batch_alphas[MAX_DRAWN_BATCHES];
extern ModelMeshBatchList *late_batches[MAX_LATE_BATCHES]; // what RS_animDraw draws last, because it can be seen through, and how solid each is
extern unsigned char late_batch_alphas[MAX_LATE_BATCHES];
extern LateBatches late_parts[MAX_LATE_PARTS];
extern const unsigned char white_vertex_bytes[]; // for the parts that a batch does not have: all of its vertices read the same three bytes, 255 each
// For the parts of mini instances, from RS_miniPartsSetupMaterial for the calls of RS_miniPartDraw after it.
extern float mini_part_normal_scale; // how long the normals are for the material
extern int mini_part_attributes; // the attributes that the graphics chip knows; 0xffff: none

void fn_7F63C590(int index, int matrix); // takes a matrix for normals from the array of ARRAY_NORMAL_MATRICES
void fn_8003BA38(const float (*normal_matrix)[3], int matrix, float scale); // gives the graphics chip a matrix for normals, made longer
void fn_8003BAAC(const float (*normal_matrix)[3], int matrix, float scale); // the same, but for a matrix that the processor has written itself: it leaves the cache alone

// Gives the graphics chip the matrix of a model and one for its normals, which is kept in normal_matrix.
void fn_8003BB14(Matrix34 matrix, float (*normal_matrix)[3]);
void fn_8003BC20(Matrix34 matrix, Matrix34 normal_source, float (*normal_matrix)[3]); // the one for the normals is made from another matrix

// These make the matrices of the nodes in the locked cache.
void RS_drawMatricesStart(void *result, unsigned char count); // starts
void RS_drawMatricesAdd(int size, int has_normal_source); // the next one, from ModelDrawCache::matrix; the normals from it too, or from normal_source
void RS_drawMatricesAddMixed(const ModelNodeMix *items, unsigned int count, Matrix34 *node_matrices, Matrix34 *binds, unsigned char size); // count more, each from several nodes
void RS_meshMixMatrices(const ModelNodeMix *items, unsigned int count, Matrix34 *node_matrices, Matrix34 *binds, Matrix34 *bind, Matrix34 *result); // for vertices that the processor moves
void RS_drawMatricesFinish(); // copies the last ones to main memory
void fn_8003A940(); // waits until the locked cache has made all copies

void RS_animViewsFreeAll(); // makes all eight numbers of RS_animViewAllocate free
void RS_meshDrawInit(int has_three); // sets up the drawing of models at the start of the game
void RS_meshLoadMatrix(Matrix34 matrix, float scale); // gives the graphics chip the matrix of a model, and one for its normals

unsigned short RS_vertexFormatsSkipAttributes(VertexFormats *drawer, unsigned short attributes, unsigned int texture_count);
// Moves the vertices of a batch with its nodes, in the locked cache. positions_end and normals_end: where the lists end; nothing is read there.
void fn_8003BD44(void *new_positions, const void *positions, unsigned short position_type, unsigned char position_stride, void *new_normals, const void *normals,
    unsigned short normal_type, unsigned char normal_stride, const unsigned short *nodes, unsigned int node_count, const void *matrices, const void *positions_end,
    const void *normals_end, unsigned int end_mark);
int RS_meshMoveVertices(VertexFormats *drawer, ModelMeshBatch *batch, int group, AnimState *animation);
int RS_miniInstanceHasOnlyOneBatch(MiniInstance *instance); // whether it is only one batch that nothing is seen through
void RS_occlusionPlanesCreate(ModelBuffers *planes); // gets their memory
void RS_occlusionPlanesFree(ModelBuffers *planes); // and frees it
void RS_occlusionPlanesUpdate(ModelBuffers *planes, const ModelHidingShape *shapes, Matrix34 matrix, Matrix34 *node_matrices); // makes the planes of the shapes that hide something
int RS_occlusionPlanesHideBatch(ModelBuffers *planes, ModelMeshBatch *batch, Matrix34 matrix); // whether a batch is behind one of these shapes
// normal_matrices: one for each node, normal_matrix_size bytes each.
void RS_meshDrawBatches(VertexFormats *drawer, ModelMeshBatchList **batches, const unsigned char *alphas, unsigned int count, Color color, Material *material,
    int has_nodes, const unsigned char *normal_matrices, int normal_matrix_size, int flags, ModelShade *shade, int detail, int needs_arrays,
    unsigned char fog_mask, AnimState *animation, float scale);

}

// How high something is in the world that the camera sees at a place.
inline float RS_heightInWorld(const ViewCamera *camera, const Vec3 &place)
{
    return ((const Vec3 *)camera->facing_matrix[1][1])->RS_dot(place) + camera->facing_matrix[1][1][3];
}

// Tells the graphics chip where a batch has its positions and normals.
inline void RS_setBatchArrays(VertexFormats *drawer, ModelMeshBatch *batch)
{
    fn_7F637410(ATTRIBUTE_POSITION, batch->positions, drawer->position_sizes[batch->RS_getFormat()]);
    if (batch->normals)
        fn_7F637410(ATTRIBUTE_NORMAL, batch->normals, drawer->normal_sizes[batch->RS_getFormat()]);
    else
        fn_7F637410(ATTRIBUTE_NORMAL, white_vertex_bytes, 3);
}

// And the rest.
inline void RS_setBatchColors(VertexFormats *drawer, ModelMeshBatch *batch)
{
    if (batch->colors)
        fn_7F637410(ATTRIBUTE_COLOR_0, batch->colors, 4);
    if (batch->texture_coordinates)
        fn_7F637410(ATTRIBUTE_TEXTURE_0, batch->texture_coordinates, drawer->texture_coordinate_sizes[batch->RS_getFormat()]);
}

#endif
