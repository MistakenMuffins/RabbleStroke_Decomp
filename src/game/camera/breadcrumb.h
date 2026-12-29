#ifndef BREADCRUMB_H
#define BREADCRUMB_H

#include "system/list.h"
#include "math/vector.h"

// Remembers the way of what goes ahead, so that something can follow it around corners: a camera its target (CAMERAfollow::RS_followCrumbs).
struct BREADcrumbHandler {
    List<Transform> crumbs; // places on the way that can't be reached directly, from the follower to the leader
    float radius; // of the ball that must fit through between two places
    Transform last_leader; // where the leader was in the last step
    Transform last_follower; // and what follows it
    float follow_distance; // how far behind the leader the follower should be

    BREADcrumbHandler() NAMED(BREADcrumbHandler__ctor);

    void RS_setDistance(float new_distance) { follow_distance = new_distance; }
    float RS_getDistance() const { return follow_distance; }
    float RS_getRadius() const { return radius; }
    virtual ~BREADcrumbHandler();
    virtual void RS_init() NAMED(BREADcrumbHandler__RS_init); // calls RS_reset
    virtual void RS_free(); // the same, for the destructor
    virtual void RS_reset() NAMED(BREADcrumbHandler__RS_reset); // forgets the way
    virtual int RS_isWayFree(const Transform &from, const Transform &to) NAMED(BREADcrumbHandler__RS_isWayFree); // whether nothing is between two places
    virtual int RS_add(Transform place) NAMED(BREADcrumbHandler__RS_add); // adds one
    virtual int RS_takeFirst(Transform *result) NAMED(BREADcrumbHandler__RS_takeFirst); // takes the first one out; returns 0 if there is none
    virtual int RS_takeLast(Transform *result) NAMED(BREADcrumbHandler__RS_takeLast); // takes the last one out
    virtual int RS_getFirst(Transform *result) NAMED(BREADcrumbHandler__RS_getFirst); // gives the first one: where the follower should go now
    virtual void RS_clear() NAMED(BREADcrumbHandler__RS_clear); // removes all
    // Removes those after the first one from which the leader can be reached.
    virtual void RS_removeDetour(const Transform *leader) NAMED(BREADcrumbHandler__RS_removeDetour);
    virtual void RS_removeReached(const Transform *follower) NAMED(BREADcrumbHandler__RS_removeReached); // removes those that are near the follower
    // Gives the place with a velocity that leads from the leader through it, as far as it is free. distance: the most, below 0 for follow_distance.
    virtual Transform RS_findRoomBehind(float distance, const Transform *follower, const Transform *leader, const Transform *place)
        NAMED(BREADcrumbHandler__RS_findRoomBehind);
    // One step: adds where the leader was, if he can't be reached directly any more.
    virtual void RS_update(const Transform *follower, const Transform *leader) NAMED(BREADcrumbHandler__RS_update);
};

inline void BREADcrumbHandler::RS_clear()
{
    crumbs.RS_clear();
}

extern "C" const int camera_hit_types[1]; // the type of the objects that can be in the way, also between a camera and its target

#endif
