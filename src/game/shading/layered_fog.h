// The fog that lies in layers over a landscape (0x498 bytes). RS_layeredFogCreate makes the only one. RS_registryLoadEnvironment reads the
// settings from "LayeredFog" in the registry.
#ifndef LAYERED_FOG_H
#define LAYERED_FOG_H

#include "common.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

struct StageCounters;
struct ViewCamera;

// In LayeredFog::flags; RS_registryLoadEnvironment sets them.
enum {
    LAYERED_FOG_ON = 0x1,
    LAYERED_FOG_EXPLICIT = 0x2, // "Explicit Mode": whoever draws something says whether it is in the fog
    LAYERED_FOG_SECOND_LAYER = 0x4, // there are two layers with colors of their own; the setting is called "Second Layer Enable"
    LAYERED_FOG_COLOR_MODE = 0x8, // "Enable Color Mode": its color depends on distance and height
    LAYERED_FOG_DENSITY_MODE = 0x10, // "Enable Density Mode": swirls move through it
    LAYERED_FOG_XY_MODE = 0x20, // "Enable XY Mode": its height does not matter
    LAYERED_FOG_PER_LAYER_NEAR_FAR = 0x40, // "Enable Per Layer NearFar": each layer has distances of its own
    LAYERED_FOG_SQUARED = 0x80 // its texture gets thicker with the square of the distance; "Enable Old Fog Function"
};

enum { LAYERED_FOG_LAYERS = 2, LAYERED_FOG_VIEWS = 2 };
enum { LAYERED_FOG_ALL_VIEWS = (1 << LAYERED_FOG_VIEWS) - 1 }; // for LayeredFog::new_colors
enum { LAYERED_FOG_TEXTURE_SIZE = 48 }; // how wide and high the texture of a view is
enum { SWIRL_TEXTURE_SIZE = 64, SWIRL_COLOR_COUNT = 256 };
// The colors of a layer: "Color Up Near", "Color Up Medium", "Color Up Far", and the same for "Medium" and "Down".
enum { LAYERED_FOG_COLOR_COLUMNS = 3, LAYERED_FOG_COLORS = 9 };

struct FogLayer {
    float top_level;
    float bottom_level; // below the top, or above it for fog that gets thicker upwards
    float in_offset; // the camera counts as so much lower for LayeredFog::inside
    float near_distance; // where it begins, with LAYERED_FOG_PER_LAYER_NEAR_FAR
    float far_distance; // and where it is thickest
    // Between two heights the fog goes from one row of colors to the next.
    union {
        Color colors[LAYERED_FOG_COLORS]; // the same nine, by their number
        struct {
            Color color_up_near;
            Color color_up_medium;
            Color color_up_far;
            Color color_medium_near;
            Color color_medium_medium;
            Color color_medium_far;
            Color color_down_near;
            Color color_down_medium;
            Color color_down_far;
        };
    };
};

struct FogMove {
    float x;
    float z;
};

struct LayeredFogSettings {
    float near_distance;
    float far_distance;
    unsigned char max_intensity;
    float repeats; // from here on for LAYERED_FOG_DENSITY_MODE: how often its texture repeats in one unit
    float anim_speed;
    FogMove move; // per second
    float strength_near_far; // how much the swirls change it
    float strength_top_down;
    float color_center_near_far; // where the "Medium" colors are, 0 to 1
    float color_center_top_down;
    FogLayer layers[LAYERED_FOG_LAYERS];
};

// What is saved for a cutscene.
struct LayeredFogState {
    int flags; // LAYERED_FOG_...
    unsigned char is_saved; // saved has something. UNUSED: nothing reads it
    float blend; // between the two settings: 1 is the first one
    float blend_from; // RS_layeredFogStartBlend lets blend go from one to the other
    float blend_to;
    float blend_progress; // 0 to 1
    float blend_speed; // per second
    LayeredFogSettings settings[2];
    LayeredFogSettings current; // a mix of both
};

struct LayeredFog : LayeredFogState {
    unsigned short texture_width;
    unsigned short texture_height;
    unsigned int texture_size; // in bytes
    float texel_width; // 1 / texture_width
    float texel_height;
    unsigned char is_upright[LAYERED_FOG_LAYERS]; // the top of the layer is above its bottom
    unsigned char layer_count;
    unsigned char is_second_thicker; // the camera is at least as deep in the second layer as in the first one: it is drawn last
    unsigned char new_colors; // one bit for each view: the colors of its texture are wrong
    float offset_x; // how far the swirls have moved
    float offset_z;
    float time; // of the swirls
    TextureObject swirl_texture; // "fog indirect"
    PaletteObject swirl_palette;
    unsigned short *swirl_colors; // of that palette, see RS_layeredFogMakeSwirlPalette
    Matrix34 swirl_matrix;
    void *textures[LAYERED_FOG_VIEWS]; // for each view: distance from left to right, height from top to bottom
    TextureObject texture; // "fog gradient"
    float inside[LAYERED_FOG_VIEWS]; // for each view: how far the camera is in the fog, 0 to 1
    unsigned char intensity[LAYERED_FOG_VIEWS]; // max_intensity when its texture was made
    unsigned char saved[sizeof(LayeredFogState)]; // by RS_layeredFogPushConfig, not aligned
};

extern "C" {

extern LayeredFog *current_layered_fog;

void RS_layeredFogCreate();
void RS_layeredFogReset(); // the usual settings again, and off
void RS_layeredFogUpdateSwirls(); // updates the swirls for one frame of the picture
void RS_layeredFogUpdate(int view); // makes everything ready for drawing a view
// Which layers something is in, one bit for each, as an argument of RS_materialSetupDraw. is_in_fog is for LAYERED_FOG_EXPLICIT, the height and the radius for all others.
unsigned char RS_layeredFogObjectMask(int is_in_fog, float height, float radius);
// Adds the stages for these layers to a material. fades: what is drawn also gets more transparent in the fog.
void RS_layeredFogAddStages(StageCounters *counters, int layers, int fades);
void RS_layeredFogMixSettings(LayeredFog *fog, float blend); // works out current
void RS_layeredFogBuildTexture(LayeredFog *fog, int view, unsigned char max_intensity, float inside);
Color RS_layeredFogTexelColour(const LayeredFog *fog, unsigned int x, unsigned int y);
unsigned char RS_layeredFogTexel(const LayeredFog *fog, float x, float y, float inside, unsigned char limit);
void RS_layeredFogSetSettings(const LayeredFogSettings *settings, int second); // sets one of the two settings
int RS_layeredFogSetFlags(int flags); // sets the flags and returns what they were
void RS_layeredFogStartBlend(float blend, float seconds); // changes from one of the settings to the other in so many seconds
void RS_layeredFogPushConfig(); // saves the settings and how far they are mixed
void RS_layeredFogPopConfig(); // and takes them back
void RS_layeredFogAdvanceTime(float seconds);
void RS_layeredFogLoadSecondColor(); // sets the color of the second layer for the graphics chip
void RS_layeredFogMakeSwirlPalette(unsigned short *colors, unsigned int time); // makes the palette of the swirls
void RS_layeredFogUpdateBlend(LayeredFog *fog, float seconds); // updates blend
// Makes the matrix from a place in the view to one in the fog's texture.
void RS_layeredFogMakeMatrix(Matrix34 result, ViewCamera *camera, float top, float bottom, float near_distance, float far_distance, int ignores_height);

}

#endif
