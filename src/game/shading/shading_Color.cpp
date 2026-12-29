#include "effects/marks.h"
#include "graphics/rendering.h"
#include "graphics_library.h"
#include "math/vector.h"
#include "math_asm.h"
#include "shading/chip_lights.h"
#include "shading/color_mix.h"
#include "shading/scattering.h"
#include "shading/tev.h"

// Sets up the color channels of the graphics chip: which lights fall on what is drawn next, and what comes from the vertices.
//
// channel_setup: CHANNELS_...; color_source: COLOR_OF_VERTEX if the vertices have a color; alpha_source: the same for the alpha, 2: the alpha stays as it is; uses_lights:
// whether all lights fall on it, else only the point lights; has_haze: only for CHANNELS_WITHOUT_LIGHTS, whether the first channel is needed for the haze.
void RS_shadingSetChanCtrl(int channel_setup, int color_source, int alpha_source, int uses_lights, int has_haze)
{
    ColorChannels *state = &current_color_channels;
    unsigned int masks[COLOR_CHANNEL_COUNT];
    unsigned char is_enabled[COLOR_CHANNEL_COUNT];
    int ambient_sources[COLOR_CHANNEL_COUNT];
    int material_sources[COLOR_CHANNEL_COUNT];
    int channels[COLOR_CHANNEL_COUNT];
    int count = 1;

    state->channel_setup = channel_setup;
    state->uses_lights = uses_lights;
    unsigned int lights = used_light_mask;
    unsigned int point_lights = used_point_light_mask;
    ambient_sources[1] = material_sources[1] = COLOR_OF_REGISTER;
    ambient_sources[0] = material_sources[0] = COLOR_OF_REGISTER;
    is_enabled[0] = 1;
    is_enabled[1] = 0;
    channels[0] = CHANNEL_COLOR_0;
    channels[1] = CHANNEL_COLOR_1;

    switch (channel_setup) {
    case CHANNELS_WITHOUT_LIGHTS:
        is_enabled[0] = 0;
        masks[0] = 0;
        if (has_haze) {
            count = 2;
            channels[0] = CHANNEL_ALPHA_1;
            masks[1] = 0;
            fn_7F63965C(CHANNEL_COLOR_0, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, RS_scatteringGetLightMask(), DIFFUSE_NONE, FALLOFF_SPOT);
        }
        break;
    case CHANNELS_ONE:
        masks[0] = uses_lights ? lights : point_lights;
        break;
    case CHANNELS_LIGHTS_IN_ALPHA:
        channels[0] = CHANNEL_ALPHA_0;
        channels[1] = CHANNEL_COLOR_0;
        // goes on like the next one
    case CHANNELS_LIGHTS_AND_POINTS:
        count = 2;
        masks[0] = uses_lights ? lights & ~point_lights : 0;
        masks[1] = point_lights;
        is_enabled[1] = 1;
        break;
    case CHANNELS_HAZE_AND_ONE:
        channels[0] = CHANNEL_ALPHA_1;
        count = 2;
        masks[0] = 0;
        masks[1] = uses_lights ? lights : point_lights;
        is_enabled[1] = 1;
        fn_7F63965C(CHANNEL_COLOR_0, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, RS_scatteringGetLightMask(), DIFFUSE_NONE, FALLOFF_SPOT);
        break;
    case CHANNELS_HAZE_LIGHTS_AND_POINTS:
        channels[0] = CHANNEL_ALPHA_1;
        count = 2;
        masks[0] = uses_lights ? lights & ~point_lights : 0;
        masks[1] = point_lights;
        is_enabled[1] = 1;
        fn_7F63965C(CHANNEL_COLOR_0, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, RS_scatteringGetLightMask(), DIFFUSE_NONE, FALLOFF_SPOT);
        break;
    }
    if (color_source == COLOR_OF_VERTEX)
        material_sources[0] = COLOR_OF_VERTEX;

    // The graphics chip only gets what is not the same as before.
    if (state->count != count) {
        GXSetNumChans(channel_setup == CHANNELS_LIGHTS_IN_ALPHA ? 1 : count);
        state->count = count;
    }
    ColorChannel *channel = &state->channels[0];
    if (channels[0] != channel->channel || is_enabled[0] != channel->is_enabled || ambient_sources[0] != channel->ambient_source
        || material_sources[0] != channel->material_source || masks[0] != channel->light_mask) {
        fn_7F63965C(channels[0], is_enabled[0], ambient_sources[0], material_sources[0], masks[0], DIFFUSE_CLAMPED, FALLOFF_SPOT);
        channel->channel = channels[0];
        channel->ambient_source = ambient_sources[0];
        channel->material_source = material_sources[0];
        channel->light_mask = masks[0];
        channel->is_enabled = is_enabled[0];
    }
    if (count == 2) {
        channel = &state->channels[1];
        if (channels[1] != channel->channel || is_enabled[1] != channel->is_enabled || ambient_sources[1] != channel->ambient_source
            || material_sources[1] != channel->material_source || masks[1] != channel->light_mask) {
            fn_7F63965C(channels[1], is_enabled[1], ambient_sources[1], material_sources[1], masks[1], DIFFUSE_CLAMPED, FALLOFF_SPOT);
            channel->is_enabled = is_enabled[1];
            channel->ambient_source = ambient_sources[1];
            channel->material_source = material_sources[1];
            channel->light_mask = masks[1];
            channel->channel = channels[1];
        }
    }
    if (alpha_source != 2)
        fn_7F63965C(CHANNEL_ALPHA_0, 0, COLOR_OF_REGISTER, alpha_source == COLOR_OF_VERTEX, 0, DIFFUSE_NONE, FALLOFF_NONE);
}

// Gives the color channels the lights that are there now, without a change in how they are used.
//
// BUG: with CHANNELS_WITHOUT_LIGHTS and the haze there are two channels, but masks[1] is never set for the second one.
void RS_shadingUpdateChanCtrl()
{
    ColorChannels *state = &current_color_channels;

    if (state->channel_setup == CHANNELS_NONE)
        return;
    unsigned int lights = used_light_mask;
    unsigned int point_lights = used_point_light_mask;
    unsigned int masks[COLOR_CHANNEL_COUNT];
    switch (state->channel_setup) {
    case CHANNELS_WITHOUT_LIGHTS:
        masks[0] = 0;
        break;
    case CHANNELS_ONE:
        masks[0] = state->uses_lights ? lights : point_lights;
        break;
    case CHANNELS_HAZE_AND_ONE:
        masks[0] = 0;
        masks[1] = state->uses_lights ? lights : point_lights;
        break;
    case CHANNELS_LIGHTS_AND_POINTS:
    case CHANNELS_LIGHTS_IN_ALPHA:
        masks[0] = state->uses_lights ? lights & ~point_lights : 0;
        masks[1] = point_lights;
        break;
    case CHANNELS_HAZE_LIGHTS_AND_POINTS:
        masks[0] = state->uses_lights ? lights & ~point_lights : 0;
        masks[1] = point_lights;
        break;
    }

    const ColorChannel *channel = &state->channels[0];
    if (masks[0] != channel->light_mask) {
        fn_7F63965C(channel->channel, channel->is_enabled, channel->ambient_source, channel->material_source, masks[0], DIFFUSE_CLAMPED, FALLOFF_SPOT);
        state->channels[0].light_mask = masks[0];
    }
    if (state->count == 2) {
        channel = &state->channels[1];
        if (masks[1] != channel->light_mask) {
            fn_7F63965C(channel->channel, channel->is_enabled, channel->ambient_source, channel->material_source, masks[1], DIFFUSE_CLAMPED, FALLOFF_SPOT);
            state->channels[1].light_mask = masks[1];
        }
    }
}

// Turns the color channels off and forgets how they are set up. always: also if they are not set up by RS_shadingSetChanCtrl.
void RS_shadingResetChanCtrl(int always)
{
    ColorChannels *state = &current_color_channels;

    if (state->channel_setup != CHANNELS_NONE || always) {
        for (unsigned int i = 0; i < COLOR_CHANNEL_COUNT; i++) {
            ColorChannel *channel = &state->channels[i];
            channel->ambient_source = -1;
            channel->material_source = -1;
            channel->light_mask = 0;
        }
        state->count = 0;
        state->uses_lights = 0;
        state->channel_setup = CHANNELS_NONE;
        GXSetNumChans(0);
        fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
        fn_7F63965C(CHANNEL_BOTH_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    }
}

// Finds the color at a place, from 0 to 1, in a list of colors that go over into each other.
void RS_colorLerpList(Color *result, const Color *colors, unsigned int count, float part)
{
    int index = (int)RS_clamp(part * count, 0.0f, count - 1.0f);
    int next = (index == count - 1 ? 0 : 1) + index;
    float rest = 1.0f - RS_remainder(part * count, 1.0f);

    RS_mixColors(result, &colors[index], &colors[next], rest);
}

static inline int RS_addDifference(int sum, int a, int b)
{
    int difference = a - b;

    if (difference >= 0)
        return sum + difference;
    return sum + (b - a);
}

// How different two colors are: the differences of all four parts added up.
int RS_colorGetDifference(const Color *a, const Color *b)
{
    int sum = a->r - b->r;

    if (sum < 0)
        sum = b->r - a->r;
    return RS_addDifference(RS_addDifference(RS_addDifference(sum, a->g, b->g), a->b, b->b), a->a, b->a);
}

// Mixes two colors: t = 1 gives a, t = 0 gives b.
void RS_colorLerp(Color *result, const Color *a, const Color *b, float t)
{
    RS_mixColors(result, a, b, t);
}
