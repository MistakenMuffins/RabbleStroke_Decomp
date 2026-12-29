// The classes OBJsuperStarDestroyer and OBJfondorShieldStation.

class type_info;
#pragma implementation "OBJsuperStarDestroyer"
#pragma implementation "OBJfondorShieldStation"

#include "characters/character.h"
#include "cutscene/cutscene.h"
#include "effects/ion_sparks.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "level_data/object_create.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"

extern const NodeNames fondor_station_node_names; // the names of the models of a shield station over Fondor
extern const int fondor_station_object_nodes[FONDOR_STATION_OBJECT_COUNT]; // the nodes of its model where the objects that belong to it are

// Sets up a shield station over Fondor from the level data.
void OBJfondorShieldStation::RS_init(L3Dobject *l3d_obj)
{
    L3DfondorShieldStation *record = (L3DfondorShieldStation *)l3d_obj;

    node_names = &fondor_station_node_names;
    RS_simpleObjectInit(this, l3d_obj);
    if (RS_l3dFromHandle(record->objects))
        RS_objectsCreateAtNodes(objects, record->objects, model_handle, &transform, fondor_station_object_nodes, FONDOR_STATION_OBJECT_COUNT);
    beam_mode = FONDOR_BEAMS_ON;
    has_beams = 1;
    sparks_handle = NO_HANDLE;
    has_sparks = 0;
    door_places[0] = door_places[1] = 0.0f;
    door_speeds[0] = door_speeds[1] = 0.0f;
    RS_simaSetPart(*this, 23, RS_abs(door_places[0]));
    RS_simaSetPart(*this, 24, RS_abs(door_places[1]));
    RS_simaUpdateModel(*this);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND, 0);
}

// Updates a shield station over Fondor for one frame: its beams, sparks and doors.
void OBJfondorShieldStation::RS_update()
{
    OBJsimple::RS_update();
    switch (beam_mode) {
    case FONDOR_BEAMS_ON:
        has_beams = 1;
        break;
    case FONDOR_BEAMS_OFF:
        has_beams = 0;
        break;
    case FONDOR_BEAMS_FLICKER:
        has_beams = (RS_randInt() & 0xff) <= 191;
        break;
    }
    RS_updateSparks();
    for (unsigned int i = 0; i < FONDOR_STATION_DOOR_COUNT; i++) {
        if (door_speeds[i] != 0.0f) {
            door_places[i] = RS_clamp(door_places[i] + door_speeds[i] * frame_seconds, 0.0f, 1.0f);
            if ((door_speeds[i] > 0.0f && door_places[i] >= 1.0f)
                || (door_speeds[i] < 0.0f && door_places[i] <= 0.0f))
                door_speeds[i] = 0.0f;
        }
    }
    RS_simaSetPart(*this, 23, door_places[0]);
    RS_simaSetPart(*this, 24, door_places[1]);
    RS_simaUpdateModel(*this);
}

// What a script tells a shield station over Fondor: see FONDOR_EVENT_... in character.h.
void OBJfondorShieldStation::RS_userEvent(unsigned int event, int value, float seconds)
{
    switch (event) {
    case FONDOR_EVENT_DOOR_0:
    case FONDOR_EVENT_DOOR_1:
        if ((unsigned int)value > 1)
            break;
        if (seconds == 0.0f) {
            door_places[event] = value == 0 ? 1.0f : 0.0f;
            door_speeds[event] = 0.0f;
        } else {
            door_speeds[event] = (value == 0 ? 1.0f : -1.0f) / seconds;
        }
        break;
    case FONDOR_EVENT_BEAMS:
        switch (value) {
        case 0:
            beam_mode = FONDOR_BEAMS_OFF;
            break;
        case 1:
            beam_mode = FONDOR_BEAMS_ON;
            break;
        case 2:
            beam_mode = FONDOR_BEAMS_FLICKER;
            break;
        }
        break;
    case FONDOR_EVENT_PART_25:
        RS_simaSetPart(*this, 25, value == 0 ? 1.0f : 0.0f);
        break;
    case FONDOR_EVENT_SPARKS:
        has_sparks = value ? 1 : 0;
        if (has_sparks) {
            if (sparks_handle == NO_HANDLE)
                sparks_handle = RS_ionSparksAdd(handle, 3, 1);
        } else if (sparks_handle != NO_HANDLE) {
            RS_objectRemoveByHandle(sparks_handle);
            sparks_handle = NO_HANDLE;
        }
        break;
    }
}

// An event of a cutscene for a shield station over Fondor: moves its doors.
int OBJfondorShieldStation::RS_csSendEvent(const CSEventMessage *event, int *is_done)
{
    if (event->type == CUTEVENT_TYPE_fondorStation) {
        const FondorStationEvent *doors = (const FondorStationEvent *)event->values;

        if (doors) {
            if (doors->is_start > 1)
                return 3;
            if (doors->seconds <= 0.0f) {
                float place = doors->is_start == 0 ? 1.0f : 0.0f;
                for (unsigned int i = 0; i < FONDOR_STATION_DOOR_COUNT; i++) {
                    door_places[i] = place;
                    door_speeds[i] = 0.0f;
                }
                return 1;
            }
            float speed = (doors->is_start == 0 ? 1.0f : -1.0f) / doors->seconds;
            for (unsigned int i = 0; i < FONDOR_STATION_DOOR_COUNT; i++)
                door_speeds[i] = speed;
        }
        *is_done = 1;
        return 1;
    }
    return CSObjServices::RS_csSendEvent(event, is_done);
}

OBJsuperStarDestroyer *OBJsuperStarDestroyer::RS_create(int type)
{
    return new OBJsuperStarDestroyer(type);
}

// Sets up the super star destroyer from the level data. Nothing can destroy it.
void OBJsuperStarDestroyer::RS_init(L3Dobject *l3d_obj)
{
    RS_simpleObjectInit(this, l3d_obj);
    RS_objectRemoveType(this, GRP_DESTRUCTIBLE);
}

// Marks the object of a Fondor shield station's level data when the level is loaded, so that it is not made on its own. Returns 0.
int OBJfondorShieldStation::RS_load(L3Dobject *l3d_obj)
{
    L3Dobject *object = RS_l3dFromHandle(((L3DfondorShieldStation *)l3d_obj)->objects);

    if (object) {
        L3Dcommon *common = object->RS_getCommon();
        if (common)
            common->flags |= L3D_COMMON_NEVER_FAR;
    }
    return 0;
}

void OBJfondorShieldStation::RS_delete()
{
    OBJsimple::RS_free();
    delete this;
}

// Draws a shield station over Fondor, with two beams between parts of its model.
void OBJfondorShieldStation::RS_draw(int mode)
{
    if (has_beams) {
        Transform start; // of a beam
        Transform end;

        RS_modelInstanceGetPartTransform(&start, model_handle, matrix, 19);
        RS_modelInstanceGetPartTransform(&end, model_handle, matrix, 20);
        RS_ionBeamAdd(&start.position, &end.position, 2.0f);
        RS_ionBeamAdd(&end.position, &start.position, 2.0f);
        RS_modelInstanceGetPartTransform(&start, model_handle, matrix, 21);
        RS_modelInstanceGetPartTransform(&end, model_handle, matrix, 22);
        RS_ionBeamAdd(&start.position, &end.position, 20.0f);
        RS_ionBeamAdd(&end.position, &start.position, 20.0f);
    }
    RS_objectDrawModel(*this, mode, model_handle);
}

// A shield station gets a message. It is hit, and then it takes the damage of the hit as other objects do; it cannot be destroyed.
int OBJfondorShieldStation::RS_handleMessage(Message *message)
{
    RS_takeIonHit(message);
    return OBJsimple::RS_handleMessage(message);
}

// Gives a shield station over Fondor new sparks when the old ones are gone, or takes them away.
void OBJfondorShieldStation::RS_updateSparks()
{
    if (has_sparks) {
        if (sparks_handle == NO_HANDLE || !RS_handleToObject(sparks_handle))
            sparks_handle = RS_ionSparksAdd(handle, 3, 1);
    } else if (sparks_handle != NO_HANDLE) {
        RS_objectRemoveByHandle(sparks_handle);
        sparks_handle = NO_HANDLE;
    }
}
