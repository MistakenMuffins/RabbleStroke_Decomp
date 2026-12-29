// The class CLOTHmanager.

class type_info;
#pragma implementation "CLOTHmanager"

#include "characters/character.h"
#include "models/model.h"
#include "objects/cloth.h"
#include "system/array_code.h"

// Removes the cloth of an object, with all of its pieces.
CLOTHmanager::~CLOTHmanager()
{
    for (unsigned int i = 0; i < cloths.RS_getCount(); i++)
        delete cloths[i];
    cloths.RS_clear();
}

// Makes the cloth of an object, if its model has any.
CLOTHmanager *CLOTHmanager::RS_create(R3Object *object)
{
    if (!RS_animGetJointConnection(RS_modelInstanceGetAnimation(object->model_handle), 0, 0))
        return 0;
    return new CLOTHmanager(object);
}

// Constructor of the cloth manager of an object: makes a cloth for each piece in its model.
CLOTHmanager::CLOTHmanager(R3Object *object) : cloths(0), are_moved(0)
{
    this->object = object;

    AnimState *animation = RS_modelInstanceGetAnimation(object->model_handle);
    ClothShape *shape = RS_animGetJointConnection(animation, 0, 0);
    CLOTH *cloth = 0;

    cloths.RS_clear();
    while (shape) {
        cloth = new CLOTH(this->object);
        cloth->RS_init(shape);
        cloths.RS_add(cloth);
        are_moved.RS_add(true);
        shape = RS_animGetJointConnection(animation, cloths.RS_getCount(), 0);
    }
}

// Lets all cloth of an object hang as in the animation, after the object was put somewhere else.
void CLOTHmanager::RS_reset()
{
    if (object->model_handle)
        RS_modelInstanceUpdatePose(object->model_handle);
    for (unsigned int i = 0; i < cloths.RS_getCount(); i++)
        cloths[i]->RS_reset();
}

// Sets how much the air slows the cloth of an object down.
void CLOTHmanager::RS_setDrag(float amount)
{
    for (unsigned int i = 0; i < cloths.RS_getCount(); i++)
        cloths[i]->RS_setDrag(amount);
}

// Sets how strongly the wind pushes the cloth of an object.
void CLOTHmanager::RS_setWindStrength(float strength)
{
    for (unsigned int i = 0; i < cloths.RS_getCount(); i++)
        cloths[i]->RS_setWindStrength(strength);
}

// Sets whether the cloth of an object looks at how the object moves.
void CLOTHmanager::RS_setFollowsObject(int follows_object)
{
    for (unsigned int i = 0; i < cloths.RS_getCount(); i++)
        cloths[i]->follows_object = follows_object;
}

// Sets whether the ground stops the cloth of an object.
void CLOTHmanager::RS_setGroundEnabled(int is_enabled)
{
    for (unsigned int i = 0; i < cloths.RS_getCount(); i++)
        if (cloths[i]->ground)
            cloths[i]->ground->is_enabled = is_enabled;
}

// Updates the cloth of an object for one frame.
void CLOTHmanager::RS_update(float frame_time) // frame_time. RS_update takes the time from where the callers have it
{
    if (object->model_handle)
        RS_modelInstanceUpdatePose(object->model_handle);
    for (unsigned int i = 0; i < cloths.RS_getCount(); i++)
        if (are_moved[i])
            cloths[i]->RS_update();
}
