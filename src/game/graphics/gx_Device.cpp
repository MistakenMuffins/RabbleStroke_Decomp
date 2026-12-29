#include "console.h"
#include "graphics/rendering.h"
#include "graphics/view.h"
#include "hud/pause.h"
#include "main/main_loop.h"
#include "math_asm.h"
#include "objects/object_table.h"

enum { BLOCK_SIZE = 4 }; // the pixels of a texture are in blocks of 4 x 4

// Turns a frame for the TV into a texture of 16 bit colors (GX_TF_RGB565). The bytes of a frame are Y0 U Y1 V for each two pixels: every pixel has its own
// brightness (Y), but only one of U and V. The other one is taken from the pixel beside it. aligned_height: height rounded up to whole blocks, or more; the
// lines after height are black.
void RS_frameCopierMakeTexture(FrameCopier *, void *pixels, void *frame, int width, int height, int aligned_height)
{
    unsigned short *texture = (unsigned short *)pixels;
    const unsigned char *video = (const unsigned char *)frame;
    int pixel = 0;

    for (int block_y = 0; block_y < height; block_y += BLOCK_SIZE) {
        for (int block_x = 0; block_x < width; block_x += BLOCK_SIZE) {
            for (int y = block_y; y < block_y + BLOCK_SIZE; y++) {
                for (int x = block_x; x < block_x + BLOCK_SIZE; x++) {
                    const unsigned char *source = &video[(y * width + x) * 2];
                    float r;
                    float g;
                    float b;

                    if (y < height) {
                        unsigned char brightness = source[0];
                        unsigned char u;
                        unsigned char v;

                        if ((x ^ 1) & 1) { // the first one of two pixels
                            u = source[1];
                            v = x < width - 1 ? source[3] : source[-1];
                        } else {
                            u = x > 0 ? source[-1] : source[3];
                            v = source[1];
                        }

                        // From brightness and colors to red, green and blue
                        r = RS_clamp(v * 1.595f + brightness * 1.164f - 222.657f, 0.0f, 255.0f);
                        g = RS_clamp(u * -0.391f - v * 0.813f + brightness * 1.164f + 135.604f, 0.0f, 255.0f);
                        b = RS_clamp(u * 2.018f + brightness * 1.164f - 276.748f, 0.0f, 255.0f);
                    } else {
                        r = g = b = 0.0f;
                    }
                    texture[pixel++] = ((unsigned char)r & 0xf8) << 8 | ((unsigned char)g & 0xfc) << 3 | (unsigned char)b >> 3;
                }
            }
        }
    }
    DCFlushRange(pixels, width * aligned_height * 2);
}

// Makes the object that starts and ends the frames outside of a level.
FrameCopier::FrameCopier()
{
    RS_memClear(this, sizeof(FrameCopier));
    frame_copier = this;
}

// Starts the next picture of a loop of its own: a pause or a loading screen. Returns for how many seconds the picture is.
float RS_frameCopierStartFrame(FrameCopier *)
{
    float seconds = RS_frameQueueGetFrameTime();

    RS_memFreeDue();
    RS_consoleResetUpdate();
    RS_padRead();
    return seconds;
}

extern "C" {

// Draws the picture of a loop of its own, a pause or a loading screen, and shows it. draw is called for each strip.
void RS_frameCopierDrawFrame(FrameCopier *, void (*draw)(Viewport *viewport))
{
    ScreenMode *mode = RS_screenGet();
    Renderer *renderer = main_renderer;
    Viewport *viewport = mode->viewport;
    u8 first;
    u8 last;

    RS_screenStartFrame(mode, 0);
    RS_renderGetStripRange(renderer, &first, &last);
    for (u8 strip = first; strip <= last; strip++) {
        RS_viewportPush(viewport, strip, 0);
        if (draw)
            draw(viewport);
        RS_viewportPop(viewport);
        RS_debugTextStartFrame();
        RS_screenEndFrame(mode, strip);
    }
}

}
