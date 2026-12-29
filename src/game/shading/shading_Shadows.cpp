#include "graphics/rendering.h"
#include "levels/level.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "shading/light_set.h"
#include "shading/shadow.h"

extern "C" {

// Makes the textures, the materials and the viewport that all shadows need, and gives them their standard settings. The textures are written pixel by pixel: in
// GX_TF_I8 they are in blocks of 8 x 4.
void RS_shadowTexturesCreate()
{
    ShadowTextures *shadows = (ShadowTextures *)RS_memAlloc(sizeof(ShadowTextures), 256);
    unsigned int size = GXGetTexBufferSize(256, 4, GX_TF_I8, 0, 0);
    unsigned int block;
    unsigned int row;
    unsigned int x;

    unsigned char *pixels = (unsigned char *)RS_memAlloc(size, 6);
    shadows->ramp_pixels = pixels;
    for (block = 0; block < 256; block += 8) {
        for (row = 0; row < 4; row++) {
            for (x = block; x < block + 8; x++)
                *pixels++ = x;
        }
    }
    fn_7F63999C(&shadows->ramp, shadows->ramp_pixels, 256, 4, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F63999C(&shadows->mirrored_ramp, shadows->ramp_pixels, 256, 4, GX_TF_I8, WRAP_MIRROR, WRAP_MIRROR, 0);

    pixels = (unsigned char *)RS_memAlloc(size, 6);
    shadows->tent_ramp_pixels = pixels;
    for (block = 0; block < 256; block += 8) {
        for (row = 0; row < 4; row++) {
            for (x = block; x < block + 8; x++) {
                float value = x * (1.0f / 255.0f);

                value = value < 0.5f ? value * 2.0f : 2.0f - value * 2.0f;
                *pixels++ = (unsigned char)(value * 255.0f);
            }
        }
    }
    fn_7F63999C(&shadows->tent_ramp, shadows->tent_ramp_pixels, 256, 4, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);

    pixels = (unsigned char *)RS_memAlloc(GXGetTexBufferSize(128, 4, GX_TF_I8, 0, 0), 6);
    shadows->edge_mask_pixels = pixels;
    for (block = 0; block < 128; block += 8) {
        for (row = 0; row < 4; row++) {
            for (x = block; x < block + 8; x++)
                *pixels++ = x == 0 || x == 127 ? 0 : 255;
        }
    }
    fn_7F63999C(&shadows->edge_mask, shadows->edge_mask_pixels, 128, 4, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);

    shadows->model_material.kind = MATERIAL_KIND_PLAIN;
    shadows->model_material.flags = MATERIAL_UNLIT;
    shadows->model_material.color.r = 255;
    shadows->model_material.color.g = 255;
    shadows->model_material.color.b = 255;
    shadows->model_material.color.a = 255;
    shadows->material.kind = MATERIAL_KIND_SHADOW;
    shadows->material.flags = MATERIAL_UNLIT | MATERIAL_BLENDED | MATERIAL_OTHER_ALPHA;
    shadows->material.color.r = 255;
    shadows->material.color.g = 255;
    shadows->material.color.b = 255;
    shadows->material.color.a = 255;

    Viewport *viewport = new Viewport;
    shadows->viewport = viewport;
    RS_viewportSetRect(viewport, 0, 0, 256, 256, 0);
    RS_viewportSetPixelFormat(viewport, PIXELS_RGB8_DEPTH_24);
    viewport->has_border = 1;
    viewport->is_for_texture = 1;
    viewport->has_dither = 0;
    shadows->anim_view = RS_animViewAllocate("shadow pre-render");
    shadows->change_bit = RS_animDirtyIdAllocate("shadow pre-render");
    RS_shadowMatricesForget();
    shadows->distance = 225.0f;
    shadows->camera_distance = 1000.0f;
    shadows->alpha = 75;
    shadow_textures = shadows;
}

// Sets up how the level wants its shadows. distance: how far below something its shadow can be. camera_distance: how far away something small can be seen with one
// (RS_shadowFindGround). alpha: how dark they are. angles: where their light comes from, 0: from where that of the light set does.
void RS_shadowsSetSettings(float distance, float camera_distance, unsigned char alpha, const LightAngles *angles)
{
    ShadowTextures *shadows = shadow_textures;

    shadows->distance = distance;
    shadows->camera_distance = camera_distance;
    shadows->alpha = alpha;
    if (angles) {
        RS_lightAnglesToDirection(&shadows->own_direction, angles);
        shadows->has_own_light = 1;
    } else {
        shadows->has_own_light = 0;
    }
}

// Finds which way the light shines that the shadows come from. If it is very flat, it is made steeper, so that shadows do not get too long.
void RS_shadowsUpdateLight()
{
    ShadowTextures *shadows = shadow_textures;
    const Vec3 *direction = shadows->has_own_light ? &shadows->own_direction : &current_light_set->direction;

    shadows->direction = *direction;
    if (RS_abs(direction->u.values[1]) < 0.25f) { // about 14 degrees
        shadows->direction.u.values[1] = direction->u.values[1] < 0.0f ? -0.25f : 0.25f;
        RS_vec3Normalize(&shadows->direction);
    }

    float steepness = RS_abs(shadows->direction.u.values[1]);

    if (steepness < 0.005f)
        steepness = 0.005f;
    shadows->length_factor = 1.0f / steepness;
}

// Which way the light shines that the shadows come from. Only that of the light set is made steeper: one of their own is taken as it is.
const Vec3 *RS_shadowsGetLightDirection()
{
    ShadowTextures *shadows = shadow_textures;

    return shadows->has_own_light ? &shadows->own_direction : &shadows->direction;
}

}
