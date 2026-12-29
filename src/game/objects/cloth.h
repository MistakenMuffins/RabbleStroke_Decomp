#ifndef CLOTH_H
#define CLOTH_H

// Cloth that hangs on the model of an object, such as a cape: its corners are nodes of the model, and a PHYSICScloth moves them.

#include "system/array.h"
#include "collision/clsn.h"
#include "objects/object.h"
#include "physics/physics.h"
#include "math/vector.h"

// A corner of the cloth. The bones for the volumetric shadows are stored in the same way (OLEMAboneShadow::RS_draw): there it is an end of a bone.
struct ClothVertex {
    unsigned short unk_0;
    unsigned short node; // of the model, counted from 1
    float hold; // how much it stays where the animation has it: 0 not at all, 1 entirely. For a shadow: the radius of the bone at this end
};

// An edge of the cloth. There is a spring for each. For a shadow: a bone.
struct ClothLink {
    ClothVertex a;
    ClothVertex b;
};

// One piece of cloth in the data of a model, or some of the bones for its shadow, see ModelNodeData::joint_connections.
struct ClothShape {
    unsigned int link_count;
    ClothLink *links;
};

struct AnimState;

// A piece of cloth of a model, or 0 if there are not so many.
extern "C" ClothShape *RS_animGetJointConnection(const AnimState *animation, unsigned int index, int version);

// Two vertices that are connected to one and are not in one line with it. -1: there is none.
struct ClothNeighbours {
    short a;
    short b;
};

inline void RS_setSpeed(Transform &transform, float speed) { transform.speed = speed; }
inline float RS_getSpeed(const Transform &transform) { return transform.speed; }

struct CLOTH {
    R3Object *object;
    Transform transform; // of the object, in the last update
    PHYSICScloth *cloth; // has one particle for each vertex
    ClothShape *shape;
    unsigned short vertex_count;
    Matrix34 **matrices; // of the vertices' nodes, in the model
    Matrix34 **parent_matrices; // of the nodes that these hang on; 0 for one without
    Array<ClothVertex> vertices;
    Array<unsigned short> leaves; // the vertices that nothing hangs on
    Array<short> parents; // for each vertex the one that it hangs on, or -1
    Array<ClothNeighbours> neighbours; // of each vertex
    Array<PHYSICScollisionSphere *> spheres; // the balls of the object's model
    Array4 unk_ac; // not used anywhere
    float stiffness; // of the springs; 1 at first
    float hold; // at least this much hold for every vertex; if limits_hold is 0, how far one can be from its place in the animation
    int moves_along; // whether the cloth is taken along at once when the object moves
    int limits_hold;
    int follows_object; // whether it looks at how the object moves
    ModelBalls *balls; // or 0
    PHYSICScollisionGame *ground;

    CLOTH(R3Object *object) NAMED(CLOTH__ctor);
    virtual ~CLOTH();
    virtual void RS_init(ClothShape *new_shape) NAMED(CLOTH__RS_init); // makes everything for a piece of cloth
    virtual void RS_free() NAMED(CLOTH__RS_free); // the opposite

    unsigned int RS_getVertexCount() const { return vertex_count; }
    Matrix34 *RS_getMatrix(unsigned int vertex) const { return matrices[vertex]; }
    Matrix34 *RS_getParentMatrix(unsigned int vertex) const { return parent_matrices[vertex]; }

    void RS_reset() NAMED(CLOTH__RS_reset); // lets it hang as in the animation, after the object was put somewhere else
    int RS_collectVertices(Array<ClothVertex> &result) const NAMED(CLOTH__RS_collectVertices); // every vertex of the shape once; returns how many
    int RS_isCorner(int middle, int a, int b) const NAMED(CLOTH__RS_isCorner); // whether three particles are at three places that are not in one line
    void RS_findNeighbours(Array<ClothNeighbours> &result) const NAMED(CLOTH__RS_findNeighbours);
    void RS_findNodes() NAMED(CLOTH__RS_findNodes); // the matrices, and which vertex hangs on which
    void RS_placeParticles() NAMED(CLOTH__RS_placeParticles); // where the animation has them, seen from the object
    void RS_makeSprings() NAMED(CLOTH__RS_makeSprings);
    void RS_makeColliders() NAMED(CLOTH__RS_makeColliders); // the balls and the ground
    void RS_poseModel() NAMED(CLOTH__RS_poseModel); // moves the nodes of the model to where the particles are
    void RS_moveSpheres() NAMED(CLOTH__RS_moveSpheres); // to where the model is now
    void RS_moveHeldParticles() NAMED(CLOTH__RS_moveHeldParticles); // those that have no mass go where the animation has them
    void RS_updateNormals() NAMED(CLOTH__RS_updateNormals);
    void RS_step(float seconds) NAMED(CLOTH__RS_step);
    void RS_update() NAMED(CLOTH__RS_update); // once in each frame
    void RS_setDrag(float amount) NAMED(CLOTH__RS_setDrag);
    void RS_setWindStrength(float strength) NAMED(CLOTH__RS_setWindStrength);
    void RS_setParticleIds() NAMED(CLOTH__RS_setParticleIds); // the numbers of the nodes
};

#endif
