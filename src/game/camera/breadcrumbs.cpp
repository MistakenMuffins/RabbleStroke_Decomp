// The class BREADcrumbHandler.

#define Transform ST

class type_info;
#pragma implementation "BREADcrumbHandler"

#include "camera/breadcrumb.h"
#include "physics/physics.h"
#include "tiles/tile_map.h"

// Whether nothing is between two places.
int BREADcrumbHandler::RS_isWayFree(const Transform &from, const Transform &to)
{
    Vec3 direction;

    direction.RS_setDifference(to.position, from.position);
    if (RS_isNear(direction, zero_vector))
        return 1;

    float distance = RS_vec3Normalize(&direction);

    if (RS_isNearZero(distance))
        return 1;

    GroundHit hit;

    return !RS_collideSweepRef(from.position, direction, distance, radius, RAY_USUAL, &hit, camera_hit_types, 1, 0, 0);
}

// Removes the crumbs that are closer to the follower than a tenth: it has been there.
void BREADcrumbHandler::RS_removeReached(const Transform *follower)
{
    if (crumbs.RS_getCount()) {
        mmlListItr<Transform> crumb;
        mmlListItr<Transform> next;
        Transform place;

        crumb = crumbs.RS_begin();
        while (crumb != crumbs.RS_end()) {
            place = *crumb;
            next = crumb;
            ++next;
            if (RS_distance(place.position, follower->position) < 0.1f)
                crumbs.RS_removeAt(crumb);
            crumb = next;
        }
    }
}

// Looks for the first crumb from which the leader can be reached directly, and removes all that come after it: they are a detour now.
void BREADcrumbHandler::RS_removeDetour(const Transform *leader)
{
    if (crumbs.RS_getCount() > 1) {
        mmlListItr<Transform> crumb;
        mmlListItr<Transform> next;
        Transform place; // UNUSED: never read
        Transform leader_place = *leader;

        crumb = crumbs.RS_begin();
        while (crumb != crumbs.RS_end()) {
            if (!RS_isWayFree(*crumb, leader_place))
                ++crumb;
            else
                break;
        }
        if (crumb == crumbs.RS_end())
            return;
        ++crumb;
        while (crumb != crumbs.RS_end()) {
            place = *crumb;
            next = crumb;
            ++next;
            crumbs.RS_removeAt(crumb);
            crumb = next;
        }
    }
}

// Gives a place, and in its velocity the way from the leader to where the place could be at most: in the same direction, as far away as distance, or less if
// something is in between. follower is not used.
Transform BREADcrumbHandler::RS_findRoomBehind(float distance, const Transform *follower, const Transform *leader, const Transform *place)
{
    if (distance < 0.0f)
        distance = follow_distance;

    Vec3 way;
    Transform result;
    GroundHit hit;

    way.RS_setDifference(place->position, leader->position);
    if (RS_isNear(way, zero_vector)) {
        result = *place;
        result.velocity.RS_clear();
        result.speed = 0.0f;
        return result;
    }
    RS_vec3Normalize(&way);
    if (RS_collideSweepRef(leader->position, way, distance, radius, RAY_USUAL, &hit, camera_hit_types, 1, 0, 0))
        distance *= hit.fraction;
    way.RS_scale(distance);
    result = *place;
    result.velocity = way;
    result.speed = distance;
    return result;
}

// One step: while something is between the two, remembers the last place of the leader from where the way to the last crumb (or to the follower,
// if there is none) was free. Forgets the way when nothing is between them any more.
void BREADcrumbHandler::RS_update(const Transform *follower, const Transform *leader)
{
    RS_removeReached(follower);

    Transform follower_place = *follower;
    Transform place = *leader;

    if (!RS_isWayFree(follower_place, place)) {
        if (crumbs.RS_getCount()) {
            RS_removeDetour(leader);

            Transform last_place = crumbs.RS_getLast();
            Transform new_place = *leader;

            if (!RS_isWayFree(last_place, new_place)) {
                RS_add(last_leader);
            } else {
                Transform *last = &crumbs.RS_getLast();

                *last = RS_findRoomBehind(-1.0f, follower, leader, last);
            }
        } else {
            RS_add(last_leader);
        }
    } else {
        RS_clear();
    }
    last_follower = *follower;
    last_leader = *leader;
}

// Constructor of what remembers the way of something: it knows no places at first.
BREADcrumbHandler::BREADcrumbHandler()
{
    radius = 0.2f;
    follow_distance = 2.0f;
    BREADcrumbHandler::RS_init();
}

// Destructor of what remembers the way of something: forgets it.
BREADcrumbHandler::~BREADcrumbHandler()
{
    BREADcrumbHandler::RS_free();
}

// Gets it ready: forgets the way.
void BREADcrumbHandler::RS_init()
{
    return RS_reset();
}

// The same at its end.
void BREADcrumbHandler::RS_free()
{
    return RS_reset();
}

// Forgets the way.
void BREADcrumbHandler::RS_reset()
{
    RS_clear();
    RS_transformReset(&last_leader);
    RS_transformReset(&last_follower);
}

// Adds a place at the end of a trail. Always returns 1.
int BREADcrumbHandler::RS_add(Transform place)
{
    crumbs.RS_addLast(place);
    return 1;
}

// Takes the first place out. Returns 0 if there is none.
int BREADcrumbHandler::RS_takeFirst(Transform *result)
{
    if (crumbs.RS_getCount()) {
        *result = crumbs.RS_getFirst();
        crumbs.RS_removeFirst();
        return 1;
    }
    return 0;
}

// Takes the last place out. Returns 0 if there is none.
int BREADcrumbHandler::RS_takeLast(Transform *result)
{
    if (crumbs.RS_getCount()) {
        *result = crumbs.RS_getLast();
        crumbs.RS_removeLast();
        return 1;
    }
    return 0;
}

// Gives the first place. Returns 0 if there is none.
int BREADcrumbHandler::RS_getFirst(Transform *result)
{
    if (crumbs.RS_getCount()) {
        *result = crumbs.RS_getFirst();
        return 1;
    }
    return 0;
}
