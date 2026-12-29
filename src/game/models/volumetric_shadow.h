#ifndef VOLUMETRIC_SHADOW_H
#define VOLUMETRIC_SHADOW_H

// The volumetric shadows: each part of a model that throws one has a simple shape, which is stretched away from the light. The sides of all
// shapes are drawn into the alpha of the picture first, and then everything that is inside of them is made darker (RS_volumetricShadowsDarken).

#include "graphics/display_list.h"
#include "globals.h"
#include "graphics_library.h"
#include "models/mesh_draw.h"
#include "models/model.h"
#include "math/vector.h"
#include "graphics/view.h"
#include "graphics/viewport.h"

enum { SHADOW_LIGHT_DIRECTION = 0, SHADOW_LIGHT_POSITION = 1 };

struct ShadowLight {
    int kind; // SHADOW_LIGHT_...
    Vec3 vector; // the direction that it shines in, or its position
};

enum { FRAME_NUMBERS_HALF = 0x80000000 }; // half of all numbers that a frame can have (no address).

struct ShadowCaster {
    ShadowLight light;
    float length; // of the shadow
    int frame; // when the light was set
    ShadowLight local_light; // the same as the model sees it

    ShadowCaster() NAMED(ShadowCaster__ctor);

    void RS_init()
    {
        int other_frame = current_game->frame + FRAME_NUMBERS_HALF; // any but this one
        length = 15.0f;
        frame = other_frame;
    }
};

struct OLEMAsimpleShadow;

enum { SHADOW_NEAR_CAMERA = 1 }; // it may reach to what is too near for the camera to see

// One shadow in a view.
struct ShadowEntry {
    OLEMAsimpleShadow *shadow;
    ShadowCaster *caster;
    const void *model_data; // a BoneShadowModel or a PrimShadowModel
    Matrix34 *node_matrices; // of the model instance; 0 for a mini instance
    Matrix34 view_matrix;
    float near_length; // how far it reaches towards the light, and away from it
    float far_length;
    int frame; // mesh_frame when it was added
    unsigned char flags; // SHADOW_NEAR_CAMERA

    bool RS_isFarFromCamera() const { return !(flags & SHADOW_NEAR_CAMERA); }
};

// A shape of a model that throws a shadow.
enum { SHADOW_PRIM_BOX = 0, SHADOW_PRIM_BALL = 1 };
enum { SHADOW_BOX_CORNERS = 8, SHADOW_BALL_CORNERS = 12 };

struct ShadowPrim {
    Matrix34 matrix; // makes it from a box or circle with the size 1
    unsigned short node; // from 1, or 0
    unsigned char kind; // SHADOW_PRIM_...
};

struct PrimShadowModel {
    void *unk_0; // never set
    unsigned int count;
    ShadowPrim *prims;
};

struct BoneShadowModel {
    void *unk_0; // never set
    unsigned int count;
    const ClothShape *chains; // the second list of ModelNodeData::joint_connections: each link is a bone
};

enum { SHADOW_VIEWS = 2 };

// What both kinds of shadows have in common.
struct OLEMAsimpleShadow {
    unsigned int counts[SHADOW_VIEWS]; // of the entries
    ShadowEntry *entries[SHADOW_VIEWS];
    unsigned int capacity; // of each view
    int extension; // its place in Model::extensions

    virtual void RS_draw(const void *model_data, ShadowCaster *caster, ShadowEntry *entry, int is_stencil);
    virtual bool RS_add(const Sphere *sphere, Matrix34 *node_matrices, Matrix34 matrix, ShadowCaster *caster, const void *model_data);
    virtual void RS_start();
    virtual void RS_end();
    virtual int RS_drawAll(int is_hidden); // returns whether there were any
};

// Shadows of models with bones: a tube around each bone.
struct OLEMAboneShadow : OLEMAsimpleShadow {
    void *commands; // of the tube, a display list
    unsigned int commands_size;
    short (*circle)[2]; // its corners

    virtual void RS_draw(const void *model_data, ShadowCaster *caster, ShadowEntry *entry, int is_stencil);
    virtual bool RS_add(const Sphere *sphere, Matrix34 *node_matrices, Matrix34 matrix, ShadowCaster *caster, const void *model_data);
    virtual int RS_drawAll(int is_hidden) NAMED(OLEMAboneShadow__RS_drawAll);
    virtual void RS_start();
    virtual void RS_end();
};

// Shadows of the shapes in a model's file that are called "shadowcaster": boxes and balls.
struct OLEMAprimShadow : OLEMAsimpleShadow {
    void *box_commands;
    unsigned int box_commands_size;
    Vec3 *box_corners; // SHADOW_BOX_CORNERS for each of the eight ways that the light can come from: six around the box, and one of the other two
    void *ball_commands;
    unsigned int ball_commands_size;
    Vec3 *ball_corners; // 12, a circle
    unsigned int caster_capacity;
    unsigned int caster_count;
    ShadowCaster *casters; // for the mini instances of this frame, which have none of their own

    virtual void RS_draw(const void *model_data, ShadowCaster *caster, ShadowEntry *entry, int is_stencil);
    virtual bool RS_add(const Sphere *sphere, Matrix34 *node_matrices, Matrix34 matrix, ShadowCaster *caster, const void *model_data);
    virtual void RS_start();
    virtual void RS_end();
    virtual int RS_drawAll(int is_hidden) NAMED(OLEMAprimShadow__RS_drawAll);
};

// Which matrix a corner moves with in the display lists: three rows for each. The tube of a bone has all four, the others only the first two.
enum { SHADOW_MATRIX_NEAR = 0, SHADOW_MATRIX_FAR = 3 };
enum { BONE_MATRIX_NEAR_START = 0, BONE_MATRIX_NEAR_END = 3, BONE_MATRIX_FAR_START = 6, BONE_MATRIX_FAR_END = 9 };

extern "C" {

extern OLEMAboneShadow bone_shadows;
extern OLEMAprimShadow prim_shadows;
extern unsigned char views_have_shadows[SHADOW_VIEWS]; // whether a view has any
extern const unsigned char *level_shadow_alpha; // how dark they are, 0: there are none in this level
// Colors for the alpha of the picture: what it is at first, and what a side changes it by, probably.
extern Color shadow_side_color;
extern Color volumetric_shadow_draw_color;
extern Color volumetric_shadow_count_color;

int RS_volumetricShadowGetReach(OLEMAsimpleShadow *shadow, Matrix34 matrix, const Sphere *sphere, const ShadowCaster *caster, float *near_length, float *far_length,
    bool *is_near_camera);
void RS_volumetricShadowsSetupDraw(OLEMAsimpleShadow *shadow); // sets up the drawing of the sides
int RS_volumetricShadowIsInView(OLEMAsimpleShadow *shadow, const Sphere *sphere, Matrix34 matrix, const ShadowCaster *caster); // whether the shadow is in view
void RS_volumetricShadowsEndDraw(OLEMAsimpleShadow *shadow); // sets back what they need
void RS_volumetricShadowDraw(ShadowEntry *entry, int is_stencil);
void RS_volumetricShadowsCreateEntries(OLEMAsimpleShadow *shadow, unsigned int capacity); // takes the memory for a level
void RS_volumetricShadowsFreeEntries(OLEMAsimpleShadow *shadow); // and frees it
// Makes the matrices for the tube around a bone: its two ends near the light, and the same two away from it.
void RS_boneShadowMakeMatrices(Matrix34 *results, const Vec3 *start, const Vec3 *end, const ShadowLight *light, Matrix34 matrix, float start_radius, float end_radius,
    float length, float far_length, float near_length);
void RS_boneShadowCreateTube(OLEMAboneShadow *shadow, unsigned int sides);
void RS_boneShadowInit(OLEMAboneShadow *shadow);
void RS_primShadowInit(OLEMAprimShadow *shadow);
void RS_primShadowCollectNode(const ModelShapeNode *node, ShadowPrim **next, unsigned short model_node); // makes the shapes of a node and of all below it
void RS_primShadowCountNode(const ModelShapeNode *node, unsigned int *count); // counts them
void RS_primShadowCreateBox(OLEMAprimShadow *shadow); // makes the box
void RS_primShadowCreateBall(OLEMAprimShadow *shadow); // makes the ball
void RS_primShadowAddMini(OLEMAprimShadow *shadow, MiniInstance *instance, Matrix34 matrix, float length);

// The functions of their model extensions, see ModelExtension.
void *RS_collectPrims(Model *model);
void RS_primShadowFreeModel(void *model_data);
void *RS_boneShadowCreateModel(Model *model);
void RS_boneShadowFreeModel(void *model_data);
void *RS_volumetricShadowCreateCaster(void *model_data, ModelInstance *instance);
void RS_volumetricShadowFreeCaster(void *model_data, void *caster, ModelInstance *instance);
bool RS_boneShadowAddInstance(void *model_data, void *caster, ModelInstance *instance, Matrix34 matrix, int mode, void *user);
bool RS_primShadowAddInstance(void *model_data, void *caster, ModelInstance *instance, Matrix34 matrix, int mode, void *user);

}

inline void RS_getMatrixPosition(Vec3 &result, const Matrix34 &matrix) { result.RS_set(matrix[0][3], matrix[1][3], matrix[2][3]); }

// Counts the shapes of a node, and of all nodes below it. RS_collectPrims has it as well as RS_primShadowCountNode.
inline void RS_countShadowPrims(const ModelShapeNode *node, unsigned int *count)
{
    const ModelVolume *volume = node->volumes.volumes;

    for (unsigned int i = 0; i < node->volumes.count; i++) {
        switch (volume->type) {
        case VOLUME_BOX:
            volume = volume->RS_getAfterBox();
            (*count)++;
            break;
        case VOLUME_SPHERE:
            volume = volume->RS_getAfterSphere();
            (*count)++;
            break;
        }
    }
    for (unsigned int i = 0; i < 8; i++) {
        if (node->children[i])
            RS_primShadowCountNode(node->children[i], count);
    }
}

// Write a command that draws, and one corner of it: its matrix, its position, and the color that all share.
#define RS_WRITE_DRAWING(command, primitive, count) \
    { \
        *(command)++ = (primitive); \
        *(u16 *)(command) = (count); \
        (command) += sizeof(u16); \
    }
#define RS_WRITE_CORNER(command, matrix, corner) \
    { \
        *(command)++ = (matrix); \
        *(command)++ = (corner); \
        *(command)++ = 0; \
    }

#endif
