#ifndef WATER_SHADER_H
#define WATER_SHADER_H

// Draws the water of a level: small waves that the graphics chip works out by itself in a texture, a picture of the sky and of clouds that they bend, and the
// bright spot of the sun. The settings are in water.h.

#include "graphics_library.h"
#include "shading/light_set.h"
#include "math_asm.h"
#include "graphics/rendering.h"
#include "shading/tev.h"
#include "shading/texture_priority.h"
#include "landscape/water.h"
#include "graphics_numbers.h"

enum { DISPLACEMENT_SIZE = 32 }; // of the texture displacement
enum { WAVE_PIXEL_COUNT = 5 }; // what a step of the waves reads for each pixel: the four around it, and then the pixel itself

// water_shader, for the level that is loaded (0x1a0 bytes).
struct WaterShader {
    TextureObject reflection_map; // the sky with its clouds
    TextureObject spot; // "waterSpotMap": the light of the sun
    TextureObject bumps; // the slopes of the waves
    TextureObject smooth_bumps; // the same pixels, but fewer of its smaller sizes are used
    TextureObject waves; // how high the water is at each place (red), and how fast that changes (green)
    TextureObject displacement; // moves the colors of the reflection map around, so that they lie in rings
    TextureObject ramp_texture; // of the colors below
    WaterSettings *settings;
    float rain; // how much it rains, from 0 to 1
    unsigned char *wave_pixels;
    void *bump_pixels;
    void *reflection_map_pixels;
    unsigned char *displacement_pixels;
    void *ramp_pixels;
    Viewport *viewport; // the waves are drawn here
    Matrix34 reflection_matrix; // from a direction to a place in the reflection map
    RampColors ramp; // of the sky
    int random_seed; // for the reflection map, which always gets the same clouds
    int bump_map; // the texture map that has the waves for the light
    int bump_coord; // its texture coordinates
    float wait; // for the next step of the waves: one is due when this is above 0.95
    float seed_wait; // for the next drop that makes waves: one falls when this is not above 0
    float rotation; // of the reflection map, in degrees
    float bump_scale; // how much the waves bend things: less if the camera is near
    float specular_scale; // 0 to 1: how much steeper the waves have to be to get light: more if the camera is near
    unsigned int step_count; // how many steps the waves are to do: many at first
    float wind_time; // how much longer it blows; 0: it doesn't
    float wind_wait; // until it blows again
    unsigned char has_reflection_map;
    unsigned char is_moving; // time goes on
    unsigned char unk_19a[0x1a0 - 0x19a];

    WaterShader(WaterSettings *settings) NAMED(WaterShader__ctor);
    ~WaterShader();
};

// A stage reads its texture where the waves of an indirect stage say.
inline void RS_bendWaterStage(int stage, int indirect_stage, int matrix, int adds_previous, int alpha)
{
    fn_7F63AE54(stage, indirect_stage, 0, GX_ITB_STU, matrix, GX_ITW_OFF, GX_ITW_OFF, adds_previous, 0, alpha);
    render_state->indirect_stages |= 1 << stage;
}

// setTevRegisterAlpha with a red. It is sent three times as well.
inline void RS_setTevRegisterRedAlpha(int tev_register, u8 red, u8 alpha)
{
    u32 red_alpha = 0xE0000000 | tev_register << 25 | alpha << 12 | red;

    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    GXWGFifo[0].as_u8 = DISPLAY_LIST_LOAD_BP;
    GXWGFifo[0].as_u32 = red_alpha;
    gx_state->bp_not_sent = 0;
}

// The settings for RS_waterShaderFillViewport, and for the other things that are drawn flat into a texture.
inline void RS_setupFlatDrawing()
{
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    RS_gfxSetCullMode(HIDE_NO_SIDES);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
}

extern "C" {

extern signed char wave_pixel_x[WAVE_PIXEL_COUNT]; // where these pixels are, counted from the one that is worked out: to the side
extern signed char wave_pixel_y[WAVE_PIXEL_COUNT]; // and up or down

void RS_waterShaderSetupDraw(WaterShader *water, const Vec3 *position, Matrix34 to_world, int has_vertex_alpha, float height);
void RS_waterShaderAddCloudShadowStage(WaterShader *water, StageCounters *counters);
void RS_waterShaderAddReflectionStages(WaterShader *water, StageCounters *counters, float distance, const Vec3 *eye, Matrix34 to_world);
void RS_waterShaderAddSpotStages(WaterShader *water, StageCounters *counters, const Vec3 *eye, const Vec3 *position, float distance);
void RS_waterShaderAddFinalStages(WaterShader *water, StageCounters *counters);
void RS_waterShaderLoadBumpMatrices(WaterShader *water);
void RS_waterShaderMakeSpotMatrix(WaterShader *water, Matrix34 result, const Vec3 *eye, const Vec3 *position, float distance);
u8 RS_waterShaderComputeWindForce(WaterShader *water);
void RS_waterShaderStepWaves(WaterShader *water, u8 velocity, u8 equal_force, u8 pull_force, u8 wind);
void RS_waterShaderUpdateWaves(WaterShader *water, int is_visible, float distance, float speed); // lets the waves go on, see there
void RS_waterShaderFillViewport(WaterShader *water);
void RS_waterShaderSeedWaves(WaterShader *water);
void RS_waterShaderSmoothWaves(WaterShader *water, u8 position_filter, u8 velocity_filter);
void RS_waterShaderDrawBumps(WaterShader *water);
void RS_waterShaderDrawReflectionMap(WaterShader *water);
void RS_waterShaderDrawDisplacement(WaterShader *water);
void RS_waterShaderDrawReflectionSky(WaterShader *water);
void RS_waterShaderDrawReflectionClouds(WaterShader *water);
float RS_waterShaderGetReflectionBumpStrength(WaterShader *water); // how much the waves bend a reflection
float RS_waterShaderGetReflectionBumpScale(WaterShader *water); // how often they repeat for that
void RS_waterShaderEndDraw(WaterShader *water); // after the water was drawn; it does not use the parameter
void RS_waterShaderMakeReflectionMatrix(WaterShader *water, Matrix34 result, const Vec3 *eye, Matrix34 to_world, float height, float pull_in);
void RS_waterShaderSetupChannels(WaterShader *water, int has_haze, int has_vertex_alpha);
void RS_waterShaderLoadPixelMatrices(WaterShader *water, float scale);
void RS_waterShaderResetRandom(WaterShader *water);
float RS_waterShaderNextRandom(WaterShader *water);

}

#endif
