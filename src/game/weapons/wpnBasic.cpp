// The classes WPNbasic, WPNCtrlBase and WPNbasicSingleWeapon.

class type_info;
#pragma implementation "WPNbasic"
#pragma implementation "WPNCtrlBase"
#pragma implementation "WPNbasicSingleWeapon"

#include "characters/character.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "weapons/weapon.h"

// Finds the weapon with an index, 0 to 2; returns 0 if there are not so many.
WPNCtrlBase *RS_ownerGetWeapon(WPNbasic *weapons, int index)
{
    switch (index) {
    case 0:
        if (weapons->RS_getWeaponCount() > 0)
            return weapons->RS_getWeapon(0);
        break;
    case 1:
        if (weapons->RS_getWeaponCount() > 1)
            return weapons->RS_getWeapon(1);
        break;
    case 2:
        if (weapons->RS_getWeaponCount() > 2)
            return weapons->RS_getWeapon(2);
        break;
    }
    return 0;
}

// Picks the point to aim at on each object of a list, and keeps the ones nearest to the start, nearest first.
int RS_targetPickNearest(const int *handles, int count, WeaponTarget *points, int max_count, const Transform *start, const Vec3 *line)
{
    float distances[10]; // squared, of the points found so far
    int found = 0;
    for (int i = 0; i < count; i++) {
        R3Object *object = RS_handleToObject(handles[i]);
        if (!object)
            continue;
        int point = object->RS_chooseAimPoint(&start->position, line);
        if (point == -1)
            continue;
        Vec3 position;
        if (!object->RS_getAimPoint(point, &position))
            continue;

        Vec3 offset;
        float distance = offset.RS_setDifference(start->position, position).RS_lengthSquared();
        int place;
        for (place = 0; place < found; place++) {
            if (distance < distances[place]) {
                for (int j = found - (found >= max_count); j > place; j--) {
                    distances[j] = distances[j - 1];
                    points[j] = points[j - 1];
                }
                break;
            }
        }
        if (place < max_count) {
            distances[place] = distance;
            points[place].object_handle = handles[i];
            points[place].point = point;
            if (found < max_count)
                found++;
        }
    }
    return found;
}

// Does nothing.
void WPNbasic::RS_playWeaponSound(int weapon, void *sound_object, int unk_r6)
{
}

// The usual one does nothing.
void WPNCtrlBase::RS_setLeadsTarget(int leads_target)
{
}

// The usual one does not aim ahead of a target.
int WPNCtrlBase::RS_leadTarget(Vec3 *result, const Vec3 *start, const WeaponTarget *target)
{
    return 0;
}

// Sets is_stopped.
void WPNCtrlBase::RS_stopSalvo()
{
    is_stopped = 1;
}

// Does nothing.
void WPNbasicSingleWeapon::RS_playWeaponSound(int weapon, void *sound_object, int unk_r6)
{
}

// Fires weapon 1 or 2, or weapon 0 for any other index. Returns what the weapon's RS_fire does, or 0 if there is no such weapon.
int WPNbasic::RS_fireWeapon(int index)
{
    unsigned int weapon = 0;

    switch (index) {
    case 0:
        break;
    case 1:
        weapon = 1;
        break;
    case 2:
        weapon = 2;
        break;
    }

    if (weapon >= RS_getWeaponCount() || !RS_getWeapon(weapon))
        return 0;
    return RS_getWeapon(weapon)->RS_fire();
}

// Aims weapon 1 or 2, or weapon 0 for any other index. Returns what the weapon's RS_aimAt does, or 0 if there is no such weapon.
int WPNbasic::RS_aimWeapon(int index, const WeaponTarget *target, int kind)
{
    unsigned int weapon = 0;

    switch (index) {
    case 0:
        break;
    case 1:
        weapon = 1;
        break;
    case 2:
        weapon = 2;
        break;
    }

    if (weapon >= RS_getWeaponCount() || !RS_getWeapon(weapon))
        return 0;
    return RS_getWeapon(weapon)->RS_aimAt(target, kind);
}

// The usual one has no weapons.
WPNCtrlBase *WPNbasic::RS_getWeapon(int index)
{
    return 0;
}

unsigned int WPNbasic::RS_getWeaponCount()
{
    return 0;
}

// How much ammo a weapon has, or 0 if there is no such weapon.
float WPNbasic::RS_getAmmo(int weapon)
{
    if (weapon >= (int)RS_getWeaponCount() || !RS_ownerGetWeapon(this, weapon))
        return 0.0f;
    return RS_ownerGetWeapon(this, weapon)->ammo;
}

// Sets how much ammo a weapon has.
void WPNbasic::RS_setAmmo(int weapon, float ammo)
{
    if (weapon < (int)RS_getWeaponCount() && RS_ownerGetWeapon(this, weapon))
        RS_ownerGetWeapon(this, weapon)->ammo = ammo;
}

// Whether a weapon never runs out of ammo.
int WPNbasic::RS_hasUnlimitedAmmo(int weapon)
{
    if (weapon >= (int)RS_getWeaponCount() || !RS_ownerGetWeapon(this, weapon))
        return 0;
    return RS_ownerGetWeapon(this, weapon)->ammo == unlimited_ammo;
}

// Sets the owner of a ship's weapons, and of each of them.
void RS_weaponsSetOwner(WPNbasic *weapons, R3Object *owner)
{
    weapons->weapon_owner = owner;
    for (unsigned char i = 0; i < weapons->RS_getWeaponCount(); i++) {
        WPNCtrlBase *weapon = weapons->RS_getWeapon(i);
        if (weapon)
            weapon->RS_setOwner(owner);
    }
}

// Calls RS_release of every weapon when their ship is removed, or RS_update once per frame.
void RS_weaponsRelease(WPNbasic &weapons)
{
    for (unsigned char i = 0; i < weapons.RS_getWeaponCount(); i++) {
        WPNCtrlBase *weapon = weapons.RS_getWeapon(i);
        if (weapon)
            weapon->RS_release();
    }
}

// Calls RS_release of every weapon when their ship is removed, or RS_update once per frame.
void RS_weaponsUpdate(WPNbasic &weapons)
{
    for (unsigned char i = 0; i < weapons.RS_getWeaponCount(); i++) {
        WPNCtrlBase *weapon = weapons.RS_getWeapon(i);
        if (weapon)
            weapon->RS_update();
    }
}

// Finds places to aim at in a cone or tube around a line that starts at a transform, on objects of these types. Returns how many points it wrote.
int RS_targetFindInShape(WeaponTarget *points, int max_count, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list)
{
    int handles[10];
    int count = RS_objectFindInShape(handles, 10, start, line, search, list);
    if (count == 0)
        return 0;
    return RS_targetPickNearest(handles, count, points, max_count, start, line);
}

// The same, but only on the objects of a list of handles.
int RS_targetFindListedInShape(WeaponTarget *points, int max_count, const Transform *start, const Vec3 *line, const ObjectSearch *search,
                               const int *list)
{
    int handles[10];
    int count = RS_objectFindListedInShape(handles, 10, start, line, search, list);
    if (count == 0)
        return 0;
    return RS_targetPickNearest(handles, count, points, max_count, start, line);
}

// Finds the places to aim at that are nearest to a transform, on objects of these types. Returns how many points it wrote. max_count must not be more
// than 10: it is also the limit for the handles.
int RS_targetFindNearest(WeaponTarget *points, int max_count, const Transform *start, const int *list)
{
    int handles[10];
    int count = RS_objectFindNearestOfTypes(handles, max_count, start, list);
    if (count == 0)
        return 0;
    return RS_targetPickNearest(handles, count, points, max_count, start, 0);
}

// The same, but only on the objects of a list of handles.
int RS_targetFindNearestListed(WeaponTarget *points, int max_count, const Transform *start, const int *list)
{
    int handles[10];
    int count = RS_objectFindNearestListed(handles, max_count, start, list);
    if (count == 0)
        return 0;
    return RS_targetPickNearest(handles, count, points, max_count, start, 0);
}

// How much one shot does.
void WPNCtrlBase::RS_setDamage(int damage)
{
    this->damage = damage;
}

void RS_weaponBaseSetOwner(WPNCtrlBase *weapon, R3Object *owner)
{
    weapon->owner = owner;
    weapon->is_stopped = 0;
    weapon->ammo = -69.0f;
    weapon->ignored_object_handle = -1;
}

// Does nothing.
void WPNCtrlBase::RS_release()
{
}

// The usual one does nothing.
void WPNCtrlBase::RS_update()
{
}

// The usual one cannot aim.
int WPNCtrlBase::RS_aimAt(const WeaponTarget *target, int kind)
{
    return 0;
}

int WPNCtrlBase::RS_aimAtPosition(const Vec3 *position)
{
    return 0;
}

// Constructor of a laser's muzzle: it has no recoil.
LaserMuzzle::LaserMuzzle()
{
    recoil = 0.0f;
    is_recoiling = 0;
}

// Starts the recoil of a laser's muzzle.
void RS_muzzleStartRecoil(LaserMuzzle *muzzle)
{
    muzzle->is_recoiling = 1;
}

// Moves the recoil of a laser's muzzle on for one frame, and with it the part of the model that shows it.
void RS_muzzleUpdateRecoil(LaserMuzzle *muzzle, SIMAhandler &handler, int part, float frame_time, float speed)
{
    if (muzzle->RS_update(frame_time, speed))
        RS_simaSetPart(handler, part, muzzle->recoil);
}

// Moves the recoil of a walker's laser on for one frame, and with it the part of the model that shows it.
void RS_muzzleUpdateWalkerRecoil(LaserMuzzle *muzzle, AstHandler *handler, int part, float frame_time, float speed)
{
    if (muzzle->RS_update(frame_time, speed))
        RS_astSetPartValue(*handler, part, muzzle->recoil);
}

unsigned int WPNbasicSingleWeapon::RS_getWeaponCount()
{
    return 1;
}

// Fires its weapon.
int WPNbasicSingleWeapon::RS_fireWeapon(int index)
{
    if (index != 0)
        return 0;
    return RS_getWeapon(0)->RS_fire();
}
