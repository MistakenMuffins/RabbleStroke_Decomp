// The classes AIturretBase and AIturret.

class type_info;
#pragma implementation "AIturretBase"
#pragma implementation "AIturret"
#pragma implementation "R3instCallback"

#include "ai/turret.h"
#include "characters/character.h"
#include "globals.h"
#include "models/model.h"
#include "scripts/script.h"

extern "C" {

// Works out the middle that the gun of a turret turns around, for the model that it has now. That takes a while, so the first eight results are kept until
// RS_turretsForgetMiddles forgets all of them, and turrets with the same model and nodes share them. Any others are worked out again each time.
void RS_turretFindMiddle(AIturretBase &turret)
{
    if (turret.object->is_destroyed)
        return;
    if (turret.node < 0 || !turret.object->model_handle) {
        turret.is_middle_known = 0;
        return;
    }
    const char *model_name = RS_modelInstanceGetName(turret.object->model_handle);
    turret.is_middle_known = 0;
    int i;
    for (i = 0; i < TURRET_MIDDLE_COUNT && turret_middles[i].model_name; i++) {
        if (turret_middles[i].model_name == model_name && turret_middles[i].node == turret.node
            && turret_middles[i].second_node == turret.second_node) {
            turret.middle = turret_middles[i].middle;
            turret.is_middle_known = 1;
            break;
        }
    }
    if (!turret.is_middle_known) {
        if (turret.second_node >= 0) { // between the middles of both nodes
            Vec3 first;
            RS_turretMeasureMiddle(&turret, &first, turret.node);
            Vec3 second;
            RS_turretMeasureMiddle(&turret, &second, turret.second_node);
            turret.middle.RS_setSum(first, second);
            turret.middle.RS_scale(0.5f);
        } else
            RS_turretMeasureMiddle(&turret, &turret.middle, turret.node);
        for (i = 0; i < TURRET_MIDDLE_COUNT && turret_middles[i].model_name; i++)
            ; // looks for a free place
        if (i < TURRET_MIDDLE_COUNT) {
            turret_middles[i].model_name = model_name;
            turret_middles[i].node = turret.node;
            turret_middles[i].second_node = turret.second_node;
            turret_middles[i].middle = turret.middle;
        }
        turret.is_middle_known = 1;
    }
}

// Gives the place that three planes have in common; each plane is given by one of its places and its direction. The usual formula: the cross
// products of the directions, each scaled by how far the third plane is from the origin, and the sum of that divided by the determinant.
void RS_planesIntersect(Vec3 *result, const Vec3 *place_1, const Vec3 *place_2, const Vec3 *place_3, const Vec3 *normal_1, const Vec3 *normal_2,
    const Vec3 *normal_3)
{
    float determinant = normal_1->u.values[0] * normal_2->u.values[1] * normal_3->u.values[2]
        + normal_1->u.values[1] * normal_2->u.values[2] * normal_3->u.values[0];
    determinant += normal_1->u.values[2] * normal_2->u.values[0] * normal_3->u.values[1];
    determinant -= normal_3->u.values[0] * normal_2->u.values[1] * normal_1->u.values[2];
    determinant -= normal_3->u.values[1] * normal_2->u.values[2] * normal_1->u.values[0];
    determinant -= normal_3->u.values[2] * normal_2->u.values[0] * normal_1->u.values[1];
    float distance_1 = place_1->RS_dot(*normal_1);
    float distance_2 = place_2->RS_dot(*normal_2);
    float distance_3 = place_3->RS_dot(*normal_3);
    Vec3 part_1;
    RS_vec3Cross(&part_1, normal_2, normal_3);
    Vec3 part_2;
    RS_vec3Cross(&part_2, normal_3, normal_1);
    Vec3 part_3;
    RS_vec3Cross(&part_3, normal_1, normal_2);
    part_1.RS_scale(distance_1);
    part_2.RS_scale(distance_2);
    part_3.RS_scale(distance_3);
    *result = part_1;
    result->RS_add(part_2);
    result->RS_add(part_3);
    result->RS_scale(1.0f / determinant);
}

// Works out the place that a node of a turret's model turns around. It turns the turret to four sides, each time without waiting for its motor, and takes the
// node's place and direction. The directions from two of them give a plane that the barrel stays in, and the place that all three planes have in common is the
// middle.
//
// The turret stays as the last one of them has left it. Its angles are limited (OBJturret::RS_setTurn), so one that can't turn by 90 degrees gives other
// directions, but the planes are still right.
void RS_turretMeasureMiddle(AIturretBase *turret, Vec3 *result, int node)
{
    Transform origin;
    RS_transformReset(&origin);

    Transform straight;
    turret->object->RS_setTurn(0.0f);
    turret->object->RS_setPitch(0.0f);
    turret->object->RS_updateModel(1);
    RS_modelGetNodeTransform(&straight, turret->object->model_handle, &origin, node);

    Transform turned;
    turret->object->RS_setTurn(1.5707964f);
    turret->object->RS_setPitch(0.0f);
    turret->object->RS_updateModel(1);
    RS_modelGetNodeTransform(&turned, turret->object->model_handle, &origin, node);

    Transform raised;
    turret->object->RS_setTurn(0.0f);
    turret->object->RS_setPitch(1.5707964f);
    turret->object->RS_updateModel(1);
    RS_modelGetNodeTransform(&raised, turret->object->model_handle, &origin, node);

    Transform turned_and_raised;
    turret->object->RS_setTurn(1.5707964f);
    turret->object->RS_setPitch(1.5707964f);
    turret->object->RS_updateModel(1);
    RS_modelGetNodeTransform(&turned_and_raised, turret->object->model_handle, &origin, node);

    Vec3 level_normal; // of the plane in which it turns to the side
    RS_vec3Cross(&level_normal, &straight.rotation[2], &turned.rotation[2]);
    RS_vec3Normalize(&level_normal);
    Vec3 straight_normal; // of the plane in which it moves up and down
    RS_vec3Cross(&straight_normal, &straight.rotation[2], &raised.rotation[2]);
    RS_vec3Normalize(&straight_normal);
    Vec3 turned_normal; // the same while it is turned to the side
    RS_vec3Cross(&turned_normal, &turned.rotation[2], &turned_and_raised.rotation[2]);
    RS_vec3Normalize(&turned_normal);
    RS_planesIntersect(result, &straight.position, &straight.position, &turned_and_raised.position, &level_normal, &straight_normal, &turned_normal);
}

// Turns a turret towards what it aims at, for one frame. Every 0.1 to 0.2 seconds it works out how far it has to turn; until then it goes on
// towards the angles that it has.
void RS_turretUpdateAim(AIturretBase *turret, float seconds)
{
    R3Object *target = 0;
    if (!turret->is_middle_known)
        return;
    if (turret->object->is_destroyed)
        return;
    if (turret->object->object_flags & OBJECT_ION_DISABLED) { // its gun goes back to a pitch of 0, and it does not aim until half a second after that is over
        turret->wanted_pitch = 0.0f;
        turret->wait_time = 0.5f;
    }
    turret->wait_time -= seconds;
    if (turret->wait_time < 0.0f) {
        turret->wait_time = RS_randIntMax(10) * 0.01f + 0.1f;
        WeaponTarget *aim = turret->RS_getTarget();
        if (turret->has_fixed_place || (aim && (target = RS_handleToObject(aim->object_handle)))) {
            // Which way the barrel points now, and where the middle is that it turns around: it aims from there.
            // The z of the middle counts in the direction to which the barrel is turned.
            const Transform *transform = &turret->object->transform;
            Transform barrel;
            RS_modelGetNodeTransform(&barrel, turret->object->model_handle, transform, turret->node);
            barrel.position = transform->position;
            Vec3 forward;
            RS_removeAxis(forward, barrel.rotation[2], transform->rotation[1]);
            barrel.position.RS_addScaled(forward, turret->middle.u.parts.z);
            barrel.position.RS_addScaled(transform->rotation[0], turret->middle.u.values[0]);
            barrel.position.RS_addScaled(transform->rotation[1], turret->middle.u.values[1]);

            Vec3 way;
            if (turret->has_fixed_place)
                way = turret->fixed_place;
            else if (!turret->RS_getLeadPosition(&way, &barrel.position))
                target->RS_getAimPoint(aim->point, &way);
            way.RS_setDifference(way, barrel.position);

            // To the side: the angle between both directions, seen from above.
            Vec3 from;
            RS_removeAxis(from, barrel.rotation[2], transform->rotation[1]);
            RS_vec3Normalize(&from);
            Vec3 to;
            RS_removeAxis(to, way, transform->rotation[1]);
            RS_vec3Normalize(&to);
            float angle = RS_acos(from.RS_dot(to));
            RS_vec3Cross(&from, &from, &to);
            if (from.RS_dot(transform->rotation[1]) < 0.0f)
                angle = -angle;
            float wanted_turn = turret->object->turn + angle;

            // Up and down: the same, seen from the side of the barrel.
            RS_removeAxis(to, way, barrel.rotation[0]);
            RS_vec3Normalize(&to);
            angle = RS_acos(barrel.rotation[2].RS_dot(to));
            RS_vec3Cross(&from, &barrel.rotation[2], &to);
            if (from.RS_dot(barrel.rotation[0]) > 0.0f)
                angle = -angle;
            float wanted_pitch = turret->object->pitch + angle;
            turret->wanted_turn = wanted_turn;
            turret->wanted_pitch = wanted_pitch;
        }
    }
    turret->object->RS_turnTowards(turret->wanted_turn);
    turret->object->RS_pitchTowards(turret->wanted_pitch);
    turret->object->RS_updateModel(0);
}

// The base class of what controls a turret has no place to aim at.
int RS_turretBaseGetLeadPosition(AIturretBase *, Vec3 *, const Vec3 *)
{
    return 0;
}

}

// What a turret aims at: the target of its weapon.
WeaponTarget *AIturret::RS_getTarget()
{
    return RS_aiGetWeaponTarget(this);
}

// Gives the place that a turret has to aim at so that a shot from start hits its target although that moves.
int AIturret::RS_getLeadPosition(Vec3 *result, const Vec3 *start)
{
    return weapon.RS_getTargetLeadPosition(result, start);
}

extern "C" {

// The base class has no target either.
WeaponTarget *RS_turretBaseGetTarget(AIturretBase *)
{
    return 0;
}

}

// Lets a turret aim at this place from now on, or at its target again (place: 0).
void RS_turretSetAimPlace(AIturretBase *turret, const Vec3 *place)
{
    turret->wait_time = 0.0f;
    if (!place)
        turret->has_fixed_place = 0;
    else {
        turret->has_fixed_place = 1;
        turret->fixed_place = *place;
    }
}

// Forgets the middles of all turret models.
void RS_turretsForgetMiddles(void)
{
    for (int i = 0; i < TURRET_MIDDLE_COUNT; i++)
        turret_middles[i].model_name = 0;
}

// Constructor of the AI of all turrets.
AIturret::AIturret(OBJturret *object) : AI(object), AIturretBase(object)
{
}

// Sets a turret up from its level data: its health and its weapon. RS_turretSetNodes sets from where that looks for targets.
void AIturret::RS_aiInit(void *record, int flags, int track_count)
{
    is_destroyed = 0;
    RS_objectInitHealth(this, static_cast<L3Dobject *>(record), flags, track_count);
    weapon.RS_set(AI::object, -1, record, 0);
    RS_addWeapon(&weapon);
}

// Sets the nodes of a turret's model that it aims from. Its weapon looks for targets from the first one. second_node: -1: there is only one.
void RS_turretSetNodes(AIturret &turret, int node, int second_node)
{
    AIturretBase *base = &turret;
    base->wanted_pitch = 0.0f;
    base->wanted_turn = 0.0f;
    base->wait_time = 0.0f;
    base->node = node;
    base->second_node = second_node;
    base->has_fixed_place = 0;
    if (!base->is_middle_known)
        base->RS_onModelChanged();
    turret.weapon.muzzle = node;
}

// Updates a turret for one frame, until its object is destroyed: then it is no target any more, and it has none.
void AIturret::RS_aiUpdate(float seconds)
{
    if (is_destroyed)
        return;
    RS_turretUpdateAim(this, seconds);
    AI::RS_aiUpdate(seconds);
    if (!is_destroyed && AIturretBase::object->is_destroyed) {
        is_destroyed = 1;
        RS_aiRemoveFromGroups(this);
        RS_setTargetObject(0, NO_HANDLE);
    }
}

// Makes a new turret destroyed at once if it was destroyed before. Returns whether it is destroyed.
int RS_turretRestoreDestroyed(AIturret &turret)
{
    if (!turret.AIturretBase::object->is_destroyed) {
        if (!RS_isDestroyed(turret.l3d_obj))
            return 0;
        RS_aiFireStop(&turret.weapon);
        RS_aiRemoveFromGroups(&turret);
        if (!turret.AIturretBase::object->RS_setDestroyedModel(0))
            RS_objectRemove(turret.AIturretBase::object);
    }
    return 1;
}

// The turret is destroyed: it stops firing, and its destroyed model stays in the level if it has one. Returns whether it has.
int AIturret::RS_destroyObject(Message *message)
{
    AI::object->RS_destroyed(message);
    RS_aiFireStop(&weapon);
    RS_aiRemoveFromGroups(this);
    L3Dcommon *common = l3d_obj->RS_getCommon();
    if (common && !(common->flags & L3D_COMMON_NOT_MARKED))
        common->flags |= L3D_COMMON_IS_DESTROYED;
    if (!AIturretBase::object->RS_setDestroyedModel(0))
        return 0;
    return 1;
}
