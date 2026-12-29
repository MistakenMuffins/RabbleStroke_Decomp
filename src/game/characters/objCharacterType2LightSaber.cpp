// How a character blocks lasers with its light saber: the class LightSaber.

class type_info;
#pragma implementation "LightSaber"
#pragma implementation "WPNLaserProximityNotify"

#include "characters/character.h"
#include "math_asm.h"
#include "physics/physics.h"

// Updates the light saber of a character for one frame: begins or ends blocking if next_is_blocking says so (3: no change), and while it blocks, chooses how it
// is held. While it blocks, its weapon has the type GRP_DESTRUCTIBLE, so that shots can hit it.
void LightSaber::RS_updateInHand(OBJcharacter *character)
{
    if (next_is_blocking != 3) {
        if (next_is_blocking == 0) {
            character->RS_endStrike();
            RS_laserProximityRemove(this);
            WObject *weapon = RS_handleToObject(character->weapon_handle);
            if (weapon && RS_objectHasType(weapon, GRP_DESTRUCTIBLE))
                RS_objectRemoveType(weapon, GRP_DESTRUCTIBLE);
        } else if (next_is_blocking == 1) {
            character->RS_endStrike();
            character->RS_startStrike(STRIKE_READY_TO_BLOCK, 0);
            RS_setPlace(&character->transform);
            radius = 10.0f;
            RS_laserProximityAdd(this);
            notice_count = 0;
            WObject *weapon = RS_handleToObject(character->weapon_handle);
            if (weapon && !RS_objectHasType(weapon, GRP_DESTRUCTIBLE))
                RS_objectAddType(weapon, GRP_DESTRUCTIBLE);
        }
        is_blocking = next_is_blocking;
        next_is_blocking = 3;
        is_in_pose = 0;
    }
    switch (is_blocking) {
    case 0:
        break;
    case 1:
        RS_setPlace(&character->transform);
        RS_saberBlockChoosePose(this, character);
        break;
    }
}

// Moves the light saber of a character to where a laser will come: of those that it was told of (LightSaber::RS_onLaserNear) the one that hits the character
// first, and of the poses that he has animations for the one with the blade nearest to it. The next choice comes when the animation is over.
// BUG: RS_sphereGetHitTime gives which part of the 100 metres of way it is, from 0 to 1, but hit is worked out as if that were metres: it is at most a metre
// from where the laser was noticed, not where it hits. The time is always below 0.8, too.
void RS_saberBlockChoosePose(LightSaber *saber, OBJcharacter *character)
{
    switch (saber->is_in_pose) {
    case 0: {
        int is_found = 0;
        if (saber->notice_count) {
            int nearest = -1;
            float shortest = 100000.0f;
            float distance = 0.0f;
            float radius = 1.0f; // of the character
            const Transform &place = character->transform;
            Vec3 center;
            center.u.values[0] = place.position.u.values[0];
            center.u.values[1] = place.position.u.values[1] + 0.8f;
            center.u.values[2] = place.position.u.values[2];
            int i;
            for (i = 0; i < saber->notice_count; i++) {
                float length;
                Vec3 way;
                way.RS_setScaled(saber->notices[i].direction, 100.0f);
                if (RS_sphereGetHitTime(length, saber->notices[i].position, way, center, radius)) {
                    float speed = 8.0f;
                    float time = length / speed;
                    if (time < 0.8f && time < shortest) {
                        distance = length;
                        shortest = time;
                        nearest = i;
                    }
                }
            }
            i = nearest;
            if (i != -1) {
                Vec3 hit;
                hit.RS_setAlong(saber->notices[i].position, saber->notices[i].direction, distance);
                float best_distance = 10000000.0f;
                int best = 0;
                for (i = 0; i < SABER_POSES; i++) {
                    Vec3 start;
                    Vec3 way;
                    Vec3 end;
                    start.RS_setAlong(place.position, place.rotation[0], saber_block_poses[i].start.u.values[0]);
                    start.RS_addScaled(place.rotation[1], saber_block_poses[i].start.u.values[1]);
                    start.RS_addScaled(place.rotation[2], saber_block_poses[i].start.u.values[2]);
                    end.RS_setAlong(place.position, place.rotation[0], saber_block_poses[i].end.u.values[0]);
                    end.RS_addScaled(place.rotation[1], saber_block_poses[i].end.u.values[1]);
                    end.RS_addScaled(place.rotation[2], saber_block_poses[i].end.u.values[2]);
                    way.RS_setDifference(end, start);
                    RS_vec3Normalize(&way);
                    float laser_time;
                    float saber_time;
                    float pose_distance = RS_lineSegmentsFindNearest(hit, saber->notices[nearest].direction, start, way,
                                                                     laser_time, saber_time, 0.5f, 0.9f);
                    if (pose_distance < best_distance) {
                        best_distance = pose_distance;
                        best = i;
                    }
                }
                saber->is_in_pose = 1;
                int strike = best + SABER_FIRST_BLOCK;
                if (character->strike != strike) {
                    character->RS_endStrike();
                    character->RS_startStrike(strike, 0);
                }
                is_found = 1;
            }
        }
        if (!is_found) {
            character->RS_endStrike();
            character->RS_startStrike(STRIKE_READY_TO_BLOCK, 0);
        }
        break;
    }
    case 1: {
        AstHandler &animation = *character;
        if (RS_astGetProgress(&animation) >= 1.0f)
            saber->is_in_pose = 0;
        break;
    }
    }
    saber->notice_count = 0;
}

// Finds where two lines come nearest to each other, and how near. a_time and b_time: how far along the lines, in lengths of a_way and b_way.
// BUG: the distance is wrong unless b_time is 0: the second way is added to the difference and ought to be subtracted.
float RS_linesFindNearest(const Vec3 &a_start, const Vec3 &a_way, const Vec3 &b_start, Vec3 b_way, float &a_time, float &b_time)
{
    Vec3 between;
    between.RS_setDifference(a_start, b_start);
    float a_a = a_way.RS_dot(a_way);
    float a_b = a_way.RS_dot(b_way);
    float b_b = b_way.RS_dot(b_way);
    float a_between = a_way.RS_dot(between);
    float b_between = b_way.RS_dot(between);
    float divisor = a_a * b_b - a_b * a_b;
    float a_result;
    float b_result;
    if (RS_abs(divisor) < 0.0001f) {
        // The lines are parallel.
        a_result = 0.0f;
        if (RS_abs(a_b) > RS_abs(b_b))
            b_result = a_between / a_b;
        else
            b_result = b_between / b_b;
    } else {
        divisor = 1.0f / divisor;
        a_result = (a_b * b_between - b_b * a_between) * divisor;
        b_result = (a_a * b_between - a_b * a_between) * divisor;
    }
    Vec3 difference; // between the two places
    difference.RS_setAlong(between, a_way, a_result);
    difference.RS_addScaled(b_way, b_result);
    float distance = RS_vec3Length(&difference);
    a_time = a_result;
    b_time = b_result;
    return distance;
}

// Constructor of a character's light saber, which Luke has on Dagobah, on Endor and as a Jedi.
LightSaber::LightSaber(OBJcharacter *character)
{
    is_blocking = 0;
    next_is_blocking = 3;
    is_in_pose = 0;
    notice_count = 0;
    stop_count = 0;
    owner = character;
}

// From the next frame on a light saber stops lasers.
void RS_saberBlockStart(LightSaber *saber)
{
    if (saber->is_blocking != 1)
        saber->next_is_blocking = 1;
    saber->stop_count = 0;
}

// The second call of this in a row lets a light saber no longer stop lasers.
void RS_saberBlockStop(LightSaber *saber)
{
    if (++saber->stop_count > 1) {
        if (saber->is_blocking)
            saber->next_is_blocking = 0;
        saber->stop_count = 0;
    }
}

// A light saber gets to know of a laser that comes near its character, 10 in a frame at most. RS_saberBlockChoosePose looks at them.
const GroundHit *LightSaber::RS_onLaserNear(const Vec3 &position, const Vec3 &direction, float length, float speed, int owner_handle)
{
    if (notice_count < 10) {
        notices[notice_count].position = position;
        notices[notice_count].direction = direction;
        notices[notice_count].length = length;
        notice_count++;
    }
    return 0;
}

// Sets the point around which a light saber is told of lasers: a metre ahead of the character and a metre above its position.
void LightSaber::RS_setPlace(const Transform *transform)
{
    center.RS_setAlong(transform->position, transform->rotation[2], 1.0f);
    center.RS_setAlong(center, transform->rotation[1], 1.0f);
}

// Finds where parts of two lines come nearest to each other, and how near: from their starts to a_end and b_end, which are times as in RS_linesFindNearest.
// If the nearest places of the whole lines are outside of that, each is moved to the end that it is past.
float RS_lineSegmentsFindNearest(const Vec3 &a_start, const Vec3 &a_way, const Vec3 &b_start, Vec3 b_way, float &a_time, float &b_time, float a_end,
                                 float b_end)
{
    float distance = RS_linesFindNearest(a_start, a_way, b_start, b_way, a_time, b_time);
    int is_outside = 0;
    if (a_time < 0.0f) {
        a_time = 0.0f;
        is_outside = 1;
    } else if (a_time > a_end) {
        a_time = a_end;
        is_outside = 1;
    }
    if (b_time < 0.0f) {
        b_time = 0.0f;
        is_outside = 1;
    } else if (b_time > b_end) {
        b_time = b_end;
        is_outside = 1;
    }
    if (is_outside) {
        Vec3 a_place;
        Vec3 b_place;
        a_place.RS_setAlong(a_start, a_way, a_time);
        b_place.RS_setAlong(b_start, b_way, b_time);
        distance = RS_vec3Distance(&a_place, &b_place);
    }
    return distance;
}
