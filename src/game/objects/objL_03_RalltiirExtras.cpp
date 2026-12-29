// The classes OBJWPNralltiirSDmissile, OBJralltiirSDmissile, OBJralltiirBridge, OBJralltiirBridgeAI and OBJralltiirShieldDome.

class type_info;
#pragma implementation "OBJWPNralltiirSDmissile"
#pragma implementation "OBJralltiirSDmissile"
#pragma implementation "OBJralltiirBridge"
#pragma implementation "OBJralltiirBridgeAI"
#pragma implementation "OBJralltiirShieldDome"

#include "audio/events.h"
#include "characters/character.h"
#include "common.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/point_lights.h"
#include "math/vector.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"

enum { ATTACH_POINT_COUNT = 8 };

extern const RocketShotParams ralltiir_sd_missile_shot_params;
extern const NodeNames ralltiir_sd_missile_node_names;
extern const signed char ralltiir_bridge_tow_nodes[ATTACH_POINT_COUNT]; // the nodes of its model

// Finds the nearest point of an object that a tow cable can be attached to. The two only differ in their table of points.
int OBJralltiirBridge::RS_findTowPoint(const Transform *source, float range, int *nearest_point, int any_direction)
{
    const Transform &transform = this->transform;
    Vec3 difference;
    const Sphere *sphere = RS_getSphere();

    if (!sphere)
        difference.RS_setDifference(source->position, transform.position);
    else
        difference.RS_setDifference(source->position, sphere->center);

    if (difference.RS_dot(difference) > range * range)
        return 0;

    float nearest_distance = 1e37f;
    *nearest_point = -1;

    for (int i = 0; i < TOW_CABLE_POINTS; i++) {
        Vec3 position;

        RS_modelGetNodePosition(&position, model_handle, &transform, ralltiir_bridge_tow_nodes[i]);
        difference.RS_setDifference(position, source->position);

        float distance = RS_vec3Length(&difference);

        // The number is the cosine of 100 degrees.
        if (distance != 0.0f && distance <= nearest_distance
            && (any_direction || source->rotation[2].RS_dot(difference) / distance <= -0.17364818f)) {
            *nearest_point = i;
            nearest_distance = distance;
        }
    }

    return *nearest_point != -1;
}

// How many places the bridge has that a tow cable can be fixed to.
float OBJralltiirBridge::RS_getTowPointCount()
{
    return 8.0f;
}

// The node of its model that the camera of the tow cable looks at, or -1.
int OBJralltiirBridge::RS_getCameraNode()
{
    return 9;
}

// Sets up the rockets of the missile launchers on the star destroyer above Ralltiir.
void OBJWPNralltiirSDmissile::RS_initWeapon(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlRocket &rocket = this->rocket;
    rocket.RS_setKind(&ralltiir_sd_missile_shot_params, 0);
    rocket.RS_setMuzzleNode(0);
}

// The weapon of the star destroyer of Ralltiir: it has only one, the missile.
WPNCtrlBase *OBJWPNralltiirSDmissile::RS_getWeapon(int index)
{
    return index == 0 ? &rocket : 0;
}

OBJralltiirSDmissile *OBJralltiirSDmissile::RS_create(int type)
{
    return new OBJralltiirSDmissile(type);
}

// Sets up a missile launcher on the star destroyer above Ralltiir. Its first missile comes after a second.
void OBJralltiirSDmissile::RS_init(L3Dobject *l3d_obj)
{
    node_names = &ralltiir_sd_missile_node_names;
    RS_simpleObjectInit(this, l3d_obj);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    fire_time = 1.0f;
    RS_initWeapon(this);
}

// Removes a missile launcher on the star destroyer above Ralltiir.
void OBJralltiirSDmissile::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJsimple::RS_free();
    delete this;
}

// Updates a missile launcher on the star destroyer above Ralltiir for one frame. It fires every five seconds.
void OBJralltiirSDmissile::RS_update()
{
    RS_weaponsUpdate(*this);
    fire_time -= frame_seconds;
    if (fire_time <= 0.0f) {
        fire_time = 5.0f;
        RS_fireWeapon(0);
    }
}

// Sets up a bridge on Ralltiir, which can be walked on.
void OBJralltiirBridge::RS_init(L3Dobject *l3d_obj)
{
    node_names = &ralltiir_bridge_node_names;
    RS_simpleObjectInit(this, l3d_obj);
    RS_objectAddType(this, GRP_WALKABLE);
}

void OBJralltiirBridge::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_ralltiirbridgeHit");
    RS_hitPlaySound(message);
}

// Where one of the eight places of the bridge is that the tow cable can be fixed to. Returns 0 if there is no such place.
int OBJralltiirBridge::RS_getTowPoint(unsigned int index, Vec3 *result)
{
    int is_found;
    if (index >= ATTACH_POINT_COUNT) {
        is_found = 0;
    } else {
        RS_modelGetNodePosition(result, model_handle, &transform, ralltiir_bridge_tow_nodes[index]);
        is_found = 1;
    }
    return is_found;
}

// How high a bridge on Ralltiir is: the height of one node of its model.
float OBJralltiirBridge::RS_getTowMaxHeight()
{
    Vec3 position;
    RS_modelGetNodePosition(&position, model_handle, &transform, 8);
    return position.u.values[1];
}

OBJralltiirBridgeAI *OBJralltiirBridgeAI::RS_create(int type)
{
    return new OBJralltiirBridgeAI(type);
}

// Sets up a bridge on Ralltiir that can be destroyed as well, and has a model for that.
void OBJralltiirBridgeAI::RS_init(L3Dobject *l3d_obj)
{
    OBJsimple::l3d_obj = l3d_obj;
    node_names = &ralltiir_bridge_node_names;
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_WALKABLE);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    object_flags |= OBJECT_HAS_DESTROYED_MODEL;
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    Mtx43ToMtxScaled(&transform, matrix);
}

// The bomb of a snow speeder has hit the bridge on Ralltiir: it is destroyed, and no target any more.
void OBJralltiirBridgeAI::RS_bringDown(int bomb_handle)
{
    AI &ai = *this;
    RS_aiRemoveFromSides(&ai);

    Message message;
    message.RS_setHit(bomb_handle, RS_handleToObject(bomb_handle)->affiliation, NO_HANDLE, 0, 100000, 0, 0);
    RS_objectSendMessageByHandle(&message, WObject::handle);
}

int OBJralltiirBridgeAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

int OBJralltiirBridgeAI::RS_destroyObject(Message *message)
{
    return RS_destroy(message);
}

// Updates a bridge on Ralltiir for one frame: only its AI does something.
void OBJralltiirBridgeAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
}

OBJralltiirShieldDome *OBJralltiirShieldDome::RS_create(int type)
{
    return new OBJralltiirShieldDome(type);
}

// Sets up the shield dome on Ralltiir and makes the shape that shows it.
void OBJralltiirShieldDome::RS_init(L3Dobject *l3d_obj)
{
    OBJsimpleAI::RS_init(l3d_obj);
    shape = RS_postInstanceCreate(4, 5, 6, 0, 0, 0, 0);
}

// Removes the shield dome on Ralltiir.
void OBJralltiirShieldDome::RS_delete()
{
    RS_postInstanceFree(shape);
    OBJsimple::RS_delete();
}

// Draws the shield dome on Ralltiir, in the pass for transparent things. It is a dark grey that slowly gets lighter and darker. OBJralltiirShieldDome::RS_init
// makes the shape.
void OBJralltiirShieldDome::RS_draw(int pass)
{
    if (pass == 1) {
        Color color;
        color.r = color.g = color.b = (u8)(sinf(shading_state->time * 2.0f) * 4.0f + 10.0f);
        RS_postInstanceAdd(shape, 200, &color, matrix, model_handle);
    }
}
