#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics_library.h"
#include "math/angle.h"
#include "math_asm.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/object_table.h"
#include "objects/scroller.h"
#include "shading/layered_fog.h"
#include "shading/light_set.h"
#include "shading/tev.h"
#include "system/memory_heap.h"

// Makes the layered fog of the game with its textures: a small one for each view, whose left to right is the distance and whose top to bottom is the
// height, and one with swirls that distorts it.
void RS_layeredFogCreate()
{
    LayeredFog *fog = (LayeredFog *)RS_memAlloc(sizeof(LayeredFog), MEMORY_FLAG_CLEAR);

    current_layered_fog = fog;
    RS_layeredFogReset();
    fog->texture_height = fog->texture_width = LAYERED_FOG_TEXTURE_SIZE;
    fog->texture_size = GXGetTexBufferSize(LAYERED_FOG_TEXTURE_SIZE, LAYERED_FOG_TEXTURE_SIZE, GX_TF_RGBA8, 0, 0);
    for (unsigned int i = 0; i < LAYERED_FOG_VIEWS; i++)
        fog->textures[i] = RS_memAlloc(fog->texture_size, 270);
    fn_7F63999C(&fog->texture, fog->textures[0], fog->texture_width, fog->texture_height, GX_TF_RGBA8, WRAP_CLAMP, WRAP_CLAMP, 0);
    RS_textureCacheAddKept(&fog->texture, "fog gradient");

    fog->swirl_colors = (unsigned short *)RS_memAlloc(SWIRL_COLOR_COUNT * sizeof(unsigned short), 6);
    GXInitTlutObj(&fog->swirl_palette, fog->swirl_colors, GX_TL_IA8, SWIRL_COLOR_COUNT);
    fn_7F639BE8(&fog->swirl_texture, 0, SWIRL_TEXTURE_SIZE, SWIRL_TEXTURE_SIZE, GX_TF_C8, WRAP_REPEAT, WRAP_REPEAT, 0, 0);
    RS_textureCacheAddKept(&fog->swirl_texture, "fog indirect");
    fog->texel_width = 1.0f / fog->texture_width;
    fog->texel_height = 1.0f / fog->texture_height;
}

// Gives the layered fog its usual settings and switches it off.
void RS_layeredFogReset()
{
    LayeredFog *fog = current_layered_fog;

    RS_memClear(&fog->current, sizeof(LayeredFogSettings));
    for (unsigned int layer = 0; layer < LAYERED_FOG_LAYERS; layer++) {
        for (unsigned int i = 0; i < LAYERED_FOG_COLORS; i++) {
            fog->current.layers[layer].colors[i].r = 255;
            fog->current.layers[layer].colors[i].g = 255;
            fog->current.layers[layer].colors[i].b = 255;
            fog->current.layers[layer].colors[i].a = 255;
        }
    }
    fog->current.layers[0].top_level = 100.0f;
    fog->current.layers[0].bottom_level = -200.0f;
    fog->current.layers[1].top_level = -100.0f;
    fog->current.layers[1].bottom_level = 200.0f;
    fog->current.near_distance = fog->current.layers[0].near_distance = fog->current.layers[1].near_distance = 50.0f;
    fog->current.far_distance = fog->current.layers[0].far_distance = fog->current.layers[1].far_distance = 650.0f;
    fog->current.max_intensity = 255;
    fog->current.repeats = 0.0001f;
    fog->current.anim_speed = 100.0f;
    fog->current.color_center_near_far = fog->current.color_center_top_down = 0.5f;
    RS_memCopy(&fog->settings[0], &fog->current, sizeof(LayeredFogSettings));
    RS_memCopy(&fog->settings[1], &fog->current, sizeof(LayeredFogSettings));

    fog->time = fog->offset_x = fog->offset_z = 0.0f;
    fog->blend_progress = fog->blend = 1.0f;
    for (unsigned int view = 0; view < LAYERED_FOG_VIEWS; view++) {
        fog->inside[view] = -1.0f;
        fog->intensity[view] = 1;
    }

    TextureFile *file = RS_textureFind("texIndLayeredFog", 0);
    if (file) {
        fn_7F639D94(&fog->swirl_texture, file->pixels);
        RS_textureCacheLoadKept(&fog->swirl_texture);
    }
    fog->new_colors = LAYERED_FOG_ALL_VIEWS;
    fog->flags = 0;
}

// Updates the swirls in the layered fog, a texture that distorts the fog's own one: its palette, how it lies over the landscape and how strong it is.
void RS_layeredFogUpdateSwirls()
{
    LayeredFog *fog = current_layered_fog;

    if ((fog->flags & (LAYERED_FOG_ON | LAYERED_FOG_DENSITY_MODE)) != (LAYERED_FOG_ON | LAYERED_FOG_DENSITY_MODE))
        return;

    RS_layeredFogMakeSwirlPalette(fog->swirl_colors, (unsigned int)fog->time);
    RS_memClear(fog->swirl_matrix, sizeof(fog->swirl_matrix));
    if (!(fog->flags & LAYERED_FOG_XY_MODE)) {
        // From above, a little slanted.
        fog->swirl_matrix[1][2] = fog->current.repeats;
        fog->swirl_matrix[0][0] = fog->current.repeats;
        fog->swirl_matrix[0][1] = 0.0003f;
        fog->swirl_matrix[0][3] = fog->offset_x;
        fog->swirl_matrix[1][3] = fog->offset_z;
    } else {
        // From the side.
        fog->swirl_matrix[1][1] = fog->current.repeats;
        fog->swirl_matrix[1][2] = 0.0004f;
        fog->swirl_matrix[0][0] = fog->current.repeats;
        fog->swirl_matrix[0][2] = 0.0004f;
    }
    fog->swirl_matrix[2][3] = 1.0f;

    float strength[2][3];
    RS_memClear(strength, sizeof(strength));
    strength[0][0] = fog->current.strength_near_far;
    strength[1][1] = fog->current.strength_top_down;
    fn_7F63AEC0(INDIRECT_MATRIX_2, strength, 0);
}

// These move one limit of a layer down or up, or the other way round for a layer whose top is below its bottom.
inline float RS_limitDown(float limit, float distance, int is_down)
{
    return !is_down ? limit + distance : limit - distance;
}

inline float RS_limitUp(float limit, float distance, int is_up)
{
    return !is_up ? limit - distance : limit + distance;
}

// Makes the layered fog ready for drawing one of the game's own views: how deep its camera is in each layer, the matrices for its textures, and the
// texture of the view, if something has changed.
void RS_layeredFogUpdate(int view)
{
    LayeredFog *fog = current_layered_fog;

    if (RS_viewGet(view)->is_main && fog->flags & LAYERED_FOG_ON) {
        RS_layeredFogMixSettings(fog, fog->blend);
        fog->layer_count = fog->flags & LAYERED_FOG_SECOND_LAYER ? 2 : 1;
        LayeredFogSettings *settings = &fog->current;
        if (!settings->max_intensity)
            return;

        ViewCamera *camera = current_view->camera;
        Matrix34 matrix;
        Matrix34 swirl_matrix;
        float inside[LAYERED_FOG_LAYERS];
        inside[0] = inside[1] = 0.0f;
        for (unsigned int i = 0; i < fog->layer_count; i++) {
            const Vec3 *position = &camera->position;
            FogLayer *layer = &settings->layers[i];

            if (!(fog->flags & LAYERED_FOG_XY_MODE)) {
                // Both limits are a quarter of the layer's height further in.
                float height = RS_abs(layer->top_level - layer->bottom_level);
                float top = RS_limitDown(layer->top_level, height * 0.25f, fog->is_upright[i]);
                float bottom = RS_limitUp(layer->bottom_level, height * 0.25f, fog->is_upright[i]);
                float y = position->u.values[1] - layer->in_offset;
                float depth;

                if (fog->is_upright[i]) {
                    if (y > top)
                        depth = 0.0f;
                    else if (y < bottom)
                        depth = 1.0f;
                    else
                        depth = 1.0f - (y - bottom) / (top - bottom);
                } else {
                    if (y < top)
                        depth = 0.0f;
                    else if (y > bottom)
                        depth = 1.0f;
                    else
                        depth = (y - top) / (bottom - top);
                }
                inside[i] = RS_smoothStep(RS_clamp(depth, 0.0f, 1.0f));
            }

            float near_distance = fog->flags & LAYERED_FOG_PER_LAYER_NEAR_FAR ? layer->near_distance : settings->near_distance;
            float far_distance = fog->flags & LAYERED_FOG_PER_LAYER_NEAR_FAR ? layer->far_distance : settings->far_distance;
            RS_layeredFogMakeMatrix(matrix, camera, layer->top_level, layer->bottom_level, near_distance, far_distance,
                                    (fog->flags & LAYERED_FOG_XY_MODE) != 0);
            GXLoadTexMtxImm(matrix, i ? SECOND_MATRIX_8 : SECOND_MATRIX_7, MATRIX_IS_3X4);
        }

        float deepest = inside[1];
        if (deepest < inside[0])
            deepest = inside[0];
        if (deepest > 0.0f)
            fog->is_second_thicker = inside[0] <= inside[1];
        RS_layeredFogBuildTexture(fog, view, settings->max_intensity, deepest);
        fn_7F639D94(&fog->texture, fog->textures[view]);
        RS_textureCacheLoadKept(&fog->texture);

        PSMTXConcat(swirl_matrix, fog->swirl_matrix, camera->facing_matrix[0]);
        GXLoadTexMtxImm(swirl_matrix, SECOND_MATRIX_9, MATRIX_IS_3X4);
    }
}

// Which layers of the layered fog something is in, one bit for each, so that nothing else needs the fog's textures. 0 if there is no fog.
unsigned char RS_layeredFogObjectMask(int is_in_fog, float height, float radius)
{
    LayeredFog *fog = current_layered_fog;

    if (fog->flags & LAYERED_FOG_ON && RS_isViewDrawn() && fog->current.max_intensity > 3) {
        // From inside there is fog in front of everything.
        if (fog->inside[current_view_number] > 0.0f || fog->flags & LAYERED_FOG_XY_MODE)
            return (unsigned char)((1 << fog->layer_count) - 1);
        if (fog->flags & LAYERED_FOG_EXPLICIT) {
            if (is_in_fog) {
                if (fog->flags & LAYERED_FOG_SECOND_LAYER)
                    return 1 | 2;
                return 1;
            }
            return 0;
        }

        unsigned char layers = 0;
        for (unsigned int i = 0; i < fog->layer_count; i++) {
            if (fog->is_upright[i]) {
                if (height - radius > fog->current.layers[i].top_level)
                    continue;
            } else {
                if (height + radius < fog->current.layers[i].top_level)
                    continue;
            }
            layers |= 1 << i;
        }
        return layers;
    }
    return 0;
}

// Adds the TEV stages for the layered fog to a material that is set up for drawing: one stage for each layer that the thing is in, and one more if the fog also
// makes it more transparent. The layer in which the camera is deeper comes last and so lies over the other one.
void RS_layeredFogAddStages(StageCounters *counters, int layers, int fades)
{
    LayeredFog *fog = current_layered_fog;
    int swirl_stage = 4; // none: there are only 0 to 3
    int stage;
    int coord;

    if (!current_view->is_main || fog->current.max_intensity <= 3)
        return;

    int texture_map = counters->texture_map;
    RS_stageCountersAdd(counters, 0, 0, 1, 0);
    TextureObject *texture = &fog->texture;
    fn_7F63A094(texture, RS_textureCacheGetKeptRegion(texture), texture_map);

    if (fog->flags & LAYERED_FOG_DENSITY_MODE) {
        coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_9);
        int swirl_map = counters->texture_map;
        swirl_stage = counters->indirect_stage;
        RS_stageCountersAdd(counters, 0, 0, 1, 1);
        fn_7F63B17C(swirl_stage, coord, swirl_map);
        fn_7F63A29C(&fog->swirl_palette, 0);
        TextureObject *swirl_texture = &fog->swirl_texture;
        fn_7F63A094(swirl_texture, RS_textureCacheGetKeptRegion(swirl_texture), swirl_map);
    }

    for (unsigned int i = 0; i < fog->layer_count; i++) {
        int layer;
        if (fog->layer_count > 1) {
            unsigned int next = i + 1;
            layer = (next - fog->is_second_thicker) & 1;
        } else {
            layer = i;
        }

        if (layers >> layer & 1) {
            stage = counters->tev_stage;
            coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, layer ? SECOND_MATRIX_8 : SECOND_MATRIX_7);
            RS_stageCountersAdd(counters, 1, 0, 0, 0);
            fn_7F63B978(stage, coord, texture_map, CHANNEL_NONE);
            if (fog->flags & LAYERED_FOG_DENSITY_MODE) {
                fn_7F63AE54(stage, swirl_stage, 0, GX_ITB_ST, INDIRECT_MATRIX_2, GX_ITW_OFF, GX_ITW_OFF, 0, 0, 0);
                render_state->indirect_stages |= 1 << stage;
            }

            // Without the color mode each layer has only one color. That of the first layer is all over the texture, that of the second one is a constant.
            if (fog->flags & LAYERED_FOG_COLOR_MODE) {
                setTevColor(stage, GX_CC_CPREV, GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            } else {
                if (layer)
                    fn_7F63B728(stage, COLOR_CONSTANT_K2);
                setTevColor(stage, GX_CC_CPREV, layer ? GX_CC_KONST : GX_CC_TEXC, GX_CC_TEXA, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
            }
            if (fades) {
                // An eighth more than the texture has.
                RS_setConstantAlpha(stage, ALPHA_CONSTANT_1_8);
                setTevAlpha(stage, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVREG2);
            } else {
                setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
            }
        }
    }

    if (fades) {
        // The alpha times 1 less what the last layer has left in GX_TEVREG2. The color stays: there is always a stage before, or it would be GX_CC_A2.
        stage = counters->tev_stage;
        RS_stageCountersAdd(counters, 1, 0, 0, 0);
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, stage ? GX_CC_CPREV : GX_CC_A2, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_APREV, GX_CA_ZERO, GX_CA_A2, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    }
}

// So much of a and so much of b.
inline float RS_mix(float a, float b, float part_a, float part_b)
{
    return a * part_a + b * part_b;
}

// Works out the settings of the layered fog that are used now: a mix of the two that it has.
void RS_layeredFogMixSettings(LayeredFog *fog, float blend)
{
    LayeredFogSettings *a = &fog->settings[0];
    LayeredFogSettings *b = &fog->settings[1];
    LayeredFogSettings *result = &fog->current;
    float rest = 1.0f - blend;

    result->max_intensity = (unsigned char)RS_mix((int)a->max_intensity, (int)b->max_intensity, blend, rest);
    result->near_distance = RS_mix(a->near_distance, b->near_distance, blend, rest);
    result->far_distance = RS_mix(a->far_distance, b->far_distance, blend, rest);
    result->repeats = RS_mix(a->repeats, b->repeats, blend, rest);
    result->anim_speed = RS_mix(a->anim_speed, b->anim_speed, blend, rest);
    result->move.x = RS_mix(a->move.x, b->move.x, blend, rest);
    result->move.z = RS_mix(a->move.z, b->move.z, blend, rest);
    result->strength_near_far = RS_mix(a->strength_near_far, b->strength_near_far, blend, rest);
    result->strength_top_down = RS_mix(a->strength_top_down, b->strength_top_down, blend, rest);
    result->color_center_near_far = RS_mix(a->color_center_near_far, b->color_center_near_far, blend, rest);
    result->color_center_top_down = RS_mix(a->color_center_top_down, b->color_center_top_down, blend, rest);

    for (unsigned int i = 0; i < LAYERED_FOG_LAYERS; i++) {
        FogLayer *layer_a = &a->layers[i];
        FogLayer *layer_b = &b->layers[i];
        FogLayer *layer = &result->layers[i];

        layer->top_level = RS_mix(layer_a->top_level, layer_b->top_level, blend, rest);
        layer->bottom_level = RS_mix(layer_a->bottom_level, layer_b->bottom_level, blend, rest);
        layer->in_offset = RS_mix(layer_a->in_offset, layer_b->in_offset, blend, rest);
        layer->near_distance = RS_mix(layer_a->near_distance, layer_b->near_distance, blend, rest);
        layer->far_distance = RS_mix(layer_a->far_distance, layer_b->far_distance, blend, rest);
        for (unsigned int j = 0; j < LAYERED_FOG_COLORS; j++)
            RS_colorLerp(&layer->colors[j], &layer_a->colors[j], &layer_b->colors[j], blend);
        fog->is_upright[i] = layer->top_level > layer->bottom_level;
    }
}

// Fills the texture of the layered fog for a view, but only if the fog has changed for it. It has 32 bits for each texel: the graphics chip wants them in
// blocks of 4 x 4 texels, with alpha and red in the first half of a block and green and blue in the second. The colors are only worked out again if
// they are new.
void RS_layeredFogBuildTexture(LayeredFog *fog, int view, unsigned char max_intensity, float inside)
{
    if (inside != fog->inside[view] || max_intensity != fog->intensity[view] || fog->new_colors >> view & 1) {
        unsigned char *alpha_red = (unsigned char *)fog->textures[view];
        unsigned char *green_blue = alpha_red + 32;
        int has_new_colors = fog->new_colors >> view & 1;
        Color color;

        for (unsigned int block_y = 0; block_y < fog->texture_height; block_y += 4) {
            for (unsigned int block_x = 0; block_x < fog->texture_width; block_x += 4) {
                for (unsigned int y = block_y; y < block_y + 4; y++) {
                    for (unsigned int x = block_x; x < block_x + 4; x++) {
                        *alpha_red++ = RS_layeredFogTexel(fog, x, y, inside, max_intensity);
                        if (has_new_colors) {
                            color = RS_layeredFogTexelColour(fog, x, y);
                            *alpha_red++ = color.r;
                            *green_blue++ = color.g;
                            *green_blue++ = color.b;
                        } else {
                            alpha_red++;
                            green_blue += 2;
                        }
                    }
                }
                alpha_red += 32;
                green_blue += 32;
            }
        }

        DCFlushRange(fog->textures[view], fog->texture_size);
        fog->inside[view] = inside;
        fog->intensity[view] = max_intensity;
        fog->new_colors &= ~(1 << view);
    }
}

// The color of the layered fog in one texel of its texture: between the nearest four of the nine colors of the first layer. Without
// LAYERED_FOG_COLOR_MODE it is always the first one.
Color RS_layeredFogTexelColour(const LayeredFog *fog, unsigned int x, unsigned int y)
{
    const Color *colors = fog->current.layers[0].colors;

    if (!(fog->flags & LAYERED_FOG_COLOR_MODE))
        return colors[0];

    float s = x / (fog->texture_width - 1.0f);
    float t = y / (fog->texture_height - 1.0f);
    float center_s = fog->current.color_center_near_far;
    float center_t = fog->current.color_center_top_down;
    int first;

    if (s < center_s && t < center_t)
        first = 0;
    else if (s >= center_s && t < center_t)
        first = 1;
    else if (s < center_s && t >= center_t)
        first = 3;
    else
        first = 4;

    Color upper;
    Color lower;
    Color result;

    s = s >= center_s ? 1.0f / (1.0f - center_s) * (s - center_s) : s / center_s;
    t = t >= center_t ? 1.0f / (1.0f - center_t) * (t - center_t) : t / center_t;
    RS_colorLerp(&upper, &colors[first + 1], &colors[first], s);
    RS_colorLerp(&lower, &colors[first + 4], &colors[first + 3], s);
    RS_colorLerp(&result, &lower, &upper, t);
    return result;
}

// Sets one of the two settings of the layered fog.
void RS_layeredFogSetSettings(const LayeredFogSettings *settings, int second)
{
    LayeredFog *fog = current_layered_fog;

    LayeredFogSettings *destination = &fog->settings[1];

    if (!second)
        destination = &fog->settings[0];
    RS_memCopy(destination, settings, sizeof(LayeredFogSettings));
    fog->new_colors = LAYERED_FOG_ALL_VIEWS;
}

// Sets the flags of the layered fog, and returns what they were.
int RS_layeredFogSetFlags(int flags)
{
    int old_flags = current_layered_fog->flags;
    current_layered_fog->flags = flags;
    return old_flags;
}

// Lets the layered fog go from one of its two settings to the other in so many seconds, or at once.
void RS_layeredFogStartBlend(float blend, float seconds)
{
    LayeredFog *fog = current_layered_fog;

    if (seconds > 0.0f) {
        fog->blend_from = fog->blend;
        fog->blend_to = blend;
        fog->blend_progress = 0.0f;
        fog->blend_speed = 1.0f / seconds;
    } else {
        fog->blend = blend;
        fog->blend_progress = 1.0f;
    }
}

// Saves the state of the layered fog, before a cutscene changes it.
void RS_layeredFogPushConfig()
{
    LayeredFog *fog = current_layered_fog;

    RS_memCopy(fog->saved, fog, sizeof(fog->saved));
    fog->is_saved = 1;
}

// Takes back the state of the layered fog that RS_layeredFogPushConfig has saved.
void RS_layeredFogPopConfig()
{
    LayeredFog *fog = current_layered_fog;

    RS_memCopy(fog, fog->saved, sizeof(fog->saved));
    fog->is_saved = 0;
}

// Updates the layered fog for one frame: the change from one of its settings to the other, and the swirls.
void RS_layeredFogAdvanceTime(float seconds)
{
    LayeredFog *fog = current_layered_fog;

    if (fog->flags & LAYERED_FOG_ON && fog->blend_progress != 1.0f)
        RS_layeredFogUpdateBlend(fog, seconds);
    fog->offset_x += fog->current.move.x * seconds;
    fog->offset_z += fog->current.move.z * seconds;
    fog->time += fog->current.anim_speed * seconds;
}

// Makes the color of the layered fog's second layer a constant color of the graphics chip, if there is a second layer.
void RS_layeredFogLoadSecondColor()
{
    LayeredFog *fog = current_layered_fog;

    if ((fog->flags & (LAYERED_FOG_ON | LAYERED_FOG_SECOND_LAYER)) == (LAYERED_FOG_ON | LAYERED_FOG_SECOND_LAYER)) {
        const Color *color = &fog->current.layers[1].colors[0];

        RS_constantColorSetRgb(2, color->r, color->g, color->b);
    }
}

// Makes the palette of the swirls in the layered fog. The texture has a number for each texel; two ramps that go up and down again move through the
// numbers at different speeds. One ramp becomes the alpha of the color (its upper byte), which moves the fog's texture from near to far, the other one the
// brightness (its lower byte), which moves it from the top down.
void RS_layeredFogMakeSwirlPalette(unsigned short *colors, unsigned int time)
{
    unsigned char brightness_start = time >> 2;
    unsigned char alpha_start = time >> 3;

    for (int i = 0; i < SWIRL_COLOR_COUNT; i++) {
        int brightness = (unsigned char)(brightness_start + i);

        if (brightness > 127)
            brightness = 0;
        else
            brightness = brightness > 63 ? 127 - brightness : brightness;

        int alpha = (unsigned char)(alpha_start + i);

        if (alpha > 63)
            alpha = 0;
        else
            alpha = alpha > 31 ? 63 - alpha : alpha;
        colors[i] = brightness << 2 | alpha << 11;
    }
    DCFlushRangeNoSync(colors, SWIRL_COLOR_COUNT * sizeof(unsigned short));
}

// How thick the layered fog is in one texel of its texture, from 0 to limit: the thicker the further to the right (away) and to the bottom. The deeper the camera
// is in the fog the less the height matters, and with inside = 1 not at all.
unsigned char RS_layeredFogTexel(const LayeredFog *fog, float x, float y, float inside, unsigned char limit)
{
    x *= fog->texel_width;
    y *= fog->texel_height;
    if (fog->flags & LAYERED_FOG_SQUARED) {
        y = y * y * (1.0f - inside) + inside;
        y *= x * x;
    } else {
        y = y * (1.0f - inside) + inside;
        y *= x;
    }
    y *= 255.0f;
    return (unsigned char)RS_min(y, limit);
}

// Updates the change of the layered fog from one of its settings to the other: slow at the start and at the end.
void RS_layeredFogUpdateBlend(LayeredFog *fog, float seconds)
{
    fog->blend_progress += seconds * fog->blend_speed;
    if (fog->blend_progress > 1.0f)
        fog->blend_progress = 1.0f;
    fog->blend = RS_smoothStep(fog->blend_progress) * (fog->blend_to - fog->blend_from) + fog->blend_from;
}

// Makes the matrix that gives a place in the view its place in the layered fog's texture: from left to right how far away it is, from the near to the far
// distance, and from top to bottom how deep it lies between the top and the bottom of the layer.
void RS_layeredFogMakeMatrix(Matrix34 result, ViewCamera *camera, float top, float bottom, float near_distance, float far_distance,
                             int ignores_height)
{
    float size = bottom - top;
    Matrix34 matrix;

    RS_memClear(matrix, sizeof(matrix));
    if (size == 0.0f)
        size = 0.000001f;
    if (!ignores_height) {
        matrix[1][1] = 1.0f / size;
        matrix[1][3] = -top / size;
        matrix[2][3] = 1.0f;
    } else {
        matrix[1][3] = matrix[2][3] = 1.0f;
    }
    PSMTXConcat(result, matrix, camera->facing_matrix[0]);

    size = near_distance - far_distance;
    if (size == 0.0f)
        size = 0.000001f;
    result[0][0] = result[0][1] = 0.0f;
    result[0][2] = 1.0f / size;
    result[0][3] = near_distance / size;
}

// Makes a light a spot light that is brightest in a ring, with a border that can be softer.
void RS_lightObjectSetRing(LightObject *light, float angle, float softness)
{
    float border = (1.0f - softness) * 0.09f + 1.96f;
    float cosine = fn_8003E1B4(RS_toRadians(angle));
    float width = (1.0f - cosine) * (1.0f - cosine);

    fn_7F6390C4(light, 1.0f - (cosine + cosine) * cosine / width, cosine * 4.0f / width, -border / width);
}

// Sets how a light gets darker with the distance, for a light that reaches about as far as radius.
void RS_lightObjectSetRadius(LightObject *light, float radius)
{
    fn_7F6390D4(light, 0.35f, 0.0f, 0.5f / (radius * 0.125f * radius));
}
