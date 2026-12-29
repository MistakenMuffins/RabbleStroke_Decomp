#ifndef VEGETATION_SETTINGS_H
#define VEGETATION_SETTINGS_H

// A level's settings for its forest (vegetation.h). RS_registryLoadEnvironment reads them from the registry of the level under "Vegetation".

#include "common.h"
#include "math/vector.h"

// Between these two distances something fades. RS_vegetationSetFades leaves them out if end is not larger than start.
struct VegetationFade {
    float start;
    float end;
};

struct VegetationSettings {
    int pictures_have_two_lights; // the second light of the level shines on the trees and ferns in their pictures, too
    int canopy; // there is a flat roof of leaves high over the ground (RS_vegetationDrawCanopyStrips)
    int fern_layer; // a layer of ferns covers the ground under the trees (RS_vegetationDrawFernLayerStrips)
    int clamp_fern_heights; // which layers of the fog the ferns are in goes by min_fern_height and max_fern_height; else they are in all of them
    int fade_out_close_ferns; // right in front of the camera, by fern_from_nothing
    int branch_occlusion; // branches that nearer trees hide are not drawn
    int uses_sprites; // there are no trees, only ferns, which stand at fixed places: those of the level data, and random ones (RS_placedPlantsInit)
    int dynamic_rim; // the trees have a rim of light in their pictures (RS_vegetationSetPictureRim)
    // "Vegetation/Trees" and "Vegetation/Ferns"
    unsigned short max_trees_in_a_meta_tile; // in a square of the ground of the size of Vegetation::cell_size
    unsigned short max_drawn_geometry_trees; // these two: how many there is room for in the lists of what is drawn, as models and as pictures
    unsigned short max_drawn_sprite_trees;
    float clip_dist; // trees that are seen as models and are nearer than this are cut off where they stick out of the picture
    float clip_sprite_dist; // 0: those that are seen as pictures are not cut off. Nothing else is done with it
    VegetationFade tree_to_sprite; // from the model to the picture
    unsigned short max_ferns_in_a_meta_tile;
    unsigned short num_pre_render_ferns; // nothing reads it
    unsigned short max_drawn_geometry_ferns;
    unsigned short max_drawn_sprite_ferns;
    unsigned short max_num_drawn_ferns; // nothing reads it
    float fern_sway; // how far the ferns sway in the wind; 0: not at all (RS_vegetationMakeBundles)
    float min_fern_height;
    float max_fern_height;
    VegetationFade fern_to_sprite[2]; // for each shader
    VegetationFade fern_to_nothing[2]; // from the picture to nothing
    VegetationFade fern_from_nothing; // the ferns that are close by
    // "Vegetation/Canopy"
    float canopy_height; // these two: above LandscapeData::corner
    float canopy_spot_height; // where the light is that shines down on it, always over the camera (RS_vegetationSetupCanopy)
    float canopy_spot_cutoff; // the angle at which there is no more of that light, in degrees
    unsigned short random_scale_count; // how many heights the trees, and the ferns of uses_sprites, can have, from
    float min_rnd_y_scale; // this one
    float max_rnd_y_scale; // to this one
    unsigned char tree_geom_alpha; // these two with uses_sprites: the alpha of the ferns that are seen as models,
    unsigned char tree_sprite_alpha; // and that of their pictures
    union {
        struct {
            float tree_top_light_pitch;
            float tree_top_light_yaw;
        };
        LightAngles tree_top_light_angles; // the same, for LEVEL_L_01_Yavin::RS_setLights
    };
    Color tree_top_light_color;
    // From here on: with uses_sprites
    float lying_plants_max_angle; // so far do plants that lie on the ground lean over at most, in degrees, even if the ground is steeper (RS_placedPlantSetRotation)
    float random_plants_min_height; // no random plants on ground that is lower
    float random_plants_min_x; // these four: the area that they are in
    float random_plants_min_z;
    float random_plants_max_x;
    float random_plants_max_z;
    // For RS_fernTouchesBall, which takes a fern for two balls, an upper one and a lower one. The first two arrays are for
    // the ferns that stand, the other two for those that lie on the ground (the last shader). Places: 1: in the middle of the fern, 0: only touching it, from above or
    // from below. Sizes: the radius, for a fern with a radius of 1.
    float standing_places[2];
    float standing_sizes[2];
    float lying_places[2];
    float lying_sizes[2];
    unsigned char pictures_same_in_all_parts; // all parts of the level use the files with the pictures of part 0
};

#endif
