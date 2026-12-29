#include "graphics/view.h"
#include "graphics_library.h"
#include "levels/level.h"
#include "objects/object_table.h"
#include "portals/portals.h"
#include "shading/tev.h"
#include "weapons/laser.h"

extern "C" {

// Finds the rooms that a view sees and which part of the picture each can be in. It starts with the room that the camera is in and goes on through
// every opening that is in the picture, with a window that gets smaller each time. Returns whether what is outside is seen.
int RS_portalRenderCull(Portals *portals, int view)
{
    ViewCamera *camera = RS_viewGet(view)->camera;
    PortalsData *data = portals->data;
    int starts_outside;
    int sees_outside;

    data->sees_mirror = 0;
    data->visible_count[view] = 0;

    unsigned char *visible_rooms = data->visible_rooms[view];
    unsigned char *reachable_rooms = data->reachable_rooms[view];

    RS_memClear(visible_rooms, RS_getRoomSetSize(portals->num_sectors));

    int count = RS_portalsFindCameraRooms(portals, camera, rooms_to_visit, 250, &starts_outside, reachable_rooms);

    if (count == 0)
        return 1;

    data->mirror_height = -1.0e9f;

    VisibleRoom *visible = data->visible[view];

    RS_memClear(room_waiting_places, portals->num_sectors);

    int visible_count = 0;

    sees_outside = 0;
    VisibleRoom *entry;
    PortalWindow window;

    // UNUSED: set again before it is read.
    window.left = window.bottom = -1.0f;
    window.right = window.top = 1.0f;

    do {
        count--;

        entry = &rooms_to_visit[count];
        Room *room = entry->room;
        int is_start = 1;

        window = entry->window;
        if (!entry->is_start)
            is_start = 0;

        unsigned int number = room->index;

        room_waiting_places[number] = 0;
        if (window.left >= window.right || window.bottom >= window.top)
            continue;

        if (visible_rooms[number >> 3] >> (number & 7) & 1) {
            if (!visible[room_visible_places[number]].window.RS_include(window))
                continue;
            window.RS_include(visible[room_visible_places[number]].window);
        } else {
            entry = &visible[visible_count];
            entry->room = room;
            entry->window = window;
            entry->distance = RS_vec3Distance(&room->bounds.sphere.center, &camera->position) - room->bounds.sphere.radius;
            entry->is_start = is_start;
            room_visible_places[number] = visible_count++;
            visible_rooms[number >> 3] |= 1 << (number & 7);
            if (room->flags & PORTAL_SF_IS_REFLECTIVE_GEOM) {
                if (portals->rooms[room->mirror_copy].bounds.floor_height > data->mirror_height)
                    data->mirror_height = portals->rooms[room->mirror_copy].bounds.floor_height;
                data->sees_mirror = 1;
            }
            if (room->flags & PORTAL_SF_SHOWS_OUTSIDE)
                sees_outside = 1;
        }

        if (room->portal_index == PORTAL_LT_UNCONNECTED)
            continue;
        for (unsigned int i = 0; i < room->num_portals; i++) {
            const Portal *portal = &portals->portals[room->portal_index + i];

            if (portal->flags & PORTAL_PF_IS_CLOSED)
                continue;
            if (portal->leads_to != PORTAL_LT_UNCONNECTED && !(portal->flags & PORTAL_PF_UNK_2)
                && !(reachable_rooms[portal->leads_to >> 3] >> (portal->leads_to & 7) & 1))
                continue;

            entry = &rooms_to_visit[count];

            PortalWindow *next_window = &entry->window;

            if (!RS_portalGetWindow(next_window, portals, camera, portal, room, is_start, 0))
                continue;
            if (portal->flags & PORTAL_PF_LEADS_TO_OUTSIDE) {
                sees_outside = 1;
                continue;
            }

            unsigned int leads_to = portal->leads_to;

            if (leads_to == PORTAL_LT_UNCONNECTED)
                continue;
            if (next_window->right < window.left || next_window->top < window.bottom || next_window->left > window.right
                || next_window->bottom > window.top)
                continue;
            next_window->RS_clip(window);

            int place = room_waiting_places[leads_to];

            if (place) {
                VisibleRoom *other = &rooms_to_visit[place - 1];

                other->window.RS_include(*next_window);
            } else {
                Room *next_room = &portals->rooms[leads_to];
                float range = camera->far_distance - next_room->bounds.sphere.radius;

                if (range > 0.0f && RS_vec3DistanceSquared(&next_room->bounds.sphere.center, &camera->position) < range * range) {
                    entry->room = next_room;
                    entry->is_start = 0;
                    room_waiting_places[leads_to] = ++count;
                }
            }
        }
    } while (count);

    if (sees_outside && !starts_outside)
        visible_count = RS_portalsAddOutsideRooms(portals, camera, data->visible[view], visible_count, 256, 0);
    data->visible_count[view] = visible_count;
    return sees_outside;
}

// Draws the rooms that a view sees, the nearest ones first, and what belongs to them.
void RS_portalsDrawRooms(int view)
{
    Portals *portals = current_portals;

    if (!portals || !portals->is_enabled)
        return;

    PortalsData *data = portals->data;
    VisibleRoom *visible = data->visible[view];
    int i;

    for (i = 0; i < data->visible_count[view]; i++) {
        for (int j = i + 1; j < data->visible_count[view]; j++) {
            if (visible[i].distance > visible[j].distance) {
                VisibleRoom other = visible[i];
                visible[i] = visible[j];
                visible[j] = other;
            }
        }
    }

    if (data->light_set != 1)
        RS_lightSetUse(data->light_set);
    for (i = 0; i < data->visible_count[view]; i++)
        RS_roomDraw(portals, visible[i].room, visible[i].distance, 0);
    if (data->light_set != 1)
        RS_lightSetUse(1);

    if (data->sees_mirror)
        RS_objectDrawAllOfType(GRP_FX_MIRROR_GEOMETRY, 8);
    RS_portalFxDraw(portals, portals->data->effects, view);
}

// Draws the floors that reflect only into the depth buffer, so that the upside down rooms below them are covered from then on.
void RS_portalsDrawMirrorDepth(int view)
{
    Portals *portals = current_portals;

    if (!portals || !portals->is_enabled || !portals->data->sees_mirror)
        return;

    Material material;

    RS_memClear(&material, sizeof(material));
    material.kind = 1;
    material.flags = 3;
    material.color.a = 255;

    Viewport *viewport = current_view->viewport;

    RS_viewportSetWritesColor(viewport, 0);
    RS_materialPrepareDraw(0);
    RS_materialSetupDraw(&material, &render_state->white, 0, 0, 8191, 0, 0.0f, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(current_view->camera->view_matrix[0], 0);

    for (int i = 0; i < portals->data->visible_count[view]; i++) {
        const Room *room = portals->data->visible[view][i].room;

        const PropModel *model = &portals->models[room->model];

        if (model->flags & PROP_IS_MIRROR) {
            const RoomBounds *bounds = &room->bounds;

            GXBegin(0x80, 0, 4);
            RS_writePosition(bounds->box.minimum.u.values[0], bounds->floor_height, bounds->box.minimum.u.values[2]);
            RS_writePosition(bounds->box.maximum.u.values[0], bounds->floor_height, bounds->box.minimum.u.values[2]);
            RS_writePosition(bounds->box.maximum.u.values[0], bounds->floor_height, bounds->box.maximum.u.values[2]);
            RS_writePosition(bounds->box.minimum.u.values[0], bounds->floor_height, bounds->box.maximum.u.values[2]);
        }
    }
    RS_viewportSetWritesColor(viewport, 1);
}

// Draws the round shadows on the floors of the rooms, if there are any.
void RS_portalsDrawShadows(int view)
{
    Portals *portals = current_portals;

    if (portals && portals->is_enabled && portals->data->num_shadows)
        RS_portalProjectedShadowsDraw(portals, view);
}

// Finds the rooms that a camera is in, where the search for the visible ones starts, and all that could be seen from them. If it is in none,
// it starts with the rooms that stand outside.
int RS_portalsFindCameraRooms(Portals *portals, const ViewCamera *camera, VisibleRoom *result, int max, int *is_outside,
                              unsigned char *reachable_rooms)
{
    int size = RS_getRoomSetSize(portals->num_sectors);
    int count = 0;
    RoomSearch search;

    RS_memClear(reachable_rooms, size);
    RS_roomSearchStart(&search, portals, &camera->position, 0, 0.0f);
    while (RS_roomSearchNext(&search)) {
        VisibleRoom *visible = &result[count];

        visible->room = search.room;
        visible->RS_setWholeWindow();
        visible->is_start = 1;
        RS_addReachableRooms(portals, reachable_rooms, search.room, size);
        room_waiting_places[visible->room->index] = ++count;
    }
    *is_outside = 0;
    if (count == 0) {
        count = RS_portalsAddOutsideRooms(portals, camera, result, 0, 250, reachable_rooms);
        if (count)
            *is_outside = 1;
    }
    return count;
}

// Adds all rooms that stand outside and that a camera sees to a list, and returns the new count. With reachable_rooms the search goes on from
// them; without it they are only drawn.
int RS_portalsAddOutsideRooms(Portals *portals, const ViewCamera *camera, VisibleRoom *result, int count, int max, unsigned char *reachable_rooms)
{
    PortalsData *data = portals->data;
    int size = RS_getRoomSetSize(portals->num_sectors);

    if (data->outside_room_count) {
        const unsigned short *number = data->outside_rooms;

        for (unsigned int i = 0; i < portals->data->outside_room_count; i++) {
            Room *room = &portals->rooms[*number++];
            const Sphere *sphere = &room->bounds.sphere;

            if (RS_sphereInView(&sphere->center, sphere->radius, &camera->planes)) {
                VisibleRoom *visible = &result[count];

                visible->room = room;
                visible->is_start = 1;
                visible->RS_setWholeWindow();
                room_waiting_places[room->index] = ++count;
                if (reachable_rooms)
                    RS_addReachableRooms(portals, reachable_rooms, room, size);
                else
                    visible->distance = RS_vec3Distance(&sphere->center, &camera->position) - room->bounds.sphere.radius;
            }
        }
    }
    return count;
}

// Whether a view could see a room from where it is, or one of the rooms next to it.
int RS_portalsCanViewReachRoom(Portals *portals, int number, int view)
{
    if (RS_isRoomReachable(number, view))
        return 1;

    const Room *room = &portals->rooms[number];

    for (unsigned int i = 0; i < room->num_portals; i++) {
        const Portal *portal = &portals->portals[room->portal_index + i];

        if (portal->leads_to != PORTAL_LT_UNCONNECTED && RS_isRoomReachable(portal->leads_to, view))
            return 1;
    }
    return 0;
}

// Whether a view sees a room, or one that is behind a closed opening of it.
int RS_portalsIsRoomDoorVisible(Portals *portals, int number, int view)
{
    if (RS_isRoomVisible(number, view))
        return 1;

    const Room *room = &portals->rooms[number];

    for (unsigned int i = 0; i < room->num_portals; i++) {
        const Portal *portal = &portals->portals[room->portal_index + i];

        if (portal->leads_to != PORTAL_LT_UNCONNECTED && (portal->flags & PORTAL_PF_IS_CLOSED) && RS_isRoomVisible(portal->leads_to, view))
            return 1;
    }
    return 0;
}

}
