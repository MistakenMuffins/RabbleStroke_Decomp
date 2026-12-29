#ifndef PORTALS_H
#define PORTALS_H

// The levels that are put together from rooms ("portals" in the registry).

#include "effects/effect.h"
#include "level_data/level_data.h"
#include "math/matrix.h"
#include "models/model.h"
#include "objects/object.h"
#include "level_data/point_lights.h"
#include "portals/portal_box.h"
#include "shading/shadow.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "math/vector.h"
#include "graphics/view.h"

// In PropModel::flags.
enum {
    PROP_IS_MIRROR = 1, // what is in a room with this is drawn once more, upside down (RS_objectDrawModel)
    PROP_HAS_GLOW = 2, // the material "mirrorstop", and the next two "gasshield" and "gassphere"
    PROP_HAS_GAS_SHIELD = 4,
    PROP_SMALL_LIGHTMAP = 8, // the lightmaps of its rooms are smaller
    PROP_HAS_GAS_SPHERE = 16
};

// The shape of rooms.
struct PropModel {
    char name[0x42]; // of the model
    unsigned short flags;
    int model; // a model or a model instance
    Material *glow; // a material that flickers, for props with PROP_HAS_GLOW
    unsigned char unk_4c[0x54 - 0x4c];
};

// In Prop::flags.
enum { PROP_UNK_1 = 1, PROP_UNK_2 = 2, PROP_IN_WORLD = 8 }; // PROP_IN_WORLD: its matrix has the world's scale, and it never fades

// In Room::flags.
enum {
    PORTAL_SF_UNK_1 = 1,
    PORTAL_SF_UNK_2 = 2,
    PORTAL_SF_IS_PLACED_OUTSIDE = 4, // is seen without looking through an opening
    PORTAL_SF_IS_REFLECTIVE_GEOM = 8, // the upside down copy of a room, seen in its floor; it has the world's scale and never fades
    PORTAL_SF_NO_LIGHTMAP = 0x1c, // rooms with any of these have none
    PORTAL_SF_UNK_20 = 0x20,
    PORTAL_SF_UNK_80 = 0x80, // fog gets thinner in it, see PortalEffects
    PORTAL_SF_SHOWS_OUTSIDE = 0x40 // RS_portalRenderCull answers that the outside is seen from it
};

// In PortalsData::flags.
enum {
    PORTALS_IS_LARGER = 1, // the rooms are drawn a little larger, so that there are no gaps
    PORTALS_HAS_LIGHTMAPS = 2,
    PORTALS_NO_SHADOWS = 4,
    PORTALS_NO_FADING = 8,
    PORTALS_HAS_PATH = 0x10,
    PORTALS_HAS_PICTURE = 0x20, // its effects need a copy of the picture
    PORTALS_FLAT_SHADOWS = 0x40,
    PORTALS_UNK_80 = 0x80,
    PORTALS_UNK_100 = 0x100,
    PORTALS_UNK_200 = 0x200,
    PORTALS_DARKENS_LAST = 0x400, // LightmapOutside darkens the lightmaps after their least color counts, not before it
    PORTALS_UNK_800 = 0x800,
    PORTALS_UNK_1000 = 0x1000
};

#define PORTAL_LT_UNCONNECTED 0xffff // no number of a room or an opening

#define PORTAL_TR_ADDITIONALSECTORS 0x80000000 // RS_portalsFindRooms found more rooms than there was space for

// For RS_portalsFindRooms.
enum { ROOMS_WITH_OUTSIDE = 1, ROOMS_ALL_AROUND = 2, ROOMS_CENTER_FIRST = 4 };

struct R3Object;
struct RoomList;
struct Room;
struct Portals;
struct GroundHit;
struct ShadingState;
struct ProjectedLight; // these two are in projected_light.h
struct LightList;

// Rooms one after the other.
struct RoomPath {
    unsigned short count;
    unsigned short rooms[256];
};

struct L3Dprojector;

// Shows a picture on the walls of rooms. It can move, turn and flicker.
struct PORTALprojector {
    const L3Dprojector *l3d_obj;
    Vec3 center; // of the box
    float radius; // of a ball around the box, or almost
    PortalBox box; // what is in it can be lit
    ProjectedLight *light;
    MatrixValue matrix;
    Matrix34 projection;
    float aspect; // width / height, for one that is not parallel
    unsigned char distance_brightness; // the last value for RS_projectedLightSetSpot
    float brightness_time; // for PORTALprojector::RS_flicker: the flickering of the brightness
    float size_time; // and of the size
    float brightness;
    float fade_part; // 0 to 1; 0: does not fade
    float fade_speed; // parts per second
    float fade_from;
    float fade_to;

    PORTALprojector(const L3Dprojector *new_l3d_obj, const MatrixValue &new_matrix, const Vec3 &new_center, const PortalBox &new_box, float new_radius) NAMED(PORTALprojector__ctor);

    void RS_fade(float new_brightness, float seconds)
    {
        if (seconds > 0.0f) {
            fade_to = new_brightness;
            fade_from = brightness;
            fade_part = 0.00001f;
            fade_speed = 1.0f / seconds;
        } else {
            brightness = new_brightness;
            fade_part = 0.0f;
        }
    }

    void RS_update(float seconds) NAMED(PORTALprojector__RS_update); // moves it
    Vec3 *RS_findObjectPosition(unsigned int l3d_handle) NAMED(PORTALprojector__RS_findObjectPosition); // where the first object of this level data is, or 0
    float RS_flicker(float *time, unsigned int flicker_kind, float seconds, float length, float pause, float strength) NAMED(PORTALprojector__RS_flicker);
};

enum { MAX_ROOM_PROJECTORS = 3, NO_PROJECTOR = 0xffff };

// In PortalEffects::kind.
enum {
    PORTAL_EFFECTS_NONE = 0,
    PORTAL_EFFECTS_GAS = 1, // glowing balls of gas with flashes around the camera
    PORTAL_EFFECTS_FOG = 2, // layered fog that gets thinner near some rooms
    PORTAL_EFFECTS_FOG_3 = 3 // the same, but nothing makes the places
};

// What RS_portalFxDrawPass and RS_portalFxPrepareGlows do in each pass.
enum { GLOW_PASS_HIDE = 1, GLOW_PASS_PICTURE = 2, GLOW_PASS_SHIELD = 3 };

// A flash of light in the gas, somewhere before the camera.
struct PortalFlash {
    float time; // until it is over
    float duration;
    float radius;
    Color color;
    Vec3 place;
};

// Where the layered fog is thin, and how far.
struct PortalFogRange {
    float inner; // here it is thinnest
    float outer; // so much farther away it is as thick as elsewhere

    void RS_set(float new_inner, float new_outer)
    {
        inner = new_inner;
        outer = new_outer;
    }

    void RS_setBoth(float range) { inner = outer = range; }
};

enum { PORTAL_FLASHES = 3, MAX_PORTAL_FOG_PLACES = 48 };

// What happens in the rooms of some levels.
struct PortalEffects {
    unsigned int kind; // PORTAL_EFFECTS_...
    void *pixels; // of picture, or 0
    TextureObject picture; // what is on the screen
    TextureObject sphere_texture; // the own texture of the material "gassphere"
    unsigned int matrix_frame; // when matrix was set
    Matrix34 matrix; // from the world to axes whose z points along the path through the rooms (RS_portalFxSetMatrix)
    float bend_xz; // how much the picture is bent; this and the next three are the numbers of a matrix
    float bend_zx;
    float bend_zy;
    float bend_zz;
    unsigned char has_shield_texture;
    unsigned char unk_8d[3];
    TextureObject shield_texture; // the own texture of the material "gasshield"
    PortalFlash flashes[PORTAL_FLASHES];
    SimpleShape *spheres[2];
    unsigned char fog_place_count;
    unsigned char unk_10d[3];
    Vec3 fog_places[MAX_PORTAL_FOG_PLACES];
    PortalFogRange fog_ranges[MAX_PORTAL_FOG_PLACES];
};

// The projectors that shine into a room: their numbers, or NO_PROJECTOR.
struct RoomProjectors {
    unsigned short numbers[MAX_ROOM_PROJECTORS];
};

// The projectors of a level.
struct PORTALprojectorSet {
    PORTALprojector **projectors;
    RoomProjectors *rooms; // for each room
    unsigned short count;
    unsigned short max_count;

    PORTALprojectorSet(unsigned short new_max_count, unsigned short room_count) NAMED(PORTALprojectorSet__ctor);
    ~PORTALprojectorSet();
    void RS_add(PORTALprojector *projector, const unsigned short *room_numbers, unsigned short room_count) NAMED(PORTALprojectorSet__RS_add);
    void RS_update(float seconds) NAMED(PORTALprojectorSet__RS_update);
    void RS_fadeOne(const L3Dprojector *l3d_obj, float brightness, float seconds) NAMED(PORTALprojectorSet__RS_fadeOne); // the same for one of them
    void RS_fadeAll(float brightness, float seconds) NAMED(PORTALprojectorSet__RS_fadeAll); // each gets that bright in so many seconds
    void RS_addRoomLights(LightList *lights, int room) NAMED(PORTALprojectorSet__RS_addRoomLights); // turns on the projectors that shine into a room
};

struct PortalLightmaps; // see lightmaps.h

// A place in the picture: from -1 to 1 in both directions.
struct PortalWindow {
    float left;
    float bottom;
    float right;
    float top;

    // Grows until another one is in it; returns whether it had to.
    int RS_include(const PortalWindow &other)
    {
        int has_grown = 0;

        if (other.left < left) {
            left = other.left;
            has_grown = 1;
        }
        if (other.bottom < bottom) {
            bottom = other.bottom;
            has_grown = 1;
        }
        if (other.right > right) {
            right = other.right;
            has_grown = 1;
        }
        if (other.top > top) {
            top = other.top;
            has_grown = 1;
        }
        return has_grown;
    }

    // Gets as small as another one.
    void RS_clip(const PortalWindow &other)
    {
        if (left < other.left)
            left = other.left;
        if (bottom < other.bottom)
            bottom = other.bottom;
        if (right > other.right)
            right = other.right;
        if (top > other.top)
            top = other.top;
    }
};

// A room that a view sees.
struct VisibleRoom {
    Room *room;
    PortalWindow window; // the part of the picture that it can be in
    unsigned char is_start; // the camera is in it, or it is outside: not seen through an opening
    float distance; // from the camera to its sphere

    // It can be anywhere in the picture.
    void RS_setWholeWindow()
    {
        window.left = window.bottom = -1.0f;
        window.right = window.top = 1.0f;
    }
};

// The world from above in squares, with a list of the rooms in each.
struct RoomGrid {
    short nodes_per_axis_x;
    short nodes_per_axis_z;
    int minimum[3];
    int maximum[3];
    int node_size[3];
    int size[3];
    unsigned short *nodes; // where the list of each square starts, or 0xffff
    unsigned short *lists; // numbers of rooms; the last one of a square has ROOM_LIST_END
    float nodes_per_unit_x;
    float nodes_per_unit_z;
    float start_x;
    float start_z;
};

#define ROOM_LIST_END 0x8000

// The round shadow of a model on the floor of a room.
struct PortalShadow {
    ModelShade *shade;
    Sphere sphere;
};

#define MAX_PORTAL_SHADOWS 96

struct L3Dobject;

struct PortalsData {
    RoomGrid *grid;
    unsigned short outside_room_count;
    unsigned char has_mirrors; // a room has PORTAL_SF_IS_REFLECTIVE_GEOM
    unsigned short *outside_rooms; // their numbers
    unsigned int num_shadows;
    PortalShadow shadows[MAX_PORTAL_SHADOWS];
    float scale;
    float fade_distance; // from here on rooms get transparent
    int flags;
    unsigned char light_set;
    float mirror_height;
    unsigned char views_outside; // one bit for each view: it sees what is in no room
    unsigned char sees_mirror; // the view that is worked out now sees a room upside down
    short visible_count[2]; // for each view
    VisibleRoom *visible[2]; // for each view
    unsigned char *visible_rooms[2]; // for each view: one bit for each room
    unsigned char *reachable_rooms[2]; // the same for all that can be seen from the room that the camera is in
    PortalLightmaps *lightmaps; // 0 if there are none
    PORTALprojectorSet *projectors;
    PortalEffects *effects;
    RoomPath *room_path; // see RS_portalWorldTraceStartup; or 0
};

// The size of a room in the world.
struct RoomBounds {
    Sphere sphere;
    float floor_height;
    BoundingBox box;
};

// Lets the bounds grow until a place is in them.
#define ROOM_BOUNDS_INCLUDE(bounds, place) \
    if (place.u.values[0] < bounds->box.minimum.u.values[0]) \
        bounds->box.minimum.u.values[0] = place.u.values[0]; \
    if (place.u.values[1] < bounds->box.minimum.u.values[1]) \
        bounds->box.minimum.u.values[1] = place.u.values[1]; \
    if (place.u.values[2] < bounds->box.minimum.u.values[2]) \
        bounds->box.minimum.u.values[2] = place.u.values[2]; \
    if (place.u.values[0] > bounds->box.maximum.u.values[0]) \
        bounds->box.maximum.u.values[0] = place.u.values[0]; \
    if (place.u.values[1] > bounds->box.maximum.u.values[1]) \
        bounds->box.maximum.u.values[1] = place.u.values[1]; \
    if (place.u.values[2] > bounds->box.maximum.u.values[2]) \
        bounds->box.maximum.u.values[2] = place.u.values[2]

// A room of such a level.
struct Room {
    unsigned short index;
    unsigned short model; // one of Portals::models
    unsigned short portal_index; // the first of its openings, or PORTAL_LT_UNCONNECTED
    unsigned short num_portals;
    unsigned short flags;
    unsigned short mirror_copy; // the room that this one is a reflection of
    Matrix34 matrix;
    Matrix34 inverse_matrix;
    RoomBounds bounds;
    unsigned char least_red; // the lightmap of its floor gets no darker than this color
    unsigned char least_green;
    unsigned char least_blue;
    unsigned char unk_9b;
    unsigned char lightmap_occlusion; // one of Portals::lightmap_occlusions
    unsigned char lightmap_blur; // one of Portals::lightmap_blurs
    unsigned char lightmap_outside; // one of Portals::lightmap_outsides
    unsigned char sphere; // one of PortalEffects::spheres
};

// The shape of an opening, flat.
struct PortalShape {
    unsigned char unk_0[0x1f];
    unsigned char num_points;
    unsigned char unk_20[0x24 - 0x20];
    unsigned short *points; // numbers of Portals::points; in the file it is the place in Portals::point_indices
    Sphere sphere;
};

struct Portal;

// The next three say how the lightmaps of rooms are made; see lightmaps.h. For the first three steps: how the
// walls and what is in the room darken the floor.
struct LightmapOcclusion {
    unsigned char unk_0;
    unsigned char strength;
    unsigned char unk_2[2];
    float blur;
    float range; // how far something darkens what is around it
    unsigned char unk_c[0x24 - 0xc];
};

// For the last step: the lightmap is blurred twice.
struct LightmapBlur {
    unsigned char unk_0;
    unsigned char brightness; // see RS_viewportBlurTexture
    unsigned char second_brightness;
    unsigned char unk_3;
    float blur;
    float second_blur;
    unsigned char unk_c[0x24 - 0xc];
};

// The picture of the room from above, which gets darker between two heights over its floor.
struct LightmapOutside {
    unsigned char unk_0;
    unsigned char strength; // 0: there is none
    unsigned char blur_brightness; // see RS_viewportBlurTexture
    unsigned char unk_3;
    float heights[2];
    float blur;
    unsigned char unk_10[0x28 - 0x10];
};

struct Portals {
    unsigned short num_portal_shapes;
    unsigned short num_sector_shapes;
    unsigned short num_portals;
    unsigned short num_sectors;
    unsigned char unk_8[0x11 - 0x8];
    unsigned char is_enabled; // 0: RS_objectIsInHiddenRooms hides nothing, and no room is drawn
    unsigned char unk_12[0x14 - 0x12];
    Vec2 *points;
    PortalShape *portal_shapes;
    PropModel *models;
    Portal *portals;
    Room *rooms;
    LightmapOcclusion *lightmap_occlusions; // the next three may be 0 as well
    LightmapBlur *lightmap_blurs;
    LightmapOutside *lightmap_outsides;
    unsigned char *reachable_rooms; // for each room one bit for each room that can be seen from it
    unsigned short *point_indices;
    Matrix34 *portal_matrices; // how the openings stand in their rooms
    Matrix34 *inverse_portal_matrices;
    PortalsData *data;
};

// The dot product, one number after the other.
inline float RS_dotPlain(const Vec3 &a, const Vec3 &b)
{
    return a.u.values[0] * b.u.values[0] + a.u.values[1] * b.u.values[1] + a.u.values[2] * b.u.values[2];
}

// Goes through the rooms around a place.
struct RoomSearch {
    Room *room; // the one that was found last
    unsigned short next; // place in RoomGrid::lists
    const Vec3 *place;
    Portals *portals;
    int finds_outside; // also rooms with PORTAL_SF_IS_PLACED_OUTSIDE
    float margin; // how far outside of a room the place may be

    void RS_start(Portals *search_portals, const Vec3 *search_place, int search_finds_outside, float search_margin)
    {
        RoomGrid *grid = search_portals->data->grid;
        int x = (int)((search_place->u.values[0] - grid->start_x) * grid->nodes_per_unit_x);
        int z = (int)((search_place->u.values[2] - grid->start_z) * grid->nodes_per_unit_z);

        if (x < 0 || x >= grid->nodes_per_axis_x || z < 0 || z >= grid->nodes_per_axis_z) {
            next = 0xffff;
        } else {
            place = search_place;
            portals = search_portals;
            finds_outside = search_finds_outside;
            margin = search_margin;
            next = grid->nodes[x * grid->nodes_per_axis_z + z];
        }
    }
};

// In Portal::flags. Names as above.
enum {
    PORTAL_PF_LEADS_TO_FLOOR_REFLECTION = 1,
    PORTAL_PF_UNK_2 = 2,
    PORTAL_PF_IS_REVERSED = 4, // its normal points the other way.
    PORTAL_PF_IS_CLOSED = 8,
    PORTAL_PF_LEADS_TO_OUTSIDE = 16,
    PORTAL_PF_LETS_LIGHT_THROUGH = 32 // upright and between two rooms with lightmaps
};

// An opening between two rooms.
struct Portal {
    unsigned short index;
    unsigned short flags;
    unsigned short based_on; // one of Portals::portal_shapes
    unsigned short leads_to; // a room, or PORTAL_LT_UNCONNECTED
    unsigned short leads_to_portal; // the same opening, seen from the other room
    unsigned short matrix; // one of Portals::portal_matrices
    unsigned short host_sector; // the room that it belongs to
    unsigned short mirror_copy; // the same opening in the floor's reflection, or PORTAL_LT_UNCONNECTED
    Vec3 normal;
    Vec3 point; // one place in it
    float distance; // of its plane
};

extern "C" {

extern Portals *current_portals; // 0 if the level has no rooms

void RS_portalLocationFindRooms(Portals *portals, RoomList *rooms, const Vec3 *center, float radius); // finds the rooms that a ball is in
int RS_objectIsInHiddenRooms(const R3Object *object); // whether this view does not see the object, because it sees none of its rooms

void RS_portalSetClosed(Portal *portal, int is_closed); // closes it for the drawing and the sound, or opens it; also the other side of it
Portal *RS_portalsFindNearest(Portals *portals, const Vec3 *place); // the one that is nearest to a place
void RS_portalGetCenter(Vec3 *result, Portals *portals, const Portal *portal); // the middle of it
void RS_portalGetMatrix(Matrix34 result, Portals *portals, const Portal *portal); // where it is and how it stands
int RS_roomContainsPoint(const Room *room, const Vec3 *place, float margin); // whether a place is in it, or not farther away than that
Room *RS_portalsFindRoom(Portals *portals, const Vec3 *place); // the first room that a place is in, or 0: the same as RS_portalsFindRoomWithoutGrid, but quicker
Room *RS_portalsFindRoomWithoutGrid(Portals *portals, const Vec3 *place); // the room that a place is in, or 0
unsigned int RS_roomSetLights(int room, int is_directional); // turns the lights of a room on and returns those that were on, 10 bits each
LightList *RS_worldLightsGetList(); // the lights that are on
void RS_lightListUnpack(LightList *lights, unsigned int numbers); // sets them
void RS_portalFxFlashShield(PropModel *model, Room *room, int effect); // lets the glow flicker
void RS_renderStateSetAlphaScale(int scale, int bias); // what the last stage of a material does with its alpha while things glow: SCALE_BY_..., BIAS_...
void RS_roomDraw(Portals *portals, Room *room, float distance, int effect);

extern VisibleRoom rooms_to_visit[250]; // the rooms that are still to be looked at (RS_portalRenderCull)
extern unsigned char room_waiting_places[1024]; // for each room: 1 + its place in rooms_to_visit, or 0
extern unsigned short room_visible_places[1024]; // for each room: its place in PortalsData::visible

void RS_portalCalcPlane(Portals *portals, Portal *portal); // works out its plane
// Whether an opening is seen through a window, and which part of the picture it can be in.
int RS_portalGetWindow(PortalWindow *result, Portals *portals, ViewCamera *camera, const Portal *portal, Room *room, int is_start, int ignores_side);

void RS_portalProjectedShadowsDraw(Portals *portals, int view); // draws the round shadows
void RS_portalProjectedShadowsAdd(const Vec3 *place, float radius, ModelShade *shade);
ProjectedLight *RS_lightmapsGetProjectedLight(unsigned short room); // the light of a room, or 0
// Whether a line hits a room; for the search for hits (RS_collideAddTest).
int RS_portalsRayTest(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit);
int RS_portalsSweepTest(const Vec3 *start, const Vec3 *direction, float length, float radius, int flags, GroundHit *hit); // or comes this close to it
void RS_portalWorldTraceFindNearest(Portals *portals, const RoomPath *path, const Vec3 *place, Vec3 *result, Vec3 *direction); // the nearest place on the path; direction may be 0
RoomPath *RS_portalWorldTraceStartup(Portals *portals, const Room *room);
void RS_portalWorldTraceShutdown(RoomPath *path); // frees it
void RS_roomGridFree(Portals *portals);

PortalEffects *RS_portalFxCreate(Portals *portals, int flags, unsigned int kind); // makes them; kind: PORTAL_EFFECTS_...
void RS_portalFxFree(PortalEffects *effects); // frees them
void RS_portalFxUpdate(Portals *portals, PortalEffects *effects, float seconds); // the flashes or the fog
void RS_portalFxAddLights(Portals *portals, PortalEffects *effects); // lets the flashes light what is around them
void RS_portalFxDraw(Portals *portals, PortalEffects *effects, int view); // draws them
extern PortalEffects *portal_effects;
void RS_portalFxDrawPass(int view, int pass); // draws the glowing parts of the rooms that a view sees
void RS_portalFxSetBendMatrix(PortalEffects *effects); // sets up how the picture is seen through the gas
void RS_portalFxAllocCopyBuffers(); // makes the memory for the picture
void RS_portalFxFreeCopyBuffers(); // frees it
void RS_portalFxPrepareGlows(Portals *portals, int pass); // prepares the materials of all glowing models for a pass
void RS_portalGlowHide(PropModel *model); // the glow is not seen
void RS_portalGlowUseSphereTexture(PropModel *model); // it has its own texture
void RS_portalGlowUsePicture(PropModel *model); // it has the picture
void RS_portalGlowUseShieldTexture(PropModel *model); // it has the texture of the shield
int RS_portalsCanViewReachRoom(Portals *portals, int number, int view);
int RS_portalsIsRoomDoorVisible(Portals *portals, int number, int view);
int RS_lightmapsCountRooms(Portals *portals, int flags); // how many rooms get lightmaps, or 0 if they are off
void RS_lightmapsUpdate(PortalLightmaps *lightmaps, float seconds); // does nothing
PORTALprojectorSet *RS_portalProjectorsStartup(Portals *portals); // makes it
void RS_portalProjectorsShutdown(PORTALprojectorSet *projectors); // frees it
// Where a projector is and what it can light.
void RS_portalProjectorCalcBox(L3Dprojector *l3d_obj, Matrix34 matrix, Vec3 *center, float *radius, PortalBox *box);

int RS_portalRenderCull(Portals *portals, int view); // finds the rooms that a view sees; returns whether it sees what is outside
int RS_portalsFindCameraRooms(Portals *portals, const ViewCamera *camera, VisibleRoom *result, int max, int *is_outside, unsigned char *reachable_rooms);
int RS_portalsAddOutsideRooms(Portals *portals, const ViewCamera *camera, VisibleRoom *result, int count, int max, unsigned char *reachable_rooms);
void RS_roomCalcBounds(Portals *portals, Room *room); // works out its size
void RS_roomGetBox(PortalBox *result, const Room *room);
void RS_roomGetFloorCorners(Vec2 *points, Portals *portals, const Room *room); // makes the corners of an opening that is all of a room's floor
RoomGrid *RS_roomGridCreate(Portals *portals); // makes it
int RS_roomSearchNext(RoomSearch *search); // finds the next one; returns 0 if there is none
void RS_roomSearchStart(RoomSearch *search, Portals *portals, const Vec3 *place, int finds_outside, float margin);
int RS_roomListAdd(unsigned short *results, unsigned int max, unsigned short room, unsigned int count);
int RS_roomTouchesBox(const Room *room, const Vec3 *minimum, const Vec3 *maximum); // whether it reaches into a box
int RS_portalsFindRooms(Portals *portals, unsigned short *results, unsigned int max, const Vec3 *center, float radius, int flags);

}

// Finds the first room that a place is in, or 0.
inline Room *RS_findRoom(Portals *portals, const Vec3 *place)
{
    RoomSearch search;

    RS_roomSearchStart(&search, portals, place, 1, 0.0f);
    return RS_roomSearchNext(&search) ? search.room : 0;
}

// Finds the rooms that a sphere is in, or none if there is no sphere.
inline void PDLSystem::RS_findRooms(const Sphere *sphere)
{
    if (sphere)
        RS_portalLocationFindRooms(current_portals, &rooms, &sphere->center, sphere->radius < 0.001f ? 0.001f : sphere->radius);
    else
        rooms.count = 0;
}

// Prepares the materials of all glowing models for a pass.
inline void RS_prepareGlows(Portals *portals, int pass)
{
    PropModel *model = portals->models;

    for (unsigned int i = 0; i < portals->num_sector_shapes; i++, model++) {
        if (model->flags & PROP_HAS_GAS_SPHERE) {
            switch (pass) {
            case GLOW_PASS_PICTURE:
                RS_portalGlowUsePicture(model);
                break;
            case GLOW_PASS_HIDE:
                RS_portalGlowHide(model);
                break;
            default:
                RS_portalGlowUseSphereTexture(model);
                break;
            }
        } else if (model->flags & PROP_HAS_GAS_SHIELD) {
            switch (pass) {
            case GLOW_PASS_PICTURE:
                RS_portalGlowUsePicture(model);
                break;
            case GLOW_PASS_HIDE:
                RS_portalGlowHide(model);
                break;
            case GLOW_PASS_SHIELD:
                RS_portalGlowUseShieldTexture(model);
                break;
            }
        }
    }
}

// Whether a view sees a room.
inline int RS_isRoomVisible(unsigned int room, int view)
{
    return (current_portals->data->visible_rooms[view][room >> 3] >> (room & 7)) & 1;
}

// The same for the view that is drawn now.
inline int RS_isRoomVisible(unsigned int room) { return RS_isRoomVisible(room, current_view_number); }

// The opposite, for the view that is drawn now.
inline int RS_isRoomHidden(unsigned int room) { return !(current_portals->data->visible_rooms[current_view_number][room >> 3] & (1 << (room & 7))); }

// Whether a view could see a room from where it is.
inline int RS_isRoomReachable(unsigned int room, int view)
{
    return (current_portals->data->reachable_rooms[view][room >> 3] >> (room & 7)) & 1;
}

// How many bytes a set of rooms with one bit for each takes.
inline int RS_getRoomSetSize(int count) { return (count + 7) >> 3; }

// Adds the rooms that can be seen from one to a set.
inline void RS_addReachableRooms(Portals *portals, unsigned char *set, const Room *room, unsigned int size)
{
    const unsigned char *rooms = &portals->reachable_rooms[room->index * size];

    for (unsigned int i = 0; i < size; i++)
        set[i] |= rooms[i];
}

#endif
