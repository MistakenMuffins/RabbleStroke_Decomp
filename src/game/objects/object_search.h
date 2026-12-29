#ifndef OBJECT_SEARCH_H
#define OBJECT_SEARCH_H

// Finding the objects in a cone or a tube around a line.

#include "math/angle.h"
#include "objects/object.h"

struct FoundObject {
    int handle;
    float distance; // cone: the distance squared; tube: how far along the line, from 0 to 1
};

extern "C" {

extern int object_limit; // how many objects there can be, and fit in found_objects
extern FoundObject *found_objects; // room for the objects that a search finds
extern int object_search_count; // how many searches are using it

}

// The results of a search, while it runs.
struct FoundObjects {
    FoundObject *items;
    int count;

    FoundObjects()
    {
        object_search_count++;
        items = found_objects;
        count = 0;
    }
    ~FoundObjects() { object_search_count--; }

    int RS_getCount() { return count; }

    void RS_add(int handle, float distance)
    {
        if (count < object_limit) {
            items[count].handle = handle;
            items[count].distance = distance;
            count++;
        }
    }

    void RS_sort(int first, int last) NAMED(RS_foundObjectsSort); // nearest first

    void RS_sortAll()
    {
        if (count > 2) {
            int last = count - 1;
            RS_sort(0, last);
        } else if (count == 2 && items[0].distance > items[1].distance) {
            FoundObject first = items[0];
            items[0] = items[1];
            items[1] = first;
        }
    }
};

struct TubeSearch : ObjectSearch {
    float radius;
};

// Goes through the objects of one type.
struct ObjectIterator {
    u16 index; // 0xffff at the end
};

enum { NO_HANDLE = -1, OBJECT_TYPE_COUNT = 78 };

extern "C" {

WObject *RS_objectFromHandle(int handle); // the object, or 0 if it is gone
int RS_objectIterFirst(int type, ObjectIterator *iterator); // the handle of the first object of a type, or -1
int RS_objectIterNext(ObjectIterator *iterator); // the next one

// These give at most max_count handles and return how many. A list of object types ends with 78, one of handles with -1.
int RS_objectFindInShape(int *handles, int max_count, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list);
int RS_objectFindListedInShape(int *handles, int max_count, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list);
int RS_objectFindNearestOfTypes(int *handles, int max_count, const Transform *start, const int *list); // by type, all of them, nearest first
int RS_objectFindNearestListed(int *handles, int max_count, const Transform *start, const int *list); // by handle
int RS_objectFindInRange(int *handles, int max_count, const Transform *start, float radius, const int *list); // by type, within a distance; in no order

// By object type: the list ends with 78.
void RS_objectFindInCone(FoundObjects *found, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list);
void RS_objectFindInTube(FoundObjects *found, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list);
// By handle: the list ends with -1.
void RS_objectFindListedInCone(FoundObjects *found, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list);
void RS_objectFindListedInTube(FoundObjects *found, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list);

// The nearest object in a cone that is easy to aim at, or -1. Only used for the help with aiming of the players, by type.
// min_range and range: how near and how far it may be; angle: half the width of the cone in degrees. is_flat: heights do not count.
int RS_objectFindNearestInCone(int player_handle, int unk_r4, const Vec3 *place, const Vec3 *direction, float min_range, float range, float angle, const int *types, int is_flat);

// The nearest places to aim at, nearest first, at most max_count and 10. They return how many they found.
int RS_targetFindInShape(WeaponTarget *points, int max_count, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list); // likewise, in a cone or tube; by type
int RS_targetFindListedInShape(WeaponTarget *points, int max_count, const Transform *start, const Vec3 *line, const ObjectSearch *search, const int *list); // by handle
int RS_targetFindNearest(WeaponTarget *points, int max_count, const Transform *start, const int *list); // objects by type
int RS_targetFindNearestListed(WeaponTarget *points, int max_count, const Transform *start, const int *list); // by handle

// Picks the nearest point of each object that can be aimed at, nearest first. line may be 0. Returns how many it found.
int RS_targetPickNearest(const int *handles, int count, WeaponTarget *points, int max_count, const Transform *start, const Vec3 *line);

}

// The distance that it adds is squared.
inline void RS_addByDistance(FoundObjects &found, int handle, const Vec3 &position, const Vec3 &start)
{
    Vec3 offset;
    offset.RS_setDifference(start, position);
    found.RS_add(handle, offset.RS_dot(offset));
}

// Compares squares that keep their sign, so that it needs no square root.
inline void RS_addIfInCone(FoundObjects &found, int handle, const Vec3 &position, const Vec3 &start, const Vec3 &line,
                           const ConeSearch &cone, float length_squared, float min_squared)
{
    Vec3 offset;
    offset.RS_setDifference(position, start);
    float distance_squared = offset.RS_dot(offset);
    if (distance_squared >= length_squared || distance_squared < min_squared)
        return;

    float along = line.RS_dot(offset);
    along = along < 0.0f ? -(along * along) : along * along;
    float low = cone.min_cosine * cone.min_cosine * (cone.min_cosine < 0.0f ? -distance_squared : distance_squared)
        * length_squared;
    float high = cone.max_cosine * cone.max_cosine * (cone.max_cosine < 0.0f ? -distance_squared : distance_squared)
        * length_squared;
    if (along < low || along > high)
        return;

    found.RS_add(handle, distance_squared);
}

// The distance that it adds is how far along the line the nearest point is, from 0 to 1.
inline void RS_addIfInTube(FoundObjects &found, int handle, const Vec3 &position, const Vec3 &start, const Vec3 &line,
                           float length_squared, float min_squared, float radius_squared)
{
    Vec3 offset;
    offset.RS_setDifference(position, start);
    float distance = offset.RS_dot(line);
    if (distance < min_squared || distance >= length_squared)
        return;

    float along = distance / length_squared;
    Vec3 nearest;
    nearest.RS_setAlong(start, line, along);
    offset.RS_setDifference(nearest, position);
    if (offset.RS_dot(offset) < radius_squared)
        found.RS_add(handle, along);
}

// Whether a direction points into a cone and is not longer than the cone, whose length is that of line. Compares squares like RS_addIfInCone.
inline int RS_isInCone(const Vec3 &way, const Vec3 &line, const ConeSearch &cone, float length_squared)
{
    float distance_squared = way.RS_dot(way);
    if (distance_squared < length_squared) {
        float along = line.RS_dot(way);
        along = along < 0.0f ? -(along * along) : along * along;
        float low = cone.min_cosine;
        low = low * low * (low < 0.0f ? -distance_squared : distance_squared) * length_squared;
        if (along >= low)
            return 1;
    }
    return 0;
}

inline void ObjectSearch::RS_setNearestFirst()
{
    min_distance = 10.0f;
    flags = SEARCH_CONE | SEARCH_NEAREST_FIRST;
}

// Both need angle.h.
inline void WPNPlayerLaser::RS_setAimAngle()
{
    search.max_cosine = 1.0f;
    search.min_cosine = RS_cos(RS_toRadians(settings->aim_angle));
    search.RS_setNearestFirst();
}

inline void WPNPlayerIon::RS_setAimAngle()
{
    search.max_cosine = 1.0f;
    search.min_cosine = RS_cos(RS_toRadians(params.aim_angle));
    search.RS_setNearestFirst();
}

#endif
