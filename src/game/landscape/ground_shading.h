#ifndef GROUND_SHADING_H
#define GROUND_SHADING_H

// Sets up the graphics chip for drawing the ground, one strip of up to three materials at a time.

#include "landscape/landscape.h"
#include "shading/projected_light.h"
#include "shading/tev.h"

// From a place on the ground to one in a texture.
struct TextureMatrix {
    float rows[2][4];
};

// In LandscapeData::flags, which the constructor of GroundTextures gets.
enum {
    GROUND_HAS_BUMPS = 4, // these two: materials with a relief_texture
    GROUND_HAS_EMBOSS = 8,
    GROUND_FOG_BY_STRIP = 0x10, // only strips with GROUND_KEY_HAS_FOG are drawn with the layered fog, else all of them
    GROUND_HAS_HOLES = 0x20,
    GROUND_CLOUDS_IN_ALPHA = 0x80
};

// The textures of the ground of a level, and how large each one is (0xb8 bytes).
struct GroundTextures {
    LandscapeMaterial *materials;
    LandscapeTexture *textures;
    TextureObject *blends; // where each of two or three materials is, across a cell
    TextureObject *emboss; // these four are for the whole ground and may be 0
    float emboss_matrix[2][4];
    TextureObject *bumps;
    float bump_matrix[2][3]; // for the indirect stage
    float emboss_depth;
    TextureObject *far_detail;
    unsigned char replaces_far_detail; // LandscapeSettings::replace_far_detail_map
    unsigned char unk_55[3];
    float far_detail_matrix[2][4];
    TextureObject *clouds; // whose shadows move over the ground
    Vec2 cloud_speed; // along x and z
    TextureMatrix cloud_matrix;
    ProjectedLight *cloud_light; // instead of the texture of the clouds
    unsigned char has_fog_by_strip; // GROUND_FOG_BY_STRIP
    unsigned char has_material_relief; // emboss or bumps
    unsigned char has_material_bumps; // GROUND_HAS_BUMPS
    unsigned char has_material_emboss; // GROUND_HAS_EMBOSS
    unsigned char has_holes; // GROUND_HAS_HOLES
    unsigned char has_relief; // from the materials, or emboss or bumps: emboss_matrix is used
    unsigned char clouds_are_in_alpha; // GROUND_CLOUDS_IN_ALPHA: the shadows of the clouds are in the alpha of the texture
    unsigned char unk_af;
    float bump_scale; // that bump_matrix is made for
    float texture_weight; // LandscapeSettings::texture_weight

    GroundTextures(LandscapeMaterial *materials, LandscapeTexture *textures, TextureObject *blends, unsigned short flags) NAMED(GroundTextures__ctor);

    // Whether anything of the ground has bumps or is embossed: all of it, or one of its materials.
    int RS_hasBumps() const { return bumps || has_material_bumps; }
    int RS_hasEmboss() const { return emboss || has_material_emboss; }
};

enum { GROUND_MATERIAL_COUNT = 3 };

// How the ground is drawn, one bit for each thing.
enum {
    GROUND_DRAW_RELIEF = 4,
    GROUND_DRAW_CLOUDS = 8,
    GROUND_DRAW_FAR_DETAIL = 0x10,
    GROUND_DRAW_FAR_DETAIL_FADES = 0x20, // the far detail gets weaker nearby
    GROUND_DRAW_FOG = 0x40, // the layered one
    GROUND_DRAW_HAZE = 0x80,
    GROUND_DRAW_BLENDED = 0x100, // mixed with what is there, by the alpha of the light
    GROUND_DRAW_HOLES = 0x200,
    GROUND_DRAW_EMBOSS = 0x400, // these two: with the relief_texture of a material
    GROUND_DRAW_BUMPS = 0x800
};

// What is drawn next: up to three materials in one word.
enum {
    GROUND_KEY_COUNT = 3, // so many materials
    GROUND_KEY_MATERIAL = 0x7f, // seven bits for each, the first one from bit 2 on
    GROUND_KEY_HAS_FOG = 0x800000, // only counts with GROUND_FOG_BY_STRIP
    GROUND_KEY_SHARES_MATRICES = 0x3000000, // some of them have the same texture_matrix
    GROUND_KEY_SHARES_TEXTURES = 0xc000000 // or the same texture
};

// 0x80 bytes. The members from used_blend on are what the graphics chip has now.
struct GroundShader {
    GroundTextures *textures;
    unsigned short flags; // GROUND_DRAW_..., for everything that a view sees
    unsigned char fog_layers;
    unsigned char unk_7;
    int color_scale; // of the last stage: 0, 1 or 2 for one, two or four times as bright
    Matrix34 turn_matrix;
    float cloud_x; // how far the clouds have moved, from 0 to 1
    float cloud_z;
    unsigned char used_blend; // place in GroundTextures::blends; 255: none
    unsigned char unk_45;
    unsigned short used_matrices[GROUND_MATERIAL_COUNT]; // of which material
    unsigned short used_flags;
    unsigned short used_blending;
    unsigned short used_materials[GROUND_MATERIAL_COUNT];
    unsigned char tests_alpha;
    unsigned char unk_57;
    float texture_weight; // less when the camera is high
    unsigned short relief_material; // the one with the relief_texture that is used
    unsigned char relief_materials; // which of the materials have one, or holes; one bit for each
    unsigned char relief_place; // which channel of the blend texture says where that is, see ground_relief_places
    unsigned char shares_far_detail; // the far detail and the shadows of the clouds are one texture
    unsigned char unk_61[3];
    int far_detail_map; // the texture map that it has
    unsigned short materials[GROUND_MATERIAL_COUNT];
    unsigned char unk_6e[2];
    unsigned int key; // GROUND_KEY_...
    unsigned char unk_74;
    unsigned char unk_75; // this one and unk_77 to unk_7a: always 1, but nothing reads them
    unsigned char unk_76; // always 1. If it were 0, RS_groundShaderEnd would set the color channels back
    unsigned char unk_77;
    unsigned char unk_78;
    unsigned char unk_79;
    unsigned char unk_7a;
    unsigned char unk_7b; // always 0, but nothing reads it
    unsigned char unk_7c[0x80 - 0x7c];

    GroundShader(GroundTextures *textures) NAMED(GroundShader__ctor);
    ~GroundShader();

    TextureObject *RS_getTexture(int material) { return &textures->textures[textures->materials[material].texture].object; }
    TextureObject *RS_getRelief(int material) { return &textures->textures[textures->materials[material].relief_texture].object; }
};

extern "C" {

extern GroundShader *ground_shader; // there is only one
extern const int ground_material_matrices[GROUND_MATERIAL_COUNT]; // which texture matrix each of the materials uses: 36, 38, 40
// GroundShader::relief_place by the number of materials - 1 and by relief_materials.
extern const unsigned char ground_relief_places[GROUND_MATERIAL_COUNT][8];

// These set the textures and how large they are.
void RS_groundTexturesSetEmboss(GroundTextures *textures, TextureObject *emboss);
void RS_groundTexturesSetBumps(GroundTextures *textures, TextureObject *bumps);
void RS_groundTexturesSetEmbossDetails(GroundTextures *textures, float repeats, float depth); // of emboss
void RS_groundTexturesSetFarDetail(GroundTextures *textures, TextureObject *far_detail, int replaces_far_detail, float repeats);
void RS_groundTexturesSetClouds(GroundTextures *textures, TextureObject *clouds, float repeats, float aspect);
void RS_groundTexturesSetCloudSpeed(GroundTextures *textures, const Vec2 *speed); // of the clouds
void RS_groundTexturesSetCloudLight(GroundTextures *textures, ProjectedLight *light); // the clouds are the picture of this light
void RS_groundTexturesSetTextureWeight(GroundTextures *textures, float weight);
void RS_groundTexturesMakeBumpMatrix(GroundTextures *textures, float scale, int always); // makes bump_matrix if the scale has changed; always: in any case
int RS_groundShaderLoadMaterialMatrix(GroundShader *shader, unsigned short material, int place); // loads its texture_matrix and returns the number of it
unsigned short RS_groundShaderAddCommonFlags(GroundShader *shader, unsigned short flags, int has_fog); // adds GroundShader::flags and the fog; has_fog: the strip has GROUND_KEY_HAS_FOG
unsigned short RS_groundShaderFindRelief(GroundShader *shader, unsigned short flags, unsigned int count); // finds the material with a relief or holes
void RS_groundShaderLoadMatrices(GroundShader *shader); // loads the texture matrices of GroundTextures
void RS_groundShaderSetupChannels(GroundShader *shader, int has_haze); // sets up the light

void RS_groundShaderMoveClouds(GroundShader *shader, float seconds); // moves the clouds
// The texture of the clouds' shadows with its matrix, or 0. The rest: whether it says how dark they are, not how bright the light is, whether that is in its alpha,
// and whether it is the picture of a light.
TextureObject *RS_groundShaderGetClouds(GroundShader *shader, TextureMatrix *matrix, int *is_darkness, int *is_in_alpha, int *has_light);
void RS_groundShaderBegin(GroundShader *shader, int has_bumps, float low, float high); // before the ground is drawn; low, high: its lowest and highest place
void RS_groundShaderEnd(GroundShader *shader); // after that
void RS_groundShaderSetupDraw(GroundShader *shader, unsigned int key, unsigned short flags, int is_needed); // before a strip is drawn

// Each of these adds some stages. The one, two or three materials:
void RS_groundShaderAddOneMaterial(GroundShader *shader, StageCounters *counters, unsigned short material, unsigned short flags);
void RS_groundShaderAddTwoMaterials(GroundShader *shader, StageCounters *counters, unsigned short material, unsigned short material_2, unsigned short flags);
void RS_groundShaderAddThreeMaterials(GroundShader *shader, StageCounters *counters, unsigned short material, unsigned short material_2, unsigned short material_3,
    unsigned short flags);
void RS_groundShaderAddFarDetail(GroundShader *shader, StageCounters *counters, unsigned short flags, int is_after); // the far detail, by one of the next two
void RS_groundShaderAddReplacingFarDetail(GroundShader *shader, StageCounters *counters, unsigned short flags, int is_after); // that replaces the texture far away
void RS_groundShaderAddMultipliedFarDetail(GroundShader *shader, StageCounters *counters, unsigned short flags, int is_after); // that is multiplied with it
void RS_groundShaderAddClouds(GroundShader *shader, StageCounters *counters, int uses_alpha); // the shadows of the clouds
void RS_groundShaderAddEmboss(GroundShader *shader, StageCounters *counters, unsigned short flags); // embossing
void RS_groundShaderAddBumps(GroundShader *shader, StageCounters *counters, unsigned short flags); // bumps, with an indirect stage
void RS_groundShaderAddLight(GroundShader *shader, StageCounters *counters, unsigned short flags); // the light, and what belongs to it

}

#endif
