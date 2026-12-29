#ifndef TEV_H
#define TEV_H

// Materials, and what the graphics chip is set up for to draw them: above all its stages (TEV), which mix the colors of light, textures and registers for each pixel.
// Much of it is written straight to the chip instead of through the graphics library.
#include "graphics_numbers.h"
#include "common.h"
#include "graphics_library.h"
#include "graphics/display_list.h"
#include "shading/glow.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

struct Material;
struct ModelPicture;
struct ModelShade;
struct ViewCamera;

struct Viewport;
struct VolumetricFog;

// How what is drawn is mixed with the picture.
enum {
    BLENDING_NONE = 0,
    BLENDING_ALPHA = 1,
    BLENDING_ADD = 2,
    BLENDING_SUBTRACT = 3,
    BLENDING_BEHIND = 4 // by the alpha that is already in the picture
};

// Texture coordinates that are reserved, but set up later, by RS_stageCountersApply, with the stage that uses them.
struct TexCoordSettings {
    int coord; // -1: none
    int function;
    int source;
    int stage;
    int texture_map;
    int color_channel;
};

// The same for up to four stages, always made from COORDS_OF_COLOR_0.
struct TexCoordSum {
    int coord; // -1: none
    int function;
    int stages[4];
    int texture_maps[4];
    int color_channels[4];
    u8 count;
    u8 unk_39[3];
};

// StageCounters::light_kinds
enum {
    COUNTERS_SHADOW = 1, // a shadow falls on it
    COUNTERS_LIGHTS = 2, // lights that have textures shine on it
    COUNTERS_MODULATED_AMBIENT = 4, // such lights with LightList::modulates_ambient
    COUNTERS_REFLECTION = 8, // it reflects what is around
    COUNTERS_UNLIT = 16 // no light at all, it is as bright as it can be
};

struct StageCounters {
    int tev_stage;
    int tex_coord; // texture coordinates
    int texture_map;
    int indirect_stage;
    TexCoordSettings bump;
    TexCoordSum sums[2];
    u8 sum_count;
    u8 unk_a1[3];
    int light_kinds; // COUNTERS_... above
    int channel_use; // 0 to 4, by light_kinds: what the two color channels are used for
    int channel_setup; // 1 to 5: how they are set up, see RS_shadingSetChanCtrl
    int scattering_map; // the map that has the first texture of the light scattering already, from RS_modelShadeAddStages; 255: none
};

struct RenderState {
    u8 shining_views; // one bit for each view: something with a reflection was drawn in it
    u8 unk_1[3];
    StageCounters counters; // of the material that is set up
    const Material *material; // that the graphics chip is set up for now, or 0
    // What it was set up for (RS_materialSetupDraw): if all of it is the same, there is nothing to do.
    ModelShade *shade;
    ModelPicture *used_picture;
    unsigned int light_numbers; // LightList::numbers, or LIGHT_NUMBERS_NONE
    u8 has_vertex_color;
    u8 has_vertex_alpha;
    u8 unk_ca[0xcc - 0xca];
    float unlit_part; // 0 to 1: how much of it looks as if it was fully lit
    int draw_flags;
    int cull_mode; // these are what the graphics chip was given last
    u8 blending; // BLENDING_...
    u8 unk_d9[0xdc - 0xd9];
    int depth_function;
    u8 writes_depth;
    u8 fog_layers; // for the material, one bit for each
    u8 unk_e2[0xe4 - 0xe2];
    int setup_flags; // these three: MaterialSetup::flags, alpha_scale and alpha_bias
    int alpha_scale;
    int alpha_bias;
    u8 stage_count;
    u8 unk_f1;
    u16 indirect_stages; // one bit for each TEV stage with a texture that another one distorts
    u8 glow_alpha; // for the material: GlowPass::target_mode, or 0
    u8 unk_f5[0xf8 - 0xf5];
    float shine_size; // Material::shine_size that the matrix SECOND_MATRIX_0 is made for; -1: none
    float bent_shine_size; // the same for SECOND_MATRIX_3
    u8 unk_100[0x104 - 0x100];
    int has_tint; // for the material: its color is not white
    float (*used_picture_matrix)[4];
    float used_bump_scale; // that the matrices for the indirect stages are made for
    int texture_map;
    Color tint; // that the material is drawn with
    u8 added_alpha; // for materials with a texture for their alpha: its alpha is added to this one
    u8 unk_119[0x11c - 0x119];
    float bump_scale; // how far the bump maps move the pictures of the light and of the shine
    VolumetricFog *fog; // whose pictures RS_materialSetupDraw puts on what it draws, or 0
    Color white; // the color for drawing something in its own colors
    Color black;
    Matrix34 normal_matrix; // SECOND_MATRIX_1: from a normal to a place in the round pictures of the light
    Matrix34 bump_matrix; // SECOND_MATRIX_2: the same a little smaller, for materials with a bump map
    float shine_scale; // how many times larger the round pictures of the light are than those of the shine
    ModelPicture *picture; // that a model is drawn into now, if only what is above the water shows; else 0
    int alpha_output; // GLOW_... If none is set, viewport stops writing alpha
    int output_alpha_scale;
    int output_alpha_bias;
    float (*picture_matrix)[4]; // everything that is drawn is multiplied with one of two pictures of the shadows by this matrix (RS_materialAddPictureStage); 0: not
    int picture_index; // which one: 0 or 1
    Viewport *viewport; // one that writes alpha for a while, or 0
    ViewCamera *camera;
    int kept_states; // KEEPS_...
    u8 unk_1b4[0x1b8 - 0x1b4];
};

enum { MATERIAL_TEXTURE_COUNT = 3 };

struct MaterialTexture {
    u16 width;
    u16 height;
    u8 mipmap_count;
    u8 format; // GX_TF_..., or MATERIAL_FORMAT_...
    u8 kind; // 3 to 8: RS_materialsInitTextures chooses one of the numbers of TextureLodBiases by it. 3 and 4 are for bump maps
    u8 unk_7;
    PaletteObject palette;
    TextureObject texture;
    TextureChecksum checksum; // of its picture, which stands in another file
};

// Formats that only a MaterialTexture has: RS_materialTextureInit makes GX_TF_CMPR and GX_TF_C4 of them.
enum { MATERIAL_FORMAT_15 = 15, MATERIAL_FORMAT_16 = 16 };

// The places in Material::uses. RS_materialSetCoordSource and the functions like it count the last two the other way round (material_use_places).
enum {
    MATERIAL_USE_COLOR = 0,
    MATERIAL_USE_1 = 1,
    MATERIAL_USE_ALPHA = 2,
    MATERIAL_USE_GLOW = 3, // the lower its alpha, the more it lights up by itself
    MATERIAL_USE_BUMP = 4, // the height of its bumps: it gets two texture coordinates that lie a little apart
    MATERIAL_USE_COUNT = 5
};

// What one of the textures is used for.
struct MaterialTextureUse {
    signed char texture; // in Material::textures; -1: none
    u8 flags; // 1: for MATERIAL_USE_ALPHA: the alpha is in a color of the texture
    u16 coord; // where its coordinates come from: MATERIAL_COORD_...; see RS_textureProjectionSetFromMaterial
};

enum {
    MATERIAL_COORD_SOURCE = 0xf, // COORD_SOURCE_...
    MATERIAL_COORD_MATRIX = 0xf0, // 0: none, else the 3 rows from TEXTURE_MATRIX_0 + 3 * this on
    MATERIAL_COORD_POST_MATRIX = 0x1f00, // the same from SECOND_MATRIX_0 + 3 * (this - 1) on
    MATERIAL_COORD_NORMALIZED = 0x2000, // what the first matrix gives is made 1 long before the second one
    MATERIAL_COORD_2X4 = 0x4000, // the first matrix has two rows
    MATERIAL_COORD_MATRIX_SHIFT = 4, // where these start
    MATERIAL_COORD_POST_MATRIX_SHIFT = 8,
    MATERIAL_COORD_NORMALIZED_SHIFT = 13,
    MATERIAL_COORD_2X4_SHIFT = 14
};

// What texture coordinates are made of, before the matrices (RS_textureProjectionAddCoord).
enum {
    COORD_SOURCE_TEXTURE = 0, // this one to the last one: the texture coordinates of the vertices
    COORD_SOURCE_TEXTURE_3 = 3,
    COORD_SOURCE_PLACE = 4, // the place of the vertex in the model
    COORD_SOURCE_NORMAL = 5, // its normal
    COORD_SOURCE_VIEW_PLACE = 6, // the same two as the camera sees them: with the matrices POSITION_MATRIX_0 and TEXTURE_MATRIX_0
    COORD_SOURCE_VIEW_NORMAL = 7
};

// Material::kind if it is below 0.
enum {
    MATERIAL_HAS_TEXTURE = 1,
    MATERIAL_HAS_GLOW = 2, // the lower the alpha of a texture, the more it lights up by itself
    MATERIAL_HAS_SHINE = 4, // a bright spot
    MATERIAL_HAS_SHINE_ALPHA = 8, // how much it shines comes from the green of its texture (RS_materialStagesShineMap)
    MATERIAL_HAS_LIGHT_BUMPS = 0x20, // its bump map moves where the picture of the light is read
    MATERIAL_HAS_BUMPS = 0x40, // the simpler way of RS_materialAddBumpsStages
    MATERIAL_HAS_UNK_80 = 0x80, // another kind of bump map (RS_materialsInitTextures)
    MATERIAL_KIND_BITS = 0x80000000
};

// Bits of BendSettings::flags.
enum {
    BEND_NOT_X = 1,
    BEND_NOT_Y = 2,
    BEND_JUMPS = 4, // the texture with the offsets is somewhere else in every frame
    BEND_FLOATS = 8, // it moves slowly
    BEND_ALPHA = 0x10,
    BEND_TURNS = 0x20, // the direction that things are moved to turns
    BEND_SWINGS = 0x40, // it goes there and back
    BEND_TWICE = 0x80, // the offsets of two places are added up
    BEND_SUBTRACTS = 0x100, // the color is taken away from the picture instead of added
    BEND_GLINTS = 0x200, // as BEND_TWICE, and glint_color is added where both offsets are high (RS_materialAddGlintStages)
    BEND_ALPHA_IS_GREEN = 0x400, // the alpha is in the green of its picture
    BEND_COLORS_PARTS = 0x800 // where the picture for the alpha has one of three certain values, a color is added
};

// How a material bends what is behind it.
struct BendSettings {
    int flags; // BEND_...
    float x; // how far
    float y;
    signed char exponent; // of 2: x and y are multiplied with that
    unsigned char unk_d[0x10 - 0xd];
    float speed; // of BEND_TURNS and BEND_SWINGS
    float first_scale; // how often the texture repeats, for the two places that it is read at
    float second_scale;
    TextureObject *offsets; // how far each place is moved, and where to
    TextureObject *alpha; // with BEND_ALPHA or BEND_ALPHA_IS_GREEN
    Color color; // for BEND_COLORS_PARTS; its alpha is the highest of the three values
};

// The textures of a material. A struct of its own, as RS_materialsInitTextures, RS_materialsUnlinkTextures, RS_texMgrGetTextureSet and RS_materialsLookAlike
// keep its address.
struct MaterialTextures {
    u8 texture_count;
    u8 has_textures; // they are ready for drawing (RS_materialsInitTextures)
    u8 unk_32[2];
    MaterialTexture list[MATERIAL_TEXTURE_COUNT];
    MaterialTextureUse uses[MATERIAL_USE_COUNT];
};

// Material::kind: the function that sets up its stages, by its place in material_stage_functions
enum {
    MATERIAL_KIND_NONE = 0,
    MATERIAL_KIND_PLAIN = 1,
    MATERIAL_KIND_TEXTURE = 2,
    MATERIAL_KIND_GLOW = 3,
    MATERIAL_KIND_PLAIN_SHINE = 4,
    MATERIAL_KIND_SHINE = 5,
    MATERIAL_KIND_SHINE_MAP = 6,
    MATERIAL_KIND_SHINE_GLOW = 7,
    MATERIAL_KIND_SHINE_MAP_GLOW = 8,
    MATERIAL_KIND_PLAIN_REFLECT = 9,
    MATERIAL_KIND_REFLECT = 10,
    MATERIAL_KIND_REFLECT_SHINE_MAP = 11,
    MATERIAL_KIND_REFLECT_GLOW = 12,
    MATERIAL_KIND_REFLECT_SHINE_MAP_GLOW = 13,
    MATERIAL_KIND_LIGHT_BUMPS = 14,
    MATERIAL_KIND_LIGHT_BUMPS_GLOW = 15,
    MATERIAL_KIND_LIGHT_BUMPS_SHINE = 16,
    MATERIAL_KIND_LIGHT_BUMPS_SHINE_MAP = 17,
    MATERIAL_KIND_LIGHT_BUMPS_SHINE_GLOW = 18,
    MATERIAL_KIND_LIGHT_BUMPS_SHINE_MAP_GLOW = 19,
    MATERIAL_KIND_LIGHT_BUMPS_REFLECT = 20,
    MATERIAL_KIND_LIGHT_BUMPS_REFLECT_SHINE_MAP = 21,
    MATERIAL_KIND_LIGHT_BUMPS_REFLECT_GLOW = 22,
    MATERIAL_KIND_LIGHT_BUMPS_REFLECT_SHINE_MAP_GLOW = 23,
    MATERIAL_KIND_BUMPS = 24,
    MATERIAL_KIND_BUMPS_GLOW = 25,
    MATERIAL_KIND_BUMPS_IN_COLOR = 26,
    MATERIAL_KIND_BUMPS_IN_COLOR_SHINE_MAP = 27,
    MATERIAL_KIND_XYZ_BUMPS = 28,
    MATERIAL_KIND_XYZ_BUMPS_GLOW = 29,
    MATERIAL_KIND_XYZ_BUMPS_SHINE = 30,
    MATERIAL_KIND_XYZ_BUMPS_SHINE_MAP = 31,
    MATERIAL_KIND_XYZ_BUMPS_SHINE_GLOW = 32,
    MATERIAL_KIND_XYZ_BUMPS_SHINE_MAP_GLOW = 33,
    MATERIAL_KIND_XYZ_BUMPS_REFLECT = 34,
    MATERIAL_KIND_XYZ_BUMPS_REFLECT_SHINE_MAP = 35,
    MATERIAL_KIND_XYZ_BUMPS_REFLECT_GLOW = 36,
    MATERIAL_KIND_XYZ_BUMPS_REFLECT_SHINE_MAP_GLOW = 37,
    MATERIAL_KIND_SHADOW = 38,
    MATERIAL_KIND_WATER_REFLECTION = 39,
    MATERIAL_KIND_OUTLINES = 40,
    MATERIAL_KIND_BLACK_PICTURE = 41,
    MATERIAL_KIND_BEND = 42,
    MATERIAL_KIND_TWO_TEXTURES = 43,
    MATERIAL_KIND_COUNT = 44
};

// Material::flags
enum {
    MATERIAL_TWO_SIDED = 1,
    MATERIAL_UNLIT = 2,
    MATERIAL_ALPHA_TESTED = 4, // nothing is drawn where the alpha is not above Material::lowest_alpha
    MATERIAL_KEEPS_DEPTH = 8, // drawing it does not change the depth
    MATERIAL_LEAVES_OUT_ZERO = 0x10, // with MATERIAL_BLENDED_ALPHA_TESTED: only what has no alpha at all is left out
    MATERIAL_UNK_20 = 0x20,
    MATERIAL_NEVER_GLOWS = 0x40, // while something else glows, its alpha is that of a targeting display
    MATERIAL_HAS_FACING_STAGE = 0x80, // it gets the stage of RS_materialAddFacingStage
    MATERIAL_XYZ_BUMPS = 0x100, // its bump map is an indirect texture that bends the normals: it needs three axes
    MATERIAL_CLAMP_S = 0x800, // its textures end at their edges in this direction; else they are repeated
    MATERIAL_CLAMP_T = 0x1000, // the same in the other one
    MATERIAL_BUMPS_IN = 0x2000, // what stands out in its bump map goes in instead
    MATERIAL_COLOR_HAS_BUMPS = 0x4000, // the bump map is in the alpha of the color texture
    MATERIAL_DITHERED = 0x8000, // RS_ditherAddStage
    MATERIAL_BLENDED = 0x10000, // it is mixed with what is behind it by its alpha
    MATERIAL_ADDED = 0x20000, // it is added to what is behind it
    MATERIAL_HAS_VERTEX_COLOR = 0x40000,
    MATERIAL_MOVIE = 0x80000, // a movie is drawn on it (RS_movieShadersAddMovieLookup)
    MATERIAL_WEAK_HAZE = 0x100000,
    MATERIAL_LIGHT_PICTURE_1 = 0x200000, // it is lit by the second picture of the light set
    MATERIAL_LIGHT_PICTURE_2 = 0x400000, // it is lit a second time, by the alpha of the picture of the light
    MATERIAL_OTHER_SHINE = 0x800000, // it shines with the second one of the two pictures
    MATERIAL_FULL_ALPHA = 0x1000000, // it glows by all of its alpha, not an eighth of it
    MATERIAL_HAS_VERTEX_ALPHA = 0x2000000,
    MATERIAL_BLACK = 0x4000000, // drawn black
    MATERIAL_KEEPS_LIGHTS = 0x8000000, // the lights of a list shine on it, even if it is unlit otherwise
    MATERIAL_BLENDED_ALPHA_TESTED = 0x10000000, // mixed with what is behind it, and its stages leave out what is not above Material::lowest_alpha
    MATERIAL_OTHER_ALPHA = 0x20000000, // its alpha comes from the third source of RS_shadingSetChanCtrl
    MATERIAL_UNK_40010000 = 0x40010000,
    MATERIAL_WITHOUT_GLOW = 0x80000000 // it never glows, as with DRAW_WITHOUT_GLOW
};

struct Material {
    char name[0x10]; // RS_vegetationFindTreeShaders looks for "trunk"
    int kind; // MATERIAL_KIND_... Below 0: RS_materialGetKind finds it by the lowest bits, MATERIAL_HAS_...
    int flags;
    int unk_18;
    Color color;
    Color shine_color; // of what it reflects; a goes with the light set's number at 0xc
    union {
        float shine_size; // how small the bright spot on it is
        BendSettings *bend; // for kind 42 (RS_materialStagesBend)
    };
    float bump_scale; // how strong its bump map is
    u8 movie_brightness;
    u8 shine; // how much it reflects
    u8 lowest_alpha; // nothing is drawn where the alpha is not above this; 0: 64
    u8 unk_2f;
    MaterialTextures textures;

    bool RS_isUnlit() const { return (flags & MATERIAL_UNLIT) != 0; }
    bool RS_keepsDepth() const { return (flags & MATERIAL_KEEPS_DEPTH) != 0; } // drawing it does not change the depth
    bool RS_isDithered() const { return (flags & MATERIAL_DITHERED) != 0; } // RS_ditherAddStage
    bool RS_isAdded() const { return (flags & MATERIAL_ADDED) != 0; } // to what is behind it
    bool RS_isBlendedAlphaTested() const { return (flags & MATERIAL_BLENDED_ALPHA_TESTED) != 0; }
    bool RS_hasOtherAlpha() const { return (flags & MATERIAL_OTHER_ALPHA) != 0; } // its alpha comes from the third source of RS_shadingSetChanCtrl
};

struct LightList;

// What the functions in material_stage_functions need to set up the stages for a material.
struct MaterialSetup {
    StageCounters *counters;
    ModelShade *shade; // the shadow that falls on it, or 0
    LightList *lights; // that shine on it, or 0
    int draw_flags; // DRAW_...
    int flags; // GLOW_...: what the alpha of the last stage is made of
    int alpha_scale;
    int alpha_bias;
    int color_scale;
    u8 has_light_map; // the light comes from the pictures of the light set, see LightMaps
    u8 unlit_alpha; // how much of it looks as if it was fully lit; 255: all
    int alpha_input;
    u8 has_vertex_light; // its own colors are multiplied with the light of the pictures
    u8 has_haze; // of the air
    int color_channel; // CHANNEL_...
};

struct TextureProjection;


extern "C" {

void RS_renderStateSetAlphaOutput(int flags); // sets RenderState::alpha_output
void RS_renderStateMarkAllViewsShining(); // sets all bits of RenderState::shining_views
extern RenderState *render_state;
extern int bumps_reflect_added_inputs[]; // what is added after the reflection, by StageCounters::light_kinds: GX_CC_...
void RS_renderStateLoadLightMatrix(ViewCamera *camera);
int RS_colorGetDifference(const Color *a, const Color *b); // how different two colors are: the differences of all four parts added up
// For the grey that RS_materialAddFacingStage adds by which way a surface faces, first with changes_alpha, then without.
extern u8 facing_alpha_grey; // how bright it is where the ramp is 1
extern short facing_alpha_bias; // what is added to the alpha of the ramp
extern float facing_alpha_y_factor; // these two: how much y and z of the surface's normal in the world count for the place in the ramp
extern float facing_alpha_z_factor;
extern u8 facing_grey;
extern short facing_bias;
extern float facing_y_factor;
extern float facing_z_factor;
extern float bump_light_distance; // how far a bump map moves the pictures of the light,
extern float bump_shine_distance; // and those of the bright spots
extern Color glint_color; // of the glints with BEND_GLINTS (RS_materialAddGlintStages)
extern int shade_added_inputs[]; // like bumps_reflect_added_inputs, but what is added after a shadow (RS_modelShadeAddStages)
extern u8 stage_has_constant_alpha[]; // for each stage: whether its constant alpha is not 0
extern Material flat_color_material; // these two are for drawing a picture over the screen
extern Material flat_texture_material;
enum { CONSTANT_COLOR_COUNT = 4 };
extern Color constant_colors[CONSTANT_COLOR_COUNT]; // the constant colors that the graphics chip has now

// draw_flags of RS_materialSetupDraw: what a material is drawn without
enum {
    DRAW_WITHOUT_SHINE_MAPS = 1, // these six: as the kind of material that has the same without that, by a table for each (material_draw.h)
    DRAW_WITHOUT_LIGHT_BUMPS = 4,
    DRAW_WITHOUT_BUMPS = 8,
    DRAW_WITHOUT_SHINE_AND_REFLECTION = 16,
    DRAW_WITHOUT_COLOR_BUMPS = 32,
    DRAW_WITHOUT_GLOW_MAPS = 64,
    DRAW_WITHOUT_REFLECTION = 2,
    DRAW_WITHOUT_FOG_LAYERS = 128,
    DRAW_WITHOUT_LIGHTS = 256, // the lights of its list whose picture is read by the place
    DRAW_WITHOUT_NORMAL_LIGHTS = 512, // and those with PROJECTED_LIGHT_USES_NORMALS
    DRAW_WITHOUT_HAZE = 1024,
    DRAW_WITHOUT_GLOW = 2048, // neither GLOW_ILLUM nor GLOW_PHONG
    DRAW_WITHOUT_LIGHT_MAPS = 4096,
    DRAW_PLAIN = 8191 // all of them
};

// Sets up the graphics chip for drawing with a material. shade: a shadow to draw with it, or 0. fog_layers: see RS_layeredFogObjectMask. Nothing reads the third one.
float RS_materialSetupDraw(Material *material, const Color *tint, int, ModelShade *shade, int draw_flags, int is_inside_out, float unlit_part, int fog_layers);
void RS_colorLerp(Color *result, const Color *a, const Color *b, float t); // t = 1 gives a, t = 0 gives b
// The first stages of the materials that are bent: the bump map moves where the picture of the light is read, instead of changing how bright it is as in
// RS_materialAddBumpsStages. adds_glow: how much the texture lights up by itself is in the alpha of register 2. has_shine_alpha: how much it shines is in that of register
// 1, instead of the material's own. texture_coord is -1 or that of the texture, and never used.
void RS_materialAddLightBumpsStages(Material *material, MaterialSetup *setup, int texture_coord, int adds_glow); // without shine
void RS_materialAddLightBumpsShineStages(Material *material, MaterialSetup *setup, int texture_coord, int adds_glow, int has_shine_alpha); // with shine
void RS_materialAddLightBumpsReflectStages(Material *material, MaterialSetup *setup, int texture_coord, int adds_glow, int has_shine_alpha); // that and a reflection
// The same three for the materials with MATERIAL_XYZ_BUMPS:
void RS_materialAddXyzBumpsStages(Material *material, MaterialSetup *setup, int texture_coord, int adds_glow);
void RS_materialAddXyzBumpsShineStages(Material *material, MaterialSetup *setup, int texture_coord, int adds_glow, int has_shine_alpha);
void RS_materialAddXyzBumpsReflectStages(Material *material, MaterialSetup *setup, int texture_coord, int adds_glow, int has_shine_alpha);
int RS_stageCountersAddTexCoord(StageCounters *counters, int function, int source, int matrix, int normalize, int post_matrix);
void RS_stageCountersClear(StageCounters *counters); // nothing is used yet
void RS_ditherAddStage(StageCounters *counters); // adds a stage that puts the pattern of the dither texture on what is drawn
void RS_stageCountersApply(StageCounters *counters); // tells the graphics chip how many stages and coordinates are used
void RS_skyLayerAddScatterStages(StageCounters *counters); // the haze of the air
// Adds stages for the layered fog (kinds: 1) and the haze (2, 4 or 8; 2: it only makes things darker, 8: it is weaker). uses_second_channel: the second color channel stays on.
void RS_effectAddFogStages(StageCounters *counters, int kinds, int uses_second_channel);
void RS_scatteringAddStages(StageCounters *counters, u8 alpha, int only_darker); // adds the haze to something that has a color already
int RS_scatteringIsOn(); // whether that is on
int RS_stageCountersReserveBumpCoord(StageCounters *counters, int function, int source, int stage, int texture_map, int color_channel);
int RS_stageCountersReserveColorCoord(StageCounters *counters, int source, int stage, int texture_map, int color_channel);
void RS_stageCountersAddColorCoordStage(StageCounters *counters, int number, int stage, int texture_map, int color_channel);

struct ProjectedLight;

// Made once at the start: all lights that throw a picture.
struct ProjectedLights {
    ProjectedLight *all_lights[512]; // by their numbers
    unsigned int used_numbers[512 / 32]; // a bit for each
    Matrix34 *loaded_matrices[3]; // ProjectedLight::view_matrix: those that the graphics chip has, or 0
    LightList *lights; // that are on while the world is drawn, else 0; none while a sky is drawn
    int chip_light; // of the graphics chip, that one of them uses while something is drawn, or 0
};
extern ProjectedLights *projected_lights;
extern u8 has_indirect_stages; // whether indirect stages are on
extern u8 has_alpha_test; // whether something is only drawn above a certain alpha
extern u8 indirect_stage_has_scale[4]; // for each texture coordinate or indirect stage: whether its scale has been set
void RS_renderStateForgetLights(); // has the lights that throw a picture set up again

// The stages for the light on a material with a bump map. If loads_color, that is in the alpha of the color texture. coord and map (can be 0) get where that is.
void RS_materialAddBumpsStages(MaterialSetup *setup, Material *material, int loads_color, int *coord, int *map);
void RS_materialAddReflectStages(MaterialSetup *setup, Material *material); // as RS_materialAddShineStages, for the materials that reflect what is around
// Sets up the two color channels and which lights go into them. channel_setup: StageCounters::channel_setup, or 0: no lights. color_source, alpha_source: 1: the color or alpha
// is that of the vertices; alpha_source 2: the alpha stays as it is set up. uses_lights: all lights count, not only the point lights. has_haze: without lights, the first
// channel still gets the light of the haze.
void RS_shadingSetChanCtrl(int channel_setup, int color_source, int alpha_source, int uses_lights, int has_haze);
void RS_stageCountersAdd(StageCounters *counters, int tev_stages, int tex_coords, int texture_maps, int indirect_stages); // so many more are used
void fn_7F63A29C(PaletteObject *palette, u32 number); // into which of the palettes of the chip's texture memory it is loaded
void fn_7F63B6B4(int constant, Color color); // one of the four constant colors
// These change a constant color, if it is not the same already.
void RS_constantColorSetAlpha(int constant, int alpha);
void RS_constantColorSetRgb(int constant, int r, int g, int b);
void RS_constantColorSetRed(int constant, int r);
void RS_constantColorSetGreen(int constant, int g);
void RS_constantColorSetBlue(int constant, int b);
void RS_constantColorsClear(); // makes all of them 0
void RS_materialSetShineAlpha(int stage, const Material *material);
void RS_gfxSetCullMode(int mode); // GXSetCullMode, if it changes: 0: none, 2: the back
// Gives a material one more texture. The kind (0: colors, 2: alpha) decides what is done with it.
void RS_materialAddTexture(Material *material, int use, int place, TextureObject *texture);
void RS_materialSetTexture(Material *material, int use, int place, TextureObject *texture); // the same with a copy of the texture
int RS_materialGetKind(const Material *material); // the place of the function that sets up its stages in material_stage_functions
void RS_materialSetCoordSource(Material *material, int kind, int source); // these five set what is in MaterialTextureUse::coord
void RS_materialSetCoordUses2x4(Material *material, int kind, int is_on);
void RS_materialSetCoordNormalized(Material *material, int kind, int is_normalized);
void RS_materialSetCoordMatrix(Material *material, int kind, int matrix);
void RS_materialSetCoordPostMatrix(Material *material, int kind, int post_matrix);
void RS_materialLoadCoordMatrix(const Material *material, int kind, Matrix34 matrix); // loads it for the graphics chip
void RS_materialSetTextureUse(Material *material, int use, signed char place); // which one of its textures is for this place in Material::uses
void RS_renderStateSetCamera(ViewCamera *camera); // that things are drawn with now
void RS_gfxSetBlending(int blending); // BLENDING_...: GXSetBlendMode, if it changes and is not kept
// These states do not change until RS_gfxReleaseStates.
enum { KEEPS_CULL_MODE = 1, KEEPS_BLENDING = 2, KEEPS_DEPTH = 4 };
void RS_gfxKeepStates(int bits);
void RS_gfxReleaseStates(int bits);
void RS_materialSetTextureCount(Material *material, unsigned char texture_count);
void RS_textureProjectionSetFromMaterial(TextureProjection *result, const Material *material, int kind);
void RS_renderStateForgetMaterial(const Material *material); // it, or all of them if 0, has changed: it has to be set up again
extern u8 material_use_places[MATERIAL_USE_COUNT]; // the places in Material::uses for the kinds of the functions above
int RS_textureProjectionAddCoord(TextureProjection *settings, StageCounters *counters); // reserves these texture coordinates
int RS_materialHasAlphaTexture(const Material *material); // whether it has a texture of its own for its alpha
// Adds the stages for a shadow, for the lights and for unlit_alpha. color_input: what is there before.
void RS_modelShadeAddStages(ModelShade *shade, StageCounters *counters, int color_input);
void RS_lightListAddStages(LightList *lights, MaterialSetup *setup, int draw_flags, int color_input);
void RS_materialAddUnlitStages(MaterialSetup *setup, const Material *material);
void RS_materialSetBend(Material *material, BendSettings *bend);
void RS_materialAddGlintStages(int indirect_stage, int indirect_stage_2, StageCounters *counters, int subtracts);
void RS_materialAddFacingStage(StageCounters *counters, const Material *material, int changes_alpha, int color_input);
void RS_materialLoadShineColor(const Material *material, int tev_register); // puts its shine_color and shine into a register
void RS_materialLoadShineMatrix(int is_bent, float size, float scale); // scale: how much wider the bump map moves the bright spot; below 0: the usual
int RS_materialAddLightStages(MaterialSetup *setup, Material *material); // the stages for the light, without and with a shine; returns the color input for the next one
int RS_materialAddShineStages(MaterialSetup *setup, Material *material);
// Adds the stages that show the picture of the movie (movie_screen.h). into_register: only its brightness, into the color register GX_TEVREG0.
void RS_movieShadersAddMovieLookup(StageCounters *counters, Material *material, int into_register);
struct MaterialList;
void RS_materialUnlinkTexture(MaterialList *materials, Material *material, int place); // the texture manager forgets one of the material's textures
void fn_7F639DA4(TextureObject *texture, int wrap_s, int wrap_t); // what is outside of the picture: WRAP_
TextureObject *RS_materialGetTexture(Material *material, int place); // one of its textures

// These hold the result of the stage before; the first stage has none, so it starts with the light, or with 0.
inline int RS_previousColor(int stage)
{
    return stage == 0 ? GX_CC_RASC : GX_CC_CPREV;
}

inline int RS_previousAlpha(int stage)
{
    return stage == 0 ? GX_CA_ZERO : GX_CA_APREV;
}

// GX_CA_KONST is this constant in the stage.
inline void RS_setConstantAlpha(int stage, int constant)
{
    fn_7F63B784(stage, constant);
    stage_has_constant_alpha[stage] = 1;
}

// Only that a stage has one.
inline void RS_setHasConstantAlpha(int stage, int has_constant)
{
    stage_has_constant_alpha[stage] = has_constant;
}

inline void RS_loadMaterialTexture(Material *material, int index, int texture_map)
{
    fn_7F63A210(&material->textures.list[index].texture, texture_map);
    if (material->textures.list[index].format == GX_TF_C8)
        fn_7F63A29C(&material->textures.list[index].palette, 0);
}

// The texture that gives a material its color.
inline void RS_loadColorTexture(Material *material, int texture_map)
{
    render_state->texture_map = texture_map;
    RS_loadMaterialTexture(material, 0, texture_map);
}

// The graphics library wants to know whether the last thing that was sent is the value of a register.
static inline void setBpNotSent(int not_sent)
{
    gx_state->bp_not_sent = not_sent;
}

// Loads one of the graphics chip's registers; the register number is the top byte of the value.
static inline void writeBp(u32 value)
{
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = value;
    setBpNotSent(0);
}

// Loads the 12 numbers of one matrix of the array of ARRAY_POSITION_MATRICES. id: which of the position matrices it becomes, 3 for each (POSITION_MATRIX_0 ...).
static inline void loadPositionMatrix(u32 index, u32 id)
{
    id *= 4; // four numbers in each row
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_POSITION_MATRIX;
    GXWGFifo[0].as_u32 = index << 16 | 11 << 12 | id;
}

// Loads 3 numbers from the array for ARRAY_NORMAL_MATRICES, whose entries are the rows of the matrices, as one row of the first normal matrix.
static inline void loadNormalMatrixRow(u32 index, u32 row)
{
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_NORMAL_MATRIX;
    GXWGFifo[0].as_u32 = index << 16 | 2 << 12 | 0x400 + row * 3; // the normal matrices start at 0x400 in the chip's memory
}

// Sets what a stage does for the color: (d + a * (1 - c) + b * c + bias) * scale; with GX_TEV_SUB the middle part is taken away. a to d: GX_CC_..., out: GX_TEVPREV ...
// bias: BIAS_..., op: GX_TEV_ADD or GX_TEV_SUB, clamp: the result is from 0 to 255, scale: SCALE_BY_...
static inline void setTevColor(int stage, int a, int b, int c, int d, int bias, int op, int clamp, int scale, int out)
{
    int not_sent = 0;
    u32 value = 0xC0000000 | stage << 25 | a << 12 | b << 8 | c << 4 | d | bias << 16 | op << 18 | scale << 20
            | clamp << 19 | out << 22;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = value;
    gx_state->bp_not_sent = not_sent;
}

// The same for the alpha; a to d: GX_CA_... It also makes the stage use the channels of its texture and light as they are (GX_TEV_SWAP0).
static inline void setTevAlpha(int stage, int a, int b, int c, int d, int bias, int op, int clamp, int scale, int out)
{
    int not_sent = 0;
    u32 value = 0xC1000000 | stage << 25 | a << 13 | b << 10 | c << 7 | d << 4 | bias << 16 | op << 18 | scale << 20
        | clamp << 19 | out << 22;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = value;
    gx_state->bp_not_sent = not_sent;
}

// As setTevColor, but for any operation. Those above 1 compare a and b, and need no bias.
static inline void setTevColorOperation(int stage, int a, int b, int c, int d, int bias, int op, int clamp, int scale, int out)
{
    u32 value = 0xC0000000 | stage << 25 | a << 12 | b << 8 | c << 4 | d | (op & 1) << 18 | (op > 1 ? 3 : bias) << 16
        | (op > 1 ? op >> 1 & 3 : scale) << 20 | out << 22 | clamp << 19;

    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = value;
    gx_state->bp_not_sent = 0;
}

// The same for the alpha.
static inline void setTevAlphaOperation(int stage, int a, int b, int c, int d, int bias, int op, int clamp, int scale, int out)
{
    u32 value = 0xC1000000 | stage << 25 | a << 13 | b << 10 | c << 7 | d << 4 | (op & 1) << 18 | (op > 1 ? 3 : bias) << 16
        | (op > 1 ? op >> 1 & 3 : scale) << 20 | out << 22 | clamp << 19;

    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = value;
    gx_state->bp_not_sent = 0;
}

// As setTevAlpha, but also picks the channel swap table used for the texture.
static inline void setTevAlphaSwap(int stage, int a, int b, int c, int d, int bias, int op, int clamp, int scale,
                                   int out, int swap)
{
    writeBp(0xC1000000 | stage << 25 | a << 13 | b << 10 | c << 7 | d << 4 | bias << 16 | op << 18 | scale << 20
            | out << 22 | clamp << 19 | swap << 2);
}

// Sets a color register. Both halves are sent twice.
static inline void setTevRegister(int tev_register, Color color)
{
    u32 red_alpha = 0xE0000000 | tev_register << 25 | color.a << 12 | color.r;
    u32 blue_green = 0xE1000000 | tev_register << 25 | color.g << 12 | color.b;

    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = blue_green;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = blue_green;
    gx_state->bp_not_sent = 0;
}

// The same for a color that is given as four numbers.
static inline void setTevRegisterParts(int tev_register, int r, int g, int b, int a)
{
    u32 red_alpha = 0xE0000000 | tev_register << 25 | a << 12 | r;
    u32 blue_green = 0xE1000000 | tev_register << 25 | g << 12 | b;

    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = blue_green;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = blue_green;
    gx_state->bp_not_sent = 0;
}

// Sets only the alpha of a color register, and its red to 0. It is sent three times.
static inline void setTevRegisterAlpha(int tev_register, u8 alpha)
{
    u32 red_alpha = 0xE0000000 | tev_register << 25 | alpha << 12;

    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    gx_state->bp_not_sent = 0;
}

// The same for an alpha that can be below 0 or above 255.
static inline void setTevRegisterAlphaSigned(int tev_register, short alpha)
{
    u32 red_alpha = 0xE0000000 | tev_register << 25 | (alpha & 0x7ff) << 12;

    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    gx_state->bp_not_sent = 0;
}

// setTevRegister with 10 bits and a sign for each part: it can be below 0 or above 255. The second half is sent three times.
static inline void setTevRegisterSigned(int tev_register, SignedColor color)
{
    u32 red_alpha = 0xE0000000 | tev_register << 25 | (color.a & 0x7ff) << 12 | (color.r & 0x7ff);
    u32 blue_green = 0xE1000000 | tev_register << 25 | (color.g & 0x7ff) << 12 | (color.b & 0x7ff);

    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = blue_green;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = blue_green;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = blue_green;
    setBpNotSent(0);
}

}

// These write one vertex's place or texture coordinates to the graphics chip.
inline void RS_writePosition(short x, short y)
{
    GXWGFifo[0].as_s16 = x;
    GXWGFifo[0].as_s16 = y;
}

inline void RS_writePosition(short x, short y, short z)
{
    GXWGFifo[0].as_s16 = x;
    GXWGFifo[0].as_s16 = y;
    GXWGFifo[0].as_s16 = z;
}

inline void RS_writeFlatPosition(float x, float y)
{
    GXWGFifo[0].as_f32 = x;
    GXWGFifo[0].as_f32 = y;
}

inline void RS_writeBytePosition(signed char x, signed char y)
{
    GXWGFifo[0].as_s8 = x;
    GXWGFifo[0].as_s8 = y;
}

inline void RS_writePosition(float x, float y, float z)
{
    GXWGFifo[0].as_f32 = x;
    GXWGFifo[0].as_f32 = y;
    GXWGFifo[0].as_f32 = z;
}

inline void RS_writeSignedTexCoord(signed char s, signed char t)
{
    GXWGFifo[0].as_s8 = s;
    GXWGFifo[0].as_s8 = t;
}

inline void RS_writeNormal(signed char x, signed char y, signed char z)
{
    GXWGFifo[0].as_s8 = x;
    GXWGFifo[0].as_s8 = y;
    GXWGFifo[0].as_s8 = z;
}

inline void RS_writeFloatNormal(float x, float y, float z)
{
    GXWGFifo[0].as_f32 = x;
    GXWGFifo[0].as_f32 = y;
    GXWGFifo[0].as_f32 = z;
}

inline void RS_writeColor(u8 r, u8 g, u8 b, u8 a)
{
    GXWGFifo[0].as_u8 = r;
    GXWGFifo[0].as_u8 = g;
    GXWGFifo[0].as_u8 = b;
    GXWGFifo[0].as_u8 = a;
}

// A color in two bytes: 5 bits of red, 6 of green and 5 of blue.
inline u16 RS_packColor(u8 r, u8 g, u8 b)
{
    return (r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3;
}

inline void RS_writePackedColor(u16 color)
{
    GXWGFifo[0].as_u16 = color;
}

// Which point of an array it is.
inline void RS_writeIndex(u16 index)
{
    GXWGFifo[0].as_u16 = index;
}

// The same for an array with 256 points at most.
inline void RS_writeByteIndex(u8 index)
{
    GXWGFifo[0].as_u8 = index;
}

inline void RS_writeTexCoord(u8 s, u8 t)
{
    GXWGFifo[0].as_u8 = s;
    GXWGFifo[0].as_u8 = t;
}

inline void RS_writeTexCoordFloat(float s, float t)
{
    GXWGFifo[0].as_f32 = s;
    GXWGFifo[0].as_f32 = t;
}


// Makes the graphics chip draw a display list, as GXCallDisplayList does, but without looking whether other settings still have to be sent.
inline void RS_callDisplayList(const void *commands, u32 size)
{
    GXWGFifo[0].as_u8 = DISPLAY_LIST_CALL;
    GXWGFifo[0].as_u32 = (u32)commands;
    GXWGFifo[0].as_u32 = size;
}

#endif
