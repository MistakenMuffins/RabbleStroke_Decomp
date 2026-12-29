#include "arcade/arcade.h"
#include "number_formats.h"
#include "globals.h"
#include "graphics/command_markers.h"
#include "graphics/frame_queue.h"
#include "graphics/rendering.h"
#include "graphics/side_pictures.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "main/license_screen.h"
#include "main/message_box.h"
#include "math_asm.h"
#include "models/model.h"
#include "movie/video.h"
#include "console.h"
#include "shading/texture_priority.h"
#include "system/console_reset.h"
#include "system/pad.h"

extern "C" {

// Waits until nothing is being drawn any more and the last picture is on the TV. The graphics chip forgets all textures. Always returns 1.
int RS_frameQueueWaitForLastPicture()
{
    FrameQueue *queue = tv_frame_queue;
    void *message;
    bool were_enabled = RS_disableInterrupts();

    while (queue->waiting_count > 0) {
        queue->is_waiting = true;
        OSRestoreInterrupts(were_enabled);
        OSReceiveMessage(&queue->queue, &message, OS_MESSAGE_BLOCK);
        were_enabled = RS_disableInterrupts();
    }
    OSRestoreInterrupts(were_enabled);

    int is_unused = true;

    for (int i = 0; i < queue->frame_count; i++) {
        if (queue->frames[i].state) {
            is_unused = false;
            break;
        }
    }
    if (!is_unused && !queue->is_stopped) {
        while (queue->shown_frame != queue->drawn_frame
               || queue->frames[(queue->shown_frame + queue->frame_count - 1) % queue->frame_count].state != FRAME_ON_SCREEN)
            VIWaitForRetrace();
    }
    RS_textureCacheRemoveAllTextures();
    RS_frameQueueWaitForIdle();
    return true;
}

// Ends the commands of a picture with a marker, and has it copied into its frame. With strips, this is only called for the second half.
void RS_frameQueueEndPicture(FrameQueue *queue)
{
    queue->end_time = OSGetTick();

    bool were_enabled = RS_disableInterrupts();
    void *pixels;

    queue->pictures[queue->next_picture].state = PICTURE_WAITS;
    // The number is for RS_frameQueueOnPictureDrawn, which doesn't use it.
    queue->pictures[queue->next_picture].marker = RS_commandMarkersAdd(queue->markers, RS_frameQueueOnPictureDrawn, 0x561bb3, "fifo");
    queue->next_picture = (queue->next_picture + 1) % (queue->frame_count + 1);
    if (!queue->is_direct) {
        pixels = queue->frames[queue->current].pixels;
        queue->current = (queue->current + 1) % queue->frame_count;
    } else {
        pixels = queue->frames[queue->direct_frame].pixels;
    }
    queue->waiting_count++;
    if (frame_memory)
        RS_frameMemoryEndFrame(frame_memory);
    OSRestoreInterrupts(were_enabled);
    RS_screenCopyPicture(queue->mode, pixels, queue->has_strips ? 2 : 0);
}

// The start of a retrace: shows the next frame if there is one, frees the last one and lets the chip go on with the next picture if it has waited for that.
// Also works out missed_rate: it falls while every retrace has a new frame, and is 0 after a second of that. This is an interrupt in the middle of any thread,
// so the registers for the fast conversions between numbers have to be set up.
void RS_frameQueueOnRetrace(unsigned int retrace)
{
    RS_setUpNumberFormats();

    FrameQueue *queue = tv_frame_queue;

    if (queue->is_stopped)
        return;

    unsigned int now = OSGetTick();
    int elapsed = now - queue->missed_time;

    if (queue->is_direct) {
        if (queue->pictures[queue->drawn_picture].state == PICTURE_HELD) {
            queue->direct_time = (retrace - queue->retrace) * retrace_seconds;
            RS_frameQueueShowFrame(queue, queue->frames[queue->direct_frame].pixels, retrace);
            RS_commandMarkersRelease(queue->markers, queue->pictures[queue->drawn_picture].marker);
            queue->is_held = false;
            queue->pictures[queue->drawn_picture].state = PICTURE_DONE;
            queue->drawn_picture = (queue->drawn_picture + 1) % (queue->frame_count + 1);
            queue->pictures[queue->drawn_picture].time = OSGetTick();
        }
    } else if (queue->frames[queue->shown_frame].state == FRAME_WAITS) {
        RS_frameQueueShowFrame(queue, queue->frames[queue->shown_frame].pixels, retrace);
        queue->shown_time = now;
        queue->frames[queue->shown_frame].state = FRAME_ON_SCREEN;
        if (queue->last_shown >= 0) {
            queue->frames[queue->last_shown].state = FRAME_FREE;
            if (queue->is_held) {
                RS_commandMarkersRelease(queue->markers, queue->pictures[queue->drawn_picture].marker);
                RS_frameQueueFinishPicture(queue);
                queue->is_held = false;
            }
        }
        queue->last_shown = queue->shown_frame;
        queue->shown_frame = (queue->shown_frame + 1) % queue->frame_count;

        unsigned int clock = OS_TIMER_CLOCK;
        float rate = (float)clock / (float)elapsed;

        if (rate < queue->missed_rate) {
            queue->missed_rate = rate;
            if (rate <= 1.0f) {
                queue->missed_time = now - clock;
                queue->missed_rate = 0.0f;
            }
        }
    } else if (!queue->skipped_count) {
        queue->missed_rate = (float)OS_TIMER_CLOCK / (float)elapsed;
        queue->missed_time = now;
    }
}

// The chip has finished a picture and stands before the command that copies it into its frame. It may go on at once if that frame is free. With strips,
// the first half of the next picture is copied without asking, so the frame of that one has to be free as well. Also measures how much time was left.
int RS_frameQueueOnPictureDrawn(unsigned int marker, unsigned int user)
{
    FrameQueue *queue = tv_frame_queue;
    int goes_on;

    queue->waiting_count--;
    if (queue->is_waiting) {
        queue->is_waiting = false;
        OSSendMessage(&queue->queue, 0, OS_MESSAGE_NOBLOCK);
    }
    if (frame_memory)
        RS_frameMemoryOnFrameDone(frame_memory);
    queue->draw_time = OSGetTick() - queue->pictures[queue->drawn_picture].time;
    if (queue->is_direct) {
        queue->free_time = 0.0f;
        queue->pictures[queue->drawn_picture].state = PICTURE_HELD;
        queue->is_held = true;
        return false;
    }
    goes_on = false;
    if (queue->has_strips) {
        queue->frames[queue->drawn_frame].state = FRAME_WAITS;
        queue->drawn_frame = (queue->drawn_frame + 1) % queue->frame_count;
    }
    if (queue->frames[queue->drawn_frame].state == FRAME_FREE) {
        if (queue->has_strips)
            queue->frames[queue->drawn_frame].state = FRAME_IN_WORK;
        goes_on = true;
        RS_frameQueueFinishPicture(queue);
        queue->free_time = 1.0f - game_frame_rate * (float)(int)(OSGetTick() - queue->shown_time) / (float)OS_TIMER_CLOCK;
        if (queue->free_time < 0.0f)
            queue->free_time = 0.0f;
    } else {
        queue->pictures[queue->drawn_picture].state = PICTURE_HELD;
        queue->free_time = queue->has_strips ? 0.0f : 1.0f;
        queue->is_held = true;
    }
    return goes_on;
}

}

inline void RS_setRGB(Color &color, u8 r, u8 g, u8 b)
{
    color.r = r;
    color.g = g;
    color.b = b;
}

extern "C" {

// Measures the color of a frame at a random place, at least 32 pixels away from the border, and keeps the average of the last few hundred in the mode, for
// the background of the impostors. The bytes of a frame are Y0 U Y1 V for each two pixels: they share their colors.
void RS_frameQueueMeasureColor(FrameQueue *queue, const void *pixels)
{
    int width = queue->mode->width;
    int height = queue->mode->frame_height;
    unsigned int x = (unsigned int)RS_randInt() % (width - 64) + 32;
    unsigned int y = (unsigned int)RS_randInt() % (height - 64) + 32;
    const unsigned char *bytes = (const unsigned char *)pixels;
    unsigned int place = (x + y * width) << 1;
    const unsigned char *pixel = &bytes[place];
    unsigned int u;
    unsigned int v;

    y = bytes[place]; // the brightness from here on
    if (!(x & 1)) {
        u = pixel[1];
        v = pixel[3];
    } else {
        u = pixel[-1];
        v = pixel[1];
    }

    // From brightness and colors to red, green and blue
    float r = RS_clamp(v * 1.595f + y * 1.164f - 222.657f, 0.0f, 255.0f);
    float g = RS_clamp(u * -0.391f - v * 0.813f + y * 1.164f + 135.604f, 0.0f, 255.0f);
    float b = RS_clamp(u * 2.018f + y * 1.164f - 276.748f, 0.0f, 255.0f);

    queue->color_count++;
    queue->color_sums[0] += r;
    queue->color_sums[1] += g;
    queue->color_sums[2] += b;

    Color &color = queue->mode->impostor_background;

    RS_setRGB(color, (u8)(queue->color_sums[0] / queue->color_count), (u8)(queue->color_sums[1] / queue->color_count),
              (u8)(queue->color_sums[2] / queue->color_count));
    if (queue->color_count > 500) { // what is older counts only half from now on
        queue->color_count = 250;
        queue->color_sums[0] = color.r * 250;
        queue->color_sums[1] = color.g * 250;
        queue->color_sums[2] = color.b * 250;
    }
}

// Makes the one queue. Nothing is shown until RS_frameQueueSetFrames has given it its frames.
FrameQueue *RS_frameQueueCreate(ScreenMode *mode)
{
    FrameQueue *queue = (FrameQueue *)RS_memAlloc(sizeof(FrameQueue), MEMORY_FLAG_CLEAR);

    queue->mode = mode;
    queue->is_stopped = true;
    queue->is_black = true;
    queue->color_count = 1;
    queue->unk_a8 = 1.0f;
    queue->markers = RS_commandMarkersInit(new CommandMarkers);
    tv_frame_queue = queue;
    queue->is_waiting = false;
    OSInitMessageQueue(&queue->queue, queue->messages, 1);
    VISetPreRetraceCallback(RS_frameQueueOnRetrace);
    return queue;
}

// Gives the queue its frames. With keeps_size it only goes on after a stop.
void RS_frameQueueSetFrames(FrameQueue *queue, int width, int height, int frame_count, void **frames, int has_strips, int keeps_size)
{
    queue->has_strips = has_strips;
    if (!keeps_size) {
        int i;

        queue->width = width;
        queue->height = height;
        queue->frame_count = frame_count;
        for (i = 0; i < queue->frame_count; i++) {
            queue->frames[i].state = FRAME_FREE;
            queue->frames[i].pixels = frames[i];
        }
        queue->drawn_frame = 0;
        queue->shown_frame = queue->drawn_frame;
        queue->last_shown = -1;
        queue->current = 0;
        for (i = 0; i < queue->frame_count + 1; i++)
            queue->pictures[i].state = PICTURE_DONE;
        queue->next_picture = 0;
        queue->drawn_picture = queue->next_picture;
        queue->is_held = false;
        queue->missed_time = OSGetTick();
        queue->skipped_count = 10;
        queue->retrace = 0;
        queue->black_count = 0;
        queue->color_count = 32;
        queue->color_sums[0] = queue->color_sums[1] = queue->color_sums[2] = queue->color_count * 128.0f; // grey, until some frames are measured
    }
    queue->is_stopped = false;
    queue->missed_rate = 0.0f;
}

// How many seconds the game should go on for its next picture: 1 / (retraces in a second - those that found no new frame), at least one retrace and at
// most ten. While a frame is given away: how long the last picture was shown.
float RS_frameQueueGetFrameTime()
{
    FrameQueue *queue = tv_frame_queue;
    float seconds;

    if (queue->skipped_count) {
        queue->skipped_count--;
        queue->missed_rate = 0.0f;
        return retrace_seconds;
    }
    if (!queue->is_direct)
        seconds = 1.0f / (game_frame_rate - RS_min(queue->missed_rate, game_frame_rate * 0.5f));
    else
        seconds = queue->direct_time;
    return RS_clamp(seconds, retrace_seconds, retrace_seconds * 10.0f);
}

// Stops showing frames. is_black: and makes the TV black.
void RS_frameQueueStop(int is_black)
{
    FrameQueue *queue = tv_frame_queue;

    if (is_black && !queue->is_black) {
        fn_8002D470(true);
        fn_8002D2D4();
        VIWaitForRetrace();
        queue->is_black = true;
    }
    queue->is_stopped = true;
}

// Whether the TV is kept black at the moment.
bool RS_frameQueueIsBlack()
{
    return tv_frame_queue->is_black != 0;
}

// Waits until the graphics chip has done all commands. Returns how long that took, in ticks of OSGetTick.
u32 RS_frameQueueWaitForIdle(void)
{
    FrameQueue *queue = tv_frame_queue;
    unsigned int start = OSGetTick();
    bool were_enabled = RS_disableInterrupts();

    queue->is_idle = 0;
    queue->idle_marker = RS_commandMarkersAdd(queue->markers, RS_frameQueueOnIdle, 0x5643187, "stalluntilidle"); // the number is never used
    OSRestoreInterrupts(were_enabled);
    while (!queue->is_idle) {
    }
    return OSGetTick() - start;
}

// Called when the graphics chip has done the commands that RS_frameQueueWaitForIdle waits for.
int RS_frameQueueOnIdle(unsigned int, unsigned int)
{
    tv_frame_queue->is_idle = 1;
    return 1;
}

// Waits until the game may make commands for the next picture: the graphics chip is behind by less than two pictures (or three, without a movie), and the
// place for the next one is free.
void RS_frameQueueWaitForRoom(FrameQueue *queue)
{
    int most = 2;

    RS_meshDrawEndFrame();
    fn_8001FFE8();
    if (RS_vidManagerIsEmpty())
        most = 3;

    unsigned int start = OSGetTick();

    RS_waitForPictures(queue, most);
    while (queue->pictures[queue->next_picture].state != PICTURE_DONE)
        VIWaitForRetrace();
    queue->wait_time = OSGetTick() - start;
    fn_7F63749C();
}

// Gives away the frame that is not on the screen, and its size. Until RS_frameQueueTakeBackFrame nothing is drawn into the frames, and the TV shows what the caller writes.
// Returns 0 if the picture is drawn in two halves, no frame is on the screen or a frame has been given away already.
void *RS_frameQueueLendFrame(unsigned int *size)
{
    FrameQueue *queue = tv_frame_queue;

    *size = 0;
    if (!queue->has_strips && !queue->is_direct) {
        RS_frameQueueWaitForLastPicture();

        int shown;

        for (shown = 0; shown < queue->frame_count; shown++) {
            if (queue->frames[shown].state == FRAME_ON_SCREEN)
                break;
        }
        if (shown != queue->frame_count) {
            queue->is_direct = 1;
            queue->direct_frame = shown;
            *size = queue->RS_getFrameSize();
            return queue->frames[1 - shown].pixels;
        }
    }
    return 0;
}

// Takes back the frame that RS_frameQueueLendFrame has given away.
void RS_frameQueueTakeBackFrame()
{
    FrameQueue *queue = tv_frame_queue;

    RS_frameQueueWaitForLastPicture();
    queue->is_direct = 0;
}

// Returns the frame that is on the screen, or 0 if there is none. The data cache forgets it, so that it can be read.
void *RS_frameQueueGetShownFrame()
{
    FrameQueue *queue = tv_frame_queue;
    int size = queue->RS_getFrameSize();
    void *pixels;

    if (!queue->is_direct) {
        int shown;

        for (shown = 0; shown < queue->frame_count; shown++) {
            if (queue->frames[shown].state == FRAME_ON_SCREEN)
                break;
        }
        if (shown == queue->frame_count) {
            RS_debugPrint("\x1b[31m%s();: on screen xfb not found...\n\x1b[30m", "cgxBuffering_GetOnScreenXFB");
            return 0;
        }
        pixels = queue->frames[shown].pixels;
    } else {
        pixels = queue->frames[queue->direct_frame].pixels;
    }
    DCInvalidateRange(pixels, size);
    return pixels;
}

// Shows a frame from this retrace on. If the TV is black it gets a picture again with the third frame.
void RS_frameQueueShowFrame(FrameQueue *queue, void *pixels, unsigned int retrace)
{
    queue->retrace = retrace;
    if (queue->is_black && queue->black_count++ > 1) {
        fn_8002D470(0);
        queue->is_black = 0;
    }
    RS_frameQueueMeasureColor(queue, pixels);
    fn_8002D404(pixels);
    fn_8002D2D4();
}

// The graphics chip has finished a picture: it goes on with the next one, and the frame can be shown. With two halves for each frame RS_frameQueueOnPictureDrawn looks after the
// frame.
void RS_frameQueueFinishPicture(FrameQueue *queue)
{
    queue->pictures[queue->drawn_picture].state = PICTURE_DONE;
    queue->drawn_picture = (queue->drawn_picture + 1) % (queue->frame_count + 1);
    queue->pictures[queue->drawn_picture].time = OSGetTick();
    if (!queue->has_strips) {
        queue->frames[queue->drawn_frame].state = FRAME_WAITS;
        queue->drawn_frame = (queue->drawn_frame + 1) % queue->frame_count;
    }
}

}
