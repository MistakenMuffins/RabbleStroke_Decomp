#ifndef DECOMPOSE_H
#define DECOMPOSE_H

// Objects that break into pieces.

#include "models/model.h"
#include "objects/object.h"

// One piece.
struct OBJDecomposeChild : R3Object {
    int part; // of the parent's model

    OBJDecomposeChild(int type) : R3Object(type) { part = 0; }
    static OBJDecomposeChild *RS_create(int type) NAMED(OBJDecomposeChild__RS_create); // makes one, without a model
    int RS_init(const char *model_name, int part) NAMED(OBJDecomposeChild__RS_init);
    virtual void RS_delete();
};

// OBJDecomposeBase::RS_initFromLevel gives the fields their values.
struct OBJDecomposeBase : R3Object {
    OBJDecomposeChild *children[20];
    AnimRange animation;
    float frame;
    float control; // from 0 to 1, what the model's part "ctrl_control" gets
    float control_speed;
    int control_part;
    unsigned int child_count;
    unsigned int has_animation : 1;
    unsigned int has_control : 1;
    unsigned int has_children : 1;
    unsigned int is_playing : 1;

    OBJDecomposeBase(int type) NAMED(OBJDecomposeBase__ctor);

    int RS_hasAnimation() const { return has_animation; }
    void RS_initFromLevel(L3Dobject *l3d_obj) NAMED(OBJDecomposeBase__RS_initFromLevel);
    virtual void RS_update();
    virtual void RS_delete();
    virtual void RS_draw(int mode);
    virtual void RS_userEvent(unsigned int event, int number, float value);
};

extern "C" {

// Gives one its model. part: the node of the parent that it belongs to. Returns whether there is such a model.
void RS_decomposeSetPlaying(OBJDecomposeBase *object, int is_playing);
void RS_decomposeSetTime(OBJDecomposeBase *object, float seconds); // for the whole way of its part "ctrl_control"

}

#endif
