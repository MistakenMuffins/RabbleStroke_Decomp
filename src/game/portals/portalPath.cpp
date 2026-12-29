#include "objects/object_table.h"
#include "portals/portals.h"

// Finds the point nearest to a place on the curve through the centers of the rooms of a path, and the way that the curve goes there.
void RS_portalWorldTraceFindNearest(Portals *portals, const RoomPath *path, const Vec3 *place, Vec3 *result, Vec3 *direction)
{
    float nearest_part = 1.0f;
    int rooms[4]; // the two that it is between, with the ones before and after them
    Vec3 points[4];
    int i;

    rooms[1] = 0;
    float nearest_distance = 1.0e9f;
    for (i = 0; i < path->count - 1; i++) {
        float part;
        float distance = RS_vec3DistanceToSegment(place, &portals->rooms[path->rooms[i]].bounds.sphere.center,
            &portals->rooms[path->rooms[i + 1]].bounds.sphere.center, &part);

        if (distance < nearest_distance) {
            rooms[1] = i;
            nearest_distance = distance;
            nearest_part = part;
        }
    }

    rooms[0] = rooms[1] - 1;
    rooms[2] = rooms[1] + 1;
    rooms[3] = rooms[1] + 2;
    if (rooms[0] < 0)
        rooms[0] = 0;
    if (rooms[2] >= path->count)
        rooms[2] = path->count - 1;
    if (rooms[3] >= path->count)
        rooms[3] = path->count - 1;
    for (i = 0; i < 4; i++)
        points[i] = portals->rooms[path->rooms[rooms[i]]].bounds.sphere.center;

    RS_vec3CatmullRom(result, points, nearest_part);
    if (direction) {
        Vec3 from;
        Vec3 to;

        if (nearest_part > 0.99f)
            nearest_part = 0.99f;
        RS_vec3CatmullRom(&from, points, nearest_part);
        RS_vec3CatmullRom(&to, points, nearest_part + 0.01f);
        direction->RS_setDifference(to, from);
        RS_vec3Normalize(direction);
    }
}

// Makes a list of rooms by going from one room through the first opening that doesn't lead back, until there is none.
RoomPath *RS_portalWorldTraceStartup(Portals *portals, const Room *room)
{
    RoomPath *path = (RoomPath *)RS_memAlloc(sizeof(RoomPath), 0);
    unsigned short last_room = room->index;

    path->count = 0;
    while (1) {
        path->rooms[path->count++] = room->index;

        const Portal *portal = &portals->portals[room->portal_index];
        unsigned short i;

        for (i = 0; i < room->num_portals; i++, portal++) {
            if (!(portal->flags & PORTAL_PF_LEADS_TO_OUTSIDE) && portal->leads_to != PORTAL_LT_UNCONNECTED && portal->leads_to != last_room)
                break;
        }
        if (i == room->num_portals)
            return path;
        last_room = room->index;
        room = &portals->rooms[portal->leads_to];
    }
}

// Frees the path of rooms that the camera looks through.
void RS_portalWorldTraceShutdown(RoomPath *path)
{
    RS_memFree(path);
}
