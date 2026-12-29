#ifndef LIGHT_SCATTERING_H
#define LIGHT_SCATTERING_H

#include "common.h"

// How the light scatters in the air of a level: the haze. RS_registryLoadEnvironment reads it from the registry of the level, "Scattering" and the groups in it.
struct LightScattering {
    int is_on;
    int enable_space_mode;
    int enable_skydome_only;
    int enable_clouds_only;
    float sun_intensity;
    float terrain_ref_r;
    float terrain_ref_g;
    float terrain_ref_b;
    float terrain_ref_intensity;
    float atmo_density;
    float sun_size;
    float haze_particles;
    float atmo_haze_contribution;
    float distance_offset;
    float distance_scale;
    // "Scattering/Skyblending"
    unsigned char skyblending_mode;
    float skyblending_bias;
    float skyblending_scale;
    float skyblending_clamp;
    // "Scattering/Tweaks"
    float sun_size_tweak;
    float haze_tweak_r;
    float haze_tweak_g;
    float haze_tweak_b;
    float sky_darkzone_pushout;
    float color_tweak_r;
    float color_tweak_g;
    float color_tweak_b;
    float sun_color_tweak_r;
    float sun_color_tweak_g;
    float sun_color_tweak_b;
    unsigned char direction_intensity;
    // "Scattering/Clouds"
    float before_sun_radius;
    Color base_color; // its last byte is a setting of its own: "scatterColorStrength"
    Color outline_color;
    Color before_sun_color;
    Color shine_color;
    short edge_thickness;
};

extern "C" void RS_scatteringSetDefaults(LightScattering *scattering); // sets the usual values

#endif
