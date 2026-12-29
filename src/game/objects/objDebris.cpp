// The classes OBJspaceDebris, OBJspaceDebrisAI, OBJcraftDebris and OBJasteroidAI.

class type_info;
#pragma implementation "OBJspaceDebris"
#pragma implementation "OBJspaceDebrisAI"
#pragma implementation "OBJcraftDebris"
#pragma implementation "OBJasteroidAI"

#include "ai/homing.h"
#include "audio/events.h"
#include "characters/character.h"
#include "effects/effect.h"
#include "effects/fx_settings.h"
#include "effects/impact.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "objects/object.h"
#include "physics/gravity.h"

// How the speed of pieces of ships changes in a second.
const Vec3 craft_debris_gravity = VEC3(0.0f, -100.0f, 0.0f);

// Sets up an asteroid that flies by itself: its AI and its types, how it turns, and that it flies straight on.
void OBJspaceDebrisAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    affiliation = 0;
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_transformReset(&RS_changeTransform());
    RS_applyTransform();
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_modelInstanceUpdatePose(model_handle);

    angles[0] = angles[1] = 0.0f;
    turn_speeds[0] = ((L3Dasteroid *)l3d_obj)->turn_speeds[0];
    turn_speeds[1] = ((L3Dasteroid *)l3d_obj)->turn_speeds[1];

    // It flies to a place far away.
    Vec3 target;
    target.u.values[0] = 0.0f;
    target.u.values[1] = 0.0f;
    target.u.values[2] = -5000.0f;
    Transform &transform = RS_changeTransform();
    Vec3 way;
    way.RS_setDifference(target, this->transform.position);
    float length = RS_vec3Length(&way);
    transform.speed = ((L3Dasteroid *)l3d_obj)->speed;
    this->transform.velocity.RS_setScaled(way, transform.speed / length);
    RS_applyTransform();
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Sets up a piece of debris in space: its AI and its types, how it turns, and that it flies straight on.
void OBJasteroidAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    affiliation = 0;
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_transformReset(&RS_changeTransform());
    RS_applyTransform();
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_modelInstanceUpdatePose(model_handle);

    angles[0] = angles[1] = 0.0f;
    turn_speeds[0] = ((L3DspaceDebris *)l3d_obj)->turn_speeds[0];
    turn_speeds[1] = ((L3DspaceDebris *)l3d_obj)->turn_speeds[1];

    // It flies to a place far away.
    Vec3 target;
    target.u.values[0] = 0.0f;
    target.u.values[1] = 0.0f;
    target.u.values[2] = -5000.0f;
    Transform &transform = RS_changeTransform();
    Vec3 way;
    way.RS_setDifference(target, this->transform.position);
    float length = RS_vec3Length(&way);
    transform.speed = ((L3DspaceDebris *)l3d_obj)->speed;
    this->transform.velocity.RS_setScaled(way, transform.speed / length);
    RS_applyTransform();
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates a piece of a TIE's wing for one frame: it spins, falls or flies along its curve, and fades away in the end.
void OBJcraftDebris::RS_update()
{
    time_left -= frame_seconds;
    if (time_left <= 0.0f) {
        RS_objectRemove(this);
        return;
    }
    if (time_left < 1.0f)
        RS_modelInstanceSetOpacity(model_handle, (unsigned char)(time_left * 255.0f));
    if (sparks == -1 && time_left < sparks_time)
        sparks = RS_ionSparksAdd(WObject::handle, 2, 0);

    Transform &transform = RS_changeTransform();
    RS_transformRotateAxisDeg(&transform, &spin_axis, spin_speed * frame_seconds);
    RS_transformStraighten(&transform);
    if (is_in_space)
        RS_vec3RotateByQuat(&this->transform.velocity, &this->transform.velocity, &turn);
    else
        this->transform.velocity.RS_addScaled(craft_debris_gravity, frame_seconds);
    transform.position.RS_addScaled(transform.velocity, frame_seconds);
    transform.speed = RS_vec3Length(&transform.velocity);
}

void OBJspaceDebris::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

void OBJspaceDebris::RS_showHit(Message *message)
{
    RS_hitPlaySound(message);
    RS_eventPlayFromHitAtObject(this, message, "VFX_spacedebrisHit");
}

int OBJspaceDebris::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_spacedebrisXplo");
    return 1;
}

OBJspaceDebrisAI *OBJspaceDebrisAI::RS_create(int type)
{
    return new OBJspaceDebrisAI(type);
}

// Updates a piece of debris in space for one frame: its AI moves it, and it turns around two axes. Asteroids use it as well.
void OBJspaceDebrisAI::RS_update()
{
    RS_aiUpdate(frame_seconds);
    angles[0] = RS_remainder(angles[0] + frame_seconds * turn_speeds[0], 360.0f);
    angles[1] = RS_remainder(angles[1] + frame_seconds * turn_speeds[1], 360.0f);
    RS_transformFromAngles(&RS_changeTransform(), angles[0], 0.0f, angles[1], 0);
}

int OBJspaceDebrisAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

OBJasteroidAI *OBJasteroidAI::RS_create(int type)
{
    return new OBJasteroidAI(type);
}

OBJcraftDebris *OBJcraftDebris::RS_create(int type)
{
    return new OBJcraftDebris(type);
}

void OBJcraftDebris::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Sets up a piece of a wing of a TIE that has broken into pieces. It spins around any axis; in space it flies along a curve.
void OBJcraftDebris::RS_init(const Transform *place, const char *model_name, float seconds, float sparks_time, int is_in_space, int has_smoke)
{
    RS_changeTransform() = *place;
    RS_objectSetModelByName(this, model_name, 0, 0);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    sparks = -1;
    this->is_in_space = is_in_space;
    time_left = seconds;
    this->sparks_time = sparks_time;
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_DRAW_NOT_IN_TGT_COMP);
    RS_randDirection(&spin_axis);
    spin_speed = RS_randIntRange(50, 100) * 5.0f;
    if (this->is_in_space) {
        Vec3 axis;
        RS_randDirection(&axis);
        RS_quatFromUnitAxisDeg(&turn, &axis, 0.5f);
    }
    RS_applyTransform();
    if (has_smoke)
        RS_fxSpawnSmoke(this, EffectPlace(this), &fxparam_craft_debris_smoke, 0);
}
