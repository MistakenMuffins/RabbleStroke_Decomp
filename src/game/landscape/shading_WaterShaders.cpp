#include "effects/effect.h"
#include "effects/marks.h"
#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "landscape/ground_shading.h"
#include "landscape/landscape.h"
#include "landscape/water.h"
#include "landscape/water_shader.h"
#include "levels/level.h"
#include "math/vector.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "objects/scroller.h"
#include "shading/chip_lights.h"
#include "shading/layered_fog.h"
#include "system/memory_heap.h"

// Gives the settings of the water their standard values, for what a level does not set itself.
void RS_waterSettingsSetDefaults(WaterSettings *settings)
{
    RS_memClear(settings, sizeof(WaterSettings));
    settings->enable_spot = 1;
    settings->enable_shadows = 1;
    settings->bump_scale_a = 0.33f;
    settings->bump_scale_b = 0.19f;
    settings->bump_strength_0 = -0.1f;
    settings->bump_strength_1 = -0.43f;
    settings->max_alpha = 255;
    settings->specular_strength = 126;
    settings->planar_scale_x = 3500.0f;
    settings->planar_scale_y = 7500.0f;
    settings->rotation_speed = 2.1f;
    settings->force_solid = 0;
    settings->bump_counter_scale = 0.0f;
    settings->reflection_enable = 1;
    settings->reflection_alpha = 100;
    settings->reflection_bump_strength = 0.05f;
    settings->reflection_bump_scale = 0.07f;
    settings->specular_color.r = 230;
    settings->specular_color.g = 177;
    settings->specular_color.b = 124;
    settings->specular_color.a = 0;
    settings->reflection_map_tint.r = 207;
    settings->reflection_map_tint.g = 164;
    settings->reflection_map_tint.b = 112;
    settings->reflection_map_tint.a = 0;
    settings->cloud_sub_color.r = 20;
    settings->cloud_sub_color.g = 15;
    settings->cloud_sub_color.b = 15;
    settings->cloud_sub_color.a = 0;
    settings->clearness = 4.0f;
    settings->normal_scale = 1.0f;
    settings->update_dist_scale = 3.0f;
    settings->update_speed_scale = 6.0f;
    settings->velocity = 109;
    settings->equal_force = 3;
    settings->pull_force = 255;
    settings->pos_filter = 255;
    settings->vel_filter = 227;
    settings->wave_texture_size = 256;
    settings->seed_amount = 0.0f;
    settings->seed_amount_rain = 0.0f;
    settings->seed_size = 0.15f;
    settings->seed_size_rain = 0.15f;
    settings->soft_seed = 0;
    settings->wind_basic_force = 1;
    settings->cloud_count = 275;
    settings->gradient_displace = 0.2f;
    settings->cloud_len_bias = 1.15f;
    settings->cloud_len_random = 26.0f;
    settings->cloud_alpha_bias = 0.0f;
    settings->cloud_alpha_random = 0.22f;
    settings->cloud_thickness_bias = 0.044f;
    settings->cloud_thickness_random = 0.05f;
    settings->cloud_dist_bias = 0.16f;
    settings->cloud_dist_random = 0.97f;
    settings->reflection_map_size = 128;
    settings->reflection_map_pull_in = 0.008f;
    settings->reflection_map_color_a.r = 140;
    settings->reflection_map_color_a.g = 154;
    settings->reflection_map_color_a.b = 166;
    settings->reflection_map_color_a.a = 0;
    settings->reflection_map_color_b.r = 0;
    settings->reflection_map_color_b.g = 91;
    settings->reflection_map_color_b.b = 111;
    settings->reflection_map_color_b.a = 0;
    settings->reflection_map_color_c.r = 83;
    settings->reflection_map_color_c.g = 120;
    settings->reflection_map_color_c.b = 113;
    settings->reflection_map_color_c.a = 0;
    settings->reflection_map_color_d.r = 0;
    settings->reflection_map_color_d.g = 33;
    settings->reflection_map_color_d.b = 48;
    settings->reflection_map_color_d.a = 0;
}

// Constructor of the water's shader: allocates its textures and the viewport for the waves. These start with random numbers and get 512 steps at once.
WaterShader::WaterShader(WaterSettings *new_settings)
{
    RS_memClear(this, sizeof(*this));

    settings = new_settings;
    TextureFile *spot_file = RS_textureFind("waterSpotMap", 0);
    RS_textureInitFromFile(&spot, 0, spot_file, 0, 0, 0.0f);

    unsigned short size = new_settings->wave_texture_size;
    unsigned int byte_count = GXGetTexBufferSize(size, size, GX_TF_RGBA8, 0, 0);
    wave_pixels = (unsigned char *)RS_memAlloc(byte_count, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
    for (unsigned int i = 0; i < byte_count; i++)
        wave_pixels[i] = RS_randInt();
    DCFlushRange(wave_pixels, byte_count);
    fn_7F63999C(&waves, wave_pixels, size, size, GX_TF_RGBA8, WRAP_REPEAT, WRAP_REPEAT, 0);
    fn_7F639C30(&waves, FILTER_NEAREST, FILTER_NEAREST, 0.0f, 0.0f, 0.0f, 0, 0, ANISOTROPY_1);

    bump_pixels = RS_memAlloc(GXGetTexBufferSize(size, size, GX_TF_IA8, 1, 4), MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4 | MEMORY_FLAG_FLUSH);
    fn_7F63999C(&bumps, bump_pixels, size, size, GX_TF_IA8, WRAP_REPEAT, WRAP_REPEAT, 0);
    fn_7F639C30(&bumps, FILTER_LINEAR_BOTH_MIPMAPS, FILTER_LINEAR, 0.0f, 3.0f, 0.0f, 0, 0, ANISOTROPY_1);
    fn_7F63999C(&smooth_bumps, bump_pixels, size, size, GX_TF_IA8, WRAP_REPEAT, WRAP_REPEAT, 0);
    fn_7F639C30(&smooth_bumps, FILTER_LINEAR_BOTH_MIPMAPS, FILTER_LINEAR, 0.0f, 1.0f, 0.0f, 0, 0, ANISOTROPY_1);

    viewport = new Viewport;
    RS_viewportSetRect(viewport, 0, 0, size, size, 0);
    viewport->has_dither = 0;
    RS_viewportSetWritesAlpha(viewport, true);
    viewport->is_for_texture = 1;

    Matrix34 scale;
    RS_memClear(reflection_matrix, sizeof(reflection_matrix));
    reflection_matrix[0][0] = reflection_matrix[1][2] = reflection_matrix[2][1] = 1.0f;
    RS_mtxFromScaleFactors(scale, 0.5f, -0.5f, 0.0f);
    fn_8003ED90(scale, 0.25f, 0.25f, 1.0f);
    PSMTXConcat(reflection_matrix, scale, reflection_matrix);

    size = new_settings->reflection_map_size;
    reflection_map_pixels = RS_memAlloc(GXGetTexBufferSize(size, size, GX_TF_RGB565, 0, 0), MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4 | MEMORY_FLAG_FLUSH);
    fn_7F63999C(&reflection_map, reflection_map_pixels, size, size, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);
    displacement_pixels = (unsigned char *)RS_memAlloc(
        GXGetTexBufferSize(DISPLACEMENT_SIZE, DISPLACEMENT_SIZE, GX_TF_I8, 0, 0), MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4 | MEMORY_FLAG_FLUSH);
    fn_7F63999C(&displacement, displacement_pixels, DISPLACEMENT_SIZE, DISPLACEMENT_SIZE, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
    ramp_pixels = RS_memAlloc(GXGetTexBufferSize(4, 256, GX_TF_RGB565, 0, 0), MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4 | MEMORY_FLAG_FLUSH);
    fn_7F63999C(&ramp_texture, ramp_pixels, 4, 256, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);

    ramp.count = REFLECTION_MAP_COLORS;
    ramp.places[1] = 0.33f;
    ramp.places[2] = 0.66f;
    ramp.places[3] = 1.0f;
    seed_wait = 1.0f;
    step_count = 512;
    is_moving = 1;
    wait = 0.0f;
    rain = 0.0f;
    water_shader = this;
}

// Sets up the graphics chip for drawing the water: the texture matrices, and the stages for the light, the reflection map, the sun and the fog. position: the
// place in the world that the vertices count from, to_world: the matrix from the vertices to the world, height: that of the water. The nearer the camera is to the
// water, the less the waves bend things, and the less light they get.
void RS_waterShaderSetupDraw(WaterShader *water, const Vec3 *position, Matrix34 to_world, int has_vertex_alpha, float height)
{
    const Vec3 *eye = &current_view->camera->position;
    float distance = eye->u.values[1] - height;
    float nearness = 1.0f - RS_clamp(distance, 0.0f, 220.0f) * (1.0f / 220.0f);
    StageCounters counters;

    water->bump_scale = RS_clamp(1.0f - nearness * water->settings->bump_counter_scale, 0.0f, 1.0f);
    water->specular_scale = RS_clamp(nearness * water->settings->specular_counter_scale, 0.0f, 1.0f);
    RS_materialPrepareDraw(0);
    RS_materialRestoreState(0);
    RS_lightsUseGlobal();
    RS_gfxSetCullMode(HIDE_FRONT_SIDES);
    RS_gfxSetBlending(water->settings->force_solid == 0);
    RS_gfxSetDepth(PASSES_IF_LESS_OR_EQUAL, 1);
    RS_waterShaderSetupChannels(water, RS_scatteringIsOn(), has_vertex_alpha);
    RS_waterShaderLoadBumpMatrices(water);
    RS_stageCountersClear(&counters);
    RS_waterShaderAddCloudShadowStage(water, &counters);
    RS_waterShaderAddReflectionStages(water, &counters, distance, eye, to_world);
    RS_waterShaderAddSpotStages(water, &counters, eye, position, distance);
    RS_waterShaderAddFinalStages(water, &counters);

    int fog_layers = RS_layeredFogObjectMask(0, height, 1.0f);
    if (fog_layers)
        RS_layeredFogAddStages(&counters, fog_layers, 0);
    if (RS_scatteringIsOn())
        RS_effectAddFogStages(&counters, 4, 1);
    RS_stageCountersApply(&counters);

    Color color = water->settings->specular_color;
    color.a = (u8)(water->specular_scale * 48.0f + water->settings->specular_strength);
    setTevRegister(GX_TEVREG0, color);
    color = water->settings->reflection_map_tint;
    color.a = water->settings->max_alpha;
    RS_constantColorSet(0, &color);
    RS_constantColorSet(1, &water->settings->cloud_sub_color);
}

// Adds the first stage of the water: the shadows of the clouds that move over the ground, times the shade that the vertices of the water have. Without clouds that
// shade is all.
void RS_waterShaderAddCloudShadowStage(WaterShader *water, StageCounters *counters)
{
    TextureMatrix matrix;
    int is_darkness; // the texture says how dark the shadow is, not how bright. BUG: without clouds nobody sets it, but it is read below
    int is_in_alpha; // of the texture
    int has_light; // the clouds are the picture of a light
    int coord;
    int map;
    int shadow;
    int light;

    TextureObject *clouds = ground_shader ? RS_groundShaderGetClouds(ground_shader, &matrix, &is_darkness, &is_in_alpha, &has_light) : 0;
    int stage = counters->tev_stage;

    RS_stageCountersAdd(counters, 1, 0, 0, 0);
    if (clouds) {
        map = counters->texture_map;
        RS_stageCountersAdd(counters, 0, 0, 1, 0);
        fn_7F63A210(clouds, map);
        if (!has_light) {
            coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, TEXTURE_MATRIX_5, 0, SECOND_MATRIX_NONE);
            GXLoadTexMtxImm(matrix.rows, TEXTURE_MATRIX_5, MATRIX_IS_2X4);
        } else {
            coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_11);
        }
        shadow = GX_CC_TEXC;
        if (is_in_alpha)
            shadow = GX_CC_TEXA;
    } else {
        coord = GX_TEXCOORD_NULL;
        map = GX_TEXMAP_NULL;
        shadow = GX_CC_ONE;
        if (is_darkness)
            shadow = GX_CC_ZERO;
    }
    light = GX_CC_ONE;
    if (water->settings->enable_shadows)
        light = GX_CC_RASA;
    fn_7F63B978(stage, coord, map, CHANNEL_BOTH_1);
    if (!is_darkness)
        setTevColor(stage, GX_CC_ZERO, light, shadow, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    else
        setTevColor(stage, light, GX_CC_ZERO, shadow, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
}

// Adds the stages for the reflection map, which two layers of the same waves bend, and for the light on these waves. distance: how high the camera is above the
// water. Afterwards register 1 has the reflection map, register 2 the color of the light with the shadows, and the result is the reflection map less cloud_sub_color
// in the shadows.
void RS_waterShaderAddReflectionStages(WaterShader *water, StageCounters *counters, float distance, const Vec3 *eye, Matrix34 to_world)
{
    Matrix34 reflection_matrix;

    RS_waterShaderMakeReflectionMatrix(water, reflection_matrix, eye, to_world, distance, water->settings->reflection_map_pull_in);
    GXLoadTexMtxImm(reflection_matrix, TEXTURE_MATRIX_1, MATRIX_IS_3X4);
    GXLoadTexMtxImm(water->reflection_matrix, SECOND_MATRIX_18, MATRIX_IS_3X4);

    int stage = counters->tev_stage;
    int second_stage = stage + 1;
    int light_stage = stage + 2;
    int reflection_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, TEXTURE_MATRIX_1, 1, SECOND_MATRIX_18);
    int bump_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, TEXTURE_MATRIX_2, 0, SECOND_MATRIX_NONE);
    int second_bump_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, TEXTURE_MATRIX_3, 0, SECOND_MATRIX_NONE);
    int reflection_map = counters->texture_map;
    int bump_map = reflection_map + 1;
    int indirect_stage = counters->indirect_stage;
    int second_indirect_stage = indirect_stage + 1;

    RS_stageCountersAdd(counters, 3, 0, 2, 2);
    // Without the swirls of the fog there is a texture map left for the light to have the smoother waves
    if ((current_layered_fog->flags & (LAYERED_FOG_ON | LAYERED_FOG_DENSITY_MODE)) != (LAYERED_FOG_ON | LAYERED_FOG_DENSITY_MODE)) {
        water->bump_map = counters->texture_map;
        RS_stageCountersAdd(counters, 0, 0, 1, 0);
        fn_7F63A210(&water->smooth_bumps, water->bump_map);
    } else {
        water->bump_map = bump_map;
    }
    water->bump_coord = second_bump_coord;

    fn_7F63B17C(indirect_stage, bump_coord, bump_map);
    fn_7F63B17C(second_indirect_stage, second_bump_coord, bump_map);
    RS_bendWaterStage(stage, indirect_stage, INDIRECT_MATRIX_1, 0, 1);
    RS_bendWaterStage(second_stage, second_indirect_stage, INDIRECT_MATRIX_1, 1, 1);
    fn_7F63A210(&water->reflection_map, reflection_map);
    fn_7F63A210(&water->bumps, bump_map);
    fn_7F63B978(stage, reflection_coord, reflection_map, CHANNEL_BUMP_FULL);
    fn_7F63B978(second_stage, reflection_coord, reflection_map, CHANNEL_BUMP_FULL);
    fn_7F63B978(light_stage, bump_coord, water->bump_map, CHANNEL_NONE);

    setTevColor(stage, GX_CC_ZERO, GX_CC_C0, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    fn_7F63B728(second_stage, COLOR_CONSTANT_K0);
    setTevColor(second_stage, GX_CC_ZERO, GX_CC_KONST, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    fn_7F63B728(light_stage, COLOR_CONSTANT_K1);
    setTevColor(light_stage, GX_CC_KONST, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C1, 0, 1, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(second_stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(second_stage), 0, 0, 1, 0, GX_TEVPREV);
    // How much steeper the wave is than it has to be for the light: the slope less the alpha of register 0 (specular_strength), twice
    setTevAlpha(light_stage, GX_CA_A0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 1, 1, 1, GX_TEVREG1);
}

// Adds the stages for the bright spot of the sun, which the waves bend as well. Its color goes into register 1, and the alpha becomes the opacity of the water, with the
// spot added. Without it they are there, but the color is black and the alpha only the opacity.
void RS_waterShaderAddSpotStages(WaterShader *water, StageCounters *counters, const Vec3 *eye, const Vec3 *position, float distance)
{
    Matrix34 matrix;

    RS_waterShaderMakeSpotMatrix(water, matrix, eye, position, distance);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_4, MATRIX_IS_2X4);

    int stage = counters->tev_stage;
    int spot_stage = stage + 1;
    int coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_2X4, COORDS_OF_POSITION, TEXTURE_MATRIX_4, 0, SECOND_MATRIX_NONE);
    int map = counters->texture_map;

    RS_stageCountersAdd(counters, 2, 0, 1, 0);
    fn_7F63A210(&water->spot, map);
    RS_bendWaterStage(stage, 0, INDIRECT_MATRIX_0, 0, 0);
    RS_bendWaterStage(spot_stage, 1, INDIRECT_MATRIX_0, 1, 0);
    fn_7F63B978(stage, coord, map, CHANNEL_NONE);
    fn_7F63B978(spot_stage, coord, map, CHANNEL_BOTH_0);
    // BUG: the inputs of the alpha are used for the color here. It makes no difference, because these stages are never the first ones.
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(spot_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, water->settings->enable_spot ? GX_CC_TEXC : GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(spot_stage, GX_CA_ZERO, water->settings->enable_spot ? GX_CA_TEXA : GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, 0, 0, 1, 0, GX_TEVPREV);
}

// Adds the stages that put it all together: the light on the waves, from both layers of them, is added to the bright spot, and both are multiplied with the color of the
// light and added to the reflection. The first stage also adds the point lights, the last one multiplies the alpha with max_alpha.
void RS_waterShaderAddFinalStages(WaterShader *water, StageCounters *counters)
{
    int bump_stage = counters->tev_stage;
    int has_constant = 1;
    int scale_stage = bump_stage + 1;
    int light_stage = bump_stage + 2;
    int last_stage = bump_stage + 3;

    RS_stageCountersAdd(counters, 4, 0, 0, 0);
    fn_7F63B978(bump_stage, water->bump_coord, water->bump_map, CHANNEL_BOTH_1);
    fn_7F63B978(scale_stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    fn_7F63B978(light_stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    fn_7F63B978(last_stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(bump_stage, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
    // BUG: as in RS_waterShaderAddSpotStages, the input of the alpha for the color
    setTevColor(scale_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, RS_previousAlpha(scale_stage), 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(light_stage, GX_CC_ZERO, GX_CC_RASA, GX_CC_A1, GX_CC_C1, 0, 0, 1, 0, GX_TEVREG1);
    setTevColor(last_stage, GX_CC_ZERO, GX_CC_C2, GX_CC_C1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(bump_stage, GX_CA_A0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 1, 1, 1, GX_TEVREG2);
    setTevAlpha(scale_stage, GX_CA_A1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A2, 2, 0, 1, 2, GX_TEVREG1);
    setTevAlpha(light_stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(light_stage), 0, 0, 1, 0, GX_TEVPREV);
    if (water->settings->max_alpha < 255) {
        fn_7F63B784(last_stage, ALPHA_CONSTANT_K0_A);
        RS_setHasConstantAlpha(last_stage, has_constant);
        setTevAlphaSwap(last_stage, GX_CA_ZERO, GX_CA_APREV, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV, GX_TEV_SWAP0);
    } else {
        setTevAlpha(last_stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(last_stage), 0, 0, 1, 0, GX_TEVPREV);
    }
}

// Loads the matrices for the waves: how often their texture repeats, for each of the two layers, and how far they bend the reflection map and the bright spot.
void RS_waterShaderLoadBumpMatrices(WaterShader *water)
{
    float matrix[2][4]; // from a place on the ground to the texture
    float offsets[2][3];

    RS_memClear(matrix, sizeof(matrix));
    matrix[0][0] = matrix[1][2] = water->settings->bump_scale_a * (1.0f / 128.0f);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_2, MATRIX_IS_2X4);
    matrix[0][0] = matrix[1][2] = water->settings->bump_scale_b * (1.0f / 128.0f);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_3, MATRIX_IS_2X4);

    float size = fn_7F639E64(&water->reflection_map);
    float scale = size * (1.0f / 256.0f);
    scale *= water->bump_scale;
    offsets[0][0] = offsets[0][1] = offsets[1][0] = offsets[1][1] = scale * water->settings->bump_strength_0;
    offsets[0][2] = offsets[1][2] = 0.0f;
    fn_7F63AEC0(INDIRECT_MATRIX_1, offsets, 0);
    scale = size * (1.0f / 256.0f);
    scale *= water->bump_scale;
    offsets[0][0] = offsets[0][1] = offsets[1][0] = offsets[1][1] = scale * water->settings->bump_strength_1;
    fn_7F63AEC0(INDIRECT_MATRIX_0, offsets, 0);
}

// Makes the matrix from a place on the water, counted from position, to the texture of the bright spot, which goes from below the camera towards the sun. It is larger the
// higher the camera is, and narrower while the sun is low. distance: how high the camera is above the water.
void RS_waterShaderMakeSpotMatrix(WaterShader *water, Matrix34 result, const Vec3 *eye, const Vec3 *position, float distance)
{
    Vec3 place;
    Vec3 light_way; // which way the light shines, seen from above

    place.RS_setDifference(*eye, *position);
    light_way = current_light_set->direction;
    light_way.u.values[1] = 0.0f;
    RS_vec3Normalize(&light_way);

    float part = RS_clamp(distance, 250.0f, 1250.0f);
    part = RS_smoothStep((part - 250.0f) * 0.001f) + 0.5f;
    float width = water->settings->planar_scale_x * part;
    float length = water->settings->planar_scale_y * part;
    if (part > 1.0f)
        width *= part;

    // In degrees above the horizon
    float sun_height = fn_8003D55C(current_light_set->direction.u.values[1]) * -57.29578f;
    part = RS_clamp(sun_height, 0.0f, 90.0f) * (1.0f / 90.0f);
    part = part * 2.75f;
    part = RS_clamp(part, 0.1f, 1.0f);
    width *= part;

    RS_mtxFromTranslation(result, -place.u.values[0], -place.u.values[2], 0.0f);
    RS_mtxRotZ(result, (float)atan2(light_way.u.values[0], light_way.u.values[2]) * 57.29578f - 180.0f);
    fn_8003ED90(result, place.u.values[0], place.u.values[2], 0.0f);
    fn_8003ED90(result, width * 0.5f, 0.0f, 0.0f);
    RS_mtxScaleAxes(result, 1.0f / width, 1.0f / length, 0.0f);
    fn_8003ED90(result, -place.u.values[0] / width, -place.u.values[2] / length, 0.0f);
    fn_8003ED14(result, 0.5f);

    // The texture's second coordinate comes from z, not from y
    result[0][2] = result[0][1];
    result[1][2] = result[1][1];
    result[1][1] = 0.0f;
    result[0][1] = 0.0f;
}

// Lets the waves go on by one step at most, or by all of the first ones at once. The farther away the ground is (distance: as a part of the way to where it ends) and
// the faster the camera moves (speed), the more frames go by between two steps. The graphics chip does the work: each step draws the texture of the waves
// again, from the pixels as they were before. At the end their slopes go into the texture that bends things.
void RS_waterShaderUpdateWaves(WaterShader *water, int is_visible, float distance, float speed)
{
    if (!water->has_reflection_map) {
        RS_waterShaderDrawReflectionMap(water);
        water->has_reflection_map = 1;
    }
    if (water->step_count <= 1) {
        if (!water->is_moving || !is_visible)
            return;

        float delay = water->settings->update_dist_scale * distance + water->settings->update_speed_scale * speed;
        float wait = water->wait;
        if (delay < 1.0f)
            wait += 1.0f - delay;
        water->wait = wait;
        if (wait <= 0.95f)
            return;
        water->wait = wait - 0.95f;
        if (water->wait >= 1.0f)
            water->wait = 1.0f;
    }

    RS_viewportPush(water->viewport, 0, 0);
    RS_materialPrepareDraw(0);
    RS_materialRestoreState(0);
    RS_gfxSetBlending(BLENDING_NONE);
    RS_gfxSetDepth(PASSES_ALWAYS, 0);
    RS_waterShaderLoadPixelMatrices(water, 1.0f);
    for (unsigned int i = 0; i < water->step_count; i++) {
        u8 wind = RS_waterShaderComputeWindForce(water);
        RS_waterShaderStepWaves(water, water->settings->velocity, water->settings->equal_force, water->settings->pull_force, wind);
        RS_waterShaderSeedWaves(water);
        RS_viewportCopyToTexture(water->viewport, &water->waves, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
        RS_waterShaderSmoothWaves(water, water->settings->pos_filter, water->settings->vel_filter);
        RS_viewportCopyToTexture(water->viewport, &water->waves, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    }
    water->step_count = 1;
    RS_waterShaderDrawBumps(water);
    RS_viewportCopyToTexture(water->viewport, &water->bumps, COPY_CLEARS_ALL, GX_CTF_RA8, 0);
    RS_viewportPop(water->viewport);
    RS_materialRestoreState(0);
    RS_renderStateForgetMaterial(0);
    RS_gfxSetBumpScale(1, render_state->bump_scale);
    RS_textureCacheInvalidateTexture(&water->smooth_bumps);
}

// Returns how strong the wind blows on the waves now. From time to time it gets stronger for a while and then weaker again.
u8 RS_waterShaderComputeWindForce(WaterShader *water)
{
    float frame_time = 1.0f / 60.0f;
    u8 force = water->settings->wind_basic_force;

    if (water->settings->wind_delay_time != 0.0f && water->settings->wind_on_strength && water->settings->wind_on_time != 0.0f) {
        if (water->wind_time == 0.0f) {
            water->wind_wait -= frame_time;
            if (water->wind_wait < 0.0f) {
                water->wind_wait = RS_randFloat() * water->settings->wind_delay_time * 0.3f + water->settings->wind_delay_time;
                water->wind_time = water->settings->wind_on_time;
            }
        }
        if (water->wind_time != 0.0f) {
            water->wind_time -= frame_time;
            if (water->wind_time < 0.0f)
                water->wind_time = 0.0f;
            force = water->settings->wind_basic_force + (u8)(fn_8003E108(water->wind_time * 3.1415927f / water->settings->wind_on_time) * water->settings->wind_on_strength);
        }
    }
    return force;
}

// One step of the waves: draws their texture from itself, each pixel from the four around it (texture coordinates 0 to 3) and its own values (4). Red is the height,
// green the speed. wind pushes them to one side, as two of the four pixels count a little more than the others: up to 16 it leaves out one frame of every wind + 1,
// above that it pushes harder.
void RS_waterShaderStepWaves(WaterShader *water, u8 velocity, u8 equal_force, u8 pull_force, u8 wind)
{
    unsigned int i;
    u8 push;

    RS_viewportSetPixelFormat(water->viewport, PIXELS_RGB8_DEPTH_24);
    fn_7F63A210(&water->waves, 0);
    GXSetNumTexGens(WAVE_PIXEL_COUNT);
    GXSetNumTevStages(11);
    for (i = 0; i < WAVE_PIXEL_COUNT; i++) {
        GXSetTexCoordGen2(i, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_0 + 3 * i, 0, SECOND_MATRIX_NONE);
        fn_7F63B978(i, i, 0, CHANNEL_NONE);
    }
    for (i = WAVE_PIXEL_COUNT; i < 11; i++)
        fn_7F63B978(i, WAVE_PIXEL_COUNT - 1, 0, CHANNEL_NONE);

    if (wind) {
        if (wind > 16)
            push = wind - 16;
        else
            push = shading_state->frame_count % (unsigned int)(wind + 1) ? 1 : 0;
    } else {
        push = 0;
    }

    RS_setTevRegisterRedAlpha(GX_TEVREG0, 0, 64 - push);
    RS_setTevRegisterRedAlpha(GX_TEVREG1, velocity, equal_force);
    RS_setTevRegisterRedAlpha(GX_TEVREG2, 0, equal_force >> 1);
    RS_constantColorSetAlpha(0, pull_force);
    RS_constantColorSetRgb(1, 255, 0, 0);
    RS_constantColorSetAlpha(1, (u8)(64 + push));

    // The color: the old height, then the new speed times velocity is added to it. The last stage puts the height into the red and the speed into the green
    for (i = 0; i < 7; i++)
        setTevColor(i, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(7, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXA, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(8, GX_CC_ZERO, GX_CC_C1, GX_CC_HALF, GX_CC_CPREV, 0, 1, 0, 0, GX_TEVPREV);
    setTevColor(9, GX_CC_ZERO, GX_CC_APREV, GX_CC_C1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B728(10, COLOR_CONSTANT_K1);
    setTevColor(10, GX_CC_APREV, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    // The alpha: how much higher the four pixels are than this one, times pull_force, and how far this one is from the middle height, times equal_force. The old speed is
    // added to that. The table 2 gives a stage the red of the texture as its alpha, the table 1 the green
    setTevAlphaSwap(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV, 2);
    setTevAlphaSwap(1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV, 2);
    fn_7F63B784(2, ALPHA_CONSTANT_K1_A);
    setTevAlphaSwap(2, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV, 2);
    fn_7F63B784(3, ALPHA_CONSTANT_K1_A);
    setTevAlphaSwap(3, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV, 2);
    fn_7F63B784(4, ALPHA_CONSTANT_K0_A);
    setTevAlpha(4, GX_CA_ZERO, GX_CA_APREV, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B784(5, ALPHA_CONSTANT_K0_A);
    setTevAlphaSwap(5, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV, 0, 1, 0, 0, GX_TEVPREV, 2);
    setTevAlphaSwap(6, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_APREV, 0, 1, 0, 0, GX_TEVPREV, 2);
    setTevAlphaSwap(7, GX_CA_A2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 0, 0, GX_TEVPREV, 2);
    setTevAlphaSwap(8, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV, GX_TEV_SWAP1);
    setTevAlpha(9, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(10, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    RS_setupFlatDrawing();
    RS_waterShaderFillViewport(water);
    for (i = 0; i < 6; i++)
        fn_7F63B784(i, ALPHA_CONSTANT_1);
    RS_renderStateForgetMaterial(0);
}

// Fills the whole viewport with the texture.
void RS_waterShaderFillViewport(WaterShader *)
{
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writePosition(-1.0f, 1.0f, -100.0f);
    RS_writeTexCoord(0, 0);
    RS_writePosition(1.0f, 1.0f, -100.0f);
    RS_writeTexCoord(1, 0);
    RS_writePosition(1.0f, -1.0f, -100.0f);
    RS_writeTexCoord(1, 1);
    RS_writePosition(-1.0f, -1.0f, -100.0f);
    RS_writeTexCoord(0, 1);
}

// Makes new waves: drops at random places, each one drawn as a flat shape with ten corners. There the water gets the highest speed upwards, and without soft_seed the
// greatest height, too. The more it rains, the more the settings for the rain count.
void RS_waterShaderSeedWaves(WaterShader *water)
{
    float dry = 1.0f - water->rain;
    float count = (water->settings->seed_amount * dry + water->settings->seed_amount_rain * water->rain) * (1.0f / 60.0f);
    float size = water->settings->seed_size * dry + water->settings->seed_size_rain * water->rain;

    water->seed_wait -= count;
    if (water->seed_wait > 0.0f)
        return;

    if (water->settings->soft_seed) {
        // The drops leave the height as it is, so they need the texture
        Matrix34 matrix;

        RS_viewportCopyToTexture(water->viewport, &water->waves, 0, COPY_FORMAT_OF_TEXTURE, 0);
        GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_POSITION, TEXTURE_MATRIX_9, 0, SECOND_MATRIX_NONE);
        RS_mtxFromScaleFactors(matrix, 0.5f, -0.5f, 0.0f);
        fn_8003ED90(matrix, 0.5f, 0.5f, 0.0f);
        GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_9, MATRIX_IS_2X4);
    }
    GXSetNumTevStages(1);
    fn_7F63B728(0, COLOR_CONSTANT_K1);
    setTevColor(0, GX_CC_ONE, GX_CC_TEXC, GX_CC_KONST, water->settings->soft_seed ? GX_CC_ZERO : GX_CC_ONE, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    while (water->seed_wait <= 0.0f) {
        float radius = RS_randFloat() * size * 0.15f;
        float x = RS_randFloat() * 2.0f - 1.0f;
        float y = RS_randFloat() * 2.0f - 1.0f;

        float angle = 0.0f;
        do {
            float edge_x[2];
            float edge_y[2];
            float edge_angle = angle;
            float next_angle = angle + 36.0f;

            for (unsigned int i = 0; i < 2; i++) {
                float radians = edge_angle * 0.017453292f;
                edge_angle += 36.0f;
                edge_x[i] = radius * sinf(radians) + x;
                edge_y[i] = radius * cosf(radians) + y;
            }
            GXBegin(PRIMITIVE_TRIANGLES, 0, 3);
            RS_writePosition(x, y, -100.0f);
            RS_writeTexCoord(0, 0);
            RS_writePosition(edge_x[0], edge_y[0], -100.0f);
            RS_writeTexCoord(0, 0);
            RS_writePosition(edge_x[1], edge_y[1], -100.0f);
            RS_writeTexCoord(0, 0);
            angle = next_angle;
        } while (angle < 360.0f);
        water->seed_wait += 1.0f;
    }
    if (water->settings->soft_seed)
        GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_0, 0, SECOND_MATRIX_NONE);
}

// Smooths the waves: each pixel gets a part of the four around it. position_filter and velocity_filter say how much of it stays, for the height and for how
// fast it changes; 255 is all. The texture coordinates are still those of RS_waterShaderStepWaves.
void RS_waterShaderSmoothWaves(WaterShader *water, u8 position_filter, u8 velocity_filter)
{
    GXSetNumTevStages(6);

    int position_part = (u8)((255 - position_filter) / 4); // of each pixel around it
    int velocity_part = (u8)((255 - velocity_filter) / 4);
    RS_setTevRegisterRedAlpha(GX_TEVREG0, position_part, velocity_part);
    RS_setTevRegisterRedAlpha(GX_TEVREG1, position_filter, velocity_filter);
    // For one of the four: with what the divisions above have left over, so that all together are 255
    RS_setTevRegisterRedAlpha(GX_TEVREG2, position_part + (255 - (position_filter + position_part * 4)),
        velocity_part + (255 - (velocity_filter + velocity_part * 4)));
    fn_7F63B828(0, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_GREEN);
    setTevColor(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C2, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(3, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(4, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B728(5, COLOR_CONSTANT_K1);
    setTevColor(5, GX_CC_APREV, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A2, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(2, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(3, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(4, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A1, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(5, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    RS_waterShaderFillViewport(water);
    RS_gfxSetSwapTables(1);
}

// Works out the slopes of the waves from their heights, for the texture that bends things: the difference between the pixels on both sides goes to the alpha,
// and that between the ones above and below to the color. 0.5 is flat.
void RS_waterShaderDrawBumps(WaterShader *water)
{
    RS_viewportSetPixelFormat(water->viewport, PIXELS_RGBA6_DEPTH_24);
    GXSetNumTevStages(5);
    fn_7F63B828(0, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(2, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(3, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 1, 0, 3, GX_TEVPREV);
    setTevColor(4, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 1, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(2, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 1, 0, 3, GX_TEVPREV);
    setTevAlpha(3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 1, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(4, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    RS_waterShaderFillViewport(water);
    RS_gfxSetSwapTables(1);
}

// Draws the reflection map, once for a level: the colors of the sky and its clouds.
void RS_waterShaderDrawReflectionMap(WaterShader *water)
{
    RS_waterShaderResetRandom(water);
    for (unsigned int i = 0; i < REFLECTION_MAP_COLORS; i++)
        water->ramp.colors[i] = water->settings->reflection_map_colors[i];
    RS_colorRampDraw(&water->ramp_texture, &water->ramp);
    RS_waterShaderDrawDisplacement(water);
    RS_textureCacheInvalidateTexture(&water->displacement);
    RS_textureCacheInvalidateTexture(&water->ramp_texture);

    Viewport *viewport = new Viewport;
    RS_viewportSetRect(viewport, 512, 0, water->settings->reflection_map_size, water->settings->reflection_map_size, 0);
    viewport->is_for_texture = 1;
    RS_viewportPush(viewport, 0, 0);
    RS_materialPrepareDraw(0);
    RS_materialRestoreState(0);
    RS_gfxSetBlending(BLENDING_NONE);
    RS_gfxSetDepth(PASSES_ALWAYS, 0);
    RS_waterShaderDrawReflectionSky(water);
    RS_waterShaderDrawReflectionClouds(water);
    RS_viewportCopyToTexture(viewport, &water->reflection_map, COPY_CLEARS_ALL, COPY_FORMAT_OF_TEXTURE, 0);
    RS_viewportPop(viewport);
    RS_materialRestoreState(0);
    RS_renderStateForgetMaterial(0);
    RS_gfxSetBumpScale(1, render_state->bump_scale);
    delete viewport;
}

// Draws the texture that says how far from the middle of the sky each pixel is, with some noise. The pixels lie in blocks of 8 x 4.
void RS_waterShaderDrawDisplacement(WaterShader *water)
{
    int size = DISPLACEMENT_SIZE;
    unsigned char *pixel = water->displacement_pixels;

    for (int block_y = 0; block_y < size; block_y += 4) {
        for (int block_x = 0; block_x < size; block_x += 8) {
            for (int y = block_y; y < block_y + 4; y++) {
                for (int x = block_x; x < block_x + 8; x++) {
                    Vec3 place;

                    place.u.values[0] = (float)x / ((float)size - 1.0f) * 2.0f - 1.0f;
                    place.u.values[1] = (float)y / ((float)size - 1.0f) * 2.0f - 1.0f;
                    place.u.values[2] = 0.0f;
                    float distance = RS_estimateSqrt(place.u.values[0] * place.u.values[0] + place.u.values[1] * place.u.values[1]);
                    if (distance > 1.0f)
                        distance = 1.0f;
                    distance += (RS_waterShaderNextRandom(water) - 0.5f) * water->settings->gradient_displace;
                    distance = RS_clamp(distance, 0.0f, 1.0f);
                    *pixel++ = (u8)(distance * 255.0f);
                }
            }
        }
    }
    DCFlushRange(water->displacement_pixels, DISPLACEMENT_SIZE * DISPLACEMENT_SIZE);
}

// Draws the sky of the reflection map: the texture of its colors, whose places are moved by the other one, so that the colors lie in rings.
void RS_waterShaderDrawReflectionSky(WaterShader *water)
{
    RS_setupFlatDrawing();
    GXSetNumChans(0);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    fn_7F63965C(CHANNEL_BOTH_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    GXSetNumTexGens(2);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    GXSetTexCoordGen2(1, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    fn_7F63B268(1);
    fn_7F63B17C(0, 0, 0);
    fn_7F63AE54(0, 0, 0, GX_ITB_NONE, INDIRECT_MATRIX_0, GX_ITW_0, GX_ITW_0, 0, 0, 0);

    float offsets[2][3];
    RS_memClear(offsets, sizeof(offsets));
    offsets[1][1] = 0.5f;
    fn_7F63AEC0(INDIRECT_MATRIX_0, offsets, 1);
    fn_7F63A210(&water->displacement, 0);
    fn_7F63A210(&water->ramp_texture, 1);
    GXSetNumTevStages(1);
    fn_7F63B978(0, 1, 1, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_A0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_waterShaderFillViewport(water);
    fn_7F63B28C(0);
    fn_7F63B268(0);
    RS_renderStateForgetMaterial(0);
}

// Draws the clouds of the reflection map: each one is an arc around the middle of many small white squares, at a random place,
// with a random length and width and more or less transparent.
void RS_waterShaderDrawReflectionClouds(WaterShader *water)
{
    Vec3 place;

    RS_gfxSetBlending(BLENDING_ALPHA);
    GXSetNumTexGens(1);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0, 0, 0, 1, 0, GX_TEVPREV);
    if (water->settings->cloud_count) {
        Color color;

        color.r = color.g = color.b = 255;
        for (unsigned int i = 0; i < water->settings->cloud_count; i++) {
            float start = RS_waterShaderNextRandom(water) * 360.0f;
            float end = RS_waterShaderNextRandom(water) * water->settings->cloud_len_random + start + water->settings->cloud_len_bias;
            float angle = start;

            color.a = (u8)(RS_clamp(RS_waterShaderNextRandom(water) * water->settings->cloud_alpha_random + water->settings->cloud_alpha_bias, 0.0f,
                                    1.0f) * 255.0f);
            setTevRegister(GX_TEVREG0, color);

            float size = RS_waterShaderNextRandom(water) * water->settings->cloud_thickness_random + water->settings->cloud_thickness_bias;
            float distance = RS_waterShaderNextRandom(water) * water->settings->cloud_dist_random + water->settings->cloud_dist_bias;

            while (angle < end) {
                float radians = angle * 0.017453292f;

                place.u.values[0] = sinf(radians) * distance;
                place.u.values[1] = cosf(radians) * distance;
                GXBegin(PRIMITIVE_QUADS, 0, 4);
                RS_writePosition(place.u.values[0] - size, place.u.values[1] + size, -100.0f);
                RS_writeTexCoord(0, 0);
                RS_writePosition(place.u.values[0] + size, place.u.values[1] + size, -100.0f);
                RS_writeTexCoord(1, 0);
                RS_writePosition(place.u.values[0] + size, place.u.values[1] - size, -100.0f);
                RS_writeTexCoord(1, 1);
                RS_writePosition(place.u.values[0] - size, place.u.values[1] - size, -100.0f);
                RS_writeTexCoord(0, 1);
                angle += 2.5f;
            }
        }
    }
}

// Frees the textures and the viewport of the water.
WaterShader::~WaterShader()
{
    RS_memFree(wave_pixels);
    RS_memFree(bump_pixels);
    RS_memFree(reflection_map_pixels);
    RS_memFree(displacement_pixels);
    RS_memFree(ramp_pixels);
    delete viewport;
    water_shader = 0;
}

// Turns the reflection map a little, once a frame. While no time goes by, the waves stand still, too.
void RS_waterShaderUpdate(WaterShader *water, float seconds)
{
    water->rotation += seconds * water->settings->rotation_speed;
    water->is_moving = seconds > 0.0f;
}

// Returns whether models are reflected in the water.
int RS_waterShaderHasReflections(WaterShader *water)
{
    return water->settings->reflection_enable ? 1 : 0;
}

// Returns how well one sees the reflections of models.
int RS_waterShaderGetReflectionAlpha(WaterShader *water)
{
    return water->settings->reflection_alpha;
}

// Returns how much the waves bend the reflections of models.
float RS_waterShaderGetReflectionBumpStrength(WaterShader *water)
{
    return water->settings->reflection_bump_strength;
}

// Returns how often the texture of the waves repeats for the reflections of models.
float RS_waterShaderGetReflectionBumpScale(WaterShader *water)
{
    return water->settings->reflection_bump_scale * water->settings->bump_scale_a;
}

// Returns the color of the light on the waves.
const Color *RS_waterShaderGetSpecularColor(WaterShader *water)
{
    return &water->settings->specular_color;
}

// Sets the graphics chip back to the usual state after the water has been drawn. The parameter is not used, but the caller (RS_landscapeWaterDraw) gives it.
void RS_waterShaderEndDraw(WaterShader *)
{
    RS_materialRestoreState(0);
    RS_renderStateForgetMaterial(0);
    RS_gfxSetBumpScale(1, render_state->bump_scale);
}

// Makes the matrix from the vertices of the water to the direction in which the camera sees them, for the reflection map. to_world: from the vertices to the world, height:
// how high the camera is above the water. The sides of the direction are multiplied with that height, so the picture on the water does not get larger when the camera
// goes up. pull_in: how fast it goes to the edges of the map with the distance.
void RS_waterShaderMakeReflectionMatrix(WaterShader *water, Matrix34 result, const Vec3 *eye, Matrix34 to_world, float height, float pull_in)
{
    Matrix34 scale;
    const float up_scale = 1.0f;
    float side_scale = RS_max(height, 0.0f);

    side_scale *= 0.01f;
    side_scale = side_scale * pull_in + 0.00001f;

    RS_mtxFromTranslation(result, -eye->u.values[0], -eye->u.values[1], -eye->u.values[2]);
    PSMTXConcat(result, result, to_world);
    RS_mtxRotY(result, water->rotation);
    RS_mtxFromScaleFactors(scale, side_scale, up_scale, side_scale);
    PSMTXConcat(result, scale, result);
}

// Sets up the color channels for the water: which lights shine on it, and what the alphas of the two are: the opacity of the water and its shade, both from the
// vertices, or 255.
void RS_waterShaderSetupChannels(WaterShader *, int has_haze, int has_vertex_alpha)
{
    int opacity_source;
    if (has_vertex_alpha)
        opacity_source = COLOR_OF_VERTEX;
    else
        opacity_source = COLOR_OF_REGISTER;

    if (has_haze)
        RS_shadingSetChanCtrl(CHANNELS_HAZE_LIGHTS_AND_POINTS, COLOR_OF_REGISTER, opacity_source, 0, 1);
    else
        RS_shadingSetChanCtrl(CHANNELS_LIGHTS_AND_POINTS, COLOR_OF_REGISTER, opacity_source, 0, 0);

    int shade_source = COLOR_OF_REGISTER;
    if (has_vertex_alpha)
        shade_source = COLOR_OF_VERTEX;
    fn_7F63965C(CHANNEL_ALPHA_1, 0, COLOR_OF_REGISTER, shade_source, 0, DIFFUSE_NONE, FALLOFF_NONE);
    GXSetChanAmbColor(CHANNEL_BOTH_0, render_state->black);
    GXSetChanMatColor(CHANNEL_BOTH_0, render_state->white);
    GXSetChanAmbColor(CHANNEL_BOTH_1, render_state->black);
    GXSetChanMatColor(CHANNEL_BOTH_1, render_state->white);
}

// Loads the texture matrices for reading a pixel of the waves and the ones around it. scale: how many pixels away these are.
void RS_waterShaderLoadPixelMatrices(WaterShader *water, float scale)
{
    Matrix34 matrix;

    RS_mtxIdentity(matrix);
    float size = fn_7F639E64(&water->waves);
    for (unsigned int i = 0; i < WAVE_PIXEL_COUNT; i++) {
        matrix[0][3] = scale * wave_pixel_x[i] / size;
        matrix[1][3] = scale * wave_pixel_y[i] / size;
        GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_0 + 3 * i, MATRIX_IS_2X4);
    }
}

// Starts the random numbers for the reflection map again, always at the same place.
void RS_waterShaderResetRandom(WaterShader *water)
{
    water->random_seed = 123459876;
}

// Returns the next random number for the reflection map, from 0 to 1. It is the generator of Park and Miller, worked out the way of Schrage so that it
// needs no more than 32 bits.
float RS_waterShaderNextRandom(WaterShader *water)
{
    int quotient = water->random_seed / 127773;

    water->random_seed = 16807 * (water->random_seed - quotient * 127773) - 2836 * quotient;
    if (water->random_seed < 0)
        water->random_seed += 2147483647;
    return water->random_seed * (1.0f / 2147483647.0f);
}
