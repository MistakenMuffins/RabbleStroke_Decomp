#ifndef WATER_H
#define WATER_H

#include "math/vector.h"

#include "common.h"

enum { REFLECTION_MAP_COLORS = 4 };

// The water of a level. The settings are those in the registry of the level ("Water/Rotation Speed", "Water/Spot/Planar Scale X" ...), which
// RS_registryLoadEnvironment reads.
struct WaterSettings {
    int enable_spot; // the bright spot of the sun
    int enable_shadows; // the shade that the vertices have makes the water darker
    int force_solid; // it is not mixed with what is under it
    float bump_scale_a; // how often the waves repeat: those of the first layer and for the reflections of models,
    float bump_scale_b; // and those of the second layer
    float bump_strength_0; // how far the waves bend the reflection map,
    float bump_strength_1; // and the bright spot
    float bump_counter_scale; // how much less they do that if the camera is near the water
    Color specular_color; // of the light on the waves and of the bright spot
    unsigned char specular_strength; // how steep a wave has to be before it gets that light: the higher, the less light there is
    float specular_counter_scale; // how much steeper if the camera is near the water
    unsigned char max_alpha; // 255: the opacity of the water stays as it is, else it is multiplied with this
    Color reflection_map_tint; // the reflection map is multiplied with it
    float planar_scale_x; // how large the bright spot is: across the direction to the sun,
    float planar_scale_y; // and along it
    Color cloud_sub_color; // is taken away from the reflection map where a shadow is
    float rotation_speed; // of the reflection map, in degrees per second
    // "Water/Reflections"
    unsigned char reflection_enable; // these four are for the reflections of models
    unsigned char reflection_alpha;
    float reflection_bump_strength;
    float reflection_bump_scale; // is multiplied with bump_scale_a
    // "Water/Vertex_Generation"
    float clearness; // the larger it is, the deeper one sees into the water
    float normal_scale; // the height of its normals
    // "Water/Simulation": the waves
    float update_dist_scale; // these two: how much more seldom they are worked out the farther away the ground is, and the faster the camera moves
    float update_speed_scale;
    unsigned char velocity; // how much the speed of a place changes its height in one step
    unsigned char equal_force; // how strongly each place is pulled to the middle height,
    unsigned char pull_force; // and to the height of the places around it
    unsigned char pos_filter; // how much of its height a place keeps when the waves are smoothed; 255: all
    unsigned char vel_filter; // the same for its speed
    float seed_amount; // how many drops fall in 60 steps
    float seed_amount_rain;
    float seed_size;
    float seed_size_rain;
    int soft_seed; // the drops only change the speed of the water, not its height
    unsigned char wind_basic_force; // see RS_waterShaderStepWaves
    unsigned char wind_on_strength; // how much stronger the wind gets at most
    float wind_delay_time; // how long it takes until it gets stronger; 0: never
    float wind_on_time; // and how long that lasts
    // "Water/Reflection_Map": a picture of a sky with clouds
    union {
        Color reflection_map_colors[REFLECTION_MAP_COLORS]; // from the middle of the map to its edges
        struct {
            Color reflection_map_color_a;
            Color reflection_map_color_b;
            Color reflection_map_color_c;
            Color reflection_map_color_d;
        };
    };
    unsigned int cloud_count;
    float gradient_displace; // how much noise the rings of these colors have
    // The clouds. These are pairs: the smallest value, and how much is added to it at most, at random
    float cloud_len_bias;
    float cloud_len_random;
    float cloud_alpha_bias;
    float cloud_alpha_random;
    float cloud_thickness_bias;
    float cloud_thickness_random;
    float cloud_dist_bias;
    float cloud_dist_random;
    float reflection_map_pull_in; // how fast the map goes to its edges with the distance
    // How wide and high these are, in pixels. Not in the registry.
    unsigned short wave_texture_size;
    unsigned short reflection_map_size;
};

extern "C" float RS_landscapeGetWaterHeight(); // how high the water is; far down if the level has none

#endif
