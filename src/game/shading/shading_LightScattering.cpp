#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "shading/chip_lights.h"
#include "shading/light_scattering.h"
#include "shading/light_set.h"
#include "shading/scattering.h"
#include "shading/tev.h"
#include "shading/usage_list.h"

// Two bytes of a texture with 32 bits for each texel: in a block of 4 x 4 texels, 16 pairs of alpha and red come first, then 16 of green and blue.
struct TexelPair {
    unsigned char first;
    unsigned char second;
};

// Sets the usual values of how the light scatters in the air.
void RS_scatteringSetDefaults(LightScattering *scattering)
{
    RS_memClear(scattering, sizeof(LightScattering));
    scattering->atmo_density = 0.14f;
    scattering->haze_particles = 0.07f;
    scattering->atmo_haze_contribution = 0.4f;
    scattering->sun_size = 0.998307f;
    scattering->sun_intensity = 1.0f;
    scattering->terrain_ref_r = 0.0088f;
    scattering->terrain_ref_g = 0.0092f;
    scattering->terrain_ref_b = 0.008969f;
    scattering->terrain_ref_intensity = 1.4f;
    scattering->distance_offset = 0.0f;
    scattering->distance_scale = 0.25f;
    scattering->sun_size_tweak = 0.0f;
    scattering->sky_darkzone_pushout = 0.0f;
    scattering->haze_tweak_r = scattering->haze_tweak_g = scattering->haze_tweak_b = scattering->color_tweak_r = scattering->color_tweak_g = scattering->color_tweak_b
            = scattering->sun_color_tweak_r = scattering->sun_color_tweak_g = scattering->sun_color_tweak_b = 1.0f;
    scattering->direction_intensity = 0;
    scattering->skyblending_bias = 0.089f;
    scattering->skyblending_scale = 3.553f;
    scattering->skyblending_clamp = 0.41f;
    scattering->before_sun_radius = 0.002f;
    scattering->edge_thickness = -104;
    scattering->skyblending_mode = 0;
    scattering->base_color.r = 174;
    scattering->base_color.g = 139;
    scattering->base_color.b = 105;
    scattering->base_color.a = 88;
    scattering->outline_color.r = 29;
    scattering->outline_color.g = 40;
    scattering->outline_color.b = 61;
    scattering->outline_color.a = 0;
    scattering->before_sun_color.r = 98;
    scattering->before_sun_color.g = 65;
    scattering->before_sun_color.b = 49;
    scattering->before_sun_color.a = 0;
    scattering->shine_color.r = 135;
    scattering->shine_color.g = 116;
    scattering->shine_color.b = 96;
    scattering->shine_color.a = 0;
}

// Gets the light scattering ready for a frame: its textures are filled again if the settings or the direction of the light have changed.
void RS_scatteringUpdate()
{
    if (!scattering_state.scattering)
        return;
    RS_scatteringSetOn(scattering_state.scattering->is_on);
    if (!(scattering_state.flags & SCATTERING_ON))
        return;

    if (scattering_state.scattering->enable_space_mode)
        scattering_state.flags |= SCATTERING_SPACE_MODE;
    else
        scattering_state.flags &= ~SCATTERING_SPACE_MODE;
    if (scattering_state.scattering->enable_skydome_only)
        scattering_state.flags |= SCATTERING_ONLY_SKYDOME;
    else
        scattering_state.flags &= ~SCATTERING_ONLY_SKYDOME;
    if (scattering_state.scattering->enable_clouds_only)
        scattering_state.flags |= SCATTERING_ONLY_CLOUDS;
    else
        scattering_state.flags &= ~SCATTERING_ONLY_CLOUDS;
    if (!scattering_state.pixels)
        RS_scatteringCreateTextures();

    Vec3 directions[2];
    Color colors[2];
    if (RS_lightsFindDirectional(LIGHT_SET_FIRST, 0, 2, directions, colors, 1))
        scattering_state.direction = directions[0];
    else
        scattering_state.direction.RS_set(0.0f, 1.0f, 0.0f);

    if (!(scattering_state.flags & SCATTERING_SPACE_MODE)) {
        scattering_state.direction_cosine = scattering_state.direction.RS_dot(minus_y_vector);
        scattering_state.angle = RS_acos(scattering_state.direction_cosine);
    } else {
        scattering_state.direction_cosine = 1.0f;
        scattering_state.angle = 0.0f;
    }

    if (RS_memCompare(scattering_state.scattering, &scattering_state.old_scattering, sizeof(LightScattering))
        || scattering_state.old_angle != scattering_state.angle) {
        RS_scatteringFillTextures(&scattering_state);
        scattering_state.old_scattering = *scattering_state.scattering;
        scattering_state.old_angle = scattering_state.angle;

        // The color of the sun's light after its way through the air.
        short color[3];
        int brightness = current_light_set->full_brightness;
        for (unsigned char i = 0; i < 3; i++) {
            color[i] = (short)((float)brightness * scattering_state.light_after_air[i]);
            color[i] = CLAMP(color[i] + scattering_state.scattering->direction_intensity, 0, 255);
        }
        scattering_state.light_color.r = color[0];
        scattering_state.light_color.g = color[1];
        scattering_state.light_color.b = color[2];
        scattering_state.light_color.a = 255;
        if (RS_saveIsFlagOn(&current_saved_game, PROFILE_BLACK_AND_WHITE)) // the picture is black and white
            scattering_state.light_color.r = scattering_state.light_color.g = scattering_state.light_color.b = (color[0] + color[1] + color[2]) / 3;
    }
}

// Sets the three lights of the graphics chip that the light scattering is drawn with. They don't light anything: the color that they give a corner is its place in
// the textures (COORDS_OF_COLOR_0). All of them stand where the camera is. The first one gives red, by the distance. The other two give green, by the angle to
// the sun: together it is (1 - cosine * cosine) / 2 on the side where the sun is and (1 + cosine * cosine) / 2 on the other side, when
// LightScattering::sun_size_tweak is 0. That is multiplied by the cosine and added to both.
void RS_scatteringSetupLights()
{
    Vec3 direction;
    Vec3 unused;
    LightObject object;

    RS_memClear(&object, sizeof(object));
    fn_8003E8E0(&direction, current_view->camera->view_matrix[0], &scattering_state.direction);
    fn_7F639354(&object, direction.u.values[0], direction.u.values[1], direction.u.values[2]);
    fn_7F639370(&object, scattering_state.first_light_color);
    fn_7F6390A8(&object, scattering_state.angle_factors[0], scattering_state.angle_factors[1], scattering_state.angle_factors[2],
            scattering_state.distance_factors[0], scattering_state.distance_factors[1], scattering_state.distance_factors[2]);
    fn_7F63937C(&object, scattering_state.chip_lights[0]);
    fn_7F639370(&object, scattering_state.last_lights_color);
    fn_7F6390A8(&object, 0.5f, scattering_state.scattering->sun_size_tweak, 0.5f, 1.0f, 0.0f, 0.0f);
    fn_7F63937C(&object, scattering_state.chip_lights[1]);
    fn_7F639354(&object, -direction.u.values[0], -direction.u.values[1], -direction.u.values[2]);
    fn_7F6390A8(&object, 0.0f, scattering_state.scattering->sun_size_tweak, 0.5f, -1.0f, 0.0f, 0.0f);
    fn_7F63937C(&object, scattering_state.chip_lights[2]);
}

// Adds the TEV stages for the haze to what is drawn next. The sky dome and the clouds have their own ones; everything else gets one texture that says
// how much of its own color is left, and one with the color of the haze.
// alpha: below 255, the haze gets weaker. only_darker: without the color of the haze.
void RS_scatteringAddStages(StageCounters *counters, u8 alpha, int only_darker)
{
    if (scattering_state.flags & SHADING_LSM_SKYDOME) {
        if (scattering_state.flags & SCATTERING_ONLY_SKYDOME || !(scattering_state.flags & SCATTERING_ONLY_CLOUDS))
            RS_scatteringAddSkyDomeStages(counters);
    } else if (scattering_state.flags & SHADING_LSM_CLOUDS) {
        if (!(scattering_state.flags & SCATTERING_ONLY_SKYDOME) || scattering_state.flags & SCATTERING_ONLY_CLOUDS)
            RS_skyLayerAddScatterStages(counters);
    } else if (!(scattering_state.flags & (SCATTERING_ONLY_SKYDOME | SCATTERING_ONLY_CLOUDS))) {
        int stage;
        int texture_map;
        int next_stage;
        int second_map;

        // textures[0]: how much is left of the color, textures[1]: the haze that comes on top.
        if (alpha < 255) {
            // Both weaker: the first one goes towards white.
            stage = counters->tev_stage;
            texture_map = counters->texture_map;
            next_stage = stage + 1;
            second_map = texture_map + 1;

            RS_stageCountersAdd(counters, 3, 0, 2, 0);
            RS_stageCountersReserveColorCoord(counters, COORDS_OF_COLOR_0, stage, texture_map, CHANNEL_NONE);
            RS_stageCountersAddColorCoordStage(counters, COORDS_OF_COLOR_0, next_stage, second_map, CHANNEL_NONE);
            fn_7F63A210(&scattering_state.textures[0], texture_map);
            fn_7F63A210(&scattering_state.textures[1], second_map);
            RS_constantColorSetGreen(3, alpha);
            fn_7F63B978(stage + 2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
            fn_7F63B728(stage, COLOR_CONSTANT_K3_G);
            setTevColor(stage, GX_CC_ONE, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG1);
            fn_7F63B728(next_stage, COLOR_CONSTANT_K3_G);
            setTevColor(next_stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG2);
            setTevColor(stage + 2, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C1, GX_CC_C2, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, stage ? GX_CA_APREV : GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(next_stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, next_stage ? GX_CA_APREV : GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(stage + 2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, stage + 2 ? GX_CA_APREV : GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        } else if (only_darker) {
            stage = counters->tev_stage;
            texture_map = counters->texture_map;

            RS_stageCountersAdd(counters, 1, 0, 1, 0);
            RS_stageCountersReserveColorCoord(counters, COORDS_OF_COLOR_0, stage, texture_map, CHANNEL_NONE);
            fn_7F63A210(&scattering_state.textures[0], texture_map);
            setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, stage ? GX_CA_APREV : GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        } else {
            stage = counters->tev_stage;
            next_stage = stage + 1;
            texture_map = counters->texture_map;

            RS_stageCountersAdd(counters, 2, 0, 1, 0);
            second_map = counters->scattering_map;
            if (second_map == GX_TEXMAP_NULL) {
                second_map = texture_map + 1;
                RS_stageCountersAdd(counters, 0, 0, 1, 0);
            }
            RS_stageCountersReserveColorCoord(counters, COORDS_OF_COLOR_0, stage, second_map, CHANNEL_NONE);
            RS_stageCountersAddColorCoordStage(counters, COORDS_OF_COLOR_0, next_stage, texture_map, CHANNEL_NONE);
            fn_7F63A210(&scattering_state.textures[0], second_map);
            fn_7F63A210(&scattering_state.textures[1], texture_map);
            setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            setTevColor(next_stage, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, stage ? GX_CA_APREV : GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            setTevAlpha(next_stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, next_stage ? GX_CA_APREV : GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        }
    }
}

// Adds the TEV stages for the haze to the sky dome. The settings say how the texture and the color of the dome are put together.
void RS_scatteringAddSkyDomeStages(StageCounters *counters)
{
    int stage = counters->tev_stage;
    int texture_map = counters->texture_map;

    RS_stageCountersReserveColorCoord(counters, COORDS_OF_COLOR_0, stage, texture_map, CHANNEL_NONE);
    RS_stageCountersAdd(counters, 1, 0, 1, 0);
    fn_7F63A210(&scattering_state.textures[2], texture_map);

    switch (scattering_state.scattering->skyblending_mode) {
    case 1: // the haze on top of the color
        setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_TEXA, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        break;
    case 2: // the haze in the place of the color, as much as its alpha says
        setTevColor(stage, GX_CC_CPREV, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        break;
    case 3: { // the same, but the color is multiplied by that of the haze first
        int next_stage = counters->tev_stage;

        RS_stageCountersAddColorCoordStage(counters, COORDS_OF_COLOR_0, next_stage, texture_map, CHANNEL_NONE);
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
        setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG0);
        setTevColor(next_stage, GX_CC_C0, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(next_stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, next_stage ? GX_CA_APREV : GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        break;
    }
    default: // only the haze
        setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVPREV);
        break;
    }
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, stage ? GX_CA_APREV : GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
}

// Adds the TEV stages for the haze to the clouds: five of them, and the one before the first is changed too.
// The clouds have a mix of base_color and the color of the haze, by base_color's alpha. Before the sun they are multiplied with before_sun_color, and their
// edges there get shine_color on top; where they are thin and not before the sun, outline_color is taken away. edge_thickness is below 0: it is added to how
// transparent a cloud is, and what is left above 0 is an edge.
void RS_skyLayerAddScatterStages(StageCounters *counters)
{
    int stage = counters->tev_stage;
    int texture_map = counters->texture_map;

    RS_stageCountersReserveColorCoord(counters, COORDS_OF_COLOR_0, stage, texture_map, CHANNEL_NONE);
    RS_stageCountersAddColorCoordStage(counters, COORDS_OF_COLOR_0, stage + 1, texture_map, CHANNEL_NONE);
    RS_stageCountersAddColorCoordStage(counters, COORDS_OF_COLOR_0, stage + 2, texture_map, CHANNEL_NONE);
    RS_stageCountersAddColorCoordStage(counters, COORDS_OF_COLOR_0, stage + 3, texture_map, CHANNEL_NONE);
    fn_7F63A210(&scattering_state.textures[3], texture_map);
    fn_7F63B978(stage + 4, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);

    fn_7F63B728(stage - 1, COLOR_CONSTANT_K1_A);
    setTevColor(stage - 1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_KONST, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B728(stage, COLOR_CONSTANT_K0);
    setTevColor(stage, GX_CC_KONST, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG0);
    setTevColor(stage + 1, GX_CC_ZERO, GX_CC_C1, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage + 2, GX_CC_C0, GX_CC_CPREV, GX_CC_TEXA, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage + 3, GX_CC_ZERO, GX_CC_A0, GX_CC_C2, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B728(stage + 4, COLOR_CONSTANT_K1);
    setTevColor(stage + 4, GX_CC_KONST, GX_CC_ZERO, GX_CC_A1, GX_CC_CPREV, BIAS_NONE, GX_TEV_SUB, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_APREV, GX_CA_A2, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVREG0);
    setTevAlpha(stage + 1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG0);
    // No edge where there is no cloud at all.
    setTevAlphaOperation(stage + 2, GX_CA_APREV, GX_CA_ZERO, GX_CA_A0, GX_CA_ZERO, BIAS_NONE, GX_TEV_COMP_A8_GT, 1, SCALE_BY_1, GX_TEVREG0);
    setTevAlpha(stage + 3, GX_CA_APREV, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_2, GX_TEVREG1);
    setTevAlpha(stage + 4, GX_CA_ZERO, GX_CA_A0, GX_CA_APREV, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    RS_stageCountersAdd(counters, 5, 0, 1, 0);

    SignedColor color;
    color.r = scattering_state.scattering->shine_color.r;
    color.g = scattering_state.scattering->shine_color.g;
    color.b = scattering_state.scattering->shine_color.b;
    color.a = scattering_state.scattering->edge_thickness;
    RS_constantColorSetRgb(0, scattering_state.scattering->base_color.r, scattering_state.scattering->base_color.g,
                           scattering_state.scattering->base_color.b);
    RS_constantColorSetRgba(1, scattering_state.scattering->outline_color.r, scattering_state.scattering->outline_color.g,
                            scattering_state.scattering->outline_color.b, scattering_state.scattering->base_color.a);
    setTevRegister(GX_TEVREG1, scattering_state.scattering->before_sun_color);
    setTevRegisterSigned(GX_TEVREG2, color);
}

// Makes the light scattering's textures, which are filled later, and reserves its lights.
void RS_scatteringCreateTextures()
{
    scattering_state.flags = SCATTERING_ON;
    scattering_state.angle_factors[0] = 0.4033203f;
    scattering_state.distance_factors[0] = 0.404863f;
    scattering_state.distance_factors[1] = 0.0000473538f;
    scattering_state.distance_factors[2] = 0.0000000280174f;
    scattering_state.first_light_color.r = 255;
    scattering_state.first_light_color.g = 0;
    scattering_state.first_light_color.b = 0;
    scattering_state.first_light_color.a = 0;
    scattering_state.last_lights_color.r = 0;
    scattering_state.last_lights_color.g = 255;
    scattering_state.last_lights_color.b = 0;
    scattering_state.last_lights_color.a = 0;

    // Where the textures after the first one begin.
    unsigned int second = GXGetTexBufferSize(256, 1, GX_TF_RGBA8, 0, 0);
    unsigned int square_size = GXGetTexBufferSize(256, 256, GX_TF_RGBA8, 0, 0);
    unsigned int line_size = GXGetTexBufferSize(4, 256, GX_TF_RGBA8, 0, 0);
    unsigned int third = second + square_size;
    unsigned int fourth = third + line_size;
    unsigned char *pixels = (unsigned char *)RS_memAlloc(fourth + line_size, 6);

    scattering_state.pixels = pixels;
    fn_7F63999C(&scattering_state.textures[0], pixels, 256, 1, GX_TF_RGBA8, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F63999C(&scattering_state.textures[1], pixels + second, 256, 256, GX_TF_RGBA8, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F63999C(&scattering_state.textures[2], pixels + third, 1, 256, GX_TF_RGBA8, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F63999C(&scattering_state.textures[3], pixels + fourth, 1, 256, GX_TF_RGBA8, WRAP_CLAMP, WRAP_CLAMP, 0);

    scattering_state.last_lights_mask = 0;
    scattering_state.all_lights_mask = 0;
    for (unsigned int i = 0; i < SCATTERING_LIGHT_COUNT; i++) {
        scattering_state.chip_lights[i] = RS_chipLightReserve("scattering");
        scattering_state.all_lights_mask |= scattering_state.chip_lights[i];
        if (i != 0)
            scattering_state.last_lights_mask |= scattering_state.chip_lights[i];
    }
    scattering_state.old_angle = -1e9f;
}

// Writes red, green and blue of a texel, each from 0 to 1. Rounded to the nearest value.
inline void RS_writeTexelColor(TexelPair *pixel, float red, float green, float blue)
{
    RS_STORE_COLOR_BYTE_AT(&pixel[0].second, red);
    RS_STORE_COLOR_BYTE_AT(&pixel[16].first, green);
    RS_STORE_COLOR_BYTE_AT(&pixel[16].second, blue);
}

// How much of the light larger things send on in a direction, without the constant factor. g: how much they prefer the direction of the light. (The formula of Henyey and
// Greenstein.)
inline float RS_getForwardPhase(float g, float cosine)
{
    float distance = RS_sqrt((g + 1.0f) + 2.0f * g * cosine);

    return (1.0f - g * g) / (distance * distance * distance);
}

// Fills the four textures of the light scattering from the settings, the angle of the light and the light set that is in use.
// The haze follows the usual formulas for light in the air: what small things in it (air) and larger ones (dust, water) take away and scatter, for red,
// green and blue each.
void RS_scatteringFillTextures(ScatteringState *state)
{
    float small_loss[3];
    float small_scatter[3];
    float large_loss[3];
    float large_scatter[3];
    float phase[3];
    float loss[3];
    float far_loss[3];
    float left[3][256];
    float far_left[3][256];
    float scattered[3];
    LightScattering *settings = state->scattering;
    unsigned int i;
    float cosine;
    float small_phase;
    float large_phase;
    float distance;
    TexelPair *pixel;
    unsigned int j;
    float red;
    float green;
    float blue;
    float alpha;

    RS_SET_PACKED_FORMAT_7(PACKED_FORMAT(PACKED_U8, 8));
    large_loss[0] = settings->haze_particles * 0.0057406f;
    large_loss[1] = settings->haze_particles * 0.0073996894f;
    large_loss[2] = settings->haze_particles * 0.0105143f;
    small_loss[0] = settings->atmo_density * 0.00069714f;
    small_loss[1] = settings->atmo_density * 0.00117889f;
    small_loss[2] = settings->atmo_density * 0.00244454504f;
    large_scatter[0] = settings->haze_particles * 0.00133379f * settings->sun_color_tweak_r;
    large_scatter[1] = settings->haze_particles * 0.00173446f * settings->sun_color_tweak_g;
    large_scatter[2] = settings->haze_particles * 0.00249762f * settings->sun_color_tweak_b;
    small_scatter[0] = settings->atmo_density * 0.0000416074f * settings->color_tweak_r;
    small_scatter[1] = settings->atmo_density * 0.00007036f * settings->color_tweak_g;
    small_scatter[2] = settings->atmo_density * 0.000145898f * settings->color_tweak_b;
    for (i = 0; i < 3; i++) {
        float falloff;
        if (i == 0)
            falloff = settings->haze_tweak_r;
        else if (i == 1)
            falloff = settings->haze_tweak_g;
        else
            falloff = settings->haze_tweak_b;
        loss[i] = small_loss[i] + large_loss[i];
        far_loss[i] = small_loss[i] + large_loss[i] / falloff;
    }
    float average_loss = (loss[0] + loss[1] + loss[2]) * 0.33333334f;

    // How much of a color is left after the distance at which the first light of the chip has the brightness j.
    for (i = 0; i < 3; i++) {
        float start = state->angle_factors[0] * 256.0f;
        float k0 = state->distance_factors[0];
        float k1 = state->distance_factors[1];
        float k2 = state->distance_factors[2];

        for (j = 0; j < 256; j++) {
            if (j == 0) {
                distance = 1e37f;
            } else {
                float level = (float)j;
                distance = (-k1 * level + RS_sqrt(k1 * k1 * level * level - k2 * 4.0f * level * (k0 * level - start))) / (2.0f * k2 * level);
            }
            distance = (distance + settings->distance_offset) * settings->distance_scale;
            left[i][j] = expf(-loss[i] * distance);
            far_left[i][j] = expf(-far_loss[i] * distance);
        }
    }

    // The light on its way through the air: the longer, the lower it stands. (180 / pi is not the rounded number of RS_toDegrees here.)
    float angle = MIN(state->angle, 1.5707964f);
    float angle_cosine = RS_cos(angle);
    float way = (float)(1.0 / (angle_cosine + powf(93.885f - angle * (180.0f / 3.1415927f), -1.253f) * 0.15f));
    for (j = 0; j < 3; j++) {
        float light = expf(-way * 100.0f * small_loss[j]);

        scattering_state.light_after_air[j] = light * expf(-way * 100.0f * large_loss[j]);
    }

    float brightness = settings->sun_intensity * 100.0f;
    float haze_brightness = brightness * settings->atmo_haze_contribution;
    unsigned int second = GXGetTexBufferSize(256, 1, GX_TF_RGBA8, 0, 0);
    unsigned int square_size = GXGetTexBufferSize(256, 256, GX_TF_RGBA8, 0, 0);
    unsigned int line_size = GXGetTexBufferSize(4, 256, GX_TF_RGBA8, 0, 0);
    TexelPair *pixels = (TexelPair *)scattering_state.pixels;

    // The first one: how much of a thing's own color is left. Its alpha is the place.
    for (j = 0; j < 256; j++) {
        pixel = &pixels[(j >> 2) * 32 + (j & 3)];
        red = far_left[0][j] * settings->terrain_ref_r * settings->terrain_ref_intensity * scattering_state.light_after_air[0] * brightness;
        green = far_left[1][j] * settings->terrain_ref_g * settings->terrain_ref_intensity * scattering_state.light_after_air[1] * brightness;
        blue = far_left[2][j] * settings->terrain_ref_b * settings->terrain_ref_intensity * scattering_state.light_after_air[2] * brightness;

        RS_writeTexelColor(pixel, red, green, blue);
        pixel[0].first = j;
    }

    // The second one: the light that the air sends on, by the angle to the light and the distance.
    for (i = 0; i < 256; i++) {
        cosine = (float)i * (1.0f / 256.0f);
        if (cosine >= 0.5f)
            cosine = RS_sqrt((cosine - 0.5f) * 2.0f);
        else
            cosine = -RS_sqrt((cosine - 0.5f) * -2.0f);
        small_phase = cosine * cosine + 1.0f;
        large_phase = settings->sun_size;
        large_phase = RS_getForwardPhase(large_phase, cosine);
        phase[0] = small_scatter[0] * small_phase + large_scatter[0] * large_phase;
        phase[1] = small_scatter[1] * small_phase + large_scatter[1] * large_phase;
        phase[2] = small_scatter[2] * small_phase + large_scatter[2] * large_phase;
        for (j = 0; j < 256; j++) {
            red = loss[0] != 0.0f ? phase[0] * ((1.0f - left[0][j]) / loss[0]) : 0.0f;
            green = loss[1] != 0.0f ? phase[1] * ((1.0f - left[1][j]) / loss[1]) : 0.0f;
            blue = loss[2] != 0.0f ? phase[2] * ((1.0f - left[2][j]) / loss[2]) : 0.0f;
            pixel = &pixels[((j >> 2) + (i >> 2) * 64) * 32 + (j & 3) + (i & 3) * 4 + second / 2];
            red *= scattering_state.light_after_air[0] * haze_brightness;
            green *= scattering_state.light_after_air[1] * haze_brightness;
            blue *= scattering_state.light_after_air[2] * haze_brightness;
            RS_writeTexelColor(pixel, red, green, blue);
        }
    }

    // The third one: the sky dome.
    float depth;
    if (state->angle <= 1.5707964f)
        depth = 1250.0f / (powf(RS_toDegrees(1.6386f - state->angle), -1.253f) * 0.15f + state->direction_cosine);
    else
        depth = 1250.0f / (powf(3.884862f, -1.253f) * 0.15f);
    for (j = 0; j < 3; j++)
        scattered[j] = 1.0f - expf(-loss[j] * depth);

    unsigned int third = second + square_size;
    for (i = 0; i < 256; i++) {
        cosine = (float)i * (1.0f / 256.0f);
        if (cosine >= 0.5f)
            cosine = RS_sqrt((cosine - 0.5f) * 2.0f);
        else
            cosine = -RS_sqrt((cosine - 0.5f) * -2.0f);
        if (cosine < settings->sky_darkzone_pushout && cosine > -settings->sky_darkzone_pushout)
            cosine = cosine >= 0.0f ? settings->sky_darkzone_pushout : -settings->sky_darkzone_pushout;
        small_phase = cosine * cosine + 1.0f;
        large_phase = settings->sun_size;
        large_phase = RS_getForwardPhase(large_phase, cosine);
        phase[0] = small_scatter[0] * small_phase + large_scatter[0] * large_phase;
        phase[1] = small_scatter[1] * small_phase + large_scatter[1] * large_phase;
        phase[2] = small_scatter[2] * small_phase + large_scatter[2] * large_phase;
        red = loss[0] != 0.0f ? phase[0] / loss[0] * scattered[0] : 0.0f;
        green = loss[1] != 0.0f ? phase[1] / loss[1] * scattered[1] : 0.0f;
        blue = loss[2] != 0.0f ? phase[2] / loss[2] * scattered[2] : 0.0f;
        red *= scattering_state.light_after_air[0] * haze_brightness;
        green *= scattering_state.light_after_air[1] * haze_brightness;
        blue *= scattering_state.light_after_air[2] * haze_brightness;
        float strength = (phase[0] + phase[1] + phase[2]) * 0.33333f;
        alpha = strength * ((1.0f - left[0][128]) / average_loss);
        alpha *= scattering_state.light_after_air[0] * haze_brightness;
        alpha = (alpha * (1.0f - (float)i * (1.0f / 255.0f)) + settings->skyblending_bias) * settings->skyblending_scale;
        alpha = RS_min(alpha, settings->skyblending_clamp);
        pixel = &pixels[(i >> 2) * 32 + (i & 3) * 4 + third / 2];
        RS_STORE_COLOR_BYTE_AT(&pixel[0].first, alpha);
        RS_writeTexelColor(pixel, red, green, blue);
    }

    // The last one: the clouds.
    if (state->angle <= 1.5707964f)
        depth = 1250.0f / (powf(RS_toDegrees(1.6386f - state->angle), -1.253f) * 0.15f + state->direction_cosine);
    else
        depth = 1250.0f / (powf(3.8848615f, -1.253f) * 0.15f);
    for (j = 0; j < 3; j++)
        scattered[j] = 1.0f - expf(-loss[j] * depth);

    for (i = 0; i < 256; i++) {
        cosine = (float)i * (1.0f / 256.0f);
        if (cosine >= 0.5f)
            cosine = RS_sqrt((cosine - 0.5f) * 2.0f);
        else
            cosine = -RS_sqrt((cosine - 0.5f) * -2.0f);
        small_phase = cosine * cosine + 1.0f;
        large_phase = settings->sun_size - 0.001f;
        large_phase = RS_getForwardPhase(large_phase, cosine);
        phase[0] = small_scatter[0] * small_phase + large_scatter[0] * large_phase;
        phase[1] = small_scatter[1] * small_phase + large_scatter[1] * large_phase;
        phase[2] = small_scatter[2] * small_phase + large_scatter[2] * large_phase;
        red = loss[0] != 0.0f ? phase[0] / loss[0] * scattered[0] : 0.0f;
        green = loss[1] != 0.0f ? phase[1] / loss[1] * scattered[1] : 0.0f;
        blue = loss[2] != 0.0f ? phase[2] / loss[2] * scattered[2] : 0.0f;
        red *= scattering_state.light_after_air[0] * haze_brightness;
        green *= scattering_state.light_after_air[1] * haze_brightness;
        blue *= scattering_state.light_after_air[2] * haze_brightness;

        large_phase = settings->sun_size - settings->before_sun_radius;
        large_phase = RS_getForwardPhase(large_phase, cosine);
        phase[0] = small_scatter[0] * small_phase + large_scatter[0] * large_phase;
        phase[1] = small_scatter[1] * small_phase + large_scatter[1] * large_phase;
        phase[2] = small_scatter[2] * small_phase + large_scatter[2] * large_phase;
        float strength = (phase[0] + phase[1] + phase[2]) * 0.33333f;
        alpha = strength * ((1.0f - left[0][128]) / average_loss);
        alpha *= scattering_state.light_after_air[0] * haze_brightness;
        alpha *= 0.7f;
        alpha *= 1.0f - (float)i * (1.0f / 255.0f);
        alpha = RS_clamp(alpha, 0.0f, 1.0f);
        pixel = &pixels[(i >> 2) * 32 + (i & 3) * 4 + (second + square_size + line_size) / 2];
        RS_STORE_COLOR_BYTE_AT(&pixel[0].first, (alpha - 0.2f) * 1.2f);
        RS_writeTexelColor(pixel, red, green, blue);
    }

    DCFlushRange(pixels, third + line_size * 2);
    for (unsigned int texture = 0; texture < 4; texture++)
        RS_textureCacheInvalidateTexture(&scattering_state.textures[texture]);
}

// Starts the light scattering with these settings. If it is off, its textures are only made when it is turned on (RS_scatteringUpdate).
void RS_scatteringInit(LightScattering *scattering)
{
    RS_memClear(&scattering_state, sizeof(scattering_state));
    scattering_state.scattering = scattering;
    if (scattering->is_on)
        RS_scatteringCreateTextures();
    fn_7F3C2928();
}

// Frees the textures and the lights of the light scattering.
void RS_scatteringFree()
{
    if (scattering_state.pixels) {
        for (unsigned int i = 0; i < SCATTERING_LIGHT_COUNT; i++)
            RS_chipLightRelease(scattering_state.chip_lights[i]);
        RS_memFree(scattering_state.pixels);
        scattering_state.pixels = 0;
    }
}

// Before something with the light scattering is drawn: sets its lights, and turns the fog off.
void RS_scatteringBeginDraw()
{
    if (scattering_state.flags & SCATTERING_ON) {
        RS_scatteringSetupLights();
        RS_viewportPushFog(current_view->viewport, 0, 0.0f, 0.0f, 0);
    }
}

// Takes the fog away that RS_scatteringBeginDraw has set.
void RS_scatteringEndDraw()
{
    if (scattering_state.flags & SCATTERING_ON)
        RS_viewportPopFog(current_view->viewport);
}

// Turns the light scattering on or off. Returns whether it was on.
int RS_scatteringSetOn(int is_on)
{
    int was_on = scattering_state.scattering->is_on;
    if (is_on)
        scattering_state.flags |= SCATTERING_ON;
    else
        scattering_state.flags &= ~SCATTERING_ON;
    scattering_state.scattering->is_on = is_on;
    return was_on;
}

// Returns whether the light scattering is on.
int RS_scatteringIsOn()
{
    return scattering_state.flags >> 7; // SCATTERING_ON
}

// Sets flags of the light scattering, if it is on.
void RS_scatteringSetFlags(int flags)
{
    int old_flags = scattering_state.flags;
    if (old_flags & SCATTERING_ON)
        scattering_state.flags = flags | old_flags;
}

// Clears flags of the light scattering, if it is on.
void RS_scatteringClearFlags(int flags)
{
    if (scattering_state.flags & SCATTERING_ON)
        scattering_state.flags &= ~flags;
}

// Returns the bits of the graphics chip's lights that the haze of what is drawn now needs, or 0 if it is off. The sky has no distance, so it does not need the
// first one.
int RS_scatteringGetLightMask()
{
    if (scattering_state.flags & SCATTERING_ON) {
        if (scattering_state.flags & (SHADING_LSM_SKYDOME | SHADING_LSM_CLOUDS))
            return scattering_state.last_lights_mask;
        return scattering_state.all_lights_mask;
    }
    return 0;
}

// Returns the textures of the light scattering.
TextureObject *RS_scatteringGetTextures()
{
    return scattering_state.textures;
}

// Returns the color that the sun's light has after its way through the air.
Color *RS_scatteringGetLightColor()
{
    return &scattering_state.light_color;
}

// Does nothing. RS_scatteringInit calls it last.
void fn_7F3C2928()
{
}

// Makes a list for a fixed number of things.
UsageList::UsageList(int most)
{
    nodes = (UsageNode *)RS_memAlloc(most * sizeof(UsageNode), 256);
    most_count = most;
    RS_usageListClear(this, most);
}

// Empties the list, and limits it to so many things.
void RS_usageListClear(UsageList *list, unsigned int limit)
{
    list->limit = limit;
    list->count = 0;
    list->last = 0;
    list->first = 0;
    RS_memClear(list->nodes, list->most_count * sizeof(UsageNode));
    for (unsigned int i = 0; i < limit; i++)
        list->nodes[i].number = i;
}

// Adds a thing to the front of the list.
void RS_usageListAdd(UsageList *list, int number)
{
    list->count++;
    list->RS_link(number);
}

// Takes a thing out of the list.
void RS_usageListRemove(UsageList *list, int number)
{
    list->RS_unlink(number);
    list->count--;
}

// Moves a thing to the front of the list: it was used just now.
void RS_usageListMoveToFront(UsageList *list, int number)
{
    if (list->first != &list->nodes[number]) {
        list->RS_unlink(number);
        list->RS_link(number);
    }
}

// Returns the thing that was not used for the longest time.
int RS_usageListGetOldest(const UsageList *list)
{
    return list->last->number;
}

// Returns the one before RS_usageListGetOldest's.
int RS_usageListGetSecondOldest(const UsageList *list)
{
    return list->last->previous->number;
}
