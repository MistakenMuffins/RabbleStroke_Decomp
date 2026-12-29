#include "console.h"
#include "graphics/depth_picture.h"
#include "graphics/frame_queue.h"
#include "graphics/viewport.h"
#include "objects/object_table.h"

#define CACHED_DEPTH_BUFFER 0x88400000

extern "C" {

// The thread that makes pictures of the depth buffer. They have the upper 16 of a depth's 24 bits for each pixel, the lower byte first, in blocks of 4 x 4 pixels: in a
// texture of the format GX_TF_IA8 that is the brightness, and the lower byte the alpha.
//
// With antialiasing the depth buffer has only 16 bits for each depth, too, but in steps that are finer far away (DEPTH_FINER_FAR_3). The picture has equal steps, so each
// depth is turned into one with 24 bits first.
//
// The console's hardware lets the processor read the picture that the graphics chip is working on, which lies in the chip's own memory, as if it were normal memory. It
// starts at 0x08000000, and bit 22 (0x00400000) chooses the depths instead of the colors: 0x08400000. A whole picture is read here, and through the cache the processor
// gets several words at once. The console has that range switched off, since it has no normal memory there: RS_depthBufferMap switches it on before and RS_depthBufferUnmap off after.
void RS_depthPictureThread(void *)
{
    const unsigned int *depth_buffer = (const unsigned int *)CACHED_DEPTH_BUFFER;

    for (;;) {
        OSSuspendThread(OSGetCurrentThread());

        DepthPicture *picture = &depth_pictures[current_depth_picture];
        unsigned char *pixels = (unsigned char *)picture->pixels;
        unsigned int width = picture->width;
        unsigned int height = picture->height;

        RS_depthBufferMap(); // the depth buffer can be read from here on

        unsigned char *to = pixels;

        for (unsigned int block_y = 0; block_y < height; block_y += 4) {
            for (unsigned int block_x = 0; block_x < width; block_x += 4) {
                for (unsigned int y = block_y; y < block_y + 4; y++) {
                    for (unsigned int x = block_x; x < block_x + 4; x++) {
                        // Every second pixel of every second line; a line of the buffer has 1024 words
                        unsigned int depth = depth_buffer[(y << 11) + (x << 1)];
                        int mantissa = depth & 0xfff;
                        depth = depth >> 12 & 15;
                        int high = -1 << (24 - depth);
                        int shift = 0;

                        if (depth != 12)
                            shift = 11 - depth;

                        int value = mantissa << shift | high;

                        *to++ = value >> 8;
                        *to++ = value >> 16;
                    }
                }
            }
        }
        RS_depthBufferUnmap();
        DCFlushRange(pixels, width * height * 2);
        picture->is_waiting = 0;
        RS_commandMarkersRelease(tv_frame_queue->markers, picture->marker);
    }
}

// Sets up the pictures of the depth buffer and starts the thread that makes them.
void RS_depthPicturesInit()
{
    next_depth_picture = 0;
    RS_memClear(depth_pictures, sizeof(depth_pictures));
    depth_picture_thread = RS_gsysCreateThread(2, 0x2000, 14, RS_depthPictureThread);
    RS_gsysStartThread(depth_picture_thread, 0);
}

// Has a picture of the depth buffer made in the memory of a texture, half as wide and high as what is drawn. The graphics chip stops when it gets to this
// place, until the thread has done it.
void RS_depthPictureRequest(TextureObject *texture)
{
    FrameQueue *queue = tv_frame_queue;
    DepthPicture *picture = &depth_pictures[next_depth_picture];

    picture->width = fn_7F639E64(texture);
    picture->height = fn_7F639E74(texture);
    picture->pixels = (unsigned short *)(GXGetTexObjData(texture) | OS_BASE_CACHED);
    picture->is_waiting = 1;
    RS_textureCacheInvalidateTexture(texture);

    bool were_enabled = RS_disableInterrupts();

    picture->marker = RS_commandMarkersAdd(queue->markers, RS_depthPictureOnMarker, next_depth_picture, "z16");
    OSRestoreInterrupts(were_enabled);
    next_depth_picture = (next_depth_picture + 1) % DEPTH_PICTURE_COUNT;
}

// The graphics chip has got to a place where a picture of the depth buffer is to be made: wakes the thread that does it. The chip waits there.
int RS_depthPictureOnMarker(unsigned int, unsigned int user)
{
    Thread *thread = depth_picture_thread;

    current_depth_picture = user;
    OSResumeThread(RS_threadGetOSThread(thread));
    return 0;
}

// Lets the processor read the graphics chip's depth buffer through its cache, at 0x88400000 (why there: see RS_depthPictureThread).
//
// The processor has four pairs of registers that each open a range of addresses for data. This one, the third, opens 32 MB outside of RS_depthPictureThread; here it is made
// 256 MB large, so that 0x88400000 lies in it. The two numbers are the hardware's own format for such a range:
//   0x82001FFF   the address 0x82000000 as the processor sees it, the size (0x7FF: 256 MB) and that the game may use it (the lowest two bits)
//   0x02000002   the physical address behind it, 0x02000000, and that reading and writing are allowed (2)
// With 256 MB the processor only looks at the first digit of the address, so the range is all of 0x80000000 to 0x8FFFFFFF.
// Interrupts are off meanwhile, so that nothing else runs while the range is being changed. RS_depthBufferUnmap makes it small again.
void RS_depthBufferMap()
{
    bool were_enabled = RS_disableInterrupts();

    RS_setDataBlock2(0x82001fff, 0x02000002);
    OSRestoreInterrupts(were_enabled);
}

// Takes the graphics chip's depth buffer away from the processor's cache again: undoes RS_depthBufferMap, which says what the two numbers mean.
//
//   0x820003FF   the same address 0x82000000, but the size is 0xFF: 32 MB, which does not reach the depth buffer
void RS_depthBufferUnmap()
{
    bool were_enabled = RS_disableInterrupts();

    RS_setDataBlock2(0x820003ff, 0x02000002);
    OSRestoreInterrupts(were_enabled);
}

}
