#ifndef SIMPLE_SHAPE_H
#define SIMPLE_SHAPE_H

// Simple shapes made of a few points that bend what is seen through them: heat, shields, shock waves. They are kept in a list for each view and drawn together.
// point_lights.h has the functions for one.

#include "level_data/point_lights.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

enum { SIMPLE_SHAPE_MATERIAL_COUNT = 9, SIMPLE_SHAPE_VIEW_COUNT = 2 };

// form. The points of the first are in the world, those of the others are placed by the matrix. A ball has its center and radius instead of points.
enum {
    SIMPLE_SHAPE_WORLD_POINTS = 0, // these two: a polygon
    SIMPLE_SHAPE_POINTS = 1,
    SIMPLE_SHAPE_AROUND_CAMERA = 2, // the side of a wide cylinder with the camera in its middle; it has no matrix
    SIMPLE_SHAPE_CIRCLE = 3,
    SIMPLE_SHAPE_BALL = 4,
    SIMPLE_SHAPE_MODEL = 5
};

// Bits of kind.
enum {
    SIMPLE_SHAPE_FADES = 1, // it is not seen from far away
    SIMPLE_SHAPE_ALWAYS = 2, // it is drawn even if it is not in view
    SIMPLE_SHAPE_SECOND_MESHES = 16, // the second meshes of the model are drawn, see RS_modelQueueAdd
    SIMPLE_SHAPE_TWO_SIDES = 4, // the inside of the model is drawn first, then the outside
    SIMPLE_SHAPE_UNK_8 = 8 // the model is not tested for being in view, and it is drawn with MESH_ONE_NODE
};

struct AnimState;

struct SimpleShape {
    unsigned char kind;
    unsigned char form;
    unsigned char material;
    unsigned char unk_3;
    unsigned short point_count;
    unsigned char opacity[SIMPLE_SHAPE_VIEW_COUNT]; // in each view
    const Vec3 *points;
    Vec3 *texture_places; // where each point is in the texture: x and z, from 0 to 1; or 0
    AnimState *model; // for SIMPLE_SHAPE_MODEL
    Color color;
    float radius_scale; // of SIMPLE_SHAPE_AROUND_CAMERA
    Sphere sphere; // around it
    MatrixValue matrix; // where it is
    SimpleShape *next[SIMPLE_SHAPE_VIEW_COUNT]; // that is drawn in this view
};

struct SimpleShapes {
    Material materials[SIMPLE_SHAPE_MATERIAL_COUNT];
    BendSettings settings[SIMPLE_SHAPE_MATERIAL_COUNT]; // of the materials
    TextureObject textures[SIMPLE_SHAPE_MATERIAL_COUNT];
    unsigned char has_material[SIMPLE_SHAPE_MATERIAL_COUNT]; // whether RS_postInstanceInitMaterial has made it
    unsigned char views; // that had some to draw, one bit for each
    unsigned char unk_cb2[0xcb4 - 0xcb2];
    SimpleShape *first[SIMPLE_SHAPE_VIEW_COUNT];
};

extern "C" {

extern SimpleShapes *post_instances;

// Draws the side of a round thing, without its ends. matrix: 0 if it is around the camera.
void RS_postInstanceDrawCylinder(int part_count, Matrix34 matrix, float radius, float bottom, float top);

void RS_postInstanceMakeTexCoords(SimpleShape *shape, const Vec3 *points, int point_count); // makes what is drawn of it
void RS_postInstanceInitMaterial(int material); // makes the texture for one
void RS_postInstanceDraw(SimpleShape *shape, int view); // draws one

}

#endif
