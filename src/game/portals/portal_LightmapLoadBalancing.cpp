#include "objects/object.h"
#include "objects/object_table.h"
#include "console.h"
#include "portals/lightmaps.h"
#include "portals/portals.h"

// Decides which lightmaps are needed. The memory of those that were not seen for long is taken away.
void RS_lightmapTexturesRequestNeeded(LightmapTextures *textures, Portals *portals)
{
    unsigned int freed_blocks = 0;

    for (unsigned int i = 0; i < portals->num_sectors; i++) {
        int number = textures->numbers[i];

        if (!number)
            continue;
        number--;

        RoomLightmap *map = textures->maps[number];
        int detail = portals->models[portals->rooms[i].model].flags & PROP_SMALL_LIGHTMAP ? 2 : 0;
        unsigned short room = i;
        int is_seen = RS_portalsIsRoomDoorVisible(portals, room, 0);

        if (RS_portalsCanViewReachRoom(portals, room, 0)) {
            if (is_seen && !map->RS_isComplete()) {
                textures->RS_request(portals, number, detail, 0, 0xffff);
            } else if (!textures->requests[number].is_queued && !textures->requests[number].priority) {
                if (!map->RS_hasOwnLight())
                    textures->RS_request(portals, number, detail, 1, 1);
                else if (!map->RS_isComplete() && RS_lightmapAreNeighboursLit(map))
                    textures->RS_request(portals, number, detail, 0, 1);
            }
        } else {
            if (map->RS_hasMemory() && !textures->requests[number].is_queued) {
                if ((textures->requests[number].unused_frames++ > 7200 || (!RS_lightmapMemoryHasSpace(textures->memory, 128) && freed_blocks < 32))
                    && RS_lightmapMemoryCanFreeLater(textures->memory))
                    freed_blocks += RS_lightmapTexturesFreeMap(textures, number);
            }
            if (textures->requests[number].priority)
                textures->requests[number].priority = 0;
        }
    }
}

// Puts the lightmaps in order: those that are needed first, the most important ones before the others and those that are seen before all.
// Returns how many are needed.
unsigned int RS_lightmapTexturesSort(LightmapTextures *textures, Portals *)
{
    unsigned int i;
    unsigned int j;
    unsigned int needed;

    for (i = 0; i < textures->count; i++)
        textures->order[i] = i;
    for (i = 0; i < textures->count; i++) {
        for (j = i + 1; j < textures->count; j++) {
            int number = textures->order[i];
            int other = textures->order[j];

            if (textures->requests[number].priority < textures->requests[other].priority) {
                textures->order[i] = other;
                textures->order[j] = number;
            }
        }
    }
    for (needed = 0; needed < textures->count && textures->requests[textures->order[needed]].priority; needed++)
        ;
    for (i = 0; i < needed; i++) {
        for (j = i + 1; j < needed; j++) {
            int number = textures->order[i];

            if (!textures->requests[number].is_seen) {
                int other = textures->order[j];

                if (textures->requests[other].is_seen) {
                    textures->order[i] = other;
                    textures->order[j] = number;
                }
            }
        }
    }
    return needed;
}

// Makes a lightmap at once, after those of the rooms that it gets light from. Returns 0 if there is not enough memory.
int RS_lightmapTexturesDrawNow(LightmapTextures *textures, Portals *portals, RoomLightmap *map)
{
    const Room *room = &portals->rooms[map->room];
    const Portal *portal = &portals->portals[room->portal_index];

    for (unsigned int i = 0; i < room->num_portals; i++, portal++) {
        if (portal->flags & PORTAL_PF_LETS_LIGHT_THROUGH) {
            int number = textures->numbers[portal->leads_to];

            if (number) {
                RoomLightmap *other = textures->maps[number - 1];

                if (!other->RS_hasOwnLight()) {
                    if (!other->RS_hasMemory()) {
                        int detail = portals->models[portals->rooms[portal->leads_to].model].flags & PROP_SMALL_LIGHTMAP ? 2 : 0;

                        int block_count = RS_lightmapGetBlockCount(other, detail);
                        void *pixels = RS_lightmapMemoryAlloc(textures->memory, (unsigned short)block_count);

                        if (!pixels)
                            return 0;
                        RS_lightmapSetMemory(other, pixels, (unsigned char)detail);
                    }
                    for (unsigned int step = 1; step < 4; step++)
                        RS_lightmapDrawStep(other, step);
                }
            }
        }
    }
    RS_lightmapDrawStep(map, 0);
    return 1;
}

// Does one step of the first lightmap in the queue.
void RS_lightmapTexturesDrawQueued(LightmapTextures *textures)
{
    if (textures->queue_start == textures->queue_end)
        return;

    int number = textures->queue[textures->queue_start] & LIGHTMAP_QUEUE_NONE;
    int is_seen = textures->queue[textures->queue_start] >> 15;

    if (number == LIGHTMAP_QUEUE_NONE) {
        textures->queue_start = (textures->queue_start + 1) & (LIGHTMAP_QUEUE_SIZE - 1);
        return;
    }

    RoomLightmap *map = textures->maps[number];
    unsigned char step = is_seen ? textures->step + 1 : 4;

    if (is_seen || RS_lightmapAreNeighboursLit(map))
        RS_lightmapDrawStep(map, step);

    int steps_done = ++textures->step;

    if (is_seen ? steps_done == 3 : steps_done == 1) {
        textures->step = 0;
        textures->queue_start = (textures->queue_start + 1) & (LIGHTMAP_QUEUE_SIZE - 1);
        textures->requests[number].is_queued = 0;
    }
}

// Makes what decides about the lightmaps of a level.
LightmapTextures::LightmapTextures(RoomLightmap **new_maps, unsigned short *new_numbers, unsigned short new_count, unsigned short block_count)
{
    RS_memClear(this, sizeof(*this));
    maps = new_maps;
    numbers = new_numbers;
    count = new_count;
    memory = new LightmapMemory(block_count, new_count);
    requests = (LightmapRequest *)RS_memAlloc(new_count * sizeof(LightmapRequest), 256);
    order = (unsigned short *)RS_memAlloc(new_count * sizeof(unsigned short), 256);
    queue = (unsigned short *)RS_memAlloc(LIGHTMAP_QUEUE_SIZE * sizeof(unsigned short), 256);
}

// Frees it again.
LightmapTextures::~LightmapTextures()
{
    delete memory;
    RS_memFree(requests);
    RS_memFree(order);
    RS_memFree(queue);
}

// Once a frame: makes the most important lightmaps that are needed, as many as there is time for.
void RS_lightmapTexturesUpdate(LightmapTextures *textures, Portals *portals)
{
    unsigned int work = 0;
    unsigned int i;

    RS_lightmapMemoryUpdate(textures->memory);
    RS_lightmapTexturesDrawQueued(textures);
    RS_lightmapTexturesRequestNeeded(textures, portals);
    RS_lightmapTexturesRaisePriorities(textures);

    unsigned int needed = RS_lightmapTexturesSort(textures, portals);

    for (i = 0; i < needed; i++) {
        const LightmapRequest *request = &textures->requests[textures->order[i]];

        if (RS_lightmapTexturesStart(textures, portals, textures->order[i], 1)) {
            if (request->detail == 2)
                work += 25;
            else
                work += 100;
            RS_lightmapTexturesClearRequest(textures, textures->order[i]);
        }
        if (work >= 100)
            break;
    }
}

// Asks for a lightmap. detail below 0: as it is. priority 0xffff: at once.
void RS_lightmapTexturesRequest(LightmapTextures *textures, Portals *portals, unsigned short number, int detail, int is_seen, int priority)
{
    textures->RS_request(portals, number, detail, is_seen, priority);
}

// Makes the lightmaps that wait more important.
void RS_lightmapTexturesRaisePriorities(LightmapTextures *textures)
{
    for (unsigned int i = 0; i < textures->count; i++) {
        if (textures->requests[i].priority) {
            if (textures->requests[i].priority < 1000)
                textures->requests[i].priority++;
        }
    }
}

// Starts to make a lightmap: gives it memory and puts it into the queue, or makes it at once. Returns 0 if that can't be done now.
int RS_lightmapTexturesStart(LightmapTextures *textures, Portals *portals, unsigned short number, int can_wait)
{
    LightmapRequest *request = &textures->requests[number];
    int detail = request->detail;
    int is_queued = can_wait && detail != 2;

    if (is_queued) {
        int next = (textures->queue_end + 1) & (LIGHTMAP_QUEUE_SIZE - 1);

        if (next == textures->queue_start)
            return 0;
    }

    RoomLightmap *map = textures->maps[number];
    unsigned short block_count = RS_lightmapGetBlockCount(map, detail);

    if (map->detail < 0) {
        void *pixels = RS_lightmapMemoryAlloc(textures->memory, block_count);

        if (!pixels)
            return 0;
        RS_lightmapSetMemory(map, pixels, (unsigned char)detail);
    }
    if (is_queued) {
        textures->queue[textures->queue_end] = number | (request->is_seen ? LIGHTMAP_QUEUE_IS_SEEN : 0);
        textures->queue_end = (textures->queue_end + 1) & (LIGHTMAP_QUEUE_SIZE - 1);
        request->is_queued = 1;
        return 1;
    }
    return RS_lightmapTexturesDrawNow(textures, portals, map);
}

// Notes that a lightmap is no longer needed.
void RS_lightmapTexturesClearRequest(LightmapTextures *textures, unsigned short number)
{
    textures->requests[number].priority = 0;
}

// Takes the memory of a lightmap away. Returns how many blocks it had.
unsigned int RS_lightmapTexturesFreeMap(LightmapTextures *textures, unsigned short number)
{
    RoomLightmap *map = textures->maps[number];
    void *pixels = OSPhysicalToCached(GXGetTexObjData(&map->texture));
    unsigned short block_count = RS_lightmapGetBlockCount(map, -1);

    RS_lightmapMemoryFreeBlocks(textures->memory, pixels, block_count, 4);
    RS_lightmapSetMemory(map, 0, 0);
    textures->requests[number].unused_frames = 0;
    return block_count;
}

// Gives a list of rooms its first values: there are none.
void RS_portalLocationInit(RoomList *rooms)
{
    rooms->count = 0;
    unsigned short *number = rooms->rooms;

    for (int i = 0; i < 11; i++)
        *number++ = 0xffff;
}

// Finds the rooms that a ball is in.
void RS_portalLocationFindRooms(Portals *portals, RoomList *rooms, const Vec3 *center, float radius)
{
    unsigned int count = RS_portalsFindRooms(portals, rooms->rooms, 11, center, radius, ROOMS_WITH_OUTSIDE | ROOMS_CENTER_FIRST);

    rooms->count = count;
    rooms->is_incomplete = count >> 31;
}
