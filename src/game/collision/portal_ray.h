#ifndef PORTAL_RAY_H
#define PORTAL_RAY_H

// The search for what a line hits in a level that is put together from rooms (portals.h). It finds the rooms that the line goes through, sorts them by the
// distance at which it gets there, and looks for hits from room to room.

#include "collision/model_ray.h"
#include "portals/portals.h"

enum { MAX_RAY_ROOMS = 128 };

extern "C" {

extern unsigned short ray_rooms[MAX_RAY_ROOMS]; // the rooms that the line goes through
extern float ray_room_distances[MAX_RAY_ROOMS]; // and where

// Whether a line hits a room, and whether something with a radius does that moves along a line. hit->distance: only what is nearer counts.
int RS_rayHitsRooms(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, int flags);
int RS_sweepHitsRooms(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, int flags);
int RS_portalContainsPoint(const Portals *portals, const Portal *portal, const Vec3 *place); // whether a place on the plane of an opening is in it
// Adds a room if it is not there yet and there is space for it. Returns how many there are.
int RS_rayAddRoom(unsigned short room, unsigned short count, float distance);

}

#endif
