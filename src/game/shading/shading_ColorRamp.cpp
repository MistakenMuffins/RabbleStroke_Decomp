#include "math_asm.h"
#include "objects/object_table.h"
#include "shading/light_set.h"
#include "shading/tev.h"
#include "system/memory_heap.h"

// Draws the texture of colors along a line: each row of pixels has one color. The rows follow each other in memory, for a block of such a texture is 4 pixels
// wide.
void RS_colorRampDraw(const TextureObject *texture, const RampColors *ramp)
{
    int row_count = fn_7F639E74(texture);
    int index = 0;
    unsigned short *pixels = (unsigned short *)(GXGetTexObjData(texture) | OS_BASE_CACHED);
    unsigned short *pixel = pixels;

    for (int i = 0; i < row_count; i++) {
        float place = (float)i / (float)row_count;
        Color color;

        if (index < ramp->count - 1 && place >= ramp->places[index + 1])
            index++;
        if (index == ramp->count - 1) {
            color = ramp->colors[index];
        } else {
            float part = (place - ramp->places[index]) / (ramp->places[index + 1] - ramp->places[index]);
            RS_colorLerp(&color, &ramp->colors[index + 1], &ramp->colors[index], RS_clamp(part, 0.0f, 1.0f));
        }

        unsigned short packed = RS_packColor(color.r, color.g, color.b);
        pixel[0] = pixel[1] = pixel[2] = pixel[3] = packed;
        pixel += RAMP_WIDTH;
    }
    DCFlushRange(pixels, row_count * RAMP_WIDTH * sizeof(unsigned short));
}

// Makes a texture of colors along a line.
ColorRamp *RS_colorRampCreate(unsigned char count, const float *places, const Color *colors)
{
    ColorRamp *ramp = (ColorRamp *)RS_memAlloc(sizeof(ColorRamp), MEMORY_FLAG_CLEAR);

    ramp->pixels = RS_memAlloc(RAMP_HEIGHT * RAMP_WIDTH * sizeof(unsigned short), 6);
    fn_7F63999C(&ramp->texture, ramp->pixels, RAMP_WIDTH, RAMP_HEIGHT, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);
    ramp->count = count;
    for (unsigned int i = 0; i < count; i++) {
        ramp->places[i] = places[i];
        ramp->colors[i] = colors[i];
    }
    RS_colorRampDraw(&ramp->texture, ramp);
    return ramp;
}

// Frees colors along a line and their texture.
void RS_colorRampFree(ColorRamp *ramp)
{
    RS_textureCacheRemoveTexture(&ramp->texture);
    RS_memFree(ramp->pixels);
    RS_memFree(ramp);
}

// Does nothing. Called in every frame for the colors that lights throw on the level by height.
void RS_colorRampUpdate(ColorRamp *, float)
{
}
