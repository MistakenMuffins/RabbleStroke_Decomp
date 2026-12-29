#include "math_asm.h"
#include "objects/object_table.h"
#include "portals/portals.h"

// Divides the level into at most about 50 by 50 squares, seen from above, and makes a list of the rooms that reach into each.
RoomGrid *RS_roomGridCreate(Portals *portals)
{
    RoomGrid *grid = (RoomGrid *)RS_memAlloc(sizeof(RoomGrid), 256);
    Vec3 minimum;
    Vec3 maximum;
    int x;
    int z;
    int i;

    minimum.RS_set(1.0e9f, 1.0e9f, 1.0e9f);
    maximum.RS_set(-1.0e9f, -1.0e9f, -1.0e9f);
    for (i = 0; i < portals->num_sectors; i++) {
        const Room *room = &portals->rooms[i];
        const RoomBounds *bounds = &room->bounds;

        if (room->flags & PORTAL_SF_IS_REFLECTIVE_GEOM)
            continue;
        if (minimum.u.values[0] > bounds->box.minimum.u.values[0])
            minimum.u.values[0] = bounds->box.minimum.u.values[0];
        if (minimum.u.values[1] > bounds->box.minimum.u.values[1])
            minimum.u.values[1] = bounds->box.minimum.u.values[1];
        if (minimum.u.values[2] > bounds->box.minimum.u.values[2])
            minimum.u.values[2] = bounds->box.minimum.u.values[2];
        if (maximum.u.values[0] < bounds->box.maximum.u.values[0])
            maximum.u.values[0] = bounds->box.maximum.u.values[0];
        if (maximum.u.values[1] < bounds->box.maximum.u.values[1])
            maximum.u.values[1] = bounds->box.maximum.u.values[1];
        if (maximum.u.values[2] < bounds->box.maximum.u.values[2])
            maximum.u.values[2] = bounds->box.maximum.u.values[2];
    }

    grid->minimum[0] = (int)(minimum.u.values[0] - 1.0f);
    grid->minimum[1] = (int)(minimum.u.values[1] - 1.0f);
    grid->minimum[2] = (int)(minimum.u.values[2] - 1.0f);
    grid->maximum[0] = (int)(maximum.u.values[0] + 1.0f);
    grid->maximum[1] = (int)(maximum.u.values[1] + 1.0f);
    grid->maximum[2] = (int)(maximum.u.values[2] + 1.0f);
    grid->size[0] = grid->maximum[0] - grid->minimum[0];
    grid->size[1] = grid->maximum[1] - grid->minimum[1];
    grid->size[2] = grid->maximum[2] - grid->minimum[2];

    grid->nodes_per_axis_x = grid->size[0];
    grid->nodes_per_axis_z = grid->size[2];
    while (grid->nodes_per_axis_x > 50)
        grid->nodes_per_axis_x >>= 1;
    while (grid->nodes_per_axis_z > 50)
        grid->nodes_per_axis_z >>= 1;
    grid->node_size[0] = grid->size[0] / grid->nodes_per_axis_x;
    grid->node_size[1] = 0;
    grid->node_size[2] = grid->size[2] / grid->nodes_per_axis_z;
    while (grid->minimum[0] + grid->nodes_per_axis_x * grid->node_size[0] < maximum.u.values[0])
        grid->nodes_per_axis_x++;
    while (grid->minimum[2] + grid->nodes_per_axis_z * grid->node_size[2] < maximum.u.values[2])
        grid->nodes_per_axis_z++;

    int count = 0;

    grid->nodes = (unsigned short *)RS_memAlloc(grid->nodes_per_axis_x * grid->nodes_per_axis_z * sizeof(unsigned short), 0);
    for (x = 0; x < grid->nodes_per_axis_x; x++) {
        for (z = 0; z < grid->nodes_per_axis_z; z++) {
            Vec3 low;
            Vec3 high;

            low.u.values[0] = grid->minimum[0] + (float)x * grid->node_size[0];
            low.u.values[1] = -1.0e9f;
            low.u.values[2] = grid->minimum[2] + (float)z * grid->node_size[2];
            high.u.values[0] = low.u.values[0] + grid->node_size[0];
            high.u.values[1] = 1.0e9f;
            high.u.values[2] = low.u.values[2] + grid->node_size[2];
            for (i = 0; i < portals->num_sectors; i++) {
                if (RS_roomTouchesBox(&portals->rooms[i], &low, &high))
                    count++;
            }
        }
    }

    grid->lists = (unsigned short *)RS_memAlloc(count * sizeof(unsigned short), 0);

    unsigned short *node = grid->nodes;
    unsigned short used = 0;

    for (x = 0; x < grid->nodes_per_axis_x; x++) {
        for (z = 0; z < grid->nodes_per_axis_z; z++) {
            unsigned short first = 0xffff;
            Vec3 low;
            Vec3 high;

            low.u.values[0] = grid->minimum[0] + (float)x * grid->node_size[0];
            low.u.values[1] = -1.0e9f;
            low.u.values[2] = grid->minimum[2] + (float)z * grid->node_size[2];
            high.u.values[0] = low.u.values[0] + grid->node_size[0];
            high.u.values[1] = 1.0e9f;
            high.u.values[2] = low.u.values[2] + grid->node_size[2];
            for (i = 0; i < portals->num_sectors; i++) {
                if (RS_roomTouchesBox(&portals->rooms[i], &low, &high)) {
                    if (first == 0xffff)
                        first = used;
                    grid->lists[used++] = i;
                }
            }
            if (used)
                grid->lists[used - 1] |= ROOM_LIST_END;
            *node++ = first;
        }
    }

    grid->nodes_per_unit_x = 1.0f / grid->node_size[0];
    grid->nodes_per_unit_z = 1.0f / grid->node_size[2];
    grid->start_x = grid->minimum[0];
    grid->start_z = grid->minimum[2];
    return grid;
}

// Finds the rooms around a place: those that it is in, or all that a ball touches, and those behind an opening that the ball reaches. Returns how
// many, with PORTAL_TR_ADDITIONALSECTORS if there was no space for all.
int RS_portalsFindRooms(Portals *portals, unsigned short *results, unsigned int max, const Vec3 *center, float radius, int flags)
{
    int count = 0;
    int finds_outside = 0;
    unsigned int i;
    RoomSearch search;
    Vec3 place;

    if (flags & ROOMS_WITH_OUTSIDE)
        finds_outside = 1;

    if (flags & ROOMS_ALL_AROUND) {
        const RoomGrid *grid = portals->data->grid;

        place.u.values[1] = center->u.values[1];

        float step_x = radius * 0.5f;

        if (step_x > grid->node_size[0])
            step_x = grid->node_size[0];

        float step_z = radius * 0.5f;

        if (step_z > grid->node_size[2])
            step_z = grid->node_size[2];

        for (float x = -radius; x <= radius; x += step_x) {
            for (float z = -radius; z <= radius; z += step_z) {
                place.u.values[0] = center->u.values[0] + x;
                place.u.values[2] = center->u.values[2] + z;
                search.RS_start(portals, &place, finds_outside, radius);
                while (RS_roomSearchNext(&search)) {
                    count = RS_roomListAdd(results, max, search.room->index, count);
                    if (count < 0)
                        goto found;
                }
            }
        }
    } else {
        search.RS_start(portals, center, finds_outside, radius);
        while (RS_roomSearchNext(&search)) {
            count = RS_roomListAdd(results, max, search.room->index, count);
            if (count < 0)
                goto found;
        }
    }

    for (i = 0; i < count; i++) {
        Room *room = &portals->rooms[results[i]];

        if (room->portal_index == PORTAL_LT_UNCONNECTED)
            continue;
        for (unsigned int j = room->portal_index; j < room->portal_index + room->num_portals; j++) {
            const Portal *portal = &portals->portals[j];

            if (portal->leads_to == PORTAL_LT_UNCONNECTED)
                continue;

            int next_flags = portals->rooms[portal->leads_to].flags;

            if (next_flags & PORTAL_SF_IS_REFLECTIVE_GEOM)
                continue;
            if ((next_flags & PORTAL_SF_IS_PLACED_OUTSIDE) && !finds_outside)
                continue;

            float distance = RS_dotPlain(portal->normal, *center) - portal->distance;

            if (RS_abs(distance) < radius) {
                const PortalShape *shape = &portals->portal_shapes[portal->based_on];
                place.RS_setAlong(*center, portal->normal, -distance);
                fn_8003E710(&place, portals->inverse_portal_matrices[portal->matrix], room->inverse_matrix, &place);

                float x = place.u.values[0] - shape->sphere.center.u.values[0];
                float y = place.u.values[1] - shape->sphere.center.u.values[1];

                if (x * x + y * y <= shape->sphere.radius * shape->sphere.radius + radius * radius) {
                    count = RS_roomListAdd(results, max, portal->leads_to, count);
                    if (count < 0)
                        goto found;
                }
            }
        }
    }

found:
    if (flags & ROOMS_CENTER_FIRST) {
        unsigned int found_count = count & ~PORTAL_TR_ADDITIONALSECTORS;

        if (found_count > 1) {
            const Room *room = RS_findRoom(portals, center);

            if (room && results[0] != room->index) {
                for (i = 1; i < found_count; i++) {
                    if (results[i] == room->index) {
                        unsigned short other = results[0];

                        results[0] = results[i];
                        results[i] = other;
                        break;
                    }
                }
            }
        }
    }
    return count;
}

// Finds the next room around a place. The list of a square holds all rooms that reach into it, so each one still has to be tested.
int RS_roomSearchNext(RoomSearch *search)
{
    if (search->next != 0xffff) {
        RoomGrid *grid = search->portals->data->grid;
        unsigned short entry;

        do {
            entry = grid->lists[search->next++];
            Room *room = &search->portals->rooms[entry & (ROOM_LIST_END - 1)];
            if (!(room->flags & PORTAL_SF_IS_PLACED_OUTSIDE) || search->finds_outside) {
                if (RS_roomContainsPoint(room, search->place, search->margin)) {
                    search->room = room;
                    if (entry & ROOM_LIST_END)
                        search->next = 0xffff;
                    return 1;
                }
            }
        } while (!(entry & ROOM_LIST_END));
    }
    return 0;
}

// Frees the grid that finds rooms.
void RS_roomGridFree(Portals *portals)
{
    RS_memFree(portals->data->grid->lists);
    RS_memFree(portals->data->grid->nodes);
    RS_memFree(portals->data->grid);
    portals->data->grid = 0;
}

// Finds the first room that a place is in, or 0.
Room *RS_portalsFindRoom(Portals *portals, const Vec3 *place)
{
    return RS_findRoom(portals, place);
}

// Starts to look for the rooms that a place is in.
void RS_roomSearchStart(RoomSearch *search, Portals *portals, const Vec3 *place, int finds_outside, float margin)
{
    search->RS_start(portals, place, finds_outside, margin);
}

// Adds a room to a list if it isn't in there yet. Returns the new count, with PORTAL_TR_ADDITIONALSECTORS if there was no space for it.
int RS_roomListAdd(unsigned short *results, unsigned int max, unsigned short room, unsigned int count)
{
    for (unsigned int i = 0; i < count; i++) {
        if (results[i] == room)
            return count;
    }
    if (count >= max)
        return count | PORTAL_TR_ADDITIONALSECTORS;
    results[count] = room;
    return count + 1;
}

// Whether a room reaches into a box. The reflections of rooms never do.
int RS_roomTouchesBox(const Room *room, const Vec3 *minimum, const Vec3 *maximum)
{
    const RoomBounds *bounds = &room->bounds;

    if (room->flags & PORTAL_SF_IS_REFLECTIVE_GEOM)
        return 0;
    return minimum->u.values[0] <= bounds->box.maximum.u.values[0] && maximum->u.values[0] >= bounds->box.minimum.u.values[0]
        && minimum->u.values[1] <= bounds->box.maximum.u.values[1] && maximum->u.values[1] >= bounds->box.minimum.u.values[1]
        && minimum->u.values[2] <= bounds->box.maximum.u.values[2] && maximum->u.values[2] >= bounds->box.minimum.u.values[2];
}
