#include "collision/model_ray.h"
#include "collision/portal_ray.h"
#include "effects/impact.h"
#include "portals/portals.h"

#define NO_HIT_DISTANCE 1e37f // GroundHit::distance as long as nothing is hit

// Whether a line hits one of the rooms. It begins with the rooms that the start is in, and goes on from room to room through the openings between them, but not
// into the upside down copies that are seen in the floors. Then it looks at these rooms, the nearest one first.
int RS_rayHitsRooms(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, int flags)
{
    Portals *portals = current_portals;
    int i;
    int j;
    Room *room;
    float distance;
    RoomSearch search;
    int count = 0;

    RS_roomSearchStart(&search, portals, start, 1, 0.1f);
    while (RS_roomSearchNext(&search))
        count = RS_rayAddRoom(search.room->index, count, 0.0f);

    for (i = 0; i < count; i++) {
        room = &portals->rooms[ray_rooms[i]];

        if (room->portal_index == PORTAL_LT_UNCONNECTED)
            continue;
        for (j = room->portal_index; j < room->portal_index + room->num_portals; j++) {
            const Portal *portal = &portals->portals[j];

            if (portal->leads_to == PORTAL_LT_UNCONNECTED || portals->rooms[portal->leads_to].flags & PORTAL_SF_IS_REFLECTIVE_GEOM)
                continue;

            float cosine = portal->normal.RS_dot(*direction);

            if (cosine < 0.0f) {
                distance = (RS_dotPlain(portal->normal, *start) - portal->distance) / -cosine;

                if (distance >= 0.0f && distance <= length) {
                    Vec3 place;
                    Vec3 portal_place;

                    place.RS_setAlong(*start, *direction, distance);
                    fn_8003E710(&portal_place, portals->inverse_portal_matrices[portal->matrix], room->inverse_matrix, &place);
                    if (RS_portalContainsPoint(portals, portal, &portal_place))
                        count = RS_rayAddRoom(portal->leads_to, count, distance);
                }
            }
        }
    }
    // The nearest room first.
    for (i = 0; i < count; i++) {
        for (j = i + 1; j < count; j++) {
            if (ray_room_distances[i] > ray_room_distances[j]) {
                distance = ray_room_distances[i];
                unsigned short number = ray_rooms[i];

                ray_rooms[i] = ray_rooms[j];
                ray_room_distances[i] = ray_room_distances[j];
                ray_rooms[j] = number;
                ray_room_distances[j] = distance;
            }
        }
    }

    float full_length = length;

    for (i = 0; i < count; i++) {
        room = &portals->rooms[ray_rooms[i]];
        PropModel *model = &portals->models[room->model];

        if (ray_room_distances[i] >= hit->distance) // all other rooms begin behind the hit
            return 1;

        Vec3 room_start;
        Vec3 room_direction;
        GroundHit found;

        fn_8003E978(&room_start, &room_direction, room->inverse_matrix, start, direction);

        int first = RS_hitListMark(hit);
        int is_hit = RS_rayHitsMiniInstance(&found, &room_start, &room_direction, length, (const MiniInstance *)model->model, flags);
        int new_count = RS_hitListCountSinceMark(hit);

        if (!is_hit)
            continue;

        found.hit_id = (int)room;
        found.room_model = (int)model;
        for (int k = 0; k < new_count; k++) {
            GroundHit *other = RS_hitListGet(hit, first + k);

            fn_8003E978(&other->position, &other->normal, room->matrix, &other->position, &other->normal);
            other->object_handle = hit_source.landscape_handle;
            other->kind = HIT_KIND_ROOM;
            other->position_2 = other->position;
            other->normal_2 = other->normal;
            other->hit_id = (int)room;
            other->room_model = (int)model;
        }
        if (found.distance < hit->distance) {
            *hit = found;
            fn_8003E978(&hit->position, &hit->normal, room->matrix, &found.position, &found.normal);
            if (full_length != length)
                hit->fraction *= length / full_length;
            if (new_count == 0)
                length = found.distance;
        }
    }
    return hit->distance < NO_HIT_DISTANCE;
}

// Whether something with a radius that moves along a line hits one of the rooms: RS_rayHitsRooms for that.
int RS_sweepHitsRooms(GroundHit *hit, const Vec3 *start, const Vec3 *direction, float length, float radius, int flags)
{
    Portals *portals = current_portals;
    int i;
    int j;
    Room *room;
    int count = RS_portalsFindRooms(portals, ray_rooms, MAX_RAY_ROOMS, start, radius, ROOMS_WITH_OUTSIDE);

    if (count == 0)
        return 0;
    count &= ~PORTAL_TR_ADDITIONALSECTORS; // those that there was no space for don't count
    for (i = 0; i < count; i++)
        ray_room_distances[i] = 0.0f;

    for (i = 0; i < count; i++) {
        room = &portals->rooms[ray_rooms[i]];

        if (room->portal_index == PORTAL_LT_UNCONNECTED)
            continue;
        for (j = room->portal_index; j < room->portal_index + room->num_portals; j++) {
            const Portal *portal = &portals->portals[j];

            if (portal->leads_to == PORTAL_LT_UNCONNECTED || portals->rooms[portal->leads_to].flags & PORTAL_SF_IS_REFLECTIVE_GEOM)
                continue;

            float cosine = portal->normal.RS_dot(*direction);

            if (cosine < 0.0f) {
                Vec3 portal_place;
                GroundHit plane_hit;

                if (RS_sweepHitsPlane(&plane_hit, start, direction, length, radius, cosine, &portal->point, &portal->normal)) {
                    fn_8003E710(&portal_place, portals->inverse_portal_matrices[portal->matrix], room->inverse_matrix, &plane_hit.position);
                    if (RS_portalContainsPoint(portals, portal, &portal_place))
                        count = RS_rayAddRoom(portal->leads_to, count, plane_hit.distance);
                }
            }
        }
    }
    // The nearest room first.
    for (i = 0; i < count; i++) {
        for (j = i + 1; j < count; j++) {
            if (ray_room_distances[i] > ray_room_distances[j]) {
                float distance = ray_room_distances[i];
                unsigned short number = ray_rooms[i];

                ray_rooms[i] = ray_rooms[j];
                ray_room_distances[i] = ray_room_distances[j];
                ray_rooms[j] = number;
                ray_room_distances[j] = distance;
            }
        }
    }

    float full_length = length;

    for (i = 0; i < count; i++) {
        room = &portals->rooms[ray_rooms[i]];
        PropModel *model = &portals->models[room->model];

        if (ray_room_distances[i] >= hit->distance)
            return 1;

        Vec3 room_start;
        Vec3 room_direction;
        GroundHit found;

        fn_8003E978(&room_start, &room_direction, room->inverse_matrix, start, direction);

        int first = RS_hitListMark(hit);
        int is_hit = RS_sweepHitsMiniInstance(&found, &room_start, &room_direction, length, radius, (const MiniInstance *)model->model, flags);
        int new_count = RS_hitListCountSinceMark(hit);

        if (!is_hit)
            continue;

        found.hit_id = (int)room;
        found.room_model = (int)model;
        for (int k = 0; k < new_count; k++) {
            GroundHit *other = RS_hitListGet(hit, first + k);

            fn_8003E978(&other->position, &other->normal, room->matrix, &other->position, &other->normal);
            fn_8003E978(&other->position_2, &other->normal_2, room->matrix, &other->position_2, &other->normal_2);
            other->object_handle = hit_source.landscape_handle;
            other->kind = HIT_KIND_ROOM;
            other->normal_2 = other->normal; // BUG: this overwrites the one that was turned to the level just now
            other->hit_id = (int)room;
            other->room_model = (int)model;
        }
        if (found.distance < hit->distance) {
            *hit = found;
            fn_8003E978(&hit->position, &hit->normal, room->matrix, &found.position, &found.normal);
            fn_8003E978(&hit->position_2, &hit->normal_2, room->matrix, &found.position_2, &found.normal_2);
            if (full_length != length)
                hit->fraction *= length / full_length;
            if (new_count == 0)
                length = found.distance;
        }
    }
    return hit->distance < NO_HIT_DISTANCE;
}

// Whether a place on the plane of an opening between two rooms is in it. It counts how often a line from there to the side crosses the edges of the shape, as
// RS_pointInPolygon does. place: in the space of the opening.
int RS_portalContainsPoint(const Portals *portals, const Portal *portal, const Vec3 *place)
{
    const PortalShape *shape = &portals->portal_shapes[portal->based_on];
    int count = 0;
    const unsigned short *points = shape->points;
    int last_up = -1; // whether the last edge that the line met goes up; -1: there was none yet
    int left = shape->num_points;
    int point = *points++;
    int first = point;
    int next;

    for (; left; point = next) {
        left--;
        next = left > 0 ? *points++ : first;

        Vec2 way; // of the edge. In these two the height comes first
        Vec2 offset; // from its start to the place

        way.values[0] = offset.values[0] = -portals->points[point].values[1];

        float to_y = -portals->points[next].values[1];

        way.values[0] -= to_y;

        float from_y = -portals->points[point].values[1] + place->u.values[1];

        to_y += place->u.values[1];
        if (from_y == 0.0f && to_y == 0.0f)
            continue;
        way.values[1] = offset.values[1] = -portals->points[point].values[0];
        offset.values[0] += place->u.values[1];
        way.values[1] += portals->points[next].values[0];
        offset.values[1] += place->u.values[0];

        float cross = offset.values[0] * way.values[1] - offset.values[1] * way.values[0];
        int is_negative = cross < 0.0f;

        if (way.values[0] == 0.0f)
            continue;

        int is_up = way.values[0] > 0.0f;

        if (last_up >= 0 && last_up == is_up)
            continue;

        // Only an edge with one end above the place and one below counts, or one that starts or ends just as high.
        int is_from_above = from_y < 0.0f;
        int is_to_above = to_y < 0.0f;

        if (from_y != 0.0f && to_y != 0.0f && !((is_from_above != 0) ^ (is_to_above != 0)))
            continue;
        last_up = is_up;
        // The edge is crossed if the place and the far end of its line, 10,000 to the side, are on different sides of it.
        if (cross != 0.0f) {
            int is_end_negative = cross - way.values[0] * 10000.0f < 0.0f;

            if ((is_negative != 0) ^ (is_end_negative != 0))
                count++;
        } else {
            count += is_up;
        }
    }
    return count & 1;
}

// Whether a line hits a room of a level that is put together from rooms; for the search for hits. The rooms count with the same flag as the trees.
int RS_portalsRayTest(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit)
{
    if (!(flags & RAY_TREES))
        return 0;
    hit->distance = NO_HIT_DISTANCE;
    if (!RS_rayHitsRooms(hit, start, direction, length, flags))
        return 0;
    hit->object_handle = hit_source.landscape_handle;
    hit->kind = HIT_KIND_ROOM;
    hit->position_2 = hit->position;
    hit->normal_2 = hit->normal;
    return 1;
}

// The same for something with a radius that moves along the line.
int RS_portalsSweepTest(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit)
{
    if (!(flags & RAY_TREES))
        return 0;
    hit->distance = NO_HIT_DISTANCE;
    if (!RS_sweepHitsRooms(hit, start, direction, length, radius, flags))
        return 0;
    hit->object_handle = hit_source.landscape_handle;
    hit->kind = HIT_KIND_ROOM;
    hit->part_volume = hit->object_volume; // which is 0 for a room
    return 1;
}

// Adds a room to the ones that the search along a line goes through, if it is not there yet and there is space for it. Returns how many there are.
int RS_rayAddRoom(unsigned short room, unsigned short count, float distance)
{
    if (count < MAX_RAY_ROOMS) {
        for (unsigned int i = 0; i < count; i++) {
            if (ray_rooms[i] == room)
                return count;
        }
        ray_room_distances[count] = distance;
        ray_rooms[count++] = room;
    }
    return count;
}

// Says which model of a room was hit, and where the room is. Returns 0 if it was something else.
int RS_hitGetRoomModel(HitNode *result, const GroundHit *hit)
{
    if (hit->kind != HIT_KIND_ROOM)
        return 0;

    const PropModel *model = (const PropModel *)hit->room_model;
    Room *room = (Room *)hit->hit_id;

    result->model = model->model;
    result->flags = model->flags;
    RS_keepMatrix(result->matrix, room->matrix);
    RS_keepMatrix(result->inverse_matrix, room->inverse_matrix);
    result->name = model->name;
    return 1;
}
