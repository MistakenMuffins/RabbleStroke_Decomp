// The class OBJsailBargeAI.

class type_info;
#pragma implementation "OBJsailBargeAI"
#pragma implementation "OBJsailBarge"
#pragma implementation "OBJcraftAI"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "models/model.h"

template <> void SailBarge::RS_init();

extern const NodeNames sail_barge_node_names;

// 0 for most; not 0: RS_getFloorHeight does not count (RS_groundGetHeight).
template <> int SailBarge::RS_hasNoFloorHeight()
{
    return 1;
}

// Whether this place is on its ramp or inside, if it carries troops.
template <> int SailBarge::RS_isInside(float, float)
{
    return 1;
}

extern "C" {

void RS_bargeSetEngineEffect(SailBarge *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "barge_engine");
    else
        RS_eventTurnOffAtObject(*object, "barge_engine");
}

}

// Sets up a computer-controlled sail barge: the ship itself and its door, which closes.
void OBJsailBargeAI::RS_init()
{
    SailBarge::RS_init();
    passenger_count = 0;
    door_target = 0.0f;
    door_position = 0.001f;
}

// Updates a computer-controlled sail barge for one frame: the ship itself and its door, which needs a second to open or close.
void OBJsailBargeAI::RS_update()
{
    OBJsailBarge__RS_update(*this);
    if (door_position != door_target) {
        float step = frame_seconds;
        if (door_position > door_target) {
            door_position -= step;
            if (door_position < door_target)
                door_position = door_target;
        } else {
            door_position += step;
            if (door_position > door_target)
                door_position = door_target;
        }
        RS_simaSetPart(*this, 1, door_position);
    }
}

// Where a trooper gets into the sail barge: the first node of its model.
void OBJsailBargeAI::RS_getTransform(Transform *result, int)
{
    RS_modelGetNodeTransform(result, model_handle, &transform, 0);
}

// Where a trooper stands before he gets into the sail barge: the first node of its model, a metre further back for each one of his squad, and a bit
// to the side by chance.
void OBJsailBargeAI::RS_getPassengerStart(Vec3 *result, int squad_place)
{
    Vec3 node_position;

    RS_modelGetNodePosition(&node_position, model_handle, &transform, 0);
    result->RS_setAlong(node_position, transform.rotation[2], -(float)squad_place);
    result->RS_addScaled(transform.rotation[0], RS_randRange(-0.2f, 0.2f));
}

// Where a trooper waits in the sail barge: the first node of its model, three metres further in, and a metre less for each one of his squad.
void OBJsailBargeAI::RS_getBoardingPlace(Vec3 *result, int squad_place)
{
    RS_modelGetNodePosition(result, model_handle, &transform, 0);
    result->RS_addScaled(transform.rotation[2], 3.0f - squad_place);
}

// One more trooper wants to get into the sail barge: its door opens.
void OBJsailBargeAI::RS_startBoarding()
{
    door_target = 1.0f;
    passenger_count++;
}

// A trooper has got into the sail barge, or does not want to any more. After the last one its door closes.
void OBJsailBargeAI::RS_endBoarding()
{
    passenger_count--;
    if (passenger_count == 0)
        door_target = 0.0f;
}

int OBJsailBargeAI::RS_handleMessage(Message *)
{
    return -1;
}

// Whether the door of the sail barge is open, so that troopers can get in.
int OBJsailBargeAI::RS_isDoorOpen()
{
    return door_position == 1.0f;
}

// Sets up the sail barge, which can be walked on.
template <> void SailBarge::RS_init()
{
    OBJcraft::RS_init();
    node_names = &sail_barge_node_names;
    RS_objectAddType(this, GRP_WALKABLE);
    RS_objectClearDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
    RS_objectAddDrawFlags(this, SHADOW_LARGE_PICTURE | SHADOW_HAS_BACK | SHADOW_IS_BLURRED, 0);
    object_flags |= OBJECT_NO_LOCK_ON;
}

// Updates the sail barge for one frame: its model.
template <> void SailBarge::RS_update()
{
    WObject::RS_update();
    RS_simaUpdateModel(*this);
}
