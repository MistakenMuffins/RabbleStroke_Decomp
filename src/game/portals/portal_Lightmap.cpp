#include "graphics_library.h"
#include "level_data/level_data.h"
#include "level_data/level_objects.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "portals/lightmaps.h"
#include "shading/tev.h"
#include "weapons/laser.h"

// Makes the lightmaps for the rooms of a level. block_count: how much memory they get, in units of 1024 bytes.
PortalLightmaps::PortalLightmaps(Portals *new_portals, int flags, unsigned short block_count)
{
    unsigned int i;

    RS_memClear(this, sizeof(*this));
    portals = new_portals;
    viewport = new Viewport;
    material.kind = 1;
    material.flags = 0x2020002;
    material.color.r = 255;
    material.color.g = 255;
    material.color.b = 255;
    material.color.a = 255;
    strip_pixels = RS_memAlloc(GXGetTexBufferSize(64, 32, 1, 0, 0), 14);
    fn_7F63999C(&strip_texture, strip_pixels, 64, 32, 1, 1, 1, 0);
    top_down_shadow_pixels = RS_memAlloc(GXGetTexBufferSize(128, 128, 1, 0, 0), 14);
    fn_7F63999C(&top_down_shadow, top_down_shadow_pixels, 128, 128, 1, 0, 0, 0);
    for (i = 0; i <= LIGHTMAP_CIRCLE_PARTS; i++)
        circle[i].z = fn_8003DD68(&circle[i].x, (float)i * 2.0f * 0.196349546f);
    RS_lightmapsCreateShadows(this);

    int size = block_count;
    int map_count = RS_lightmapsCountRooms(new_portals, flags);
    int number = 0;

    numbers = (unsigned short *)RS_memAlloc(new_portals->num_sectors * sizeof(unsigned short), 256);
    maps = (RoomLightmap **)RS_memAlloc(map_count * sizeof(RoomLightmap *), 256);
    for (i = 0; i < new_portals->num_sectors; i++) {
        const Room *room = &new_portals->rooms[i];

        if (!(room->flags & PORTAL_SF_NO_LIGHTMAP)) {
            maps[number] = new RoomLightmap(new_portals, this, room);
            number++;
            numbers[i] = number;
        }
    }
    count = map_count;
    textures = new LightmapTextures(maps, numbers, map_count, size);
    RS_lightmapsFindNeighbours(this, new_portals);
}

// Finds the openings that let light through from one lightmap to another: those between two rooms that have one, and only upright ones.
void RS_lightmapsFindNeighbours(PortalLightmaps *lightmaps, Portals *portals)
{
    for (unsigned int i = 0; i < portals->num_sectors; i++) {
        if (lightmaps->numbers[i]) {
            const Room *room = &portals->rooms[i];

            for (unsigned int j = 0; j < room->num_portals; j++) {
                Portal *portal = &portals->portals[room->portal_index + j];

                if (!(portal->flags & (PORTAL_PF_UNK_2 | PORTAL_PF_LEADS_TO_OUTSIDE)) && lightmaps->numbers[portal->leads_to]
                    && RS_abs(y_vector.RS_dot(portal->normal)) < 0.1f)
                    portal->flags |= PORTAL_PF_LETS_LIGHT_THROUGH;
            }
        }
    }
}

// Works out where a room lies on the lightmap of another one, in its pixels.
void RS_lightmapsGetRoomArea(PortalLightmaps *lightmaps, const Room *mapped, const Room *room, int *x, int *y, int *width, int *height)
{
    const TextureObject *texture = &lightmaps->maps[lightmaps->numbers[mapped->index] - 1]->texture;
    Vec3 mapped_center;
    Vec3 center;
    Vec3 way;
    Vec3 size;

    mapped_center.RS_setScaledSum(mapped->bounds.box.maximum, mapped->bounds.box.minimum, 0.5f);
    center.RS_setScaledSum(room->bounds.box.maximum, room->bounds.box.minimum, 0.5f);
    way.RS_setDifference(center, mapped_center);
    size.RS_setDifference(mapped->bounds.box.maximum, mapped->bounds.box.minimum);

    float x_scale = fn_7F639E64(texture) / size.u.values[0];
    float y_scale = fn_7F639E74(texture) / size.u.values[2];

    *x = (int)(way.u.values[0] * x_scale + (way.u.values[0] < 0.0f ? -0.5f : 0.5f));
    *y = (int)(way.u.values[2] * y_scale + (way.u.values[2] < 0.0f ? -0.5f : 0.5f));
    size.RS_setDifference(room->bounds.box.maximum, room->bounds.box.minimum);
    *width = (int)(size.u.values[0] * x_scale + 0.5f);
    *height = (int)(size.u.values[2] * y_scale + 0.5f);
}

// Draws a soft round shadow of size 1: dark up to core, then fading to nothing.
void RS_lightmapsDrawSoftCircle(PortalLightmaps *lightmaps, float core)
{
    for (unsigned int i = 0; i < LIGHTMAP_CIRCLE_PARTS; i++) {
        GXBegin(152, 0, 5);
        RS_writePosition(0.0f, 0.0f, 0.0f);
        RS_writeColor(0, 0, 0, 255);
        RS_writePosition(lightmaps->circle[i].x * core, 0.0f, lightmaps->circle[i].z * core);
        RS_writeColor(0, 0, 0, 255);
        RS_writePosition(lightmaps->circle[i + 1].x * core, 0.0f, lightmaps->circle[i + 1].z * core);
        RS_writeColor(0, 0, 0, 255);
        RS_writePosition(lightmaps->circle[i].x, 0.0f, lightmaps->circle[i].z);
        RS_writeColor(0, 0, 0, 0);
        RS_writePosition(lightmaps->circle[i + 1].x, 0.0f, lightmaps->circle[i + 1].z);
        RS_writeColor(0, 0, 0, 0);
    }
}

// Finds the things in the level data that throw soft shadows into the lightmaps, and works out how large and how turned those are.
void RS_lightmapsCreateShadows(PortalLightmaps *lightmaps)
{
    unsigned int i;
    unsigned int count = 0;
    L3DfloorShadowPart *part;

    for (i = 0; i < level_data.table->model_object_count; i++) {
        part = level_data.table->model_objects[i]->RS_getFloorShadowPart();

        if (part && part->number == 0 && part->kind != 2)
            count++;
    }
    lightmaps->shadow_count = count;
    if (count) {
        LightmapShadow *shadow = (LightmapShadow *)RS_memAlloc(count * sizeof(LightmapShadow), 256);

        count = 0;
        lightmaps->shadows = shadow;
        for (i = 0; i < level_data.table->model_object_count; i++) {
            L3Dobject *l3d_obj = level_data.table->model_objects[i];

            part = l3d_obj->RS_getFloorShadowPart();
            if (part && part->number == 0 && part->kind != 2) {
                ModelMeshes *meshes = RS_modelGetMeshes(l3d_obj->RS_getCommon()->vrml);

                shadow->part = part;
                shadow->sphere = RS_meshesGetSphere(meshes);
                shadow->box = RS_meshesGetTurnedBox(meshes);
                RS_l3dGetMatrix(shadow->matrix, l3d_obj);
                part->number = count;

                // The axis that goes farthest to the side, and the one that goes farthest forward.
                const Vec3 *axes = shadow->box->axes;

                if (RS_abs(axes[0].u.values[0]) > RS_abs(axes[1].u.values[0]) && RS_abs(axes[0].u.values[0]) > RS_abs(axes[2].u.values[0]))
                    shadow->half_axes[0] = axes[0];
                else
                    shadow->half_axes[0] = RS_abs(axes[1].u.values[0]) > RS_abs(axes[2].u.values[0]) ? axes[1] : axes[2];
                if (RS_abs(axes[0].u.values[2]) > RS_abs(axes[1].u.values[2]) && RS_abs(axes[0].u.values[2]) > RS_abs(axes[2].u.values[2]))
                    shadow->half_axes[1] = axes[0];
                else
                    shadow->half_axes[1] = RS_abs(axes[1].u.values[2]) > RS_abs(axes[2].u.values[2]) ? axes[1] : axes[2];
                shadow->half_axes[1].u.values[1] = 0.0f;
                shadow->half_axes[0].u.values[1] = 0.0f;
                shadow->half_axes[0].RS_scale(RS_vec3Normalize(&shadow->half_axes[0]) + part->margin);
                shadow->half_axes[1].RS_scale(RS_vec3Normalize(&shadow->half_axes[1]) + part->margin);
                count++;
                shadow++;
            }
        }
    }
}

// Frees the lightmaps of a level.
PortalLightmaps::~PortalLightmaps()
{
    RS_textureCacheRemoveTexture(&strip_texture);
    RS_textureCacheRemoveTexture(&top_down_shadow);
    for (unsigned int i = 0; i < count; i++)
        delete maps[i];
    RS_memFree(strip_pixels);
    RS_memFree(top_down_shadow_pixels);
    RS_memFree(shadows);
    RS_memFree(maps);
    RS_memFree(numbers);
    delete textures;
    delete viewport;
}

// Does nothing. It is called once a frame.
void RS_lightmapsUpdate(PortalLightmaps *, float)
{
}

// Takes the shadow of something away and lets the lightmaps that it was on be made again.
void RS_lightmapsRemoveShadow(PortalLightmaps *lightmaps, L3Dobject *, const L3DfloorShadowPart *part)
{
    LightmapShadow *shadow = &lightmaps->shadows[part->number];

    if (shadow->box) {
        shadow->box = 0;
        for (unsigned int i = 0; i < lightmaps->portals->num_sectors; i++) {
            if (lightmaps->numbers[i] && RS_lightmapsShadowReachesRoom(lightmaps, &lightmaps->portals->rooms[i], shadow))
                RS_lightmapTexturesRequest(lightmaps->textures, lightmaps->portals, lightmaps->numbers[i] - 1, -1, 0, 50);
        }
    }
}

// Returns the lightmap of a room if there is something on it already, else 0.
RoomLightmap *RS_lightmapsGetLitMap(PortalLightmaps *lightmaps, const Room *room)
{
    int number = lightmaps->numbers[room->index];

    if (number) {
        RoomLightmap *map = lightmaps->maps[number - 1];

        if (map->RS_hasOwnLight())
            return map;
    }
    return 0;
}

// Returns whether a light on the floor reaches a room.
int RS_lightmapsLightReachesRoom(PortalLightmaps *, const Room *room, const L3DfloorLight *light)
{
    float radius;

    if (light->kind == 2) {
        radius = 1.0f / light->taper;
        if (radius < light->taper)
            radius = light->taper;
    } else {
        radius = light->radius;
    }

    float size = light->light.length;

    if (size < light->rotation[1])
        size = light->rotation[1];
    radius *= size;
    radius = radius * 1.05f + room->bounds.sphere.radius;

    float distance_squared = RS_vec3DistanceSquared(&room->bounds.sphere.center, &light->position);

    radius *= radius;
    return distance_squared <= radius;
}

// Returns whether the soft shadow of something reaches a room.
int RS_lightmapsShadowReachesRoom(PortalLightmaps *lightmaps, const Room *room, LightmapShadow *shadow)
{
    float radius = (shadow->sphere->radius + shadow->part->margin) * 1.05f + room->bounds.sphere.radius;
    Vec3 center;

    RS_mtxGetColumn(&center, 3, shadow->matrix);
    radius *= radius;
    center.RS_setSum(shadow->sphere->center, center);
    return RS_vec3DistanceSquared(&room->bounds.sphere.center, &center) <= radius;
}

// Returns the light that brings the lightmap of a room into its picture, or 0 if there is none.
ProjectedLight *RS_lightmapsGetProjectedLight(unsigned short room)
{
    if (current_portals && current_portals->data->lightmaps) {
        PortalLightmaps *lightmaps = current_portals->data->lightmaps;
        int number = lightmaps->numbers[room];

        if (number) {
            ProjectedLight *light = lightmaps->maps[number - 1]->light;

            if (light->other_texture)
                return light;
            return 0;
        }
    }
    return 0;
}

extern "C" {

// Makes the lightmaps that are needed, or a part of them.
void RS_portalsUpdateLightmaps()
{
    if (current_portals) {
        PortalLightmaps *lightmaps = current_portals->data->lightmaps;

        if (lightmaps)
            RS_lightmapTexturesUpdate(lightmaps->textures, lightmaps->portals);
    }
}

}

// Counts the rooms that get lightmaps.
int RS_lightmapsCountRooms(Portals *portals, int flags)
{
    if (!(flags & PORTALS_HAS_LIGHTMAPS))
        return 0;

    int count = 0;
    const Room *room = portals->rooms;

    for (unsigned int i = 0; i < portals->num_sectors; i++, room++) {
        if (!(room->flags & PORTAL_SF_NO_LIGHTMAP))
            count++;
    }
    return count;
}
