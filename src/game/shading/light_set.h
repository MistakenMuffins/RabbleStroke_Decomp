#ifndef LIGHT_SET_H
#define LIGHT_SET_H

// The light sets: which light falls on the things that are drawn with them (shading/). level.h has the functions that make one and that choose the one in
// use.

#include "common.h"
#include "graphics_library.h"
#include "levels/level.h"
#include "shading/texture_priority.h"
#include "shading/tev.h"
#include "math/vector.h"

enum { LIGHT_SET_COUNT = 8, LIGHT_MAP_COUNT = 7, LIGHT_MAP_LIGHT_COUNT = 3 };

// The lights of a light set as a view sees them: what RS_lightSetMapsSetLights was given for what is drawn next.
struct LightMapView {
    unsigned char view; // its index: the number of its bit in all of LightMaps::changes. RS_sidePicturesSetLights always gives 0
    unsigned char light_count;
    Matrix34 *view_matrix;
    Matrix34 *light_matrix; // LightSet::light_matrix
    Color colors[LIGHT_MAP_LIGHT_COUNT]; // a: the average of the other three
    Vec3 directions[LIGHT_MAP_LIGHT_COUNT];
};

// What the pictures 3 and 5 were made with: with one light, they are only done again if it has changed.
struct LightMapHistory {
    Color diffuse_color;
    unsigned char diffuse_light_count;
    Color shiny_color;
    unsigned char shiny_light_count;
    unsigned char rim_diffuse_atten; // these three are of LightMaps::settings
    unsigned char rim_intensity;
    float rim_angle;
};

// What a light set needs if its light comes from pictures.
struct LightMaps {
    LightMapSettings settings; // the same kind as in the registry (GAME::light_map)
    LightMapView lights;
    LightMapHistory history;
    unsigned short made_pictures; // a bit for each picture that there is
    unsigned short valid_pictures; // a bit for each picture that is right for this view
    unsigned char changes[LIGHT_MAP_COUNT]; // for each picture: the views that it has to be done again for, one bit for each
    TextureObject textures[LIGHT_MAP_COUNT];
    void *pictures[LIGHT_MAP_COUNT]; // or 0
};

// 0x90 bytes. Each one has its own bit, which stands for it in calls like RS_lightSetUse.
struct LightSet {
    unsigned char flags; // LIGHT_SET_...
    LightColor ambient_color; // of what no light reaches
    float normal_bending;
    unsigned char full_brightness;
    unsigned char has_direction; // a light of the set gives it its direction
    unsigned char bit; // its own, see used_light_set_bits
    unsigned char unk_f;
    LightMaps *maps; // or 0
    // Which way its light shines, in the world, 1 long. RS_lightSetsUpdateDirections takes it from the light with FRAME_LIGHT_MAIN, for each view again. The shadows get theirs
    // from the set that is in use, only steeper if it is very flat (RS_shadowsUpdateLight), unless they have one of their own (RS_shadowsSetSettings).
    Vec3 direction;
    Vec3 view_direction; // the same as the view sees it
    Matrix34 light_matrix; // from the world to the light, for the light set's maps
    Matrix34 bent_normal_matrix; // for RS_meshDrawSetNormalMatrix, if there is LIGHT_SET_BENDS_NORMALS
    const char *name;
};

// MaterialSetup::color_scale for what a light set shines on.
inline int RS_getColorScale(const LightSet *set)
{
    if (set->flags & LIGHT_SET_SCALE_2)
        return SCALE_BY_2;
    if (set->flags & LIGHT_SET_OVERBRIGHT)
        return SCALE_BY_4;
    return SCALE_BY_1;
}

enum { FRAME_LIGHT_DIRECTION = 1, FRAME_LIGHT_POINT = 2, FRAME_LIGHT_SPOT = 3 }; // FrameLight::kind
enum {
    FRAME_LIGHT_MAIN = 1, // the light whose number goes into main_light_number: bump maps are lit by it
    FRAME_LIGHT_IMPORTANT = 2, // is sorted before the others, and never put together with another one
    FRAME_LIGHT_SCATTERED = 4 // it is the sun with the haze on: RS_lightsSetScatteringColor gives it its color
}; // FrameLight::flags
enum { MAX_LIGHT_VIEWS = 2, ALL_VIEWS = 255 };

struct Viewport;

// A light that is made again for every frame (0x3c bytes).
struct FrameLight {
    unsigned char kind; // FRAME_LIGHT_...
    unsigned char flags;
    unsigned char light_sets; // which ones it belongs to, one bit for each
    unsigned char view; // the only one that it is for, or ALL_VIEWS
    unsigned short number; // its place in frame_lights
    short chip_number; // its place in the array of LightObject for the graphics chip
    unsigned short views; // those that see it, one bit for each
    float distances[MAX_LIGHT_VIEWS]; // from each view; the nearest lights are used first
    unsigned char brightness[MAX_LIGHT_VIEWS]; // for each view: far away a light gets darker
    Vec3 position;
    Vec3 direction;
    float radius;
    float angle; // of a FRAME_LIGHT_SPOT
    Color color;
};

extern "C" {

extern FrameLight *frame_lights; // all lights of this frame
extern unsigned int frame_light_count; // how many there are
extern unsigned int max_frame_lights; // and how many there may be
extern unsigned int light_buffer_index; // which of the buffers of light_buffer_count is used in this frame
extern unsigned int light_buffer_count;
extern int used_buffer_lights; // how many of its lights are used already
extern LightObject *light_buffers[3]; // the buffers
extern unsigned int view_light_count; // how many lights the view sees that is drawn now
extern unsigned char view_light_numbers[]; // their numbers, the nearest one first
extern unsigned int light_view_count; // how many views there are
extern unsigned char are_point_lights_halved; // whether light set 1 has LIGHT_SET_OVERBRIGHT: point lights have half the brightness then
extern float full_light_distance; // a light that is nearer has its full brightness,
extern float max_light_distance; // one that is farther away than this is not used
extern float light_distance_scale; // 1 / the difference of the two

// What a light is, for the graphics chip.
void fn_7F6390A8(LightObject *light, float a0, float a1, float a2, float k0, float k1, float k2); // both of the next two at once
void fn_7F6390C4(LightObject *light, float a0, float a1, float a2); // how the brightness goes with the angle
void fn_7F6390D4(LightObject *light, float k0, float k1, float k2); // how it goes with the distance
void fn_7F6390E4(LightObject *light, float angle, int function); // the same by one of the kinds of spot lights: SPOT_
void fn_7F639274(LightObject *light, float distance, float brightness, int function); // and by one of the kinds for the distance: DISTANCE_
void fn_7F639344(LightObject *light, float x, float y, float z); // where the light is
void fn_7F639354(LightObject *light, float x, float y, float z); // where it shines
void fn_7F639370(LightObject *light, Color color);
void fn_7F63937C(const LightObject *light, int chip_light); // gives the light to the chip as one of its eight
void fn_7F6393F8(int number, int chip_light); // the same, but the chip takes it from the array of ARRAY_LIGHTS

void RS_lightObjectSetRing(LightObject *light, float angle, float softness); // makes it a spot light with a bright ring
void RS_lightObjectSetRadius(LightObject *light, float radius); // how fast it gets darker with the distance
void RS_lightsLoadForView(int view); // before a view is drawn: gives the graphics chip the lights that it sees, and sorts them
void RS_lightsInit(int max_count, unsigned int buffer_count, unsigned int view_count, float distance);
void RS_lightsFree(); // frees everything
void RS_lightsClear(); // before a frame: no lights
void RS_chipLightsForgetFrameLights(); // the chip has none of the lights any more
void RS_lightsUseOnly(const LightObject *light, const LightObject *second_light); // draws with these lights only; the second one can be 0
void RS_mtxFromZAxis(Matrix34 result, const Vec3 *direction); // makes a matrix whose z axis is direction

FrameLight *RS_lightAddPlaced(unsigned char light_set, int flags, const Color *color, const Vec3 *position, float size, int view);
FrameLight *RS_lightNew(int light_set); // the next free light of this frame, or 0. UNUSED: light_set, never read
FrameLight *RS_lightsGetAll(unsigned int *count);

extern LightSet all_light_sets[LIGHT_SET_COUNT];
extern unsigned char used_light_set_bits; // the bits of those that are used
extern unsigned char current_light_set_bit; // the bit of the one that is drawn with now
extern LightSet *current_light_set; // that one, see RS_lightSetUse
extern Vec3 default_light_direction; // the direction of the light of a set without lights: down

LightSet *RS_lightSetFind(int light_set); // the one with this bit; what is behind the last one if there is none
LightColor *RS_lightSetGetAmbientColor(int light_set);
LightSet *RS_lightSetGet(int light_set); // the light set itself
int RS_lightSetGetColorScale(int light_set);
void RS_lightSetsFreeMaps(); // frees the pictures of all sets
void RS_lightSetsRedrawMaps(); // has all pictures of all sets done again
void RS_lightSetMapsFree(LightMaps *maps, int keeps_object); // frees the pictures and, if not kept, the object
void RS_lightSetMapsMarkAll(LightMaps *maps);
bool RS_lightSetMapsRedraw(LightMaps *maps, int pictures, const char *name); // has them drawn again, else as RS_lightSetMapsRequest
bool RS_lightSetMapsUpdate(LightMaps *maps); // draws the pictures that are not right for the view any more; returns 1 if there are any
// Draws pictures. directions: those of the lights for the view, or for light_matrix.
void RS_lightSetMapsDraw(LightMaps *maps, const Vec3 *directions, const Vec3 *view_directions, int pictures, int kind);
LightMaps *RS_lightSetMapsCreate(float anisotropic_angle, float anisotropic_width, unsigned char anisotropic_diffuse_atten, float rim_angle,
        unsigned char rim_diffuse_atten, unsigned char rim_intensity); // makes one
void RS_lightSetMapsSetLights(LightMaps *maps, unsigned char view, Matrix34 *view_matrix, Matrix34 *light_matrix, unsigned char light_count,
        const Color *colors, const Vec3 *directions);
// Makes these pictures, one bit for each. name: of the light set, never used. Both return whether something was drawn.
bool RS_lightSetMapsRequest(LightMaps *maps, int pictures, const char *name);
void RS_lightSetsInit(); // removes all light sets
void RS_lightSetsCollectLights(int view); // before a view is drawn: gives its lights to all sets with pictures
// Sets the picture of the light set in use that a material needs, or the last one without a material
void RS_lightSetLoadMap(const Material *material, int texture_map);
void RS_renderStateForgetView();
void RS_meshDrawSetNormalMatrix(Matrix34 matrix); // LightSet::bent_normal_matrix, or 0

// How the pictures are drawn: a ball with the light on it, as seen from the front.
struct LightMapCamera {
    Viewport *viewport;
    void *ball; // display list
    unsigned int ball_size; // in bytes
    Matrix34 matrix;
    unsigned short size; // of a picture, in pixels
    Vec3 place; // of the camera
    Vec3 ball_place;
};

extern LightMapCamera *light_map_camera;

// The three sorts of pictures, one bit for each picture of LightMaps: the plain light, a bright ring around it, and a rim.
enum { DIFFUSE_PICTURES = 1 | 8 | 64, ANISOTROPIC_PICTURES = 2 | 16, RIM_PICTURES = 4 | 32 };

// Which picture of each sort RS_lightSetMapsDraw makes for its kind (0: as the view sees the lights, 1: with a camera of its own, 2: in the direction of the
// light); -1: none.
extern const signed char diffuse_picture_numbers[3];
extern const signed char anisotropic_picture_numbers[3];
extern const signed char rim_picture_numbers[3];

void RS_lightSetMapsInit(int size, unsigned int step_count); // makes it; step_count: how fine the ball is

// Colors along a line, as a texture that goes over from one to the next from its top to its bottom.
enum { MAX_RAMP_COLORS = 7 };
enum { RAMP_WIDTH = 4, RAMP_HEIGHT = 64 }; // of the texture, in pixels

// The colors alone.
struct RampColors {
    signed char count;
    float places[MAX_RAMP_COLORS]; // of the colors, from 0 to 1
    Color colors[MAX_RAMP_COLORS];
};

struct ColorRamp : RampColors {
    void *pixels;
    TextureObject texture;
};

ColorRamp *RS_colorRampCreate(unsigned char count, const float *places, const Color *colors);
void RS_colorRampFree(ColorRamp *ramp);
void RS_colorRampUpdate(ColorRamp *ramp, float seconds); // does nothing
void RS_colorRampDraw(const TextureObject *texture, const RampColors *ramp); // draws its texture

}

// The next free light of this frame, or 0. RS_lightNew does the same.
inline FrameLight *RS_newFrameLight()
{
    if (frame_light_count == max_frame_lights)
        return 0;
    return &frame_lights[frame_light_count++];
}

// Whether nothing uses this light set.
inline int RS_isLightSetFree(unsigned int i)
{
    return !(used_light_set_bits >> i & 1);
}

#endif
