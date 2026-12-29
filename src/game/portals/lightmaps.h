// The lightmaps on the floors of a level's rooms (portals.h): textures with the light from the openings to other rooms and the soft round
// shadows of things that stand there. They are made while the game runs, a step in each frame, and only for rooms that are seen.
#ifndef LIGHTMAPS_H
#define LIGHTMAPS_H

#include "shading/block_list.h"
#include "graphics_library.h"
#include "level_data/level_data.h"
#include "portals/portals.h"
#include "shading/projected_light.h"
#include "shading/tev.h"
#include "graphics/viewport.h"

enum {
    LIGHTMAP_BLOCK_SIZE = 1024, // in bytes
    LIGHTMAP_QUEUE_SIZE = 32,
    MAX_FREED_LIGHTMAPS = 64,
    LIGHTMAP_CIRCLE_PARTS = 16
};

// Memory that the graphics chip may still use: it is free a few frames later.
struct FreedLightmap {
    unsigned short block;
    unsigned short block_count;
    unsigned char frames; // until then; 0: this entry is not used
};

struct LightmapMemory {
    unsigned char (*blocks)[LIGHTMAP_BLOCK_SIZE];
    BlockAllocator *allocator;
    FreedLightmap *freed;
    unsigned short freed_count;

    LightmapMemory(unsigned short block_count, unsigned short map_count) NAMED(LightmapMemory__ctor);
    ~LightmapMemory();
};

// The lightmap of one room.
struct RoomLightmap {
    TextureObject texture;
    unsigned short room;
    unsigned short width;
    unsigned short height;
    signed char detail; // its size is divided by 2 so many times; -1: it has no memory
    unsigned char is_complete; // with the light from other rooms
    unsigned char has_own_light; // the first step is done
    unsigned char unk_29[3];
    ProjectedLight *light; // how the drawing uses it

    RoomLightmap(Portals *portals, PortalLightmaps *lightmaps, const Room *new_room) NAMED(RoomLightmap__ctor);
    ~RoomLightmap();

    // detail below 0: they have none.
    int RS_hasMemory() const { return detail != -1; }
    int RS_isComplete() const { return is_complete != 0; }
    int RS_hasOwnLight() const { return has_own_light != 0; }
};

// Whether and how a lightmap is to be made.
struct LightmapRequest {
    unsigned short priority; // 0: it is not needed; gets higher from frame to frame
    signed char detail; // see RoomLightmap
    unsigned char is_seen;
    unsigned short unused_frames; // since its room was last seen
    unsigned char is_queued;
    unsigned char unk_7;
};

// In LightmapTextures::queue: the number of a lightmap, with these.
enum { LIGHTMAP_QUEUE_NONE = 0x7fff, LIGHTMAP_QUEUE_IS_SEEN = 0x8000 };

// Decides which lightmaps are made and which give their memory back.
struct LightmapTextures {
    unsigned short count;
    RoomLightmap **maps;
    unsigned short *numbers; // PortalLightmaps::numbers
    LightmapMemory *memory;
    LightmapRequest *requests; // for each lightmap
    unsigned short *order; // the numbers of the lightmaps, the most important ones first
    unsigned short queue_end;
    unsigned short queue_start;
    unsigned short *queue; // those that are being made
    unsigned char step; // of the first one in the queue

    LightmapTextures(RoomLightmap **new_maps, unsigned short *new_numbers, unsigned short new_count, unsigned short block_count) NAMED(LightmapTextures__ctor);
    ~LightmapTextures();

    // Asks for a lightmap. new_detail below 0: as it is. new_priority 0xffff: at once.
    void RS_request(Portals *portals, unsigned short number, int new_detail, int is_seen, unsigned int new_priority);

    void RS_unqueue(unsigned short number)
    {
        if (requests[number].is_queued) {
            for (unsigned int i = 0; i < LIGHTMAP_QUEUE_SIZE; i++) {
                if ((queue[i] & LIGHTMAP_QUEUE_NONE) == number)
                    queue[i] |= LIGHTMAP_QUEUE_NONE;
            }
            requests[number].is_queued = 0;
        }
    }
};

// Something that throws a soft round shadow into the lightmaps.
struct LightmapShadow {
    L3DfloorShadowPart *part;
    const OrientedBox *box; // of its model; 0: the shadow is gone
    const Sphere *sphere; // the same
    Vec3 half_axes[2]; // of the shadow, flat
    Matrix34 matrix;
};

struct CirclePoint {
    float x;
    float z;
};

struct PortalLightmaps {
    unsigned short *numbers; // for each room: 1 + the number of its lightmap, or 0
    unsigned short count;
    RoomLightmap **maps;
    Viewport *viewport; // for drawing into them
    Material material;
    TextureObject strip_texture; // 64 x 32
    void *strip_pixels;
    TextureObject top_down_shadow; // 128 x 128
    void *top_down_shadow_pixels;
    CirclePoint circle[LIGHTMAP_CIRCLE_PARTS + 1];
    LightmapShadow *shadows;
    unsigned short shadow_count;
    Portals *portals;
    LightmapTextures *textures;
    TextureObject neighbours_texture; // the light from the rooms around the one that is drawn; in the memory for short-lived pictures

    PortalLightmaps(Portals *new_portals, int flags, unsigned short block_count) NAMED(PortalLightmaps__ctor);
    ~PortalLightmaps();

    unsigned int RS_getShadowCount() const { return shadow_count; }
};

extern "C" {

extern PortalLightmaps *current_lightmaps;
extern Portals *lightmap_portals;

void RS_lightmapsFindNeighbours(PortalLightmaps *lightmaps, Portals *portals); // finds the openings that let light through
// Where a room lies on the lightmap of another one, in its pixels.
void RS_lightmapsGetRoomArea(PortalLightmaps *lightmaps, const Room *mapped, const Room *room, int *x, int *y, int *width, int *height);
void RS_lightmapsDrawSoftCircle(PortalLightmaps *lightmaps, float core); // draws a soft round shadow of size 1; core: how large its dark middle is
void RS_lightmapsCreateShadows(PortalLightmaps *lightmaps); // finds the things that throw shadows
void RS_lightmapsRemoveShadow(PortalLightmaps *lightmaps, L3Dobject *l3d_obj, const L3DfloorShadowPart *part); // takes a shadow away
RoomLightmap *RS_lightmapsGetLitMap(PortalLightmaps *lightmaps, const Room *room); // its lightmap, if there is something on it; or 0
int RS_lightmapsLightReachesRoom(PortalLightmaps *lightmaps, const Room *room, const L3DfloorLight *light); // whether a light reaches a room
int RS_lightmapsShadowReachesRoom(PortalLightmaps *lightmaps, const Room *room, LightmapShadow *shadow); // whether a shadow reaches a room
void RS_lightmapDrawStep(RoomLightmap *map, unsigned char step); // draws one step of it
// The last part of a step: brings everything together in it. center and half_size: of the room. x and y: the place in the viewport.
void RS_lightmapFinishStep(RoomLightmap *map, const Room *room, const Vec3 *center, const Vec3 *half_size, unsigned short width, unsigned short height,
                 Viewport *viewport, int step, unsigned short x, unsigned short y);
int RS_lightmapDrawNeighbours(RoomLightmap *map, const Room *room, Viewport *viewport); // draws the lightmaps of the rooms around it; returns whether there are any
// How far the lightmaps of the rooms around it reach, in the pixels of its own. Returns how many there are.
int RS_lightmapMeasureNeighbours(RoomLightmap *map, const Room *room, unsigned short width, unsigned short height, short *left, short *top, short *right, short *bottom);
// Draws the room from above into PortalLightmaps::top_down_shadow, darker between two heights.
void RS_lightmapDrawTopDownShadow(RoomLightmap *map, const Room *room, const Vec3 *center, const Vec3 *half_size, Viewport *viewport, AnimState *animation,
                 unsigned short width, unsigned short height);
unsigned short RS_lightmapGetBlockCount(RoomLightmap *map, int detail); // how many blocks it needs; detail below 0: as it is
void RS_lightmapSetMemory(RoomLightmap *map, void *pixels, int detail); // gives it memory, or takes it away (0)
int RS_lightmapAreNeighboursLit(RoomLightmap *map); // whether all rooms that it gets light from have their own light
// Draws the lights and shadows of one pass into the lightmap of a room.
void RS_lightmapDrawLightsAndShadows(RoomLightmap *map, const Room *room, Matrix34 matrix, int pass);
// Draws a soft light with corners.
void RS_lightmapDrawBoxLight(RoomLightmap *map, const Vec3 *place, float width, float length, float degrees, float taper, float softness, int full_end,
                  Matrix34 matrix);
void RS_lightmapDrawBoxShadow(RoomLightmap *map, LightmapShadow *shadow, Matrix34 matrix); // draws a soft shadow with corners
void RS_lightmapBeginSoftShapes(RoomLightmap *map); // sets up the drawing of shadows
void RS_lightmapEndSoftShapes(RoomLightmap *map); // the end of it
void RS_lightmapDrawRoundLight(RoomLightmap *map, const Vec3 *place, float size, float width, float length, float degrees, float softness, Matrix34 matrix);
void RS_lightmapDrawRoundShadow(RoomLightmap *map, LightmapShadow *shadow, Matrix34 matrix);
unsigned int RS_lightmapGetStripCount(RoomLightmap *map, unsigned int size); // from how many places a room is drawn to fill so many lines of its lightmap
void RS_lightmapMemoryUpdate(LightmapMemory *memory); // once a frame
int RS_lightmapMemoryHasSpace(LightmapMemory *memory, unsigned int count); // whether there is space for so many blocks
void *RS_lightmapMemoryAlloc(LightmapMemory *memory, unsigned int count); // or 0
void RS_lightmapMemoryFreeBlocks(LightmapMemory *memory, void *pixels, unsigned short count, unsigned char frames); // frees it in so many frames; 0: now
int RS_lightmapMemoryCanFreeLater(LightmapMemory *memory); // whether one more can be noted for later
void RS_lightmapTexturesRequestNeeded(LightmapTextures *textures, Portals *portals); // decides which ones are needed
unsigned int RS_lightmapTexturesSort(LightmapTextures *textures, Portals *portals); // puts them in order; returns how many are needed
int RS_lightmapTexturesDrawNow(LightmapTextures *textures, Portals *portals, RoomLightmap *map); // makes one at once; returns 0 if there is no memory
void RS_lightmapTexturesDrawQueued(LightmapTextures *textures); // does one step of the first one in the queue
void RS_lightmapTexturesUpdate(LightmapTextures *textures, Portals *portals);
void RS_lightmapTexturesRequest(LightmapTextures *textures, Portals *portals, unsigned short number, int detail, int is_seen, int priority);
void RS_lightmapTexturesRaisePriorities(LightmapTextures *textures); // those that wait become more important
int RS_lightmapTexturesStart(LightmapTextures *textures, Portals *portals, unsigned short number, int can_wait); // starts to make one; returns 0 if it can't
void RS_lightmapTexturesClearRequest(LightmapTextures *textures, unsigned short number); // it is no longer needed
unsigned int RS_lightmapTexturesFreeMap(LightmapTextures *textures, unsigned short number); // takes its memory away; returns how many blocks

}

inline void LightmapTextures::RS_request(Portals *portals, unsigned short number, int new_detail, int is_seen, unsigned int new_priority)
{
    if (new_detail < 0) {
        new_detail = maps[number]->detail;
        if (new_detail < 0)
            return;
    }
    requests[number].detail = new_detail;
    requests[number].is_seen = is_seen;
    if (new_priority == 0xffff) {
        RS_lightmapTexturesStart(this, portals, number, 0);
        RS_lightmapTexturesClearRequest(this, number);
        RS_unqueue(number);
    } else if (new_priority > requests[number].priority) {
        requests[number].priority = new_priority;
    }
}

inline void RS_writeSoftCorner(float x, float z, unsigned char alpha)
{
    RS_writePosition(x, 0.0f, z);
    RS_writeColor(0, 0, 0, alpha);
}

#endif
