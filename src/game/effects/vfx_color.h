#ifndef VFX_COLOR_H
#define VFX_COLOR_H

#include "math/vector.h"

// The colors of a level's effects, from vfxColors/<effect> in the registry (vfxColors/<level part>/<effect> is looked for first).
// hmap is the height map, the ground of the level.

enum VfxColorEffect {
    VFX_COLOR_SURFACEDUST,
    VFX_COLOR_SURFACEDIRT,
    VFX_COLOR_SCORCHMARKS,
    VFX_COLOR_FOOTPRINTS,
    VFX_COLOR_WATER,
    VFX_COLOR_MISSILESMOKE,
    VFX_COLOR_SMOKE,
    VFX_COLOR_SURFACEDEBRIS,
    VFX_COLOR_CRAFTDUST_LAND,
    VFX_COLOR_CRAFTDUST_WATER,
    VFX_COLOR_COUNT
};

struct VfxColor {
    Color color;
    int enable;
    int passthrough; // the effect keeps its own color
    int ignores_scattering;
    int use_hmap_if_available; // takes the color of the ground instead
    int randomize_color_if_no_hmap;
    int random_hmap_color;
    int random_alpha;
    unsigned char alpha_min;
    unsigned char alpha_max;
    unsigned char unk_22[2];
    float rnd_hue_scale;
    float min_sat_scale; // saturation
    float max_sat_scale;
    float min_bri_scale; // brightness
    float max_bri_scale;
    float hmap_min_scale; // brightness of the ground's color
    float hmap_max_scale;
};

// What the effects are set up for: the level, and what time of the day it is in it.
struct VfxLevel {
    int number; // of the level
    short part;
    signed char time_count; // so many times of the day have effects of their own: 4 in the training level, 1 in the others
    signed char time; // a TIME_...; 0 with only one
};

extern "C" {

extern VfxLevel vfx_level;
extern const char *const vfx_time_names[4]; // the names of the times of the day in the registry
extern const char *const vfx_color_names[VFX_COLOR_COUNT]; // the names of the effects there

extern VfxColor vfx_colors[VFX_COLOR_COUNT];

void RS_vfxColorLoadParams(); // reads them

int RS_landscapeSampleColor(Color *color, const Vec3 *position); // the color of the ground there; returns whether there is one
void RS_fxColorRandomizeRange(Color *color, float hue, float min_saturation, float max_saturation, float min_brightness,
    float max_brightness); // changes it at random
int RS_vfxColorGet(Color *color, int effect, const Vec3 *position);
int RS_vfxColorGetAtPlace(Color *color, int effect, const Vec3 *position); // calls RS_vfxColorGet
int RS_vfxColorIsEnabled(int effect); // whether it has a color

}

#endif
