// The classes OBJelevatorPlatform, OBJelevatorPlatformAI and StandOnBase.

class type_info;
#pragma implementation "OBJelevatorPlatform"
#pragma implementation "OBJelevatorPlatformAI"
#pragma implementation "StandOnBase"

#include "audio/events.h"
#include "characters/character.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "models/model.h"
#include "objects/object.h"

extern "C" {

void RS_elevatorPlatformFree(R3Object *object);

}

// Sets up the platform of an elevator from the level data.
void OBJelevatorPlatformAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    l3d_platform = static_cast<L3DelevatorPlatform *>(l3d_obj);
    RS_l3dGetTransform(&RS_changeTransform(), l3d_obj);
    RS_applyTransform();
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
    RS_objectSetModelByName(this, l3d_platform->model_name, 0, 0);
    if (RS_stringCompareNoCase(l3d_platform->model_name, "grndElevatorPlatform") == 0 && RS_modelIsLoaded("grndElevatorPlatDown"))
        RS_gsysStrcpy(other_model_name, "grndElevatorPlatDown");
    else
        other_model_name[0] = 0;

    is_moving = false;
    has_stopped = false;
    start = l3d_platform->position;
    const L3Dobject *end = RS_l3dFromHandle(l3d_platform->end);
    if (end) {
        this->end = end->position;
        has_end = true;
    } else
        has_end = false;
    travel_time = l3d_platform->travel_time;
    if (travel_time <= 0.0f)
        travel_time = 1.0f;
    time = 0.0f;
    direction = 1.0f;

    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_WALKABLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates the platform of an elevator for one frame: moves it between its two places, and takes what stands on it along.
void OBJelevatorPlatformAI::RS_update()
{
    Vec3 old_place = this->transform.position;
    Transform &transform = this->transform;
    float old_heading = RS_transformGetHeading(&transform);

    flags |= TRANSFORM_CHANGED;
    RS_simaUpdateModel(*this);
    if (is_moving) {
        if (direction > 0.0f) {
            time += frame_seconds;
            if (time >= travel_time) {
                this->transform.position = end;
                is_moving = false;
                time = travel_time;
            }
        } else {
            time -= frame_seconds;
            if (time <= 0.0f) {
                this->transform.position = start;
                time = 0.0f;
                is_moving = false;
            }
        }
        if (!is_moving) {
            transform.velocity.RS_set(0.0f, 0.0f, 0.0f);
            transform.speed = 0.0f;
            has_stopped = true;
            RS_eventTurnOffAtObject(*this, "omega4_elevator_engine");
            RS_eventPlayAtObject(*this, "omega4_elevator_stop");
        }
        if (is_moving) {
            Vec3 way;
            way.RS_setDifference(end, start);
            transform.speed = VecNormalize(&transform.velocity, &way) / travel_time;
            transform.velocity.RS_scale(transform.speed * direction);
            transform.position.RS_setAlong(start, way, time / travel_time);
        }
    }
    StandOnBase::RS_carryObjects(&old_place, old_heading, &transform);
    RS_applyTransform();
}

// Events of a level's script for the platform of an elevator: 0: it goes, 1: it is back at its start at once, 2 and 3: it goes from a place
// between the two, to its end or back.
void OBJelevatorPlatformAI::RS_userEvent(unsigned int event, int, float value)
{
    switch (event) {
    case 0:
        if (has_end) {
            is_moving = true;
            RS_eventTurnOnAtObject(*this, "omega4_elevator_engine");
            if (RS_gsysStrlen(other_model_name) > 0)
                RS_objectSetModelByName(this, other_model_name, 0, 0);
        }
        break;
    case 1: {
        Transform &transform = RS_changeTransform();
        transform.position = start;
        transform.velocity.RS_set(0.0f, 0.0f, 0.0f);
        transform.speed = 0.0f;
        is_moving = false;
        has_stopped = false;
        time = 0.0f;
        direction = 1.0f;
        RS_applyTransform();
        if (RS_gsysStrlen(other_model_name) > 0)
            RS_objectSetModelByName(this, l3d_platform->model_name, 0, 0);
        break;
    }
    case 2:
        if (has_end) {
            is_moving = true;
            direction = 1.0f;
            time = value * travel_time;
            RS_eventTurnOnAtObject(*this, "omega4_elevator_engine");
            if (RS_gsysStrlen(other_model_name) > 0)
                RS_objectSetModelByName(this, other_model_name, 0, 0);
        }
        break;
    case 3:
        if (has_end) {
            is_moving = true;
            direction = -1.0f;
            time = value * travel_time;
            RS_eventTurnOnAtObject(*this, "omega4_elevator_engine");
            if (RS_gsysStrlen(other_model_name) > 0)
                RS_objectSetModelByName(this, other_model_name, 0, 0);
        }
        break;
    }
}

void OBJelevatorPlatform::RS_delete()
{
    RS_elevatorPlatformFree(this);
    delete this;
}

extern "C" {

void RS_elevatorPlatformFree(R3Object *object)
{
    if (object->model_handle) {
        RS_modelInstanceRemove(object->model_handle);
        object->model_handle = 0;
    }
}

}

// Updates the platform of an elevator for one frame: only its model.
void OBJelevatorPlatform::RS_update()
{
    RS_simaUpdateModel(*this);
}

void OBJelevatorPlatform::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    RS_eventPlayFromHitAtObject(this, message, "VFX_liftplatformHit");
}

extern "C" {

int RS_liftplatformDestroyed(OBJelevatorPlatform *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_liftplatformXplo");
    RS_eventPlayFromHitAtObject(object, message, "elevator_platform_xplo");
    return 1;
}

}

// An elevator platform of the level data is loaded: the place that it goes to is not made into an object. Always returns 0, as nothing has to be loaded.
int OBJelevatorPlatformAI::RS_load(L3Dobject *l3d_obj)
{
    L3Dobject *end = RS_l3dFromHandle(static_cast<L3DelevatorPlatform *>(l3d_obj)->end);

    if (end)
        static_cast<L3DcommonObject *>(end)->common.flags |= L3D_COMMON_NEVER_FAR;
    return 0;
}

// Deletes the platform of an elevator, with its model and its place in the list of the level data that it was made from.
void OBJelevatorPlatformAI::RS_delete()
{
    if (l3d_platform) {
        RS_l3dRemoveObject(l3d_platform, R3Object::handle);
        if (l3d_platform->RS_isAdded())
            RS_l3dOnObjectRemoved(l3d_platform);
    }
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}
