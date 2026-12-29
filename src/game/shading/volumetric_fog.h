#ifndef VOLUMETRIC_FOG_H
#define VOLUMETRIC_FOG_H

// Fog in the shape of a model (OBJvolFog). RS_volFogLoadParams reads the settings from the level files (VolumetricFog/Rim
// Scale x ...).

#include "common.h"
#include "graphics_library.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

struct VolumetricFogSettings {
    unsigned short size; // how wide and high its pictures are
    unsigned char inside_strength; // how strong it is for a camera inside
    unsigned char thin_factor; // from outside: where it is thicker than this, it is stronger, whatever the noise there is
    int blurs_color; // the picture of its light is copied with a filter
    int no_density; // it is as strong everywhere, however thick it is
    float rim_scale_x; // the larger these two, the more of its rim is faint
    float rim_scale_y;
    float rotation_speed; // how fast the noise moves
    float fade_distance; // it starts to fade this far away; not above 0: never
    Color ambient; // its color where no light falls on it
    Color directional; // and what the first directional light of the view adds
    Color fresnel; // that it has where the noise is weak
    float auto_rim_scale_y; // is added to rim_scale_y at a distance of auto_rim_scale_d
    float auto_rim_scale_d;
    float pos_rim_scale_x; // how large the mask is; smaller near by
    float pos_rim_scale_y;
    unsigned char rim; // which texture volCloudRim<number>; 0 for volCloudRim
    unsigned char rim_count; // so many of them take turns (RS_volFogLoadParams)
    unsigned char unk_3a[2];
};

struct MiniInstance;
struct VolumetricFog;

// The pictures of a fog that RS_volumetricFogDrawPictures draws before the view itself.
struct VolumetricFogPictures {
    TextureObject density; // GX_TF_IA8: the noise on the front of the model as the brightness, that on its back as the alpha
    TextureObject light; // half as wide and high: the colors
    void *density_pixels; // 0: there are none
    void *light_pixels;
};

// What is kept for each view.
struct VolumetricFogView {
    Matrix34 view_matrix; // from the world to the camera that the pictures are drawn with: it looks at the middle of the fog
    Matrix34 texture_matrix; // from there to the pictures
    unsigned char is_inside; // the view's camera is in the fog
    unsigned char fade; // 0 while it is inside, 255 further away
    unsigned char alpha; // 0: too far away to be seen
    unsigned char unk_63[0x68 - 0x63];
    float distance; // from the camera
    VolumetricFog *next; // that is drawn in this view
    VolumetricFogPictures pictures;
};

struct VolumetricFog {
    VolumetricFogSettings settings;
    float noise_offset; // starts as a random number, so that not all fogs move their noise in the same way
    float radius;
    Vec3 position;
    Matrix34 *matrix;
    float fade_distance; // VolumetricFogSettings::fade_distance, or a very large number
    MiniInstance *model;
    VolumetricFogView views[2];
};

struct Material;
struct StageCounters;
struct Viewport;

// What all fogs share. RS_volumetricFogsInit makes it.
struct VolumetricFogs {
    int rim_uses[4]; // how many fogs use each of the next textures
    int mask_uses;
    Viewport *viewport;
    TextureObject rims[4]; // by VolumetricFogSettings::rim
    Material *materials[2]; // for the two pictures
    TextureObject mask;
    VolumetricFog *first[2]; // that are drawn, for each view
    VolumetricFog *sorted[32]; // the same for one view, the farthest first (RS_volumetricFogsDraw)
};

extern "C" {

extern VolumetricFogs *volumetric_fogs;
VolumetricFog *RS_volumetricFogCreate(MiniInstance *model, const VolumetricFogSettings *settings, Matrix34 *matrix, float radius);

void RS_volumetricFogLoadMatrices(VolumetricFog *fog, int only_pictures); // sets the texture matrices
void RS_volumetricFogDrawPictures(VolumetricFog *fog); // draws its pictures for the view that is drawn now, and has it drawn there
void RS_volumetricFogAddStages(VolumetricFog *fog, StageCounters *counters); // adds the stages for the fog to a material (RenderState::fog)
void RS_volumetricFogSetupLights(VolumetricFog *fog, int view, Matrix34 view_matrix, int tev_register); // sets up its light and colors
void RS_volumetricFogSetupDrawDistances(float near, float far); // sets up the graphics chip for writing distances into the alpha of the picture
void RS_volumetricFogDrawObjectDistances(VolumetricFog *fog); // draws the objects in it with that
// Sets up the drawing of its pictures over the view. texture: how thick the fog is, from RS_volumetricFogDrawInside, if has_distances.
void RS_volumetricFogSetupDrawInside(VolumetricFog *fog, TextureObject *texture, int view, int has_distances);
void RS_volumetricFogDrawInside(VolumetricFog *fog, int view); // makes the picture of how thick it is, and draws it for a camera that is in it
void RS_volumetricFogLoadNoiseMatrices(VolumetricFog *fog); // moves its noise
void RS_volumetricFogPicturesCreate(VolumetricFogPictures *pictures, unsigned int size); // gets the memory for them
void RS_volumetricFogPicturesFree(VolumetricFogPictures *pictures);

}

#endif
