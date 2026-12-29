// The class WPNCtrlBomb.

class type_info;
#pragma implementation "WPNCtrlBomb"

#include "ai/homing.h"
#include "characters/character.h"
#include "objects/object.h"
#include "weapons/weapon.h"

inline void RS_turn(Transform *transform, const Quaternion *rotation)
{
    RS_vec3RotateByQuat(&transform->rotation[2], &transform->rotation[2], rotation);
    RS_vec3RotateByQuat(&transform->rotation[0], &transform->rotation[0], rotation);
    RS_vec3RotateByQuat(&transform->rotation[1], &transform->rotation[1], rotation);
}

// Where a bomb starts, at the muzzle or else where the owner is, turned if the weapon says so.
void WPNCtrlBomb::RS_getStart(Transform *result)
{
    if (muzzle_object_handle != -1 && muzzle != -1) {
        R3Object *object = RS_handleToObject(muzzle_object_handle);
        if (object) {
            RS_modelGetNodeTransform(result, object->model_handle, &object->transform, muzzle);
            if (is_turned)
                RS_turn(result, &rotation);
            return;
        }
    }
    *result = owner->transform;
    if (is_turned)
        RS_turn(result, &rotation);
}

int WPNCtrlBomb::RS_getKind()
{
    return 2;
}

void WPNCtrlBomb::RS_setOwner(R3Object *owner)
{
    RS_weaponBaseSetOwner(this, owner);
    RS_resetSettings(0);
}

void WPNCtrlBomb::RS_resetSettings(int)
{
    params.kind = 0;
    params.size = 1.0f;
    params.speed = 100.0f;
    params.blast_radius = 4.0f;
    params.damage = 100;
    params.is_cluster = 0;
    params.unk_15 = 1;
    muzzle = -1;
    muzzle_object_handle = -1;
    is_turned = 0;
}

// Makes one where RS_getStart says.
int WPNCtrlBomb::RS_fire()
{
    Transform start;

    RS_getStart(&start);
    RS_bombCreate(&start, params.size, params.kind != 0, params.speed, params.damage, params.blast_radius,
                owner->handle, params.unk_15 != 0, params.is_cluster != 0, weapon_type);
    weapons->RS_playWeaponSound(index, &start, params.kind);
    return 1;
}

// Turns the bombs of a weapon against their owner: by pitch around the x axis and by roll around the z axis, in degrees.
void RS_bombsSetAngles(WPNCtrlBomb *bomb, float pitch, float roll)
{
    const Transform *transform;

    bomb->is_turned = 0;
    if (pitch == 0.0f && roll == 0.0f)
        return;
    if (bomb->muzzle_object_handle != -1) {
        R3Object *object = RS_handleToObject(bomb->muzzle_object_handle);
        if (!object)
            return;
        transform = &object->transform;
    } else {
        transform = &bomb->owner->transform;
    }

    Quaternion turns[2];
    RS_quatFromAxisDeg(&turns[0], &transform->rotation[0], pitch);
    RS_quatFromAxisDeg(&turns[1], &transform->rotation[2], roll);
    RS_quatMult(&bomb->rotation, &turns[1], &turns[0]);
    bomb->is_turned = 1;
}

// Finds where a bomb would fall now.
int RS_bombsFindImpact(WPNCtrlBomb *bomb, Vec3 *place)
{
    Transform start;

    bomb->RS_getStart(&start);
    return RS_bombSimulateFall(place, &start, bomb->owner->handle, 1, bomb->params.speed);
}

// Sets where a ship's bombs come from: a node of the ship's model.
void RS_bombsSetNode(WPNCtrlBomb *bomb, int muzzle)
{
    bomb->muzzle = muzzle;
    bomb->muzzle_object_handle = bomb->owner->handle;
}

// Sets what a ship's bombs are like.
void RS_bombsSetSettings(WPNCtrlBomb *bomb, const BombParams *params)
{
    bomb->params = *params;
}
