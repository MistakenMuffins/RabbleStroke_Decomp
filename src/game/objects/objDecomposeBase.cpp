
class type_info;
#pragma implementation "OBJDecomposeBase"

#include "characters/character.h"
#include "globals.h"
#include "graphics/image.h"
#include "level_data/level_data.h"
#include "models/model.h"
#include "objects/decompose.h"
#include "physics/physics.h"
#include "stdlib.h"

// Sets up an object that breaks into pieces. Each locator of its model that has the name of another model gets a piece with that model. The name
// with "_an" at the end is that of its animation, and a part "ctrl_control" can move all of it.
void OBJDecomposeBase::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_objectSetModelByName(this, l3d_obj->RS_getCommon()->vrml, 0, 0);
    RS_l3dGetTransform(&RS_changeTransform(), l3d_obj);
    RS_applyTransform();
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_HARMLESS);

    OBJDecomposeChild *child = OBJDecomposeChild::RS_create(GRP_AI);
    ModelNodeSearch search;
    if (RS_modelNodeSearchStart(&search, model_handle, 0)) {
        do {
            if (child->RS_init(search.name, search.index)) {
                children[child_count++] = child;
                child = OBJDecomposeChild::RS_create(GRP_AI);
            }
        } while (RS_modelNodeSearchNext(&search));
    }
    has_children = child_count ? 1 : 0;
    child->RS_delete(); // the last one that was made has no model: deletes it

    char name[129];
    sprintf(name, "%s_an", ((L3Ddecompose *)l3d_obj)->model_name);
    AnimClip *clip = (AnimClip *)RS_textureFind(name, 0); // it finds any file in memory
    if (clip) {
        has_animation = 1;
        RS_modelInstancePrepareClip(model_handle, clip, &animation);
        RS_modelInstanceStartClip(model_handle, &animation, 0);
    }

    if (RS_modelNodeSearchStart(&search, model_handle, 1)) {
        do {
            if (fn_8003D4C8(search.name, "ctrl_control") == 0) {
                control_part = search.index;
                has_control = 1;
            }
        } while (RS_modelNodeSearchNext(&search));
    }
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates an object that breaks into pieces: plays its animation, moves its pieces to where the parts of its model are now,
// and updates them.
void OBJDecomposeBase::RS_update()
{
    WObject::RS_update();
    if (is_playing && (RS_hasAnimation() || has_control)) {
        frame += frame_seconds;
        control += frame_seconds * control_speed;
        if (control > 1.0f)
            is_playing = 0;
        if (has_control)
            RS_animSetTrackValue(&RS_modelInstance(model_handle)->animation, 0, control_part, control);
        RS_modelInstanceSetTrackFrame(model_handle, 0, frame);
        RS_modelInstanceUpdatePose(model_handle);
    }
    if (has_children) {
        Matrix34 matrix;

        Mtx43ToMtxScaled(&this->transform, matrix);
        for (unsigned int i = 0; i < child_count; i++) {
            OBJDecomposeChild *child = children[i];
            Transform transform;
            Matrix34 child_matrix;

            RS_modelGetNodeMatrix(child_matrix, model_handle, matrix, child->part);
            RS_transformFromMtxWithSpeed(&transform, child_matrix);
            transform.velocity = zero_vector;
            transform.speed = 0.0f;
            if (is_playing && !(frame_seconds < 0.000001f)) {
                Vec3 velocity;

                velocity.RS_setBehind(child->transform.position, transform.position, 1.0f / frame_seconds);
                if (!RS_isNear(velocity, zero_vector)) {
                    transform.velocity = velocity;
                    transform.speed = RS_vec3Length(&velocity);
                }
            }
            child->RS_changeTransform() = transform;
            child->RS_applyTransform();
            child->RS_update();
        }
    }
}

// Constructor of an object that breaks into pieces.
OBJDecomposeBase::OBJDecomposeBase(int type) : R3Object(type)
{
    child_count = 0;
    has_animation = 0;
    has_control = 0;
    has_children = 0;
    is_playing = 0;
    for (unsigned int i = 0; i < 20; i++)
        children[i] = 0;
}

// Removes an object that breaks into pieces, and the pieces.
void OBJDecomposeBase::RS_delete()
{
    for (unsigned int i = 0; i < child_count; i++) {
        children[i]->RS_delete();
        children[i] = 0;
    }
    RS_modelInstanceRemove(model_handle);
    delete this;
}

// Draws an object that breaks into pieces: itself, then its pieces.
void OBJDecomposeBase::RS_draw(int mode)
{
    RS_objectDrawModel(*this, mode, model_handle);
    for (unsigned int i = 0; i < child_count; i++)
        children[i]->RS_draw(mode);
}

// A level's script has an event for an object that is made of parts: event 0: its animation stops, any other: it plays. value: how many
// seconds its part "ctrl_control" takes for its whole way.
void OBJDecomposeBase::RS_userEvent(unsigned int event, int, float value)
{
    if (event) {
        RS_decomposeSetPlaying(this, 1);
        RS_decomposeSetTime(this, value);
    } else {
        RS_decomposeSetPlaying(this, 0);
        RS_decomposeSetTime(this, value);
    }
}

// Lets an object break into pieces, or stops that.
void RS_decomposeSetPlaying(OBJDecomposeBase *object, int is_playing)
{
    object->is_playing = is_playing;
}

// Sets how long an object that breaks into pieces takes for the whole way of its part "ctrl_control".
void RS_decomposeSetTime(OBJDecomposeBase *object, float seconds)
{
    object->control_speed = 1.0f / seconds;
}
