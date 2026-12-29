#ifndef TILE_SETTINGS_H
#define TILE_SETTINGS_H

// A level's settings for the ground that is put together from square tiles (tile_map.h).

enum { MAX_BUILDING_DETAILS = 4 };

// How far away the next simpler model of a building begins to appear, and from where on there is only that one: "Fade LOD %ld Start", "... End".
struct TileFadeDistances {
    float start;
    float end;
};

struct TileSettings {
    int quads_follow_landscape; // the flat pictures of tiles far away sink with the horizon, like the landscape around them
    unsigned char unk_4[0x8 - 0x4];
    int culls_trench; // draws less on both sides of the map while the camera is down in the trench: "Trench Culling"
    unsigned short max_quad_tiles; // "Max Quad Tiles"
    float fade_start; // from here on a tile fades into its simple model: "Tile LOD Fade Start"
    float fade_end; // "Tile LOD Fade End"
    float emboss_depth_scale; // TileInfo::emboss_scale for something far away is this + emboss_depth_scale_bias
    float emboss_depth_scale_bias; // and for something right in front of the camera
    float emboss_off_distance; // "Emboss Off Distance"
    float normal_general_bend; // these three bend the normals of the flat pictures: "Normal General bend", "Normal Height bend", "Normal bend bias"
    float normal_height_bend;
    float normal_bend_bias;
    unsigned char far_building_count; // how many there are in far_buildings
    unsigned char far_buildings[1]; // buildings that keep their detail for longer
    unsigned char building_details; // how many models a building has at most; 0: 5 of them. "Max LOD" in the registry of the level
    TileFadeDistances building_fades[MAX_BUILDING_DETAILS];
    float color_lod_bias; // the registry of the level calls it that
    float building_shadow_length;
};

#endif
