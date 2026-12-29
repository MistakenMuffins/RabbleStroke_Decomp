// The classes WPNCtrlLaser and WPNCtrlSalvoLaser.

class type_info;
#pragma implementation "WPNCtrlLaser"
#pragma implementation "WPNCtrlSalvoLaser"

#include "characters/character.h"
#include "globals.h"
#include "objects/object.h"
#include "player/stats.h"
#include "weapons/weapon.h"

// Turns the muzzle towards what the laser aims at, as far as it may, and makes a shot there with its flash. A shot that a player fires is counted,
// but not an ion weapon's.
int RS_projectileFire(WPNCtrlLaser *laser)
{
    MuzzlePlace place;
    Transform muzzle;
    Transform *start;
    Transform *owner_transform;

    if (!laser->RS_getMuzzle(&place)) {
        if (laser->muzzle_object_handle == -1 || laser->muzzle == -1)
            return 1;
        R3Object *object = RS_handleToObject(laser->muzzle_object_handle);
        if (!object)
            return 0;
        owner_transform = &object->transform;
        RS_modelGetNodeTransform(&muzzle, object->model_handle, owner_transform, laser->muzzle);
        start = &muzzle;
    } else {
        start = &place.transform;
        owner_transform = start;
        laser->muzzle_object_handle = place.object_handle;
        laser->muzzle = place.muzzle;
    }

    if (laser->is_aimed_at_position) {
        RS_transformTurnTowards(start, &laser->target_position, laser->aim_limit);
    } else if (laser->is_aimed_at_object) {
        R3Object *object = RS_handleToObject(laser->target.object_handle);
        if (object) {
            Vec3 position;
            if (laser->leads_target) {
                if (!laser->RS_leadTarget(&position, &start->position, &laser->target))
                    object->RS_getAimPoint(laser->target.point, &position);
            } else {
                object->RS_getAimPoint(laser->target.point, &position);
            }
            RS_transformTurnTowards(start, &position, laser->aim_limit);
        } else {
            laser->is_aimed_at_object = 0;
        }
    }

    laser->shot.damage = laser->damage;
    float share = start->rotation[2].RS_dot(owner_transform->rotation[2]);
    if (laser->ignores_owner_speed)
        RS_laserShotCreate(&laser->shot, start, laser->owner->handle, 0.0f, laser->shot_age, laser->shot_flags, laser->ignored_object_handle,
                           laser->weapon_type);
    else
        RS_laserShotCreate(&laser->shot, start, laser->owner->handle, owner_transform->speed * share, laser->shot_age, laser->shot_flags,
                    laser->ignored_object_handle, laser->weapon_type);

    if (laser->muzzle_object_handle != -1)
        RS_laserFlashCreate(laser->muzzle_object_handle, laser->muzzle, laser_flash_kinds[laser->shot.color], laser->flash_half_width, laser->flash_length,
                            laser->flash_offset);
    laser->weapons->RS_playWeaponSound(laser->index, start, 0);
    if (RS_objOwnerPlayerIndex(laser->owner) >= 0 && laser->shot.color != 2)
        RS_statsAddShot(&level_stats, RS_objOwnerPlayerIndex(laser->owner));
    return 1;
}

// Where a laser has to aim to hit a target that moves on with the same speed. 0.8 of the way that the target covers until the shot arrives is added
// to its place. Solves a quadratic equation for the time.
int WPNCtrlLaser::RS_leadTarget(Vec3 *result, const Vec3 *start, const WeaponTarget *target)
{
    if (target) {
        R3Object *object = RS_handleToObject(target->object_handle);
        if (object) {
            object->RS_getAimPoint(target->point, result);
            Transform *transform = &object->transform;

            Vec3 way;
            way.RS_setDifference(*result, *start);
            float a = transform->speed * transform->speed - shot.speed * shot.speed;
            float b = 2.0f * (way.u.values[0] + way.u.values[1] + way.u.values[2]);
            float c = 4.0f * way.RS_lengthSquared();
            float time = b * b - a * c; // not a time yet: what the root is taken of
            if (time > 0.0f && a != 0.0f) {
                time = RS_sqrt(time);
                if (a >= 0.0f)
                    time = (time - b) / (2.0f * a);
                else
                    time = (-b - time) / (2.0f * a);
                result->RS_addScaled(transform->rotation[2], time * transform->speed * 0.8f);
            }
            return 1;
        }
    }
    return 0;
}

// Fires the shots of the salvo that are due, each from the next muzzle. Shots that were due earlier in the frame start further along their way.
void RS_laserSalvoUpdate(WPNCtrlSalvoLaser *laser)
{
    laser->has_fired = 0;
    if (laser->is_stopped || !laser->muzzle_count || !laser->shots_left)
        return;

    laser->next_shot_time -= frame_seconds;
    float age = 0.0f;
    while (laser->next_shot_time <= 0.0f) {
        laser->next_shot_time += laser->shot_gap;
        laser->muzzle = laser->muzzles[laser->next_muzzle];
        laser->muzzle_object_handle = laser->owner->handle;
        laser->shot_age = age;
        int is_first = age == 0.0f;
        laser->shot_flags = is_first << 1;
        RS_projectileFire(laser);
        if (++laser->next_muzzle == laser->muzzle_count)
            laser->next_muzzle = 0;
        laser->has_fired = 1;
        age += laser->shot_gap;
        if (!--laser->shots_left)
            break;
    }
}

// Whether it aims at where the object is going to be when the shot arrives.
void WPNCtrlLaser::RS_setLeadsTarget(int leads_target)
{
    this->leads_target = leads_target;
}

int WPNCtrlLaser::RS_getKind()
{
    return 0;
}

// Sets what all weapons have, then puts back the settings.
void RS_laserSetOwner(WPNCtrlLaser *laser, R3Object *owner)
{
    RS_weaponBaseSetOwner(laser, owner);
    laser->RS_resetSettings(0);
}

void RS_laserResetSettings(WPNCtrlLaser *laser, int unk_r4)
{
    laser->shot.width = 0.5f;
    laser->shot.length = 50.0f;
    laser->shot.color = 1;
    laser->shot.speed = 150.0f;
    laser->shot.acceleration = 0.0f;
    laser->shot.acceleration_start = 0.0f;
    laser->flash_half_width = 0.5f;
    laser->flash_length = 1.0f;
    laser->flash_offset = 0.0f;
    laser->damage = 0;
    laser->muzzle = 0;
    laser->shot_age = 0.0f;
    laser->shot_flags = 2;
    laser->aim_limit = 0.5f * 0.017453292f;
    laser->is_aimed_at_position = 0;
    laser->is_aimed_at_object = 0;
    laser->leads_target = 0;
    laser->ignores_owner_speed = 0;
}

// The usual shots start at a node of the model.
int WPNCtrlLaser::RS_getMuzzle(MuzzlePlace *place)
{
    return 0;
}

// Where the muzzle of a laser that fires next is and where it points. Returns 0 if it has none.
int RS_laserGetMuzzleTransform(WPNCtrlLaser *laser, Transform *result)
{
    if (laser->muzzle_object_handle != -1 && laser->muzzle != -1) {
        R3Object *object = RS_handleToObject(laser->muzzle_object_handle);

        if (object) {
            RS_modelGetNodeTransform(result, object->model_handle, &object->transform, laser->muzzle);
            return 1;
        }
    }
    return 0;
}

// Sets the muzzle that a laser fires from next, which belongs to any object.
void RS_laserSetMuzzleOfObject(WPNCtrlLaser *weapon, int muzzle, int object_handle)
{
    weapon->muzzle = muzzle;
    weapon->muzzle_object_handle = object_handle;
}

// Sets the muzzle that a laser fires from next. It belongs to the laser's owner.
void RS_laserSetMuzzle(WPNCtrlLaser *weapon, int muzzle)
{
    weapon->muzzle = muzzle;
    weapon->muzzle_object_handle = weapon->owner->handle;
}

// Sets the object whose model has the muzzle of a laser.
void RS_laserSetMuzzleObject(WPNCtrlLaser *laser, int object_handle)
{
    laser->muzzle_object_handle = object_handle;
}

// Sets how long a shot of a laser has been under way when it is fired.
void RS_laserSetShotAge(WPNCtrlLaser *laser, float age)
{
    laser->shot_age = age;
}

// Sets the flags for the shots of a laser, see RS_laserShotCreate.
void RS_laserSetShotFlags(WPNCtrlLaser *laser, int flags)
{
    laser->shot_flags = flags;
}

// Sets the settings of a laser: the look of its shots and flashes, what the shots do, how far they turn towards a target. Without
// params, shot or aim_limit it keeps those that it has.
void RS_laserSetSettings(WPNCtrlLaser *laser, const LaserParams *params, const LaserShotParams *shot, const float *aim_limit)
{
    if (params) {
        laser->shot.width = params->width;
        laser->shot.length = params->length;
        laser->shot.color = params->color;
        laser->flash_half_width = params->flash_half_width;
        laser->flash_length = params->flash_length;
        laser->flash_offset = params->flash_offset;
    }
    if (shot) {
        laser->shot.speed = shot->speed;
        laser->shot.acceleration = shot->acceleration;
        laser->shot.acceleration_start = shot->acceleration_start;
        laser->damage = shot->damage;
    }
    if (aim_limit)
        laser->aim_limit = *aim_limit;
}

// Aims at a point of an object, or straight ahead.
int WPNCtrlLaser::RS_aimAt(const WeaponTarget *target, int kind)
{
    if (!target || kind == 0) {
        is_aimed_at_position = 0;
        is_aimed_at_object = 0;
        return 1;
    }
    if (kind != 1)
        return 0;
    this->target = *target;
    is_aimed_at_object = 1;
    is_aimed_at_position = 0;
    return 1;
}

// Aims at a place, or straight ahead without one.
int WPNCtrlLaser::RS_aimAtPosition(const Vec3 *position)
{
    if (!position) {
        is_aimed_at_position = 0;
        is_aimed_at_object = 0;
        return 1;
    }
    target_position = *position;
    is_aimed_at_object = 0;
    is_aimed_at_position = 1;
    return 1;
}

// The usual one does nothing.
void WPNCtrlLaser::RS_setFireMode(int fire_mode)
{
}

// Sets what all weapons have, puts back the settings and ends the salvo.
void WPNCtrlSalvoLaser::RS_setOwner(R3Object *owner)
{
    RS_weaponBaseSetOwner(this, owner);
    RS_resetSettings(0);
    next_muzzle = 0;
    shots_left = 0;
    has_fired = 0;
}

int WPNCtrlSalvoLaser::RS_getKind()
{
    return 1;
}

// Sets the settings of a laser with salvos: the look of its shots and flashes, what the shots do, how far they turn towards a target.
// Without params, shot or aim_limit it keeps those that it has. RS_laserSetSettings does the same for the other lasers.
void RS_laserSalvoSetSettings(WPNCtrlLaser *laser, const LaserParams *params, const LaserShotParams *shot, const float *aim_limit)
{
    if (params) {
        laser->shot.width = params->width;
        laser->shot.length = params->length;
        laser->shot.color = params->color;
        laser->flash_half_width = params->flash_half_width;
        laser->flash_length = params->flash_length;
        laser->flash_offset = params->flash_offset;
    }
    if (shot) {
        laser->shot.speed = shot->speed;
        laser->shot.acceleration = shot->acceleration;
        laser->shot.acceleration_start = shot->acceleration_start;
        laser->damage = shot->damage;
    }
    if (aim_limit)
        laser->aim_limit = *aim_limit;
    if (shot) {
        WPNCtrlSalvoLaser *salvo_laser = static_cast<WPNCtrlSalvoLaser *>(laser);
        const SalvoShotParams *salvo = static_cast<const SalvoShotParams *>(shot);
        salvo_laser->shot_gap = salvo->shot_gap;
        salvo_laser->shot_count = salvo->shot_count;
    }
}

// Starts one. RS_update then fires the shots.
int WPNCtrlSalvoLaser::RS_fire()
{
    next_shot_time = 0.0f;
    shots_left = shot_count;
    return 1;
}

// Sets the muzzles of a laser that fires salvos.
void RS_laserSalvoSetMuzzles(WPNCtrlSalvoLaser *laser, int count, const int *muzzles)
{
    laser->muzzle_count = count;
    laser->muzzles = muzzles;
}
