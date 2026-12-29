// The class WPNCtrlGrenade.

class type_info;
#pragma implementation "WPNCtrlGrenade"

#include "objects/object.h"
#include "weapons/weapon.h"

// Where a grenade starts and how fast. Without a place of its own it flies from a little above the owner and to his side, 30 degrees upwards.
void WPNCtrlGrenade::RS_getStart(Transform *result)
{
    if (has_start) {
        *result = start;
        return;
    }

    *result = owner->transform;
    result->position.RS_addScaled(result->rotation[1], 1.5f);
    result->position.RS_addScaled(result->rotation[0], -0.5f);
    RS_mtxRotateLocalAxisDeg(result, 0, -30.0f);
    result->speed = 10.0f;
    if (RS_vec3Normalize(&result->velocity) <= 0.0f)
        result->velocity = result->rotation[2];
    result->velocity.RS_scale(result->speed);
}

int WPNCtrlGrenade::RS_getKind()
{
    return 4;
}

void WPNCtrlGrenade::RS_setOwner(R3Object *owner)
{
    RS_weaponBaseSetOwner(this, owner);
    RS_resetSettings(0);
}

void WPNCtrlGrenade::RS_resetSettings(int)
{
    shot.unk_0 = 0;
    shot.blast_radius = 4.0f;
    shot.damage = 100;
    unk_34 = -1;
    unk_38 = -1;
    has_start = 0;
}

// Makes one where RS_getStart says.
int WPNCtrlGrenade::RS_fire()
{
    Transform start;

    RS_getStart(&start);
    WPNgrenadeNormal *shot = RS_grenadeThrow(&start, this->shot.damage, this->shot.blast_radius, owner->handle, weapon_type);
    shot->time_left = this->shot.life_time;
    return 1;
}

// Sets where the next grenade starts; 0: at the character that throws it.
void WPNCtrlGrenade::RS_setStart(const Transform *start)
{
    if (!start) {
        has_start = 0;
    } else {
        this->start = *start;
        has_start = 1;
    }
}

// Sets what the grenades of a weapon are like.
void RS_grenadesSetSettings(WPNCtrlGrenade *grenade, const GrenadeShotParams *params)
{
    grenade->shot = *params;
}
