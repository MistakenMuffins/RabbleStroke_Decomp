#ifndef CLSN_H
#define CLSN_H

#include "system/array.h"
#include "math/vector.h"

struct GroundHit;
struct PLAYER;

// Where the ball of a ClsnShape comes from, as CLSNhandler::RS_getShapePlace shows, which works out its center and radius.
enum ClsnShapeKind {
    CLSN_SHAPE_NODE = 0, // it is around a node of the object's model
    CLSN_SHAPE_MODEL = 1, // it is the one around the whole model
    CLSN_SHAPE_PLACE = 2, // it is at a place that was given, seen from the object
    CLSN_SHAPE_MODEL_BALL = 3 // one of the balls in the data of the model
};

// A part of the shape of what moves.
struct ClsnShape {
    int kind; // a ClsnShapeKind; CLSN_SHAPE_MODEL at first
    int node; // of the object's model that it moves with, or -1
    float radius;
    Vec3 local_center; // the center, for one at a place
    Vec3 world_center;
    int unk_24; // always 1; nothing reads this one and the next
    int unk_28; // always 0
    int ball; // for one from the model: which of ModelBalls

    void RS_reset()
    {
        kind = CLSN_SHAPE_MODEL;
        node = -1;
        radius = 0.0f;
        local_center.RS_clear();
        world_center.RS_clear();
        unk_24 = 1;
        unk_28 = 0;
    }

    // A ball around a node of the object's model.
    void RS_setAtNode(int new_node, float new_radius)
    {
        kind = CLSN_SHAPE_NODE;
        node = new_node;
        radius = new_radius;
        local_center.RS_clear();
        world_center.RS_clear();
        unk_24 = 1;
        unk_28 = 0;
    }

    // One of the balls in the model's own data.
    void RS_setModelBall(int new_ball)
    {
        kind = CLSN_SHAPE_MODEL_BALL;
        ball = new_ball;
        node = -1;
        radius = 0.0f;
        local_center.RS_clear();
        world_center.RS_clear();
        unk_24 = 1;
        unk_28 = 0;
    }

    // A ball that doesn't move with a node.
    void RS_setAtPlace(const Vec3 &center, float new_radius)
    {
        kind = CLSN_SHAPE_PLACE;
        node = -1;
        radius = new_radius;
        local_center = center;
        world_center.RS_clear();
        unk_24 = 1;
        unk_28 = 0;
    }
};

// The balls that a model has for collisions, in the volumes of one of its ModelShapes. ModelBallData: see model_balls.h.
struct ModelBallData;
struct ModelBalls {
    int count;
    ModelBallData *data;

    ModelBalls(int model, int shape) NAMED(ModelBalls__ctor); // shape: SHAPE_... (model.h)
    ~ModelBalls();
    int RS_getCount() const { return count; }
    void RS_getBall(Sphere *result, int ball, Matrix34 matrix) NAMED(ModelBalls__RS_getBall); // where one is now, if the model is at matrix
};

// For RS_addNodeBalls.
struct ClsnNode {
    int node; // of the object's model, or -1 at the end of a list
    float radius;
};

extern "C" Vec3 RS_hitsGetSurfaceVelocity(const Array<GroundHit> *hits, int index); // the velocity of what was hit; 0 for the landscape, and for something to stand on
// Lets something bounce off what it has hit: restitution is the part of its speed away from the surface that it keeps. friction changes its speed along
// the surface by this part of what the bounce has changed: below 0 it gets slower, above 0 faster.
extern "C" void RS_hitsBounceVelocity(const Array<GroundHit> *hits, Vec3 *velocity, int index, float restitution, float friction);

// Finds out where a moving object ends up when it hits something.
struct CLSNhandler {
    Array<ClsnShape> shapes; // the others
    ClsnShape shape; // the first one: the ball around all of them
    ModelBalls *model_balls; // or 0
    Array<GroundHit> hits;
    int object_handle; // that it belongs to
    int flags; // RAY_..., for RS_collideSweepRef. The constructor leaves them as they are: who makes it has to set them
    Array<unsigned int> hit_types; // the types of objects that it can run into; empty: all
    Array<int> hidden_handles; // and through these objects
    // it goes through all objects of these types: CLSNhandler::RS_listHiddenObjects puts them, up to MOST_HIDDEN_HANDLES in all, into the list of hidden
    // handles
    Array<unsigned int> hidden_object_types;
    int tries_whole_ball; // 1: looks first whether shape hits anything, and at the others only then
    int avoids_being_inside; // 1: if it is inside something before or after a move, it is pushed out
    float restitution; // 0 at first, the next one too; not 0 for a grenade, which jumps off what it hits
    float friction;
    float model_ball_scale; // makes the ball around the whole model larger, for a CLSN_SHAPE_MODEL
    float radius_scale; // and this one all of them; nothing changes it from 1

    // Puts a shape to where it is now.
    void RS_placeShape(ClsnShape *part, Matrix34 matrix)
    {
        CHECK(part);
        CHECK(matrix);
        Vec3 center;

        part->radius = CLSNhandler::RS_getShapePlace(&center, part, matrix);
        part->world_center = center;
    }
    void RS_placeShapes(Matrix34 matrix)
    {
        CHECK(matrix);
        for (unsigned int i = 0; i < shapes.RS_getCount(); i++)
            RS_placeShape(&shapes[i], matrix);
        if (&shape)
            RS_placeShape(&shape, matrix);
    }

    CLSNhandler(int shape_count) NAMED(CLSNhandler__ctor); // so many besides the first one
    virtual ~CLSNhandler();
    virtual void RS_init() NAMED(CLSNhandler__RS_init); // does nothing
    virtual void RS_addNodeBalls(const ClsnNode *nodes) NAMED(CLSNhandler__RS_addNodeBalls); // adds a ball around each of these nodes of the object's model
    virtual void RS_setObject(int object_handle) NAMED(CLSNhandler__RS_setObject); // that it belongs to; takes over the shape of its model
    virtual void RS_setBalls(const Sphere &first, const Sphere *others, unsigned int other_count) NAMED(CLSNhandler__RS_setBalls); // its shape is these balls
    virtual void RS_listHitTypes() NAMED(CLSNhandler__RS_listHitTypes); // these three: gets ready for RS_sweepBall
    virtual void RS_listHiddenObjects() NAMED(CLSNhandler__RS_listHiddenObjects);
    virtual void RS_updateFlags();
    virtual int RS_passesThroughHit(const GroundHit *hit, int hides_any) NAMED(CLSNhandler__RS_passesThroughHit); // whether it goes through what it has hit
    // Lets it go through an object until RS_listHiddenObjects. Returns 0 if there are too many.
    virtual int RS_ignoreObject(int handle) NAMED(CLSNhandler__RS_ignoreObject);
    // Finds the first thing on a way that it does not go through. Returns whether there is any.
    virtual int RS_sweepBall(const Vec3 &start, float radius, const Vec3 &direction, float length, GroundHit *hit) NAMED(CLSNhandler__RS_sweepBall);
    virtual int RS_sweepShape(const ClsnShape *shape, const Vec3 *way, GroundHit *hit) NAMED(CLSNhandler__RS_sweepShape); // the same for a shape that moves
    // Finds the first thing that any of its shapes runs into. is_inside: gets RS_hitStartsInside of the hit; first_shape: gets which one it was, or -1. Both can be 0.
    virtual int RS_sweepShapes(Matrix34 start, const Vec3 *way, GroundHit *hit, int *is_inside, int *first_shape) NAMED(CLSNhandler__RS_sweepShapes);
    virtual int RS_sweepShapesFromPlace(const Vec3 *position, const Quaternion *rotation, const Vec3 *way, GroundHit *hit) NAMED(CLSNhandler__RS_sweepShapesFromPlace); // RS_sweepShapes for one with a rotation
    virtual int clsn_unk_78(); // returns 0; nothing calls it
    // The same as RS_move, for a matrix; start = 0: from where the object is. asks: 0: nothing lets it through (RS_onHit is not called).
    virtual int RS_moveFromMatrix(Matrix34 start, const Vec3 *velocity, float seconds, Vec3 *new_position, Vec3 *new_velocity, int asks) NAMED(CLSNhandler__RS_moveFromMatrix);
    // RS_move for one with a rotation.
    virtual int RS_moveFromPlace(const Vec3 *position, const Quaternion *rotation, const Vec3 *velocity, float seconds, Vec3 *new_position, Vec3 *new_velocity) NAMED(CLSNhandler__RS_moveFromPlace);
    // Moves something from its place for so many seconds; gives where it is then and its new velocity. Returns whether it hit anything.
    virtual int RS_move(const Transform *start, const Vec3 *velocity, float seconds, Vec3 *new_position, Vec3 *new_velocity) NAMED(CLSNhandler__RS_move);
    // Turns something from one rotation to another if there is room. Returns whether anything was in the way.
    virtual int RS_turn(const Vec3 *position, const Quaternion *from, const Quaternion *to, Quaternion *result) NAMED(CLSNhandler__RS_turn);
    // Moves and turns something: velocity and target_rotation are changed to what is left of them. Returns whether it hit anything.
    virtual int RS_moveAndTurn(const Vec3 *position, const Quaternion *rotation, Vec3 *velocity, Quaternion *target_rotation, Vec3 *new_position, float seconds)
        NAMED(CLSNhandler__RS_moveAndTurn);
    // Moves the object of the handler with its own velocity, and turns it to target_rotation if that isn't 0. The new transform goes to result, or to
    // the object if that is 0. Returns whether it hit anything.
    virtual int RS_moveObject(float seconds, const Quaternion *target_rotation, Transform *result) NAMED(CLSNhandler__RS_moveObject);
    // The same, but the object stays as it is, and only what has changed goes into each of these, which can be 0.
    virtual int RS_testObjectMove(float seconds, const Quaternion *target_rotation, Vec3 *new_position, Quaternion *new_rotation, Vec3 *new_velocity) NAMED(CLSNhandler__RS_testObjectMove);
    // Asked about everything that it hits; velocity is seen from that. If it returns 0, it goes through. is_stuck: 1 from the three that stop it.
    virtual int RS_onHit(const Vec3 *velocity, const GroundHit *hit, int is_stuck);
    // Moves something on a way until it hits anything. Returns how far it gets, from 0 to 1. new_position and hit can be 0.
    virtual float RS_moveUntilHit(const Transform *start, const Vec3 *way, Vec3 *new_position, GroundHit *hit) NAMED(CLSNhandler__RS_moveUntilHit);
    // Moves something from its place in a direction for that distance, at most. Returns which part of it there was room for. bounces: it moves like RS_moveFromMatrix.
    virtual float RS_moveInDirection(Matrix34 start, const Vec3 *direction, float distance, Vec3 *new_position, int bounces) NAMED(CLSNhandler__RS_moveInDirection);
    // Looks ahead for so many seconds, in steps, if it goes on with this acceleration and drag (below 0: it gets slower). Returns when it hits something: from 0
    // for now to 1 for after that time. 0 also if it doesn't fly forward. hit can be 0.
    virtual float RS_getTimeToHit(const Transform *start, const Vec3 *acceleration, float drag, float seconds, GroundHit *hit, float step) NAMED(CLSNhandler__RS_getTimeToHit);
    // Whether it is inside something at a place. direction: where to look, 0 for forward; hit and first_shape as for RS_sweepShapes, but both can be 0.
    virtual int RS_isInside(Matrix34 start, const Vec3 *place, const Vec3 *direction, GroundHit *hit, int *first_shape) NAMED(CLSNhandler__RS_isInside);
    // Tries places on a line from place, so many of them from nearest to farthest, until there is one with room. Returns whether there is.
    virtual int RS_findRoomOnLine(float nearest, float farthest, Matrix34 start, const Vec3 *place, const Vec3 *direction, unsigned int count, Vec3 *new_position)
        NAMED(CLSNhandler__RS_findRoomOnLine);
    virtual int RS_findRoomAround(Matrix34 start, const Vec3 *place, Vec3 *new_position) NAMED(CLSNhandler__RS_findRoomAround); // looks for a place with room around this one
    // What it does when it can't go on: when it is between more than two things, when it would have to turn back, and when a hit makes no sense. Here all three
    // stop it. They return whether the move is over.
    virtual int RS_onStuck(Vec3 *velocity, const GroundHit *hit) NAMED(CLSNhandler__RS_onStuck);
    virtual int RS_onTurnBack(Vec3 *velocity, const GroundHit *hit) NAMED(CLSNhandler__RS_onTurnBack);
    virtual int RS_onBadHit(Vec3 *velocity, const GroundHit *hit) NAMED(CLSNhandler__RS_onBadHit);

    void RS_addHitType(unsigned int type)
    {
        hit_types.RS_add(type);
    }
    void RS_hideObjectsOf(unsigned int type)
    {
        hidden_object_types.RS_add(type);
    }
    void RS_hideObject(int handle)
    {
        hidden_handles.RS_add(handle);
    }
    float RS_getShapePlace(Vec3 *center, const ClsnShape *shape, Matrix34 matrix) NAMED(CLSNhandler__RS_getShapePlace);
    void RS_placeShapesAt(const Vec3 *position, const Quaternion *rotation) NAMED(CLSNhandler__RS_placeShapesAt); // moves its shapes there
    void RS_prepareSearch() NAMED(CLSNhandler__RS_prepareSearch); // calls its RS_listHitTypes, RS_listHiddenObjects and RS_updateFlags
};

struct CLSNhandlerGrenade : CLSNhandler {
    CLSNhandlerGrenade(int shape_count) : CLSNhandler(shape_count) {}
    virtual int RS_onTurnBack(Vec3 *velocity, const GroundHit *hit);
};

// For players.
struct PLAYERclsnHandler : CLSNhandler {
    PLAYER *player; // whose it is

    PLAYERclsnHandler(int shape_count) NAMED(PLAYERclsnHandler__ctor);
    virtual ~PLAYERclsnHandler();
    virtual void RS_listHiddenObjects() NAMED(PLAYERclsnHandler__RS_listHiddenObjects);
    virtual void RS_updateFlags() NAMED(PLAYERclsnHandler__RS_updateFlags); // with has_no_collision of the player he goes through all objects
    virtual int RS_onHit(const Vec3 *velocity, const GroundHit *hit, int is_stuck) NAMED(PLAYERclsnHandler__RS_onHit); // asks the player
    virtual void RS_initForPlayer(PLAYER *player) NAMED(PLAYERclsnHandler__RS_initForPlayer); // sets it up for him
};

enum { MOST_HIDDEN_HANDLES = 10 };

extern "C" {

// Two lists of the handler that moves something now, for RS_collideSweepRef.
// The types of objects that it can hit: the search skips all other objects.
extern unsigned int clsn_hit_type_count; // how many
extern int clsn_hit_types[]; // these
// The objects that it goes through, even if they have one of those types.
extern unsigned int clsn_hidden_handle_count; // how many
extern int clsn_hidden_handles[MOST_HIDDEN_HANDLES]; // these

void RS_hitRoundToZero(GroundHit *hit); // makes its numbers clean: what is nearly 0 becomes 0, and the hit is
                                        // not outside of the line
int RS_hitStartsInside(const GroundHit *hit); // whether what has hit something was inside of it from the
                                              // start
// The same for a reference.
inline int RS_isHitInside(const GroundHit &hit) { return RS_hitStartsInside(&hit); }
int RS_hitIsObject(const GroundHit *hit); // whether it is an object, and not the landscape
int RS_hitsContainObject(const Array<GroundHit> *hits, int object_handle); // whether this object is among what was hit

}

// For a player on foot.
struct PLAYERclsnHandlerActor : PLAYERclsnHandler {
    PLAYERclsnHandlerActor(int shape_count) NAMED(PLAYERclsnHandlerActor__ctor);
    virtual void RS_setObject(int object_handle) NAMED(PLAYERclsnHandlerActor__RS_setObject);
    virtual void RS_listHiddenObjects() NAMED(PLAYERclsnHandlerActor__RS_listHiddenObjects);
    virtual int RS_onStuck(Vec3 *velocity, const GroundHit *hit) NAMED(PLAYERclsnHandlerActor__RS_onStuck);
    virtual int RS_onTurnBack(Vec3 *velocity, const GroundHit *hit); // returns 0: he goes on
    virtual int RS_onBadHit(Vec3 *velocity, const GroundHit *hit) NAMED(PLAYERclsnHandlerActor__RS_onBadHit);
    virtual void RS_addNodeBalls(const ClsnNode *nodes);
    virtual void RS_setBalls(const Sphere &first, const Sphere *others, unsigned int other_count);
};

struct PLAYERclsnHandlerWalker : PLAYERclsnHandler {
    PLAYERclsnHandlerWalker(int shape_count) NAMED(PLAYERclsnHandlerWalker__ctor);
    virtual void RS_setObject(int object_handle) NAMED(PLAYERclsnHandlerWalker__RS_setObject);
    virtual void RS_listHiddenObjects() NAMED(PLAYERclsnHandlerWalker__RS_listHiddenObjects);
    virtual int RS_passesThroughHit(const GroundHit *hit, int hides_any) NAMED(PLAYERclsnHandlerWalker__RS_passesThroughHit);
    virtual int RS_onStuck(Vec3 *velocity, const GroundHit *hit) NAMED(PLAYERclsnHandlerWalker__RS_onStuck);
    virtual int RS_onTurnBack(Vec3 *velocity, const GroundHit *hit) NAMED(PLAYERclsnHandlerWalker__RS_onTurnBack);
    virtual int RS_onBadHit(Vec3 *velocity, const GroundHit *hit) NAMED(PLAYERclsnHandlerWalker__RS_onBadHit);
    virtual void RS_addNodeBalls(const ClsnNode *nodes);
    virtual void RS_setBalls(const Sphere &first, const Sphere *others, unsigned int other_count);
    virtual int RS_ignoreObject(int handle);
};

// For the speeder bike and the land speeder.
struct PLAYERclsnHandlerSpeeder : PLAYERclsnHandler {
    int chaser_handle; // these two: the handle of an object that he goes through as long as it has any health, or -1
    int rammer_handle;

    PLAYERclsnHandlerSpeeder(int shape_count) NAMED(PLAYERclsnHandlerSpeeder__ctor);
    virtual void RS_listHiddenObjects() NAMED(PLAYERclsnHandlerSpeeder__RS_listHiddenObjects);
    virtual int RS_sweepBall(const Vec3 &start, float radius, const Vec3 &direction, float length, GroundHit *hit) NAMED(PLAYERclsnHandlerSpeeder__RS_sweepBall);
    virtual int RS_onStuck(Vec3 *velocity, const GroundHit *hit) NAMED(PLAYERclsnHandlerSpeeder__RS_onStuck);
    virtual int RS_onTurnBack(Vec3 *velocity, const GroundHit *hit) NAMED(PLAYERclsnHandlerSpeeder__RS_onTurnBack); // it goes on after it has run into another speeder bike
    virtual int RS_onBadHit(Vec3 *velocity, const GroundHit *hit) NAMED(PLAYERclsnHandlerSpeeder__RS_onBadHit);
    virtual int RS_sweepShape(const ClsnShape *shape, const Vec3 *way, GroundHit *hit);
};

#endif
