// The class TOWcableTarget.

class type_info;
#pragma implementation "TOWcableTarget"

#include "characters/character.h"
#include "objects/object.h"
#include "objects/object_table.h"

// Takes everything that stands on an object along when the object has moved and turned to the side,
// and forgets who stood there: each has to say so again in the next frame.
// old_place and old_heading: where the object was before, transform: where it is now.
void StandOnBase::RS_carryObjects(const Vec3 *old_place, float old_heading, const Transform *transform)
{
    Vec3 way;
    way.RS_setDifference(transform->position, *old_place);
    float turn = RS_transformGetHeading(transform) - old_heading;
    float sine = RS_sin(turn);
    float cosine = RS_cos(turn);
    for (int i = 0; i < 10; i++) {
        if (slots[i].object_handle == NO_HANDLE)
            return;
        WObject *object = RS_handleResolve(slots[i].object_handle);
        if (object) {
            Transform &place = object->RS_changeTransform();
            place.position.RS_add(way);
            float x = place.position.u.values[0] - transform->position.u.values[0];
            float z = place.position.u.values[2] - transform->position.u.values[2];
            place.position.u.values[0] = x * cosine - z * sine;
            place.position.u.values[2] = x * sine + z * cosine;
            place.position.u.values[0] += transform->position.u.values[0];
            place.position.u.values[2] += transform->position.u.values[2];
            RS_transformRotateAxisDeg(&place, &y_vector, turn * -57.29578f);
            RS_transformStraighten(&place);
            object->RS_applyTransform();
            LegIK *legs = dynamic_cast<LegIK *>(object);
            if (legs)
                legs->last_height += way.u.values[1];
        }
        slots[i].object_handle = NO_HANDLE;
    }
}

// Constructor of what others can stand on: nobody stands on it yet.
StandOnBase::StandOnBase()
{
    unk_0 = 0;
    for (int i = 0; i < 10; i++)
        slots[i].object_handle = NO_HANDLE;
    unk_a4 = 0;
}

// Notes that an object stands on something, and where. Without a free slot nothing happens.
void StandOnBase::RS_addObject(int object, const Vec3 *place)
{
    for (int i = 0; i < 10; i++) {
        if (slots[i].object_handle == NO_HANDLE) {
            slots[i].object_handle = object;
            slots[i].place = *place;
            return;
        }
    }
}

// Notes that a tow cable is attached to it.
void TOWcableTarget::RS_attachTowCable()
{
    has_tow_cable = 1;
}

// Notes that the tow cable is off again.
void TOWcableTarget::RS_detachTowCable()
{
    has_tow_cable = 0;
}

// Something makes it fall. The usual one does nothing.
void TOWcableTarget::RS_bringDown(int owner_handle)
{
}

// Constructor of the part that a tow cable can be attached to.
TOWcableTarget::TOWcableTarget() : has_tow_cable(0)
{
}

TOWcableTarget::~TOWcableTarget()
{
}

// The node of its model that the camera of the tow cable looks at. The usual one has none.
int TOWcableTarget::RS_getCameraNode()
{
    return -1;
}
