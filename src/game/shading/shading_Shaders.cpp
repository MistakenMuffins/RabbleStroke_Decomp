#include "effects/effect.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "hud/hud.h"
#include "landscape/landscape.h"
#include "landscape/water_shader.h"
#include "math/vector.h"
#include "objects/object_table.h"
#include "shading/chip_lights.h"
#include "shading/layered_fog.h"
#include "shading/light_set.h"
#include "shading/material_draw.h"
#include "shading/model_picture.h"
#include "shading/projected_light.h"
#include "shading/shadow.h"
#include "shading/tev.h"
#include "shading/texture_projection.h"
#include "shading/volumetric_fog.h"
#include "graphics_numbers.h"
#include "shading/material_stages.h" // in front of the others it changes the order of the code in one function

extern int reflect_added_inputs[]; // what is added after the reflection, by StageCounters::light_kinds: GX_CC_...
extern int full_brightness_inputs[]; // full brightness divided by the material's color scale: GX_CC_ONE, GX_CC_HALF, GX_CC_APREV (that is made to be a quarter)

// Nothing is known any more about what the graphics chip has.
inline void RS_resetState(RenderState *state)
{
    state->blending = 255;
    state->has_vertex_color = 0;
    state->has_vertex_alpha = 0;
    state->material = 0;
    state->shade = 0;
    state->used_picture = 0;
    state->draw_flags = -1;
    state->cull_mode = -1;
    state->used_bump_scale = -1.0f;
    state->stage_count = 16;
    state->fog_layers = 0;
    state->light_numbers = LIGHT_NUMBERS_NONE;
    state->used_picture_matrix = (float (*)[4])0xcdcd; // none
    state->unlit_part = -1.0f;
    state->depth_function = -1;
    state->writes_depth = 0;
    state->shine_size = -1.0f;
    state->bent_shine_size = -1.0f;
    state->has_tint = 0;
    state->setup_flags = -1;
    state->alpha_scale = -1;
}

// Two halves of a stage that leaves the color or the alpha as the stage before made it.
static inline void RS_keepAlpha(int stage)
{
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
}

// BUG: the number for the alpha is used for the color. It is the same one, 0, except in stage 0: there it is GX_CC_A2 instead of GX_CC_ZERO.
static inline void RS_keepColor(int stage)
{
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, RS_previousAlpha(stage), 0, 0, 1, 0, GX_TEVPREV);
}

// A stage that multiplies the light so far with the colors of the vertices, which are in the first color channel then.
static inline void RS_setVertexLightStage(int stage)
{
    fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_RASC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_keepAlpha(stage);
}

// A stage in front of that, unless RS_lightListAddStages has done the same: it adds the light that does not come from the pictures, which is the ambient color
// (constant color 1) or in the second color channel.
static inline void RS_setOtherLightStage(MaterialSetup *setup, int stage)
{
    fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_1);
    fn_7F63B728(stage, COLOR_CONSTANT_K1);
    setTevColor(stage, setup->counters->channel_use == 4 ? GX_CC_KONST : GX_CC_RASC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    RS_keepAlpha(stage);
}

// A stage that adds how much the texture lights up by itself to the light: the alpha of register 2.
static inline void RS_setGlowStage(int stage)
{
    fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_A2, 0, 0, 1, 0, GX_TEVPREV);
    RS_keepAlpha(stage);
}

// One more stage for a material that is lit in the second color channel, because of the haze: it makes the alpha again, from that of the vertices, which is in the
// first one, times that of constant color 0.
static inline void RS_setVertexAlphaStage(int stage)
{
    fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    RS_keepColor(stage);
    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_RASA, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
}

// What the last stage of a material does with the alpha, in these three functions. If nothing glows (MaterialSetup::flags), it is that of the vertices or of the texture
// times that of constant color 0. Else it is how much the material glows; without shine and without light of its own that is nothing.
static inline void RS_setPlainAlpha(MaterialSetup *setup, int stage)
{
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
        setTevAlpha(stage, GX_CA_ZERO, setup->alpha_input, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    }
}

// It glows as much as the bright spot shines, which is the alpha of register 1.
static inline void RS_setShineAlpha(const Material *material, MaterialSetup *setup, int stage)
{
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
        setTevAlpha(stage, GX_CA_ZERO, setup->alpha_input, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        RS_materialSetShineAlpha(stage, material);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_KONST, setup->flags & GLOW_PHONG ? GX_CA_A1 : GX_CA_ZERO, GX_CA_ZERO, setup->alpha_bias, 0, 1, setup->alpha_scale,
                    GX_TEVPREV);
    }
}

// The same, and as much as the texture lights up by itself, which is the alpha of register 2. That comes from the alpha of the texture, so the texture's does not
// count if nothing glows.
static inline void RS_setShineGlowAlpha(const Material *material, MaterialSetup *setup, int stage)
{
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
        if (setup->alpha_input == GX_CA_TEXA)
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
        else
            setTevAlpha(stage, GX_CA_ZERO, setup->alpha_input, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        RS_materialSetShineAlpha(stage, material);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_KONST, setup->flags & GLOW_PHONG ? GX_CA_A1 : GX_CA_ZERO, setup->flags & GLOW_ILLUM ? GX_CA_A2 : GX_CA_ZERO,
                    setup->alpha_bias, 0, 1, setup->alpha_scale, GX_TEVPREV);
    }
}

// Has everything set up again that depends on the light set or the camera.
inline void RS_forgetView(RenderState *state)
{
    if (state->camera)
        RS_renderStateLoadLightMatrix(state->camera);
    state->material = 0;
    state->bent_shine_size = -1.0f;
    state->shine_size = -1.0f;
}

// Sets up the lights and the state that a list of materials with these flags (MATERIALS_...) needs. Returns whether pictures of the light had to be drawn for it: the lowest
// flags are those of LightMaps::made_pictures.
int RS_materialPrepareDraw(int material_flags)
{
    bool has_drawn;

    if (material_flags & MATERIALS_ANY_BUMPS) {
        LightSet *set = current_light_set;

        has_drawn = false;
        if (set->maps) {
            int pictures = material_flags & MATERIALS_ANY_BUMPS;
            int missing = pictures & ~set->maps->made_pictures;

            if (missing)
                has_drawn |= RS_lightSetMapsRequest(set->maps, missing, set->name);

            int old = pictures & ~set->maps->valid_pictures;

            if (old)
                has_drawn |= RS_lightSetMapsRedraw(set->maps, old, set->name);
        }
    } else {
        has_drawn = false;
    }

    if (material_flags & MATERIALS_NEED_BUMP_AXES)
        RS_gfxLoadBumpAxes(64);
    if (shading_state->is_material_reset) {
        RenderState *state = render_state;

        shading_state->is_material_reset = 0;
        RS_materialRestoreState(1);
        RS_resetState(render_state);
        RS_forgetView(render_state);
        RS_shadingResetChanCtrl(0);
        GXSetChanMatColor(CHANNEL_COLOR_0, state->white);
        GXSetChanMatColor(CHANNEL_COLOR_1, state->white);
        RS_gfxLoadBumpMatrices(state->bump_scale);
        RS_layeredFogLoadSecondColor();
    }
    return has_drawn;
}

// A corner: its place, then the three axes.
static inline void RS_writeCorner(signed char x, signed char y, signed char z, signed char size)
{
    RS_writeNormal(x, y, z);
    RS_writeNormal(0, size, 0);
    RS_writeNormal(size, 0, 0);
    RS_writeNormal(0, 0, size);
}

// Draws a triangle that is never seen, only for its normals: the graphics chip keeps the last two axes of a bump map that it got, and uses them for what is
// drawn without any. size: how long they are, which is how strong the bump maps are; 64 is 1.
void RS_gfxLoadBumpAxes(int size)
{
    RenderState *state = render_state;

    GXSetVtxAttrFmt(7, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_S8, 0);
    GXSetVtxAttrFmt(7, ATTRIBUTE_NORMAL_AND_TANGENTS, NORMAL_AND_TANGENTS, NUMBER_S8, 6);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_NORMAL_AND_TANGENTS, STORED_DIRECTLY);
    GXSetCullMode(HIDE_ALL_SIDES); // nothing is drawn
    GXBegin(PRIMITIVE_TRIANGLES, 7, 3);
    RS_writeCorner(0, 0, 0, size);
    RS_writeCorner(0, 10, 0, size);
    RS_writeCorner(10, 10, 0, size);
    if (state->cull_mode != -1)
        GXSetCullMode(state->cull_mode);
}

// Sets the graphics chip back to the usual settings after a material. is_everything: also what should not have been changed.
void RS_materialRestoreState(int is_everything)
{
    RenderState *state = render_state;
    unsigned int stage_count;

    if (is_everything)
        stage_count = 16;
    else
        stage_count = state->stage_count;
    for (unsigned int i = 0; i < stage_count; i++) {
        if (stage_has_constant_alpha[i]) {
            fn_7F63B784(i, ALPHA_CONSTANT_1);
            stage_has_constant_alpha[i] = 0;
        }
    }
    if (has_indirect_stages) {
        if (state->indirect_stages) {
            for (unsigned int i = 0; i < stage_count; i++) {
                if (state->indirect_stages >> i & 1)
                    fn_7F63B28C(i);
            }
            state->indirect_stages = 0;
        }
        fn_7F63B268(0);
        has_indirect_stages = 0;
    }
    if (has_alpha_test || is_everything) {
        GXSetZCompLoc(1);
        GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
        has_alpha_test = 0;
    }
    for (unsigned int i = 0; i < 4; i++) {
        if (indirect_stage_has_scale[i]) {
            fn_7F63B038(i, 0, 0);
            indirect_stage_has_scale[i] = 0;
        }
    }

    Viewport *viewport = state->viewport;

    if (viewport) {
        RS_viewportSetWritesAlpha(viewport, false);
        RS_viewportSetFixedAlpha(viewport, false, 0);
        state->viewport = 0;
    }

    ProjectedLights *lights = projected_lights;

    if (lights->chip_light) {
        RS_keptLightRelease(lights->chip_light);
        lights->chip_light = 0;
    }
}

// The kind that a material is drawn as if it reflects what is around.
inline int RS_getShiningKind(int kind)
{
    return shining_material_kinds[kind];
}

// What the two color channels are used for with these COUNTERS_...
inline int RS_getChannelUse(int light_kinds)
{
    return light_channel_uses[light_kinds];
}

// Sets up the graphics chip for drawing with a material: how it is mixed with the picture, the lights, and one TEV stage after the other for the material
// itself, the shadow, the glow, the fog and the haze. Nothing is done if everything is as it was the last time. Returns how strong its bump map is.
// tint: a color that everything is multiplied by. shade: a shadow that falls on it, or 0. draw_flags: DRAW_... unlit_part: from 0 to 1, how much of it is not lit.
// fog_layers: from RS_layeredFogObjectMask.
float RS_materialSetupDraw(Material *material, const Color *tint, int, ModelShade *shade, int draw_flags, int is_inside_out, float unlit_part,
                           int fog_layers)
{
    int has_vertex_light;
    bool has_tint;
    bool has_fixed_alpha;
    bool has_vertex_color;
    bool has_vertex_alpha;
    int has_haze;
    int glow_alpha;
    int alpha_scale;
    int alpha_bias;
    ModelPicture *picture;
    VolumetricFog *fog;
    int blending;
    bool is_unlit;
    int writes_depth;
    int cull_mode;
    LightList *lights;
    int setup_flags;
    unsigned int light_numbers;
    StageCounters *counters;
    int kind;
    int has_reflection;
    int map_count;
    int shade_maps;
    int has_light_map;
    RenderState *state = render_state;

    // The water of the landscape: its kind has the bit 0x100 as well.
    if ((material->kind & (MATERIAL_KIND_BITS | 0x100)) == (MATERIAL_KIND_BITS | 0x100)) {
        RS_landscapeWaterSetupDraw();
        return 1.0f;
    }

    u8 alpha = tint->a * material->color.a / 255;
    state->tint = *tint;

    if (material->RS_isAdded())
        blending = BLENDING_ADD;
    else if (material->flags & (MATERIAL_BLENDED | MATERIAL_BLENDED_ALPHA_TESTED) || alpha < 255)
        blending = BLENDING_ALPHA;
    else
        blending = BLENDING_NONE;

    is_unlit = material->RS_isUnlit() || unlit_part >= 0.995f;
    has_tint = tint->r < 255 || tint->g < 255 || tint->b < 255;
    writes_depth = blending != BLENDING_NONE ? depth_state->blended_writes_depth != 0 : 1;
    cull_mode = material->flags & MATERIAL_TWO_SIDED ? HIDE_NO_SIDES : is_inside_out ? HIDE_FRONT_SIDES : HIDE_BACK_SIDES;
    has_vertex_alpha = (material->flags & MATERIAL_HAS_VERTEX_ALPHA) != 0;
    has_vertex_color = (material->flags & MATERIAL_HAS_VERTEX_COLOR) != 0;
    has_haze = draw_flags & DRAW_WITHOUT_HAZE ? 0 : RS_scatteringIsOn();
    if (material->RS_keepsDepth())
        writes_depth = 0;

    alpha_bias = render_state->output_alpha_bias;
    picture = render_state->picture;
    fog = render_state->fog;
    alpha_scale = render_state->output_alpha_scale;
    lights = projected_lights->lights;
    setup_flags = render_state->alpha_output;
    if (draw_flags & DRAW_WITHOUT_GLOW || material->flags & MATERIAL_WITHOUT_GLOW)
        setup_flags &= ~(GLOW_ILLUM | GLOW_PHONG);
    glow_alpha = RS_bloomHasTargetComputer() && setup_flags ? current_bloom->target_mode : 0;

    RS_setBlending(blending);
    RS_setDepth(depth_state->compare, writes_depth);
    RS_constantColorSetRgba(0, tint->r, tint->g, tint->b, alpha);
    RS_setCullMode(cull_mode);
    RS_constantColorSetAlpha(1, material->shine_color.a * current_light_set->full_brightness >> 8);

    if (has_haze) {
        lights = 0;
        has_vertex_color = 0;
    }
    if (is_unlit && !(material->flags & MATERIAL_KEEPS_LIGHTS))
        lights = 0;
    if (lights && lights->RS_getCount()) {
        if (draw_flags & (DRAW_WITHOUT_LIGHTS | DRAW_WITHOUT_NORMAL_LIGHTS)) {
            unsigned int i;

            for (i = 0; i < lights->RS_getCount(); i++) {
                ProjectedLight *light = RS_lightListGet(lights, i);

                if (light->flags & PROJECTED_LIGHT_USES_NORMALS) {
                    if (!(draw_flags & DRAW_WITHOUT_NORMAL_LIGHTS))
                        break;
                } else {
                    if (!(draw_flags & DRAW_WITHOUT_LIGHTS))
                        break;
                }
            }
            if (i == lights->RS_getCount())
                lights = 0;
        }
    } else {
        lights = 0;
    }
    light_numbers = lights ? lights->numbers : LIGHT_NUMBERS_NONE;

    if (shade && material->kind != MATERIAL_KIND_SHADOW && (!shade->alpha[current_view_number] || is_unlit))
        shade = 0;
    if (draw_flags & DRAW_WITHOUT_FOG_LAYERS)
        fog_layers = 0;

    has_fixed_alpha = false;
    if (setup_flags && material->flags & (MATERIAL_ALPHA_TESTED | MATERIAL_NEVER_GLOWS)) {
        setup_flags = 0;
        has_fixed_alpha = glow_alpha != 0;
    }

    if (state->material == material && state->shade == shade && state->used_picture == picture && state->setup_flags == setup_flags
        && state->alpha_scale == alpha_scale && state->alpha_bias == alpha_bias && state->fog_layers == fog_layers
        && state->has_vertex_color == has_vertex_color && state->has_vertex_alpha == has_vertex_alpha && state->draw_flags == draw_flags
        && state->has_tint == has_tint && state->unlit_part == unlit_part && state->glow_alpha == glow_alpha
        && state->used_picture_matrix == render_state->picture_matrix && state->light_numbers == light_numbers)
        return material->bump_scale * shading_state->bump_scale;

    counters = &state->counters;

    RS_stageCountersClear(counters);
    RS_materialRestoreState(0);

    kind = RS_materialGetKind(material);
    if (material->shine > 19 && !(draw_flags & DRAW_WITHOUT_REFLECTION) && !is_unlit) {
        kind = RS_getShiningKind(kind);
        state->shining_views |= 1 << current_view_number;
        has_reflection = 1;
    } else {
        has_reflection = 0;
    }
    // What the flags leave out: the same kind without that.
    if (draw_flags & DRAW_WITHOUT_SHINE_AND_REFLECTION) // the bright spot and the reflection
        kind = kinds_without_shine_and_reflection[kind];
    if (draw_flags & DRAW_WITHOUT_LIGHT_BUMPS) // the bump map that moves the picture of the light
        kind = kinds_without_light_bumps[kind];
    if (draw_flags & DRAW_WITHOUT_LIGHT_MAPS)
        kind = kinds_without_light_bumps[kind];
    if (draw_flags & DRAW_WITHOUT_BUMPS) // the simpler bump map
        kind = kinds_without_bumps[kind];
    if (draw_flags & DRAW_WITHOUT_SHINE_MAPS) // the texture for how much it shines
        kind = kinds_without_shine_maps[kind];
    if (draw_flags & DRAW_WITHOUT_COLOR_BUMPS) // the bump map in the color texture
        kind = kinds_without_color_bumps[kind];
    if (draw_flags & DRAW_WITHOUT_GLOW_MAPS) // what lights up by itself
        kind = kinds_without_glow_maps[kind];

    // There are only eight texture maps: if they are not enough, there is no shadow.
    map_count = material_map_counts[kind];
    shade_maps = shade ? shade->RS_getMapCount(current_view_number) : 0;
    if (material->kind == MATERIAL_KIND_SHADOW)
        shade_maps = 0;
    if (lights)
        map_count += lights->RS_getCount();
    if (shade)
        map_count += shade_maps;
    if (has_haze)
        map_count++;
    if (current_layered_fog->flags & LAYERED_FOG_ON)
        map_count++;
    if (current_layered_fog->flags & LAYERED_FOG_DENSITY_MODE)
        map_count++;
    if (map_count > 8 && shade && material->kind != MATERIAL_KIND_SHADOW)
        shade = 0;

    if (!(draw_flags & DRAW_WITHOUT_LIGHT_MAPS)) {
        has_light_map = (kind >= MATERIAL_KIND_LIGHT_BUMPS && kind <= MATERIAL_KIND_LIGHT_BUMPS_REFLECT_SHINE_MAP_GLOW)
            || (kind >= MATERIAL_KIND_XYZ_BUMPS && kind <= MATERIAL_KIND_XYZ_BUMPS_REFLECT_SHINE_MAP_GLOW)
            || material->flags & (MATERIAL_LIGHT_PICTURE_1 | MATERIAL_LIGHT_PICTURE_2);
        has_vertex_light = has_vertex_color && has_light_map;
    } else {
        has_vertex_light = 0;
        has_light_map = 0;
    }

    Color ambient = current_light_set->ambient_color.RS_asColor();
    int color_source = 0;
    if (has_vertex_color)
        color_source = 1;
    int alpha_source = 0;
    if (has_vertex_alpha)
        alpha_source = 1;
    if (material->RS_hasOtherAlpha())
        alpha_source = 2;

    if (is_unlit) {
        RS_shadingSetChanCtrl(CHANNELS_WITHOUT_LIGHTS, color_source, alpha_source, 1, has_haze);
        if (has_haze)
            GXSetChanAmbColor(CHANNEL_COLOR_0, state->black);
        else
            GXSetChanAmbColor(CHANNEL_COLOR_0, state->white);
        counters->light_kinds = COUNTERS_UNLIT;
        RS_setConstantColor(1, ambient);
    } else {
        int light_kinds = shade != 0;
        if (lights) {
            light_kinds |= COUNTERS_LIGHTS;
            if (lights->RS_modulatesAmbient())
                light_kinds |= COUNTERS_MODULATED_AMBIENT;
        }
        if (has_reflection)
            light_kinds |= COUNTERS_REFLECTION;
        counters->light_kinds = light_kinds;

        int channel_use = RS_getChannelUse(light_kinds);
        int channel_setup = CHANNELS_LIGHTS_AND_POINTS;
        if (has_vertex_light) {
            switch (channel_use) {
            case 1:
                channel_use = 2;
                break;
            case 3:
                channel_use = 4;
                break;
            }
        }
        counters->channel_use = channel_use;
        switch (channel_use) {
        case 1:
            channel_setup = CHANNELS_ONE; // and what follows, too
        case 3:
            GXSetChanAmbColor(CHANNEL_COLOR_0, ambient);
            GXSetChanAmbColor(CHANNEL_COLOR_1, state->black);
            break;
        case 2:
            GXSetChanAmbColor(CHANNEL_COLOR_0, has_vertex_light ? state->white : state->black);
            GXSetChanAmbColor(CHANNEL_COLOR_1, ambient);
            break;
        case 4:
            GXSetChanAmbColor(CHANNEL_COLOR_0, has_vertex_light ? state->white : state->black);
            GXSetChanAmbColor(CHANNEL_COLOR_1, state->black);
            RS_setConstantColor(1, ambient);
            break;
        }
        if (has_haze) {
            if (channel_use == 2) {
                channel_setup = CHANNELS_HAZE_LIGHTS_AND_POINTS;
                RS_setConstantColor(1, *RS_scatteringGetLightColor());
            } else {
                channel_setup = CHANNELS_HAZE_AND_ONE;
            }
            GXSetChanAmbColor(CHANNEL_COLOR_0, state->black);
            GXSetChanAmbColor(CHANNEL_COLOR_1, ambient);
            GXSetChanAmbColor(CHANNEL_ALPHA_1, state->black);
            GXSetChanMatColor(CHANNEL_ALPHA_1, state->white);
        }
        RS_shadingSetChanCtrl(channel_setup, color_source, alpha_source, has_light_map ^ 1, has_haze);
        counters->channel_setup = channel_setup;
    }

    int lowest_alpha = 64;
    if (material->lowest_alpha)
        lowest_alpha = material->lowest_alpha;
    if (!setup_flags && material->RS_isBlendedAlphaTested()) {
        setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevRegisterAlpha(GX_TEVREG2, lowest_alpha);
        RS_constantColorSetBlue(3, lowest_alpha);
    }
    for (unsigned int i = 0; i < MATERIAL_USE_COUNT; i++) {
        TextureProjection *projection = &texture_projections->items[i];

        if (!projection->RS_isOn())
            RS_textureProjectionSetFromMaterial(projection, material, i);
    }

    MaterialSetup setup;
    setup.counters = &state->counters;
    setup.lights = lights;
    setup.shade = shade;
    setup.flags = setup_flags;
    setup.alpha_scale = alpha_scale;
    setup.alpha_bias = alpha_bias;
    setup.draw_flags = draw_flags;
    if (is_unlit)
        setup.color_scale = SCALE_BY_1;
    else
        setup.color_scale = RS_getColorScale(current_light_set);
    setup.has_light_map = has_light_map;
    if (is_unlit)
        setup.unlit_alpha = 0;
    else
        setup.unlit_alpha = (u8)(unlit_part * 255.0f);
    setup.alpha_input = has_vertex_alpha ? GX_CA_RASA : GX_CA_TEXA;
    setup.has_vertex_light = has_vertex_light;
    setup.has_haze = has_haze;
    setup.color_channel = has_haze ? CHANNEL_BOTH_1 : CHANNEL_BOTH_0;
    material_stage_functions[kind](material, &setup);

    if (material->RS_isBlendedAlphaTested() && !setup_flags)
        RS_materialSetAlphaTest(material, kind, counters, has_vertex_alpha);
    if (material->flags & MATERIAL_FULL_ALPHA)
        RS_materialSetFullAlpha(counters, setup_flags);
    if (has_tint)
        RS_materialAddTintStage(counters);
    if (RS_bloomHasTargetComputer() && setup_flags)
        RS_bloomAddStages(counters, setup_flags, (material->flags & MATERIAL_FULL_ALPHA) != 0);
    if (fog)
        RS_volumetricFogAddStages(fog, counters);
    if (picture)
        RS_modelReflectionAddWaterlineStage(picture, counters);
    if (render_state->picture_matrix)
        RS_materialAddPictureStage(counters, render_state->picture_matrix, render_state->picture_index);
    if (fog_layers)
        RS_layeredFogAddStages(counters, fog_layers, blending == BLENDING_ADD);
    if (has_haze)
        RS_scatteringAddStages(counters, material->flags & MATERIAL_WEAK_HAZE ? 190 : 255, 0);
    if (material->RS_isDithered())
        RS_ditherAddStage(counters);
    RS_stageCountersApply(counters);

    if (material->flags & MATERIAL_ALPHA_TESTED || picture) {
        int reference = 0;

        if (!material->RS_isBlendedAlphaTested())
            reference = lowest_alpha;
        else if (material->flags & MATERIAL_LEAVES_OUT_ZERO)
            reference = 1;
        if (reference) {
            GXSetAlphaCompare(PASSES_IF_GREATER_OR_EQUAL, reference, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
            GXSetZCompLoc(0);
            has_alpha_test = 1;
        }
    }
    if (RS_isViewDrawn()) {
        Viewport *viewport = current_view->viewport;
        bool writes_alpha = true;

        if (!(setup_flags & (GLOW_ILLUM | GLOW_PHONG | GLOW_TARGET_COMPUTER)))
            writes_alpha = has_fixed_alpha;

        RS_viewportSetWritesAlpha(viewport, writes_alpha);
        if (has_fixed_alpha)
            RS_viewportSetFixedAlpha(viewport, 1, glow_alpha << 5);
        if (writes_alpha)
            state->viewport = viewport;
        else
            state->viewport = 0;
    }

    state->has_vertex_color = has_vertex_color;
    state->has_vertex_alpha = has_vertex_alpha;
    state->shade = shade;
    state->used_picture = picture;
    state->fog_layers = fog_layers;
    state->setup_flags = setup_flags;
    state->alpha_scale = alpha_scale;
    state->alpha_bias = alpha_bias;
    state->draw_flags = draw_flags;
    state->unlit_part = unlit_part;
    state->has_tint = has_tint;
    state->material = material;
    state->light_numbers = light_numbers;
    state->used_picture_matrix = render_state->picture_matrix;
    state->glow_alpha = glow_alpha;
    return material->bump_scale * shading_state->bump_scale;
}

// The first stages of most materials: the light. The picture of the light set gives it, and then come the shadow and the lights that shine on it.
// Returns the color input for the stage behind them.
int RS_materialAddLightStages(MaterialSetup *setup, Material *material)
{
    int stage;

    if (setup->has_light_map) {
        stage = setup->counters->tev_stage;
        int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_1);
        int texture_map = setup->counters->texture_map;

        RS_lightSetLoadMap(material, texture_map);
        fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
        setTevColor(stage, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, setup->has_vertex_light ? GX_CC_ZERO : GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);
    }
    if (setup->shade)
        RS_modelShadeAddStages(setup->shade, setup->counters, RS_previousColor(setup->counters->tev_stage));
    if (setup->lights)
        RS_lightListAddStages(setup->lights, setup, setup->draw_flags, RS_previousColor(setup->counters->tev_stage));
    if (setup->unlit_alpha)
        RS_materialAddUnlitStages(setup, material);
    if (setup->has_vertex_light) {
        stage = setup->counters->tev_stage;

        RS_setVertexLightStage(stage);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
    if (material->flags & MATERIAL_HAS_FACING_STAGE)
        RS_materialAddFacingStage(setup->counters, material, 0, RS_previousColor(setup->counters->tev_stage));
    return RS_previousColor(setup->counters->tev_stage);
}

extern "C" {

// Sets up the stages for a material without a texture: the light times its color.
void RS_materialStagesPlain(Material *material, MaterialSetup *setup)
{
    int light = RS_materialAddLightStages(setup, material);
    int stage = setup->counters->tev_stage;

    RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, setup->color_channel);
    setTevColor(stage, GX_CC_ZERO, light, GX_CC_C1, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
        setTevAlpha(stage, GX_CA_ZERO, setup->alpha_input == GX_CA_TEXA ? GX_CA_A1 : GX_CA_RASA, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    }
    if (setup->color_channel == CHANNEL_BOTH_1 && setup->flags == 0 && setup->alpha_input == GX_CA_RASA) {
        stage = setup->counters->tev_stage;
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
        RS_setVertexAlphaStage(stage);
    }
    setTevRegister(GX_TEVREG1, material->color);
}

// Sets up the stages for a material with one texture: the light times its color. The texture can also be a movie, and the alpha can have one of its own.
void RS_materialStagesTexture(Material *material, MaterialSetup *setup)
{
    int light = RS_materialAddLightStages(setup, material);
    int has_texture = material->textures.uses[MATERIAL_USE_COLOR].texture != -1;
    int has_no_color = !has_texture;
    int has_alpha_texture = RS_materialHasAlphaTexture(material);
    int is_movie = (material->flags & MATERIAL_MOVIE) != 0;
    int is_black = (material->flags & MATERIAL_BLACK) != 0;

    if (is_movie) {
        RS_movieShadersAddMovieLookup(setup->counters, material, 0);
        has_texture = 0;
    }

    int stage = setup->counters->tev_stage;
    int texture_coord = RS_textureProjectionAddCoord(&texture_projections->items[MATERIAL_USE_COLOR], setup->counters);
    int texture_map;

    RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    if (has_texture) {
        texture_map = setup->counters->texture_map;
        RS_stageCountersAdd(setup->counters, 0, 0, 1, 0);
        RS_loadColorTexture(material, texture_map);
    } else {
        texture_map = GX_TEXMAP_NULL;
    }
    fn_7F63B978(stage, texture_coord, texture_map, setup->color_channel);

    int color;

    if (is_black)
        color = GX_CC_ZERO;
    else if (is_movie)
        color = GX_CC_CPREV;
    else
        color = has_no_color ? GX_CC_ONE : GX_CC_TEXC;
    setTevColor(stage, GX_CC_ZERO, color, light, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
        if (!has_texture && setup->alpha_input == GX_CA_TEXA)
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
        else
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_KONST, setup->alpha_input, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    }
    if (setup->color_channel == CHANNEL_BOTH_1 && setup->flags == 0 && setup->alpha_input == GX_CA_RASA) {
        stage = setup->counters->tev_stage;
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
        RS_setVertexAlphaStage(stage);
    }
    // The alpha of its own texture. If something has an alpha already (RenderState::added_alpha), that is where the texture has none.
    if (has_alpha_texture) {
        stage = setup->counters->tev_stage;
        texture_map = setup->counters->texture_map;
        texture_coord = RS_textureProjectionAddCoord(&texture_projections->items[MATERIAL_USE_ALPHA], setup->counters);

        u8 alpha = render_state->added_alpha;
        bool uses_green = material->textures.uses[MATERIAL_USE_ALPHA].flags & 1;

        fn_7F63A210(&material->textures.list[material->textures.uses[MATERIAL_USE_ALPHA].texture].texture, texture_map);
        fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
        RS_keepColor(stage);
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
        setTevAlphaSwap(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, alpha ? GX_CA_A0 : GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV,
            uses_green ? GX_TEV_SWAP1 : GX_TEV_SWAP0);
        if (alpha)
            setTevRegisterAlpha(GX_TEVREG0, alpha);
        RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);
    }
}

// Sets up the stages for a material with a texture that lights up by itself: the lower its alpha, or that of another texture, the more.
void RS_materialStagesGlow(Material *material, MaterialSetup *setup)
{
    int light = RS_materialAddLightStages(setup, material);
    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int texture_coord = RS_textureProjectionAddCoord(&texture_projections->items[MATERIAL_USE_COLOR], setup->counters);
    int texture_map = setup->counters->texture_map;
    int glow_map;

    RS_stageCountersAdd(setup->counters, 2, 0, 1, 0);
    RS_loadColorTexture(material, texture_map);
    if (RS_isOtherTexture(material->textures.uses[MATERIAL_USE_GLOW].texture, material)) {
        glow_map = setup->counters->texture_map;
        RS_stageCountersAdd(setup->counters, 0, 0, 1, 0);
        fn_7F63A210(&material->textures.list[material->textures.uses[MATERIAL_USE_GLOW].texture].texture, glow_map);
    } else {
        glow_map = texture_map;
    }

    fn_7F63B978(stage, texture_coord, glow_map, setup->color_channel);
    fn_7F63B978(stage_2, texture_coord, texture_map, CHANNEL_BOTH_0);
    fn_7F63B728(stage, COLOR_CONSTANT_K1_A);
    setTevColor(stage, GX_CC_KONST, GX_CC_ZERO, GX_CC_TEXA, light, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K1_A);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage_2, ALPHA_CONSTANT_K0_A);
        if (setup->alpha_input == GX_CA_RASA)
            setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_KONST, GX_CA_RASA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        else
            setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, setup->flags & GLOW_ILLUM ? GX_CA_APREV : GX_CA_ZERO, setup->alpha_bias, 0, 1,
                    setup->alpha_scale, GX_TEVPREV);
    }
}

// Sets up the stages for a material that mixes two textures with the green of the constant color 3.
void RS_materialStagesTwoTextures(Material *material, MaterialSetup *setup)
{
    int light = RS_materialAddLightStages(setup, material);
    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;
    int texture_map_2 = texture_map + 1;

    RS_stageCountersAdd(setup->counters, 3, 0, 2, 0);
    RS_loadColorTexture(material, texture_map);
    fn_7F63A210(&material->textures.list[1].texture, texture_map_2);
    if (material->textures.list[1].format == GX_TF_C8)
        fn_7F63A29C(&material->textures.list[1].palette, 0);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(stage_2, texture_coord, texture_map_2, CHANNEL_NONE);
    fn_7F63B978(stage_3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, setup->color_channel);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVREG0);
    fn_7F63B728(stage_2, COLOR_CONSTANT_K3_G);
    setTevColor(stage_2, GX_CC_C0, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG0);
    setTevColor(stage_3, GX_CC_ZERO, GX_CC_C0, light, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);

    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVPREV);
    RS_setConstantAlpha(stage_2, ALPHA_CONSTANT_K3_G);
    setTevAlpha(stage_2, GX_CA_APREV, GX_CA_TEXA, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG0);
    RS_setConstantAlpha(stage_3, ALPHA_CONSTANT_K0_A);
    setTevAlpha(stage_3, GX_CA_ZERO, setup->alpha_input == GX_CA_TEXA ? GX_CA_A0 : GX_CA_RASA, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    if (setup->alpha_input == GX_CA_RASA && setup->color_channel == CHANNEL_BOTH_1) {
        stage = setup->counters->tev_stage;
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
        RS_setVertexAlphaStage(stage);
    }
}

// The first stages of the materials that shine, as RS_materialAddLightStages, but it also sets up the shine.
int RS_materialAddShineStages(MaterialSetup *setup, Material *material)
{
    int stage;

    if (setup->has_light_map) {
        stage = setup->counters->tev_stage;
        int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_1);
        int texture_map = setup->counters->texture_map;
        int color;

        if (setup->counters->channel_use == 1 || setup->counters->channel_use == 3)
            color = setup->color_channel;
        else
            color = CHANNEL_BOTH_1;
        RS_lightSetLoadMap(material, texture_map);
        fn_7F63B978(stage, texture_coord, texture_map, color);
        setTevColor(stage, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, setup->has_vertex_light ? GX_CC_ZERO : GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);
    }
    if (setup->shade)
        RS_modelShadeAddStages(setup->shade, setup->counters, RS_previousColor(setup->counters->tev_stage));
    if (setup->lights)
        RS_lightListAddStages(setup->lights, setup, setup->draw_flags, RS_previousColor(setup->counters->tev_stage));
    RS_materialLoadShineColor(material, GX_TEVREG0);
    RS_materialLoadShineMatrix(0, material->shine_size, -1.0f);
    if (setup->unlit_alpha)
        RS_materialAddUnlitStages(setup, material);
    if (setup->has_vertex_light) {
        stage = setup->counters->tev_stage;

        RS_setVertexLightStage(stage);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
    return RS_previousColor(setup->counters->tev_stage);
}

// Sets up the stages for a material that shines and has no texture: the light times its color, and then the bright spot is added.
void RS_materialStagesPlainShine(Material *material, MaterialSetup *setup)
{
    int light = RS_materialAddShineStages(setup, material);
    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0);
    int shine_map = setup->counters->texture_map;

    RS_stageCountersAdd(setup->counters, 3, 0, 1, 0);
    RS_loadShineTexture(material, shine_map);

    fn_7F63B978(stage, shine_coord, shine_map, CHANNEL_NONE);
    fn_7F63B978(stage_2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, setup->color_channel);
    fn_7F63B978(stage_3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, setup->color_channel);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    setTevColor(stage_2, GX_CC_ZERO, light, GX_CC_C2, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVREG2);
    setTevColor(stage_3, GX_CC_ZERO, light, GX_CC_C1, GX_CC_C2, 0, 0, 1, 0, GX_TEVPREV);

    RS_constantColorSetAlpha(0, render_state->tint.a);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVREG2);
    setTevAlpha(stage_2, GX_CA_A2, GX_CA_ZERO, GX_CA_ZERO, setup->alpha_input == GX_CA_TEXA ? GX_CA_A1 : GX_CA_RASA, 0, 0, 1, 0, GX_TEVPREV);
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage_3, ALPHA_CONSTANT_K0_A);
        setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_APREV, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        RS_materialSetShineAlpha(stage_3, material);
        setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_KONST, setup->flags & GLOW_PHONG ? GX_CA_A1 : GX_CA_ZERO, GX_CA_ZERO, setup->alpha_bias, 0, 1,
                    setup->alpha_scale, GX_TEVPREV);
    }
    GXSetTevColor(GX_TEVREG1, material->color);
}

// Sets up the stages for a material that shines and has a texture.
void RS_materialStagesShine(Material *material, MaterialSetup *setup)
{
    int light = RS_materialAddShineStages(setup, material);
    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0);
    int texture_map = setup->counters->texture_map;
    int shine_map = texture_map + 1;

    RS_stageCountersAdd(setup->counters, 3, 0, 2, 0);
    RS_loadColorTexture(material, texture_map);
    RS_loadShineTexture(material, shine_map);

    fn_7F63B978(stage, texture_coord, texture_map, setup->color_channel);
    fn_7F63B978(stage_2, shine_coord, shine_map, CHANNEL_BOTH_0);
    fn_7F63B978(stage_3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, setup->color_channel);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, light, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVREG1);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    setTevColor(stage_3, GX_CC_ZERO, GX_CC_C2, light, GX_CC_C1, 0, 0, 1, 0, GX_TEVPREV);

    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVPREV);
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage_2, ALPHA_CONSTANT_K0_A);
        setTevAlpha(stage_2, GX_CA_ZERO, setup->alpha_input == GX_CA_TEXA ? GX_CA_APREV : GX_CA_RASA, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0,
                    GX_TEVPREV);
    } else {
        setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, setup->flags & GLOW_PHONG ? GX_CA_TEXA : GX_CA_ZERO, setup->alpha_bias, 0, 1,
                    setup->alpha_scale, GX_TEVPREV);
    }
    RS_keepAlpha(stage_3);
}

// Sets up the stages for a material whose texture also has how much it shines: not at all up to a quarter of its green, fully from a half on.
void RS_materialStagesShineMap(Material *material, MaterialSetup *setup)
{
    int light = RS_materialAddShineStages(setup, material);
    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0);
    int texture_map = setup->counters->texture_map;
    int shine_map = texture_map + 1;

    RS_stageCountersAdd(setup->counters, 3, 0, 2, 0);
    RS_loadColorTexture(material, texture_map);
    RS_loadShineTexture(material, shine_map);

    fn_7F63B978(stage, texture_coord, texture_map, setup->color_channel);
    fn_7F63B978(stage_2, shine_coord, shine_map, setup->color_channel);
    fn_7F63B978(stage_3, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, light, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVREG1);
    setTevColor(stage_2, GX_CC_ZERO, light, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_3, GX_CC_ZERO, GX_CC_CPREV, GX_CC_A1, GX_CC_C1, 0, 0, 1, 0, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVPREV, GX_TEV_SWAP1);
    setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    RS_setShineAlpha(material, setup, stage_3);
}

// Sets up the stages for a material that shines and has a texture that lights up by itself: the lower its alpha, the more.
void RS_materialStagesShineGlow(Material *material, MaterialSetup *setup)
{
    int light = RS_materialAddShineStages(setup, material);
    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int stage_4 = stage + 3;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0);
    int texture_map = setup->counters->texture_map;
    int shine_map = texture_map + 1;

    RS_stageCountersAdd(setup->counters, 4, 0, 2, 0);
    RS_loadColorTexture(material, texture_map);
    RS_loadShineTexture(material, shine_map);

    fn_7F63B978(stage, texture_coord, texture_map, setup->color_channel);
    fn_7F63B978(stage_2, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(stage_3, shine_coord, shine_map, CHANNEL_NONE);
    fn_7F63B978(stage_4, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    fn_7F63B728(stage, COLOR_CONSTANT_K1_A);
    setTevColor(stage, GX_CC_KONST, GX_CC_ZERO, GX_CC_TEXA, light, 0, 0, 1, 0, GX_TEVREG1);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_C1, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVREG2);
    setTevColor(stage_3, GX_CC_ZERO, GX_CC_C0, GX_CC_C1, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_4, GX_CC_ZERO, GX_CC_CPREV, GX_CC_A1, GX_CC_C2, 0, 0, 1, 0, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K1_A);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_keepAlpha(stage_2);
    setTevAlpha(stage_3, GX_CA_TEXA, GX_CA_ZERO, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage_4, ALPHA_CONSTANT_K0_A);
        if (setup->alpha_input == GX_CA_TEXA)
            setTevAlpha(stage_4, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
        else
            setTevAlpha(stage_4, GX_CA_ZERO, setup->alpha_input, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        RS_materialSetShineAlpha(stage_4, material);
        setTevAlpha(stage_4, GX_CA_ZERO, GX_CA_KONST, setup->flags & GLOW_PHONG ? GX_CA_A1 : GX_CA_ZERO,
                    setup->flags & GLOW_ILLUM ? GX_CA_APREV : GX_CA_ZERO, setup->alpha_bias, 0, 1, setup->alpha_scale, GX_TEVPREV);
    }
}

// Sets up the stages for a material as in RS_materialStagesShineGlow, but the green of its texture is how much it shines, as in RS_materialStagesShineMap. The more it
// lights up by itself, the less it shines.
void RS_materialStagesShineMapGlow(Material *material, MaterialSetup *setup)
{
    int light = RS_materialAddShineStages(setup, material);
    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int stage_4 = stage + 3;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0);
    int texture_map = setup->counters->texture_map;
    int shine_map = texture_map + 1;

    RS_stageCountersAdd(setup->counters, 4, 0, 2, 0);
    RS_loadColorTexture(material, texture_map);
    RS_loadShineTexture(material, shine_map);

    fn_7F63B978(stage, texture_coord, texture_map, setup->color_channel);
    fn_7F63B978(stage_2, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(stage_3, shine_coord, shine_map, CHANNEL_NONE);
    fn_7F63B978(stage_4, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    fn_7F63B728(stage, COLOR_CONSTANT_K1_A);
    setTevColor(stage, GX_CC_KONST, GX_CC_ZERO, GX_CC_TEXA, light, 0, 0, 1, 0, GX_TEVREG1);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_C1, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVREG2);
    setTevColor(stage_3, GX_CC_ZERO, GX_CC_C0, GX_CC_C1, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_4, GX_CC_ZERO, GX_CC_CPREV, GX_CC_A1, GX_CC_C2, 0, 0, 1, 0, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K1_A);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    RS_setConstantAlpha(stage_2, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(stage_2, GX_CA_TEXA, GX_CA_ZERO, GX_CA_A2, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVPREV, GX_TEV_SWAP1);
    setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    RS_setShineGlowAlpha(material, setup, stage_4);
}

// The first stages of the materials that reflect what is around: as RS_materialAddShineStages, but the round picture of what is around is mixed with the light, as much
// as the material shines.
void RS_materialAddReflectStages(MaterialSetup *setup, Material *material)
{
    if (setup->has_light_map) {
        int stage = setup->counters->tev_stage;
        int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_1);
        int texture_map = setup->counters->texture_map;
        RS_lightSetLoadMap(material, texture_map);
        fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
        setTevColor(stage, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);
    }
    if (setup->shade)
        RS_modelShadeAddStages(setup->shade, setup->counters, setup->has_light_map ? GX_CC_CPREV : GX_CC_RASC);

    int texture_map = setup->counters->texture_map;
    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_1);
    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);
    fn_7F63A210(RS_getEnvironmentTexture(), texture_map);

    int added = reflect_added_inputs[setup->counters->light_kinds];

    fn_7F63B978(stage, texture_coord, texture_map, added == GX_CC_RASC ? CHANNEL_BOTH_1 : setup->color_channel);
    if (added == GX_CC_KONST)
        fn_7F63B728(stage, COLOR_CONSTANT_K1);
    setTevColor(stage, setup->has_light_map || setup->shade ? GX_CC_CPREV : GX_CC_RASC, GX_CC_TEXC, GX_CC_A0,
                setup->has_vertex_light ? GX_CC_ZERO : added, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlphaSwap(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO, 0, 0, 1, 3, GX_TEVREG2, GX_TEV_SWAP1);
    if (setup->lights)
        RS_lightListAddStages(setup->lights, setup, setup->draw_flags, GX_CC_CPREV);
    if (setup->counters->light_kinds == COUNTERS_REFLECTION) {
        stage = setup->counters->tev_stage;
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_1);
        setTevColor(stage, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);
        RS_keepAlpha(stage);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
    if (setup->unlit_alpha)
        RS_materialAddUnlitStages(setup, material);
    if (setup->has_vertex_light) {
        stage = setup->counters->tev_stage;
        RS_setVertexLightStage(stage);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
    RS_materialLoadShineColor(material, GX_TEVREG0);
    RS_materialLoadShineMatrix(0, material->shine_size, -1.0f);
}

// Sets up the stages for a material without a texture that reflects what is around.
void RS_materialStagesPlainReflect(Material *material, MaterialSetup *setup)
{
    RS_materialAddReflectStages(setup, material);

    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int stage_4 = stage + 3;
    int shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0);
    int shine_map = setup->counters->texture_map;

    RS_stageCountersAdd(setup->counters, 4, 0, 1, 0);
    RS_loadShineTexture(material, shine_map);

    fn_7F63B978(stage, shine_coord, shine_map, CHANNEL_NONE);
    fn_7F63B978(stage_2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    fn_7F63B978(stage_3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    fn_7F63B978(stage_4, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_TEXA, GX_CC_ZERO, GX_CC_ZERO, GX_CC_A2, 0, 0, 1, 0, GX_TEVREG2);
    RS_keepColor(stage_2);
    setTevColor(stage_3, GX_CC_ZERO, GX_CC_C1, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(stage_4, GX_CC_ZERO, GX_CC_C2, GX_CC_C0, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);

    RS_constantColorSetAlpha(0, render_state->tint.a);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_2, GX_CA_A2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, 0, 0, 1, 0, GX_TEVREG2);
    setTevAlpha(stage_3, GX_CA_A2, GX_CA_ZERO, GX_CA_ZERO, setup->alpha_input == GX_CA_TEXA ? GX_CA_A1 : GX_CA_RASA, 0, 0, 1, 0, GX_TEVREG2);
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage_4, ALPHA_CONSTANT_K0_A);
        setTevAlpha(stage_4, GX_CA_ZERO, GX_CA_A2, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        RS_materialSetShineAlpha(stage_4, material);
        setTevAlpha(stage_4, GX_CA_ZERO, GX_CA_KONST, setup->flags & GLOW_PHONG ? GX_CA_APREV : GX_CA_ZERO, GX_CA_ZERO, setup->alpha_bias, 0,
                    1, setup->alpha_scale, GX_TEVPREV);
    }
    GXSetTevColor(GX_TEVREG1, material->color);
}

// Sets up the stages for a material with a texture that reflects what is around. A movie can take the place of the texture.
void RS_materialStagesReflect(Material *material, MaterialSetup *setup)
{
    int has_movie = (material->flags & MATERIAL_MOVIE) != 0;

    RS_materialAddReflectStages(setup, material);

    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0);
    int texture_map = setup->counters->texture_map;
    int shine_map = texture_map + 1;
    int stage;

    RS_stageCountersAdd(setup->counters, 0, 0, 2, 0);
    if (has_movie) {
        RS_movieShadersAddMovieLookup(setup->counters, material, 1);
        stage = setup->counters->tev_stage;
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
        fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
        setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C1, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG1);
        RS_keepAlpha(stage);
    }
    stage = setup->counters->tev_stage;
    RS_stageCountersAdd(setup->counters, 3, 0, 0, 0);

    int stage_2 = stage + 1;
    int stage_3 = stage + 2;

    RS_loadColorTexture(material, texture_map);
    RS_loadShineTexture(material, shine_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    fn_7F63B978(stage_2, shine_coord, shine_map, CHANNEL_NONE);
    fn_7F63B978(stage_3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, has_movie ? GX_CC_C1 : GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVREG1);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_TEXA, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_3, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C0, GX_CC_C1, 0, 0, 1, 0, GX_TEVPREV);

    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, setup->alpha_input, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVREG1);
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage_3, ALPHA_CONSTANT_K0_A);
        setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_APREV, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        RS_materialSetShineAlpha(stage_3, material);
        setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_KONST, setup->flags & GLOW_PHONG ? GX_CA_A1 : GX_CA_ZERO, GX_CA_ZERO, setup->alpha_bias, 0, 1,
                    setup->alpha_scale, GX_TEVPREV);
    }
}

// Sets up the stages for a material that reflects what is around, with a texture whose green is how much it shines, as in RS_materialStagesShineMap.
void RS_materialStagesReflectShineMap(Material *material, MaterialSetup *setup)
{
    RS_materialAddReflectStages(setup, material);

    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0);
    int texture_map = setup->counters->texture_map;
    int shine_map = texture_map + 1;

    RS_stageCountersAdd(setup->counters, 3, 0, 2, 0);
    RS_loadColorTexture(material, texture_map);
    RS_loadShineTexture(material, shine_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(stage_2, shine_coord, shine_map, CHANNEL_NONE);
    fn_7F63B978(stage_3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVREG1);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_C0, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_3, GX_CC_ZERO, GX_CC_CPREV, GX_CC_A1, GX_CC_C1, 0, 0, 1, 0, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVPREV, GX_TEV_SWAP1);
    setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    RS_setShineAlpha(material, setup, stage_3);
}

// Sets up the stages for a material that reflects what is around, with a texture that lights up by itself: the lower its alpha, the
// more.
void RS_materialStagesReflectGlow(Material *material, MaterialSetup *setup)
{
    RS_materialAddReflectStages(setup, material);

    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int stage_4 = stage + 3;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0);
    int texture_map = setup->counters->texture_map;
    int shine_map = texture_map + 1;

    RS_stageCountersAdd(setup->counters, 4, 0, 2, 0);
    RS_loadColorTexture(material, texture_map);
    RS_loadShineTexture(material, shine_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(stage_2, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(stage_3, shine_coord, shine_map, CHANNEL_NONE);
    fn_7F63B978(stage_4, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    fn_7F63B728(stage, COLOR_CONSTANT_K1_A);
    setTevColor(stage, GX_CC_KONST, GX_CC_ZERO, GX_CC_TEXA, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVREG1);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C1, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(stage_3, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    setTevColor(stage_4, GX_CC_ZERO, GX_CC_C1, GX_CC_C2, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K1_A);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA, 0, 0, 1, 0, GX_TEVREG1);
    RS_setShineGlowAlpha(material, setup, stage_4);
}

// Sets up the stages for a material as in RS_materialStagesReflectGlow, but the green of its texture is how much it shines, as in RS_materialStagesShineMap. The more it
// lights up by itself, the less it shines.
void RS_materialStagesReflectShineMapGlow(Material *material, MaterialSetup *setup)
{
    RS_materialAddReflectStages(setup, material);

    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int stage_4 = stage + 3;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0);
    int texture_map = setup->counters->texture_map;
    int shine_map = texture_map + 1;

    RS_stageCountersAdd(setup->counters, 4, 0, 2, 0);
    RS_loadColorTexture(material, texture_map);
    RS_loadShineTexture(material, shine_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(stage_2, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(stage_3, shine_coord, shine_map, CHANNEL_NONE);
    fn_7F63B978(stage_4, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    fn_7F63B728(stage, COLOR_CONSTANT_K1_A);
    setTevColor(stage, GX_CC_KONST, GX_CC_ZERO, GX_CC_TEXA, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVREG1);
    setTevColor(stage_3, GX_CC_ZERO, GX_CC_C0, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_4, GX_CC_ZERO, GX_CC_A1, GX_CC_CPREV, GX_CC_C1, 0, 0, 1, 0, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K1_A);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    RS_setConstantAlpha(stage_2, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(stage_2, GX_CA_TEXA, GX_CA_ZERO, GX_CA_A2, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVPREV, GX_TEV_SWAP1);
    setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    RS_setShineGlowAlpha(material, setup, stage_4);
}

// The first stages of the materials with a bump map: as RS_materialAddLightStages, but the light is also changed by how much brighter the bump map is a little further
// towards the light.
void RS_materialAddBumpsStages(MaterialSetup *setup, Material *material, int loads_color, int *coord, int *map)
{
    int light;

    if (setup->has_light_map) {
        int stage = setup->counters->tev_stage;
        int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_1);
        int texture_map = setup->counters->texture_map;
        RS_lightSetLoadMap(material, texture_map);
        fn_7F63B978(stage, texture_coord, texture_map, setup->color_channel);
        setTevColor(stage, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, setup->has_vertex_light ? GX_CC_ZERO : GX_CC_RASC, 0, 0, 1, 0, GX_TEVREG2);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);
        light = GX_CC_C2;
    } else {
        light = GX_CC_RASC;
    }
    if (light == GX_CC_RASC && setup->color_channel == CHANNEL_BOTH_1 && setup->counters->channel_setup == 4)
        light = GX_CC_RASA;

    int bumps_in = (material->flags & MATERIAL_BUMPS_IN) != 0;

    int stage = setup->counters->tev_stage;
    int texture_map = setup->counters->texture_map;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);

    int stage_2 = stage + 1;
    int bump_coord = RS_stageCountersReserveBumpCoord(setup->counters, main_light_number + 2, texture_coord + 12, bumps_in ? stage : stage_2,
                                                      texture_map, setup->color_channel);
    int coord_1 = bumps_in ? bump_coord : texture_coord;
    int coord_2 = bumps_in ? texture_coord : bump_coord;

    if (loads_color)
        RS_loadColorTexture(material, texture_map);
    else
        RS_loadBumpTexture(material, texture_map);

    fn_7F63B978(stage, coord_1, texture_map, setup->color_channel);
    fn_7F63B978(stage_2, coord_2, texture_map, setup->color_channel);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXA, light, light, 0, 0, 0, 0, GX_TEVPREV);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_TEXA, light, GX_CC_CPREV, BIAS_NONE, GX_TEV_SUB, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_stageCountersAdd(setup->counters, 2, 0, 1, 0);

    if (setup->shade)
        RS_modelShadeAddStages(setup->shade, setup->counters, GX_CC_CPREV);
    if (setup->lights)
        RS_lightListAddStages(setup->lights, setup, setup->draw_flags, GX_CC_CPREV);
    if (setup->unlit_alpha)
        RS_materialAddUnlitStages(setup, material);
    if (setup->has_vertex_light) {
        stage = setup->counters->tev_stage;
        RS_setVertexLightStage(stage);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
    if (coord)
        *coord = texture_coord;
    if (map)
        *map = texture_map;
}

// Sets up the stages for a material with a bump map and a texture. Another texture can have the alpha.
void RS_materialStagesBumps(Material *material, MaterialSetup *setup)
{
    RS_materialAddBumpsStages(setup, material, 0, 0, 0);

    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);

    int has_alpha_texture = RS_materialHasAlphaTexture(material);

    RS_loadColorTexture(material, texture_map);
    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    RS_setPlainAlpha(setup, stage);
    if (has_alpha_texture) {
        int is_in_color = material->textures.uses[MATERIAL_USE_ALPHA].flags & 1;

        stage = setup->counters->tev_stage;
        texture_map = setup->counters->texture_map;
        fn_7F63A210(&material->textures.list[material->textures.uses[MATERIAL_USE_ALPHA].texture].texture, texture_map);
        texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
        fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
        RS_keepColor(stage);
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);

        int swap = GX_TEV_SWAP0;

        if (is_in_color)
            swap = GX_TEV_SWAP1;
        setTevAlphaSwap(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV, swap);
        RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);
    }
}

// Sets up the stages for a material with a bump map and a texture that lights up by itself: the lower its alpha, or that of another texture, the more.
void RS_materialStagesBumpsGlow(Material *material, MaterialSetup *setup)
{
    RS_materialAddBumpsStages(setup, material, 0, 0, 0);

    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int glow_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;
    int glow_map;

    RS_stageCountersAdd(setup->counters, 2, 0, 1, 0);
    RS_loadColorTexture(material, texture_map);
    int glow_texture = material->textures.uses[MATERIAL_USE_GLOW].texture;

    if (RS_isOtherTexture(glow_texture, material)) {
        glow_map = setup->counters->texture_map;
        fn_7F63A210(&material->textures.list[glow_texture].texture, glow_map);
        RS_stageCountersAdd(setup->counters, 0, 0, 1, 0);
    } else {
        glow_map = texture_map;
    }

    fn_7F63B978(stage, glow_coord, glow_map, CHANNEL_NONE);
    fn_7F63B978(stage_2, texture_coord, texture_map, CHANNEL_BOTH_0);
    fn_7F63B728(stage, COLOR_CONSTANT_K1_A);
    setTevColor(stage, GX_CC_KONST, GX_CC_ZERO, GX_CC_TEXA, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K1_A);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage_2, ALPHA_CONSTANT_K0_A);
        if (setup->alpha_input == GX_CA_TEXA)
            setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
        else
            setTevAlpha(stage_2, GX_CA_ZERO, setup->alpha_input, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, setup->flags & GLOW_ILLUM ? GX_CA_APREV : GX_CA_ZERO, setup->alpha_bias, 0, 1,
                    setup->alpha_scale, GX_TEVPREV);
    }
}

// Sets up the stages for a material with a texture that has a bump map in its alpha.
void RS_materialStagesBumpsInColor(Material *material, MaterialSetup *setup)
{
    int texture_coord;
    int texture_map;

    RS_materialAddBumpsStages(setup, material, 1, &texture_coord, &texture_map);

    int stage = setup->counters->tev_stage;

    RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
        if (setup->alpha_input == GX_CA_TEXA)
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
        else
            setTevAlpha(stage, GX_CA_ZERO, setup->alpha_input, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    }
}

// Sets up the stages for a material that shines, with a texture that has a bump map in its alpha. Its green is how much it shines, as in
// RS_materialStagesShineMap.
void RS_materialStagesBumpsInColorShineMap(Material *material, MaterialSetup *setup)
{
    int texture_coord;
    int texture_map;

    RS_materialAddBumpsStages(setup, material, 1, &texture_coord, &texture_map);

    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0);
    int shine_map = setup->counters->texture_map;

    RS_stageCountersAdd(setup->counters, 3, 0, 1, 0);
    RS_loadShineTexture(material, shine_map);
    RS_materialLoadShineMatrix(0, material->shine_size, -1.0f);
    RS_materialLoadShineColor(material, GX_TEVREG0);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(stage_2, shine_coord, shine_map, CHANNEL_NONE);
    fn_7F63B978(stage_3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVREG1);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_C0, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_3, GX_CC_ZERO, GX_CC_A1, GX_CC_CPREV, GX_CC_C1, 0, 0, 1, 0, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVPREV, GX_TEV_SWAP1);
    setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    if (setup->flags == 0) {
        RS_setConstantAlpha(stage_3, ALPHA_CONSTANT_K0_A);
        if (setup->alpha_input == GX_CA_TEXA)
            setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
        else
            setTevAlpha(stage_3, GX_CA_ZERO, setup->alpha_input, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        RS_materialSetShineAlpha(stage_3, material);
        setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_KONST, setup->flags & GLOW_PHONG ? GX_CA_A1 : GX_CA_ZERO, GX_CA_ZERO, setup->alpha_bias,
            0, 1, setup->alpha_scale, GX_TEVPREV);
    }
}

// The first stages of the bent materials. See tev.h.
void RS_materialAddLightBumpsStages(Material *material, MaterialSetup *setup, int texture_coord, int adds_glow)
{
    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int texture_coord_2 = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int coord_s = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_TANGENT, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_2);
    int coord_t = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_BINORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_2);
    int normal_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_1);
    int texture_map = setup->counters->texture_map;
    int indirect_stage = setup->counters->indirect_stage;
    int light_map = texture_map + 1;

    RS_loadBumpTexture(material, texture_map);
    RS_lightSetLoadMap(material, light_map);
    fn_7F63B978(stage, coord_s, light_map | GX_TEX_DISABLE, CHANNEL_NONE);
    fn_7F63B978(stage_2, coord_t, light_map | GX_TEX_DISABLE, CHANNEL_NONE);
    fn_7F63B978(stage_3, normal_coord, light_map, setup->color_channel);
    fn_7F63B17C(indirect_stage, texture_coord_2, texture_map);
    RS_bendStage(stage, indirect_stage, GX_ITB_ST, INDIRECT_MATRIX_S1, GX_ITW_0, 0);
    RS_bendStage(stage_2, indirect_stage, GX_ITB_ST, INDIRECT_MATRIX_T1, GX_ITW_0, 1);
    RS_bendStage(stage_3, indirect_stage, GX_ITB_NONE, INDIRECT_MATRIX_OFF, GX_ITW_OFF, 1);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(stage_3, setup->has_vertex_light ? GX_CC_ZERO : GX_CC_RASC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_stageCountersAdd(setup->counters, 3, 0, 2, 1);

    if (setup->shade)
        RS_modelShadeAddStages(setup->shade, setup->counters, GX_CC_CPREV);
    if (setup->lights)
        RS_lightListAddStages(setup->lights, setup, setup->draw_flags, GX_CC_CPREV);
    if (setup->unlit_alpha)
        RS_materialAddUnlitStages(setup, material);
    if (setup->has_vertex_light) {
        // Adds the other light first, unless the lights have done it.
        if (setup->lights == 0) {
            stage = setup->counters->tev_stage;
            RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
            RS_setOtherLightStage(setup, stage);
        }
        stage = setup->counters->tev_stage;
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
        RS_setVertexLightStage(stage);
    }
    if (adds_glow) {
        stage = setup->counters->tev_stage;
        RS_setGlowStage(stage);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
}

// Sets up the stages for a bent material with a texture. After the stages of RS_materialAddLightBumpsStages, one more multiplies the light with the texture.
void RS_materialStagesLightBumps(Material *material, MaterialSetup *setup)
{
    RS_materialAddLightBumpsStages(material, setup, -1, 0);

    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;
    int stage = setup->counters->tev_stage;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);

    RS_setPlainAlpha(setup, stage);

    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);
}

// Sets up the stages for a bent material with a texture that lights up by itself: the lower its alpha, the more. A stage in front of those of
// RS_materialAddLightBumpsStages puts that into the alpha of register 2; the last one multiplies the light with the texture.
void RS_materialStagesLightBumpsGlow(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K1_A);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);

    RS_materialAddLightBumpsStages(material, setup, texture_coord, 1);

    stage = setup->counters->tev_stage;
    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);

    if (setup->flags == 0) {
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
        if (setup->alpha_input == GX_CA_TEXA)
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
        else
            setTevAlpha(stage, GX_CA_ZERO, setup->alpha_input, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, setup->flags & GLOW_ILLUM ? GX_CA_A2 : GX_CA_ZERO, setup->alpha_bias, 0, 1, setup->alpha_scale,
                    GX_TEVPREV);
    }

    RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
}

// The first stages of the bent materials that shine. See tev.h.
void RS_materialAddLightBumpsShineStages(Material *material, MaterialSetup *setup, int texture_coord, int adds_glow, int has_shine_alpha)
{
    if (setup->shade)
        RS_modelShadeAddStages(setup->shade, setup->counters, GX_CC_ONE);

    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int stage_4 = stage + 3;
    int texture_coord_2 = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int coord_s = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_TANGENT, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_2);
    int coord_t = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_BINORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_2);
    int normal_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_1);
    int shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_3);
    int texture_map = setup->counters->texture_map;
    int indirect_stage = setup->counters->indirect_stage;
    int light_map = texture_map + 1;
    int shine_map = texture_map + 2;

    RS_loadBumpTexture(material, texture_map);
    RS_lightSetLoadMap(material, light_map);
    RS_loadShineTexture(material, shine_map);

    int channel = setup->counters->channel_use == 1 || setup->counters->channel_use == 3 ? setup->color_channel : CHANNEL_BOTH_1;

    fn_7F63B978(stage, coord_s, light_map | GX_TEX_DISABLE, CHANNEL_NONE);
    fn_7F63B978(stage_2, coord_t, light_map | GX_TEX_DISABLE, CHANNEL_NONE);
    fn_7F63B978(stage_3, normal_coord, light_map, channel);
    fn_7F63B978(stage_4, shine_coord, shine_map, CHANNEL_NONE);
    fn_7F63B17C(indirect_stage, texture_coord_2, texture_map);
    RS_bendStage(stage, indirect_stage, GX_ITB_ST, INDIRECT_MATRIX_S1, GX_ITW_0, 0);
    RS_bendStage(stage_2, indirect_stage, GX_ITB_ST, INDIRECT_MATRIX_T1, GX_ITW_0, 1);
    RS_bendStage(stage_3, indirect_stage, GX_ITB_NONE, INDIRECT_MATRIX_OFF, GX_ITW_OFF, 1);
    RS_bendStage(stage_4, indirect_stage, GX_ITB_NONE, INDIRECT_MATRIX_OFF, GX_ITW_OFF, 1);
    RS_keepColor(stage);
    RS_keepColor(stage_2);
    setTevColor(stage_3, GX_CC_ZERO, setup->shade ? GX_CC_CPREV : GX_CC_ONE, GX_CC_TEXC, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);

    int added = setup->counters->channel_use == 4 ? GX_CC_KONST : GX_CC_ZERO;

    fn_7F63B728(stage_4, COLOR_CONSTANT_K1);
    setTevColor(stage_4, added, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_4, GX_CA_ZERO, has_shine_alpha ? GX_CA_A1 : GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    RS_stageCountersAdd(setup->counters, 4, 0, 3, 1);
    RS_materialLoadShineMatrix(1, material->shine_size, -1.0f);
    RS_materialLoadShineColor(material, GX_TEVREG0);

    if (setup->lights)
        RS_lightListAddStages(setup->lights, setup, setup->draw_flags, GX_CC_CPREV);
    if (setup->has_vertex_light) {
        // Adds the other light first, unless the lights have done it.
        if (setup->lights == 0) {
            stage = setup->counters->tev_stage;
            RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
            RS_setOtherLightStage(setup, stage);
        }
        stage = setup->counters->tev_stage;
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
        RS_setVertexLightStage(stage);
    }
    if (adds_glow) {
        stage = setup->counters->tev_stage;
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        setTevColor(stage, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_A2, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
    if (setup->unlit_alpha)
        RS_materialAddUnlitStages(setup, material);
    // The light without the shine times the color of that goes into register 1, for the function that called this.
    stage = setup->counters->tev_stage;
    fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    if (!adds_glow) {
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K3_B);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVREG2);
    } else {
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    }
    RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
}

// Sets up the stages for a bent material that shines and has a texture. After the stages of RS_materialAddLightBumpsShineStages, one multiplies the light
// with the texture, and one adds the shine from register 1.
void RS_materialStagesLightBumpsShine(Material *material, MaterialSetup *setup)
{
    RS_materialAddLightBumpsShineStages(material, setup, -1, 0, 0);

    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;
    int stage = setup->counters->tev_stage;
    int next_stage = stage + 1;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    fn_7F63B978(next_stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);

    RS_setShineAlpha(material, setup, stage);
    RS_keepAlpha(next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 1, 0);
}

// Sets up the stages for a bent material that shines and has a texture whose green is how much it shines. A stage in front of those of
// RS_materialAddLightBumpsShineStages works that out.
void RS_materialStagesLightBumpsShineMap(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_setConstantAlpha(stage, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVREG1, GX_TEV_SWAP1);
    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);

    RS_materialAddLightBumpsShineStages(material, setup, texture_coord, 0, 1);

    stage = setup->counters->tev_stage;
    int next_stage = stage + 1;

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);

    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_setShineAlpha(material, setup, next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 0, 0);
}

// Sets up the stages for a bent material that shines and has a texture that lights up by itself: the lower its alpha, the more. A stage in front of those of
// RS_materialAddLightBumpsShineStages puts that into the alpha of register 2.
void RS_materialStagesLightBumpsShineGlow(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B784(0, ALPHA_CONSTANT_K1_A);
    stage_has_constant_alpha[0] = 1;
    setTevAlpha(0, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);

    RS_materialAddLightBumpsShineStages(material, setup, texture_coord, 1, 0);

    stage = setup->counters->tev_stage;
    int next_stage = stage + 1;

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    RS_setShineGlowAlpha(material, setup, next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 0, 0);
}

// Sets up the stages for a bent material that shines and has a texture whose green is how much it shines, and which lights up by itself: the lower its
// alpha, the more. Two stages in front of those of RS_materialAddLightBumpsShineStages work both out.
void RS_materialStagesLightBumpsShineMapGlow(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int next_stage = stage + 1;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K1_A);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);

    RS_setConstantAlpha(next_stage, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(next_stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_A2, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVREG1, GX_TEV_SWAP1);

    RS_stageCountersAdd(setup->counters, 2, 0, 1, 0);
    RS_materialAddLightBumpsShineStages(material, setup, texture_coord, 1, 1);

    stage = setup->counters->tev_stage;
    next_stage = stage + 1;

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    RS_setShineGlowAlpha(material, setup, next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 0, 0);
}

// The first stages of the bent materials that shine and reflect what is around. See tev.h.
void RS_materialAddLightBumpsReflectStages(Material *material, MaterialSetup *setup, int texture_coord, int adds_glow, int has_shine_alpha)
{
    if (setup->shade)
        RS_modelShadeAddStages(setup->shade, setup->counters, GX_CC_ONE);

    int texture_coord_2;
    int coord_s;
    int coord_t;
    int normal_coord;
    int shine_coord;
    int added = bumps_reflect_added_inputs[setup->counters->light_kinds];
    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int stage_4 = stage + 3;
    int stage_5 = stage + 4;
    texture_coord_2 = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    coord_s = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_TANGENT, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_2);
    coord_t = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_BINORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_2);
    normal_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_1);
    shine_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_3);
    int texture_map = setup->counters->texture_map;
    int indirect_stage = setup->counters->indirect_stage;
    int light_map = texture_map + 1;
    int environment_map = texture_map + 2;
    int shine_map = texture_map + 3;

    RS_loadBumpTexture(material, texture_map);
    RS_lightSetLoadMap(material, light_map);
    fn_7F63A210(RS_getEnvironmentTexture(), environment_map);
    RS_loadShineTexture(material, shine_map);
    fn_7F63B978(stage, coord_s, light_map | GX_TEX_DISABLE, CHANNEL_NONE);
    fn_7F63B978(stage_2, coord_t, light_map | GX_TEX_DISABLE, CHANNEL_NONE);
    fn_7F63B978(stage_3, normal_coord, light_map, CHANNEL_NONE);
    fn_7F63B978(stage_4, normal_coord, environment_map, CHANNEL_BOTH_1);
    fn_7F63B978(stage_5, shine_coord, shine_map, CHANNEL_NONE);
    fn_7F63B17C(indirect_stage, texture_coord_2, texture_map);
    RS_bendStage(stage, indirect_stage, GX_ITB_ST, INDIRECT_MATRIX_S1, GX_ITW_0, 0);
    RS_bendStage(stage_2, indirect_stage, GX_ITB_ST, INDIRECT_MATRIX_T1, GX_ITW_0, 1);
    RS_bendStage(stage_3, indirect_stage, GX_ITB_NONE, INDIRECT_MATRIX_OFF, GX_ITW_OFF, 1);
    RS_bendStageAsBefore(stage_4);
    RS_bendStage(stage_5, indirect_stage, GX_ITB_NONE, INDIRECT_MATRIX_OFF, GX_ITW_OFF, 1);
    RS_keepColor(stage);
    RS_keepColor(stage_2);
    setTevColor(stage_3, GX_CC_ZERO, setup->shade ? GX_CC_CPREV : GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    if (added == GX_CC_KONST)
        fn_7F63B728(stage_4, COLOR_CONSTANT_K1);
    setTevColor(stage_4, GX_CC_CPREV, GX_CC_TEXC, GX_CC_A0, added, 0, 0, 1, 0, GX_TEVPREV);
    RS_keepColor(stage_5);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_4, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_5, GX_CA_ZERO, has_shine_alpha ? GX_CA_A1 : GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    RS_stageCountersAdd(setup->counters, 5, 0, 4, 1);
    RS_materialLoadShineMatrix(1, material->shine_size, -1.0f);
    RS_materialLoadShineColor(material, GX_TEVREG0);

    if (setup->lights)
        RS_lightListAddStages(setup->lights, setup, setup->draw_flags, GX_CC_CPREV);
    if (setup->unlit_alpha)
        RS_materialAddUnlitStages(setup, material);
    if (setup->has_vertex_light) {
        // Adds the other light first, unless the lights have done it.
        if (setup->lights == 0) {
            stage = setup->counters->tev_stage;
            RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
            RS_setOtherLightStage(setup, stage);
        }
        stage = setup->counters->tev_stage;
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
        RS_setVertexLightStage(stage);
    }
    if (adds_glow) {
        stage = setup->counters->tev_stage;
        RS_setGlowStage(stage);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
    // The light without the shine times the color of that goes into register 1, for the function that called this.
    stage = setup->counters->tev_stage;
    fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    RS_keepAlpha(stage);
    RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
}

// Sets up the stages for a bent material that shines and reflects what is around, with a texture. After the stages of RS_materialAddLightBumpsReflectStages,
// one multiplies the light with the texture, and one adds the shine from register 1.
void RS_materialStagesLightBumpsReflect(Material *material, MaterialSetup *setup)
{
    RS_materialAddLightBumpsReflectStages(material, setup, -1, 0, 0);

    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;
    int stage = setup->counters->tev_stage;
    int next_stage = stage + 1;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    fn_7F63B978(next_stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);

    RS_setShineAlpha(material, setup, stage);
    RS_keepAlpha(next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 1, 0);
}

// Sets up the stages for a bent material that shines and reflects what is around, with a texture whose green is how much it shines. A stage in front of
// those of RS_materialAddLightBumpsReflectStages works that out.
void RS_materialStagesLightBumpsReflectShineMap(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_setConstantAlpha(stage, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVREG1, GX_TEV_SWAP1);
    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);

    RS_materialAddLightBumpsReflectStages(material, setup, texture_coord, 0, 1);

    stage = setup->counters->tev_stage;
    int next_stage = stage + 1;

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);

    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_setShineAlpha(material, setup, next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 0, 0);
}

// Sets up the stages for a bent material that shines and reflects what is around, with a texture that lights up by itself: the lower its alpha, the more. A
// stage in front of those of RS_materialAddLightBumpsReflectStages puts that into the alpha of register 2.
void RS_materialStagesLightBumpsReflectGlow(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B784(0, ALPHA_CONSTANT_K1_A);
    stage_has_constant_alpha[0] = 1;
    setTevAlpha(0, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);

    RS_materialAddLightBumpsReflectStages(material, setup, texture_coord, 1, 0);

    stage = setup->counters->tev_stage;
    int next_stage = stage + 1;

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    RS_setShineGlowAlpha(material, setup, next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 0, 0);
}

// Sets up the stages for a bent material that shines and reflects what is around, with a texture whose green is how much it shines, and which lights up by
// itself: the lower its alpha, the more. Two stages in front of those of RS_materialAddLightBumpsReflectStages work both out.
void RS_materialStagesLightBumpsReflectShineMapGlow(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int next_stage = stage + 1;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K1_A);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);

    RS_setConstantAlpha(next_stage, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(next_stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_A2, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVREG1, GX_TEV_SWAP1);

    RS_stageCountersAdd(setup->counters, 2, 0, 1, 0);
    RS_materialAddLightBumpsReflectStages(material, setup, texture_coord, 1, 1);

    stage = setup->counters->tev_stage;
    next_stage = stage + 1;

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    RS_setShineGlowAlpha(material, setup, next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 0, 0);
}

// The first stages of the bent materials whose bump map has three axes. See tev.h.
void RS_materialAddXyzBumpsStages(Material *material, MaterialSetup *setup, int texture_coord, int adds_glow)
{
    int stage = setup->counters->tev_stage;
    int texture_coord_2 = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int bent_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_10);
    int texture_map = setup->counters->texture_map;
    int indirect_stage = setup->counters->indirect_stage;
    int light_map = texture_map + 1;

    RS_loadBumpTexture(material, texture_map);
    RS_lightSetLoadMap(material, light_map);
    fn_7F63B17C(indirect_stage, texture_coord_2, texture_map);
    RS_bendStage(stage, indirect_stage, GX_ITB_STU, INDIRECT_MATRIX_1, GX_ITW_OFF, 0);
    fn_7F63B978(stage, bent_coord, light_map, setup->color_channel);

    int has_vertex_light = setup->has_vertex_light != 0;

    setTevColor(stage, has_vertex_light ? GX_CC_ZERO : GX_CC_RASC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_stageCountersAdd(setup->counters, 1, 0, 2, 1);
    if (material->flags & MATERIAL_LIGHT_PICTURE_2) {
        stage = setup->counters->tev_stage;

        int normal_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_1);

        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
        RS_bendStage(stage, indirect_stage, GX_ITB_STU, INDIRECT_MATRIX_0, GX_ITW_OFF, 0);
        fn_7F63B978(stage, normal_coord, light_map, CHANNEL_NONE);
        setTevColor(stage, GX_CC_TEXA, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    }
    if (setup->shade)
        RS_modelShadeAddStages(setup->shade, setup->counters, GX_CC_CPREV);
    if (setup->lights)
        RS_lightListAddStages(setup->lights, setup, setup->draw_flags, GX_CC_CPREV);
    if (setup->unlit_alpha)
        RS_materialAddUnlitStages(setup, material);
    if (setup->has_vertex_light) {
        // Adds the other light first, unless the lights have done it.
        if (setup->lights == 0) {
            stage = setup->counters->tev_stage;
            RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
            RS_setOtherLightStage(setup, stage);
        }
        stage = setup->counters->tev_stage;
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
        RS_setVertexLightStage(stage);
    }
    if (adds_glow) {
        stage = setup->counters->tev_stage;
        RS_setGlowStage(stage);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
}

// Sets up the stages for a bent material with a texture. After the stages of RS_materialAddXyzBumpsStages, one more multiplies the light with the texture.
void RS_materialStagesXyzBumps(Material *material, MaterialSetup *setup)
{
    RS_materialAddXyzBumpsStages(material, setup, -1, 0);

    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;
    int stage = setup->counters->tev_stage;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);

    RS_setPlainAlpha(setup, stage);

    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);
}

// Sets up the stages for a bent material with a texture that lights up by itself: the lower its alpha, the more. A stage in front of those of
// RS_materialAddXyzBumpsStages puts that into the alpha of register 2; the last one multiplies the light with the texture.
void RS_materialStagesXyzBumpsGlow(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K1_A);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);

    RS_materialAddXyzBumpsStages(material, setup, texture_coord, 1);

    stage = setup->counters->tev_stage;
    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);

    if (setup->flags == 0) {
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
        if (setup->alpha_input == GX_CA_TEXA)
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
        else
            setTevAlpha(stage, GX_CA_ZERO, setup->alpha_input, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    } else {
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, setup->flags & GLOW_ILLUM ? GX_CA_A2 : GX_CA_ZERO, setup->alpha_bias, 0, 1, setup->alpha_scale,
                    GX_TEVPREV);
    }

    RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
}

// The first stages of the bent materials that shine and whose bump map has three axes. See tev.h.
void RS_materialAddXyzBumpsShineStages(Material *material, MaterialSetup *setup, int texture_coord, int adds_glow, int has_shine_alpha)
{
    if (setup->shade)
        RS_modelShadeAddStages(setup->shade, setup->counters, GX_CC_ONE);

    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int texture_coord_2 = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int bent_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_10);
    int coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0); // of the shine
    int texture_map = setup->counters->texture_map;
    int indirect_stage = setup->counters->indirect_stage;
    int light_map = texture_map + 1;
    int shine_map = texture_map + 2;

    RS_stageCountersAdd(setup->counters, 2, 0, 3, 1);
    RS_loadBumpTexture(material, texture_map);
    RS_loadShineTexture(material, shine_map);
    RS_lightSetLoadMap(material, light_map);
    fn_7F63B17C(indirect_stage, texture_coord_2, texture_map);
    RS_bendStage(stage, indirect_stage, GX_ITB_STU, INDIRECT_MATRIX_1, GX_ITW_OFF, 0);
    RS_bendStage(stage_2, indirect_stage, GX_ITB_STU, INDIRECT_MATRIX_1, GX_ITW_OFF, 0);
    fn_7F63B978(stage, bent_coord, light_map, setup->counters->channel_use == 1 || setup->counters->channel_use == 3 ? setup->color_channel
                : CHANNEL_BOTH_1);
    fn_7F63B978(stage_2, coord, shine_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, setup->shade ? GX_CC_CPREV : GX_CC_ONE, GX_CC_TEXC, GX_CC_RASC, 0, 0, 1, 0, GX_TEVPREV);

    int added = setup->counters->channel_use == 4 ? GX_CC_KONST : GX_CC_ZERO;

    fn_7F63B728(stage_2, COLOR_CONSTANT_K1);
    setTevColor(stage_2, added, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_2, GX_CA_ZERO, has_shine_alpha ? GX_CA_A1 : GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    RS_materialLoadShineMatrix(0, material->shine_size, -1.0f);
    RS_materialLoadShineColor(material, GX_TEVREG0);
    if (material->flags & MATERIAL_LIGHT_PICTURE_2) {
        stage = setup->counters->tev_stage;
        coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_1);
        RS_bendStage(stage, indirect_stage, GX_ITB_STU, INDIRECT_MATRIX_0, GX_ITW_OFF, 0);
        fn_7F63B978(stage, coord, light_map, CHANNEL_NONE);
        setTevColor(stage, GX_CC_TEXA, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
    if (setup->lights)
        RS_lightListAddStages(setup->lights, setup, setup->draw_flags, GX_CC_CPREV);
    if (setup->has_vertex_light) {
        // Adds the other light first, unless the lights have done it.
        if (setup->lights == 0) {
            stage = setup->counters->tev_stage;
            RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
            RS_setOtherLightStage(setup, stage);
        }
        stage = setup->counters->tev_stage;
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
        RS_setVertexLightStage(stage);
    }
    if (adds_glow) {
        stage = setup->counters->tev_stage;
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        setTevColor(stage, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_A2, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
    if (setup->unlit_alpha)
        RS_materialAddUnlitStages(setup, material);
    // The light without the shine times the color of that goes into register 1, for the function that called this.
    stage = setup->counters->tev_stage;
    fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    if (!adds_glow) {
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K3_B);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVREG2);
    } else {
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    }
    RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
}

// Sets up the stages for a bent material that shines and has a texture. After the stages of RS_materialAddXyzBumpsShineStages, one multiplies the light with
// the texture, and one adds the shine from register 1.
void RS_materialStagesXyzBumpsShine(Material *material, MaterialSetup *setup)
{
    RS_materialAddXyzBumpsShineStages(material, setup, -1, 0, 0);

    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;
    int stage = setup->counters->tev_stage;
    int next_stage = stage + 1;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    fn_7F63B978(next_stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);

    RS_setShineAlpha(material, setup, stage);
    RS_keepAlpha(next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 1, 0);
}

// Sets up the stages for a bent material that shines and has a texture whose green is how much it shines. A stage in front of those of
// RS_materialAddXyzBumpsShineStages works that out.
void RS_materialStagesXyzBumpsShineMap(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_setConstantAlpha(stage, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVREG1, GX_TEV_SWAP1);
    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);

    RS_materialAddXyzBumpsShineStages(material, setup, texture_coord, 0, 1);

    stage = setup->counters->tev_stage;
    int next_stage = stage + 1;

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);

    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_setShineAlpha(material, setup, next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 0, 0);
}

// Sets up the stages for a bent material that shines and has a texture that lights up by itself: the lower its alpha, the more. A stage in front of those of
// RS_materialAddXyzBumpsShineStages puts that into the alpha of register 2.
void RS_materialStagesXyzBumpsShineGlow(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B784(0, ALPHA_CONSTANT_K1_A);
    stage_has_constant_alpha[0] = 1;
    setTevAlpha(0, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);

    RS_materialAddXyzBumpsShineStages(material, setup, texture_coord, 1, 0);

    stage = setup->counters->tev_stage;
    int next_stage = stage + 1;

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    RS_setShineGlowAlpha(material, setup, next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 0, 0);
}

// Sets up the stages for a bent material that shines and has a texture whose green is how much it shines, and which lights up by itself: the lower its
// alpha, the more. Two stages in front of those of RS_materialAddXyzBumpsShineStages work both out.
void RS_materialStagesXyzBumpsShineMapGlow(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int next_stage = stage + 1;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K1_A);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);

    RS_setConstantAlpha(next_stage, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(next_stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_A2, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVREG1, GX_TEV_SWAP1);

    RS_stageCountersAdd(setup->counters, 2, 0, 1, 0);
    RS_materialAddXyzBumpsShineStages(material, setup, texture_coord, 1, 1);

    stage = setup->counters->tev_stage;
    next_stage = stage + 1;

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    RS_setShineGlowAlpha(material, setup, next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 0, 0);
}

// The first stages of the bent materials that shine and reflect what is around, and whose bump map has three axes. See tev.h.
void RS_materialAddXyzBumpsReflectStages(Material *material, MaterialSetup *setup, int texture_coord, int adds_glow, int has_shine_alpha)
{
    if (setup->shade)
        RS_modelShadeAddStages(setup->shade, setup->counters, GX_CC_ONE);

    int added = bumps_reflect_added_inputs[setup->counters->light_kinds];
    int stage = setup->counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int texture_coord_2 = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int bent_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_10);
    int coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_0); // of the shine
    int normal_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_1);
    int texture_map = setup->counters->texture_map;
    int indirect_stage = setup->counters->indirect_stage;
    int light_map = texture_map + 1;
    int environment_map = texture_map + 2;
    int shine_map = texture_map + 3;

    RS_loadBumpTexture(material, texture_map);
    fn_7F63A210(RS_getEnvironmentTexture(), environment_map);
    RS_loadShineTexture(material, shine_map);
    RS_lightSetLoadMap(material, light_map);
    fn_7F63B17C(indirect_stage, texture_coord_2, texture_map);
    RS_bendStage(stage, indirect_stage, GX_ITB_STU, INDIRECT_MATRIX_1, GX_ITW_OFF, 0);
    RS_bendStage(stage_2, indirect_stage, GX_ITB_STU, INDIRECT_MATRIX_1, GX_ITW_OFF, 0);
    RS_bendStage(stage_3, indirect_stage, GX_ITB_STU, INDIRECT_MATRIX_1, GX_ITW_OFF, 0);
    fn_7F63B978(stage, bent_coord, light_map, CHANNEL_NONE);
    fn_7F63B978(stage_2, normal_coord, environment_map, CHANNEL_BOTH_1);
    fn_7F63B978(stage_3, coord, shine_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, setup->shade ? GX_CC_CPREV : GX_CC_ONE, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    if (added == GX_CC_KONST)
        fn_7F63B728(stage_2, COLOR_CONSTANT_K1);
    setTevColor(stage_2, GX_CC_CPREV, GX_CC_TEXC, GX_CC_A0, added, 0, 0, 1, 0, GX_TEVPREV);
    RS_keepColor(stage_3);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage_3, GX_CA_ZERO, has_shine_alpha ? GX_CA_A1 : GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    RS_stageCountersAdd(setup->counters, 3, 0, 4, 1);
    if (material->flags & MATERIAL_LIGHT_PICTURE_2) {
        stage = setup->counters->tev_stage;
        coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_NORMAL, TEXTURE_MATRIX_0, 1, SECOND_MATRIX_1);
        RS_bendStage(stage, indirect_stage, GX_ITB_STU, INDIRECT_MATRIX_0, GX_ITW_OFF, 0);
        fn_7F63B978(stage, coord, light_map, CHANNEL_NONE);
        setTevColor(stage, GX_CC_TEXA, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
    RS_materialLoadShineMatrix(0, material->shine_size, -1.0f);
    RS_materialLoadShineColor(material, GX_TEVREG0);
    if (setup->lights)
        RS_lightListAddStages(setup->lights, setup, setup->draw_flags, GX_CC_CPREV);
    if (setup->unlit_alpha)
        RS_materialAddUnlitStages(setup, material);
    if (setup->has_vertex_light) {
        // Adds the other light first, unless the lights have done it.
        if (setup->lights == 0) {
            stage = setup->counters->tev_stage;
            RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
            fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_1);
            fn_7F63B728(stage, COLOR_CONSTANT_K1);
            setTevColor(stage, setup->counters->channel_use == 4 ? GX_CC_KONST : GX_CC_RASC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV, 0, 0, 1, 0,
                        GX_TEVPREV);
            setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        }
        stage = setup->counters->tev_stage;
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
        setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_RASC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    }
    if (adds_glow) {
        stage = setup->counters->tev_stage;
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        setTevColor(stage, GX_CC_CPREV, GX_CC_ZERO, GX_CC_ZERO, GX_CC_A2, 0, 0, 1, 0, GX_TEVPREV);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    }
    // The light without the shine times the color of that goes into register 1, for the function that called this.
    stage = setup->counters->tev_stage;
    fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVREG1);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    if (material->flags & MATERIAL_HAS_FACING_STAGE)
        RS_materialAddFacingStage(setup->counters, material, 1, 0);
}

// Sets up the stages for a bent material that shines and reflects what is around, with a texture. After the stages of RS_materialAddXyzBumpsReflectStages,
// one multiplies the light with the texture, and one adds the shine from register 1.
void RS_materialStagesXyzBumpsReflect(Material *material, MaterialSetup *setup)
{
    RS_materialAddXyzBumpsReflectStages(material, setup, -1, 0, 0);

    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int stage = setup->counters->tev_stage;
    int texture_map = setup->counters->texture_map;
    int stage_2 = stage + 1;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    fn_7F63B978(stage_2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);

    if (setup->flags == 0) {
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
        setTevAlpha(stage, GX_CA_ZERO, setup->alpha_input, GX_CA_KONST, material->flags & MATERIAL_HAS_FACING_STAGE ? GX_CA_APREV : GX_CA_ZERO, 0, 0, 1, 0,
                    GX_TEVPREV);
    } else {
        RS_materialSetShineAlpha(stage, material);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_KONST, setup->flags & GLOW_PHONG ? GX_CA_A1 : GX_CA_ZERO, GX_CA_ZERO, setup->alpha_bias, 0, 1,
                    setup->alpha_scale, GX_TEVPREV);
    }
    RS_keepAlpha(stage_2);

    RS_stageCountersAdd(setup->counters, 2, 0, 1, 0);
}

// Sets up the stages for a bent material that shines and reflects what is around, with a texture whose green is how much it shines. A stage in front of
// those of RS_materialAddXyzBumpsReflectStages works that out.
void RS_materialStagesXyzBumpsReflectShineMap(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_setConstantAlpha(stage, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVREG1, GX_TEV_SWAP1);
    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);

    RS_materialAddXyzBumpsReflectStages(material, setup, texture_coord, 0, 1);

    stage = setup->counters->tev_stage;
    int next_stage = stage + 1;

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);

    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_setShineAlpha(material, setup, next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 0, 0);
}

// Sets up the stages for a bent material that shines and reflects what is around, with a texture that lights up by itself: the lower its alpha, the more. A
// stage in front of those of RS_materialAddXyzBumpsReflectStages puts that into the alpha of register 2.
void RS_materialStagesXyzBumpsReflectGlow(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B784(0, ALPHA_CONSTANT_K1_A);
    stage_has_constant_alpha[0] = 1;
    setTevAlpha(0, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);
    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);

    RS_materialAddXyzBumpsReflectStages(material, setup, texture_coord, 1, 0);

    stage = setup->counters->tev_stage;
    int next_stage = stage + 1;

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    RS_setShineGlowAlpha(material, setup, next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 0, 0);
}

// Sets up the stages for a bent material that shines and reflects what is around, with a texture whose green is how much it shines, and which lights up by
// itself: the lower its alpha, the more. Two stages in front of those of RS_materialAddXyzBumpsReflectStages work both out.
void RS_materialStagesXyzBumpsReflectShineMapGlow(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int next_stage = stage + 1;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int texture_map = setup->counters->texture_map;

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K1_A);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG2);

    RS_setConstantAlpha(next_stage, ALPHA_CONSTANT_1_4);
    setTevAlphaSwap(next_stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_A2, GX_CA_KONST, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_4, GX_TEVREG1, GX_TEV_SWAP1);

    RS_stageCountersAdd(setup->counters, 2, 0, 1, 0);
    RS_materialAddXyzBumpsReflectStages(material, setup, texture_coord, 1, 1);

    stage = setup->counters->tev_stage;
    next_stage = stage + 1;

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(next_stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, setup->color_scale, GX_TEVPREV);
    setTevColor(next_stage, GX_CC_ZERO, GX_CC_C1, GX_CC_A1, GX_CC_CPREV, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    RS_setShineGlowAlpha(material, setup, next_stage);

    RS_stageCountersAdd(setup->counters, 2, 0, 0, 0);
}

// Sets up the stages for the shadow of a model on something: the alpha of the vertices where the first picture is darker than the constant, times the
// square of the second picture. If ModelShade::falls_behind_middle is set, one more stage takes it away from what is nearer to the light than
// about the middle of the model. A bias of 3 has a stage compare its first two inputs: the third one counts where the first is greater.
void RS_materialStagesShadow(Material *material, MaterialSetup *setup)
{
    ModelShade *shade = setup->shade;
    StageCounters *counters = setup->counters;

    RS_shadowMatricesLoad(shade, current_view->camera->facing_matrix[0], shade->falls_behind_middle != 0);

    int texture_map = setup->counters->texture_map;
    int texture_map_2 = texture_map + 1;

    fn_7F63A210(&shade->textures[0], texture_map);
    fn_7F63A210(&shade->textures[1], texture_map_2);

    int stage = counters->tev_stage;
    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int texture_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_6);
    int texture_coord_2 = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_6);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_BOTH_0);
    fn_7F63B978(stage_2, texture_coord_2, texture_map_2, CHANNEL_NONE);
    fn_7F63B978(stage_3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_keepColor(stage_2);
    RS_keepColor(stage_3);
    setTevAlpha(stage, GX_CA_KONST, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO, 3, 0, 1, 3, GX_TEVPREV);
    setTevAlpha(stage_2, GX_CA_ZERO, GX_CA_TEXA, GX_CA_TEXA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVREG0);
    setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_APREV, GX_CA_A0, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_stageCountersAdd(counters, 3, 0, 2, 0);
    if (shade->falls_behind_middle) {
        stage = counters->tev_stage;
        texture_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_5);
        texture_map = counters->texture_map;
        RS_stageCountersAdd(counters, 1, 0, 1, 0);
        fn_7F63A210(&shadow_textures->ramp, texture_map);
        fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
        RS_keepColor(stage);
        setTevAlpha(stage, GX_CA_TEXA, GX_CA_A1, GX_CA_APREV, GX_CA_ZERO, 3, 0, 1, 3, GX_TEVPREV);
        setTevRegisterAlpha(GX_TEVREG1, 122);
    }

    Color color;

    color.r = color.g = color.b = 0;
    color.a = shade->ground_alpha[current_view_number];
    GXSetChanMatColor(CHANNEL_ALPHA_0, color);
}

// Sets up the light that the shadows come from: so far away that it shines from the same side everywhere, and without the other lights.
void RS_shadowLightBegin()
{
    Vec3 position;
    LightObject light;

    RS_materialRestoreState(0);
    shadow_light = RS_keptLightObtain();
    fn_8003E8E0(&position, current_view->camera->view_matrix[0], RS_shadowsGetLightDirection());
    position.RS_scale(-10000000000.0f);

    fn_7F639370(&light, render_state->white);
    fn_7F639344(&light, position.u.values[0], position.u.values[1], position.u.values[2]);
    fn_7F639274(&light, 0.0f, 0.0f, DISTANCE_OFF);
    fn_7F6390E4(&light, 0.0f, SPOT_OFF);
    RS_chipLightSet(shadow_light, &light, 1);
    GXSetChanAmbColor(CHANNEL_ALPHA_0, render_state->black);
    fn_7F63965C(CHANNEL_ALPHA_0, 1, COLOR_OF_REGISTER, COLOR_OF_REGISTER, shadow_light, DIFFUSE_CLAMPED, FALLOFF_NONE);
}

// The stages for a material that shows a picture moved by the waves of the water (kind 39): the first stage reads the material's texture where the slopes of the
// waves say, times color register 0; its alpha is multiplied with the light's. The second one multiplies the alpha with that register's.
void RS_materialStagesWaterReflection(Material *, MaterialSetup *setup)
{
    WaterShader *water = water_shader;
    int stage = setup->counters->tev_stage;
    int coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_6);
    int bump_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_POSITION, TEXTURE_MATRIX_1, 0, SECOND_MATRIX_NONE);
    int map = setup->counters->texture_map;
    int indirect_stage = setup->counters->indirect_stage;
    int bump_map = map + 1;
    int next_stage = stage + 1;
    float offset_matrix[2][3];
    Matrix34 matrix;

    RS_stageCountersAdd(setup->counters, 2, 0, 2, 1);

    RS_memClear(matrix, sizeof(matrix));
    matrix[0][0] = matrix[1][2] = RS_waterShaderGetReflectionBumpScale(water);
    GXLoadTexMtxImm(matrix, TEXTURE_MATRIX_1, MATRIX_IS_2X4);
    fn_7F63A210(&water->bumps, bump_map);
    fn_7F63B17C(indirect_stage, bump_coord, bump_map);
    RS_bendWaterStage(stage, indirect_stage, INDIRECT_MATRIX_0, 0, 0);

    RS_memClear(offset_matrix, sizeof(offset_matrix));
    offset_matrix[0][0] = offset_matrix[1][1] = RS_waterShaderGetReflectionBumpStrength(water);
    fn_7F63AEC0(INDIRECT_MATRIX_0, offset_matrix, 1);

    fn_7F63B978(stage, coord, map, CHANNEL_BOTH_0);
    fn_7F63B978(next_stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_keepColor(next_stage);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(next_stage, GX_CA_ZERO, GX_CA_APREV, GX_CA_A0, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
}

// Sets up the stages for a material that looks like something under a sheet: only the outlines of the texture show, lit from the side by the bump map
// that is made from it.
void RS_materialStagesOutlines(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int texture_map = setup->counters->texture_map;

    RS_stageCountersAdd(setup->counters, 7, 0, 1, 0);

    int stage_2 = stage + 1;
    int stage_3 = stage + 2;
    int stage_4 = stage + 3;
    int stage_5 = stage + 4;
    int stage_6 = stage + 5;
    int stage_7 = stage + 6;
    int function = main_light_number + 2;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    int bump_coord = RS_stageCountersReserveBumpCoord(setup->counters, function, texture_coord + 12, stage_2, texture_map, setup->color_channel);

    RS_loadColorTexture(material, texture_map);

    fn_7F63B978(stage, texture_coord, texture_map, setup->color_channel);
    fn_7F63B978(stage_2, bump_coord, texture_map, setup->color_channel);
    fn_7F63B978(stage_3, texture_coord, GX_TEXMAP_NULL, CHANNEL_NONE);
    fn_7F63B978(stage_4, texture_coord, GX_TEXMAP_NULL, CHANNEL_NONE);
    fn_7F63B978(stage_5, texture_coord, GX_TEXMAP_NULL, CHANNEL_NONE);
    fn_7F63B978(stage_6, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B978(stage_7, texture_coord, GX_TEXMAP_NULL, CHANNEL_NONE);

    setTevColor(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_RASC, 0, 0, 0, 0, GX_TEVPREV);
    setTevColor(stage_2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_CPREV, BIAS_NONE, GX_TEV_SUB, 1, SCALE_BY_1, GX_TEVPREV);
    fn_7F63B728(stage_3, COLOR_CONSTANT_7_8);
    setTevColor(stage_3, GX_CC_ZERO, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO, 0, 0, 0, 0, GX_TEVPREV);
    int has_constant_alpha = 1;

    RS_keepColor(stage_4);
    RS_keepColor(stage_5);
    setTevColor(stage_6, GX_CC_ONE, GX_CC_ZERO, GX_CC_APREV, GX_CC_CPREV, BIAS_NONE, GX_TEV_SUB, 1, SCALE_BY_1, GX_TEVPREV);
    fn_7F63B728(stage_7, COLOR_CONSTANT_K0);
    setTevColor(stage_7, GX_CC_ZERO, GX_CC_KONST, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);

    setTevAlpha(stage, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 0, 0, GX_TEVPREV);
    setTevAlpha(stage_2, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, BIAS_NONE, GX_TEV_SUB, 1, SCALE_BY_HALF, GX_TEVREG1);
    setTevAlpha(stage_3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A1, BIAS_SUBTRACT_HALF, GX_TEV_ADD, 1, SCALE_BY_2, GX_TEVREG2);
    setTevAlpha(stage_4, GX_CA_A1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, BIAS_ADD_HALF, GX_TEV_SUB, 1, SCALE_BY_2, GX_TEVPREV);
    setTevAlpha(stage_5, GX_CA_A2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_2, GX_TEVPREV);
    fn_7F63B784(stage_6, ALPHA_CONSTANT_1_4);
    stage_has_constant_alpha[stage_6] = has_constant_alpha;
    setTevAlpha(stage_6, GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_APREV, 0, 0, 1, 0, GX_TEVPREV);
    fn_7F63B784(stage_7, ALPHA_CONSTANT_K0_A);
    stage_has_constant_alpha[stage_7] = has_constant_alpha;
    setTevAlpha(stage_7, GX_CA_ZERO, GX_CA_KONST, GX_CA_APREV, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
}

// Sets up the stage for a flat black picture whose alpha is that of the material's texture, as seen by the light that the shadows come from.
void RS_materialStagesBlackPicture(Material *material, MaterialSetup *setup)
{
    int stage = setup->counters->tev_stage;
    int texture_coord = RS_stageCountersAddTexCoord(setup->counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_6);
    int texture_map = setup->counters->texture_map;

    RS_stageCountersAdd(setup->counters, 1, 0, 1, 0);
    RS_loadColorTexture(material, texture_map);
    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    fn_7F63B728(stage, COLOR_CONSTANT_K0);
    setTevColor(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_KONST, 0, 0, 1, 0, GX_TEVPREV);
    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
}

// Sets up the texture matrix for a picture that lies flat on the ground: from a place on the screen to a place in the picture.
void RS_groundPictureLoadMatrix(const Vec3 *center, const float size[2])
{
    Vec3 place;
    Matrix34 projection;
    Matrix34 from_camera;
    Matrix34 result;
    Matrix34 from_above;

    RS_mtxLightOrtho(projection, -size[0], size[0], -size[1], size[1], 0.5f, 0.5f, 0.5f, 0.5f);
    place.RS_set(center->u.values[0], center->u.values[1] - 50.0f, center->u.values[2]);

    RS_mtxLookAt(from_above, &place, &x_vector, center, 0);
    PSMTXConcat(from_camera, from_above, current_view->camera->facing_matrix[0]);
    PSMTXConcat(result, projection, from_camera);
    GXLoadTexMtxImm(result, SECOND_MATRIX_6, MATRIX_IS_3X4);
}

}

// Adds a stage that multiplies with one of two pictures of the shadows, by a matrix of its own.
void RS_materialAddPictureStage(StageCounters *counters, Matrix34 matrix, int picture)
{
    int stage = counters->tev_stage;
    int texture_map = counters->texture_map;

    fn_7F63A210(picture == 0 ? &shadow_textures->tent_ramp : &shadow_textures->edge_mask, texture_map);
    GXLoadTexMtxImm(matrix, SECOND_MATRIX_18, MATRIX_IS_3X4);

    int texture_coord = RS_stageCountersAddTexCoord(counters, COORDS_BY_3X4, COORDS_OF_POSITION, 0, 0, SECOND_MATRIX_18);

    fn_7F63B978(stage, texture_coord, texture_map, CHANNEL_NONE);
    setTevColor(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_keepAlpha(stage);
    RS_stageCountersAdd(counters, 1, 0, 1, 0);
}

// Adds a stage that multiplies with constant color 0.
void RS_materialAddTintStage(StageCounters *counters)
{
    fn_7F63B978(counters->tev_stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
    fn_7F63B728(counters->tev_stage, COLOR_CONSTANT_K0);
    setTevColor(counters->tev_stage, GX_CC_ZERO, GX_CC_KONST, GX_CC_CPREV, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_keepAlpha(counters->tev_stage);
    RS_stageCountersAdd(counters, 1, 0, 0, 0);
}

// Adds the stages that light a material up by itself, by MaterialSetup::unlit_alpha.
void RS_materialAddUnlitStages(MaterialSetup *setup, const Material *material)
{
    int full = full_brightness_inputs[setup->color_scale];
    int light = RS_previousColor(setup->counters->tev_stage);
    int stage;

    if (full == GX_CC_APREV) {
        stage = setup->counters->tev_stage;
        RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
        fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_NONE);
        RS_keepColor(stage);
        RS_setConstantAlpha(stage, ALPHA_CONSTANT_1_4);
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
    }
    stage = setup->counters->tev_stage;
    RS_stageCountersAdd(setup->counters, 1, 0, 0, 0);
    fn_7F63B978(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, setup->color_channel);
    fn_7F63B728(stage, COLOR_CONSTANT_K3_A);
    setTevColor(stage, light, full, GX_CC_KONST, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    RS_constantColorSetAlpha(3, setup->unlit_alpha);
}

// Has the last stage give full alpha, so that all of a material glows. flags: GLOW_...; a targeting display needs the alpha.
void RS_materialSetFullAlpha(StageCounters *counters, int flags)
{
    if (flags && !(flags & GLOW_TARGET_COMPUTER)) {
        int stage = counters->tev_stage - 1;

        if (stage_has_constant_alpha[stage]) {
            fn_7F63B784(stage, ALPHA_CONSTANT_1);
            stage_has_constant_alpha[stage] = 0;
        }
        setTevAlpha(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST, 0, 0, 1, 0, GX_TEVPREV);
    }
}

// Has a material only drawn where the alpha of its texture is above that of register 2. By the material's kind, it is a different stage that has the texture. A bias
// of 3 has that stage compare its first two inputs: the third one counts where the first is greater, else the alpha is 0.
void RS_materialSetAlphaTest(Material *material, unsigned int kind, StageCounters *counters, int has_vertex_alpha)
{
    int alpha = GX_CA_TEXA;
    int result = has_vertex_alpha ? GX_CA_RASA : GX_CA_KONST;
    int stage;

    switch (kind) {
    case MATERIAL_KIND_TWO_TEXTURES:
        alpha = GX_CA_A0; // and what follows, too: it is in the last stage as well
    case MATERIAL_KIND_TEXTURE:
        stage = counters->tev_stage - 1;
        break;
    case MATERIAL_KIND_SHINE:
        stage = counters->tev_stage - 3;
        break;
    case MATERIAL_KIND_LIGHT_BUMPS_SHINE:
    case MATERIAL_KIND_XYZ_BUMPS_SHINE:
        stage = counters->tev_stage - 2;
        break;
    default:
        stage = 0;
        break;
    }
    RS_setConstantAlpha(stage, ALPHA_CONSTANT_K0_A);
    setTevAlpha(stage, alpha, GX_CA_A2, result, GX_CA_ZERO, 3, 0, 1, 3, GX_TEVPREV);
}
