#include "asteroids/asteroid_field.h"
#include "globals.h"
#include "graphics/view.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "portals/lightmaps.h"
#include "portals/portals.h"
#include "weapons/laser.h"

// In the file the pointers of Portals are distances from its start. This turns one into an address.
#define ADD_FILE_ADDRESS(field) \
    if (portals->field) { \
        int address = (int)portals->field + (int)portals; \
        portals->field = (typeof(portals->field))address; \
    }

extern "C" {

// Loads the rooms of a level from its file, if it has any: finds the addresses of all parts, makes the models of the rooms and works out how large
// the rooms are, and makes the floors' openings to the reflections, the grid, lightmaps, effects and projectors.
void RS_portalsLoad(int flags, int effect_kind, int light_set, int lightmap_block_count)
{
    Portals *portals = (Portals *)RS_packagesFindFile("portals", 0);
    int i;
    unsigned int j;
    PortalShape *shape;

    if (!portals) {
        current_portals = 0;
        return;
    }
    current_portals = portals;

    ADD_FILE_ADDRESS(points)
    ADD_FILE_ADDRESS(point_indices)
    ADD_FILE_ADDRESS(portal_shapes)
    ADD_FILE_ADDRESS(models)
    ADD_FILE_ADDRESS(portals)
    ADD_FILE_ADDRESS(rooms)
    ADD_FILE_ADDRESS(portal_matrices)
    ADD_FILE_ADDRESS(inverse_portal_matrices)
    ADD_FILE_ADDRESS(lightmap_occlusions)
    ADD_FILE_ADDRESS(lightmap_blurs)
    ADD_FILE_ADDRESS(lightmap_outsides)
    ADD_FILE_ADDRESS(reachable_rooms)

    PortalsData *data = (PortalsData *)RS_memAlloc(sizeof(PortalsData), 256);

    portals->data = data;
    data->scale = flags & PORTALS_IS_LARGER ? 1.0015f : 1.0f;
    data->fade_distance = 10.0f;
    data->mirror_height = 1.1e9f;
    if (current_game->has_no_landscape)
        data->fade_distance *= 5.0f;
    if (current_game->player_count == 2)
        data->fade_distance *= 0.4f;

    for (j = 0; j < 2; j++) {
        data->visible[j] = 0;
        data->visible_rooms[j] = 0;
        data->reachable_rooms[j] = 0;
    }
    for (j = 0; j < RS_viewGetCount(); j++) {
        data->visible[j] = (VisibleRoom *)RS_memAlloc(256 * sizeof(VisibleRoom), 0);
        data->visible_rooms[j] = (unsigned char *)RS_memAlloc(RS_getRoomSetSize(portals->num_sectors), 0);
        data->reachable_rooms[j] = (unsigned char *)RS_memAlloc(RS_getRoomSetSize(portals->num_sectors), 0);
    }

    for (i = 0; i < portals->num_sectors; i++) {
        if (portals->rooms[i].flags & PORTAL_SF_IS_PLACED_OUTSIDE)
            data->outside_room_count++;
    }
    if (data->outside_room_count) {
        unsigned short *number = (unsigned short *)RS_memAlloc(data->outside_room_count * sizeof(unsigned short), 0);

        data->outside_rooms = number;
        for (i = 0; i < portals->num_sectors; i++) {
            if (portals->rooms[i].flags & PORTAL_SF_IS_PLACED_OUTSIDE)
                *number++ = i;
        }
    }

    for (i = 0; i < portals->num_portal_shapes; i++) {
        shape = &portals->portal_shapes[i];

        shape->points = &portals->point_indices[(int)shape->points];
    }

    for (i = 0; i < portals->num_sector_shapes; i++) {
        PropModel *model = &portals->models[i];

        model->model = RS_modelInstanceCreate(model->name, 0, 1, 0);
        if (flags & PORTALS_UNK_800)
            RS_modelInstanceSetFlags(model->model, 2048);

        MaterialList *materials = RS_modelInstanceGetMaterials(model->model);

        for (j = 0; j < materials->count; j++) {
            Material *material = &materials->materials[j];

            if (RS_stringCompareNoCase(material->name, "mirrorstop") == 0) {
                model->flags |= PROP_HAS_GLOW;
                model->glow = material;
                material->color.a = 0;
                break;
            }
            if (RS_stringCompareNoCase(material->name, "gasshield") == 0) {
                RS_materialUnlinkTexture(materials, material, 0);
                model->glow = material;
                model->flags |= PROP_HAS_GAS_SHIELD;
                break;
            }
            if (RS_stringCompareNoCase(material->name, "gassphere") == 0) {
                RS_materialUnlinkTexture(materials, material, 0);
                model->glow = material;
                model->flags |= PROP_HAS_GAS_SPHERE;
                break;
            }
        }
    }

    for (i = 0; i < portals->num_sectors; i++) {
        Room *room = &portals->rooms[i];

        RS_roomCalcBounds(portals, room);
        if (room->flags & PORTAL_SF_IS_REFLECTIVE_GEOM) {
            // It lies as far below its floor as the room itself is above it.
            room->matrix[1][3] -= (room->matrix[1][3] - room->bounds.floor_height) * 2.0f;
            room->matrix[1][1] = -room->matrix[1][1];
            RS_roomCalcBounds(portals, room);
            portals->data->has_mirrors = 1;
        }
    }

    for (i = 0; i < portals->num_portals; i++) {
        Portal *portal = &portals->portals[i];

        if (portal->flags & PORTAL_PF_LEADS_TO_FLOOR_REFLECTION) {
            Room *room = &portals->rooms[portal->host_sector];
            Vec3 floor;

            shape = &portals->portal_shapes[portal->based_on];

            RS_roomGetFloorCorners(&portals->points[shape->points[0]], portals, room);
            floor.RS_set(0.0f, room->bounds.floor_height, 0.0f);
            PSMTXMultVec(&floor, room->inverse_matrix, &floor);

            Matrix34 *matrix = &portals->portal_matrices[portal->matrix];

            (*matrix)[1][3] = floor.u.values[1];
            RS_mtxInverse(portals->inverse_portal_matrices[portal->matrix], *matrix);
            RS_portalCalcPlane(portals, portal);
            portal->flags ^= PORTAL_PF_LEADS_TO_FLOOR_REFLECTION;
        }
    }

    portals->data->grid = RS_roomGridCreate(portals);
    RS_collideAddTest(RS_portalsRayTest, RS_portalsSweepTest);
    RS_shadingRegisterShadowCallback(shading_state, RS_portalProjectedShadowsAdd);
    if (RS_lightmapsCountRooms(portals, flags))
        data->lightmaps = new PortalLightmaps(portals, flags, lightmap_block_count);
    else
        flags &= ~PORTALS_HAS_LIGHTMAPS;
    if (flags & PORTALS_HAS_PATH)
        data->room_path = RS_portalWorldTraceStartup(portals, portals->rooms);
    data->flags = flags;
    data->effects = RS_portalFxCreate(portals, flags, effect_kind);
    data->projectors = RS_portalProjectorsStartup(portals);
    data->light_set = light_set;
    portals->is_enabled = 1;
}

// Frees the rooms of a level and everything that belongs to them.
void RS_portalsFree()
{
    Portals *portals = current_portals;

    if (!portals)
        return;

    PortalsData *data = portals->data;
    unsigned int i;

    RS_portalFxFree(data->effects);
    if (data->room_path)
        RS_portalWorldTraceShutdown(data->room_path);
    RS_portalProjectorsShutdown(data->projectors);
    delete data->lightmaps;
    RS_shadingUnRegisterShadowCallback(shading_state, RS_portalProjectedShadowsAdd);
    RS_collideRemoveTest(RS_portalsRayTest, RS_portalsSweepTest);
    RS_roomGridFree(portals);
    for (i = 0; i < portals->num_sector_shapes; i++)
        RS_modelInstanceRemove(portals->models[i].model);
    for (i = 0; i < 2; i++) {
        if (data->visible[i])
            RS_memFree(data->visible[i]);
        if (data->visible_rooms[i])
            RS_memFree(data->visible_rooms[i]);
        if (data->reachable_rooms[i])
            RS_memFree(data->reachable_rooms[i]);
    }
    RS_memFree(data->outside_rooms);
    RS_memFree(data);
    current_portals = 0;
}

// Runs the effects, projectors and lightmaps of the rooms for one frame.
void RS_portalsUpdate(float seconds)
{
    Portals *portals = current_portals;

    if (portals) {
        RS_portalFxUpdate(portals, portals->data->effects, seconds);
        if (portals->data->projectors)
            portals->data->projectors->RS_update(seconds);
        if (portals->data->lightmaps)
            RS_lightmapsUpdate(portals->data->lightmaps, seconds);
    }
}

// Passes the effects of the rooms on, if the level has rooms.
void RS_portalsAddFlashLights()
{
    if (current_portals)
        RS_portalFxAddLights(current_portals, current_portals->data->effects);
}

// Turns the rooms on or off: without them nothing is hidden and none is drawn.
void RS_portalsSetEnabled(int is_on)
{
    if (current_portals)
        current_portals->is_enabled = is_on;
}

}
