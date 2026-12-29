#include "graphics/frame_queue.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "system/pad.h"

enum {
    FILTER_SIZE = 7, // the numbers of the filter against flicker, see RS_screenMakeFilter
    SEAM_LINES = 2 // so many lines of each half of a picture belong to the other half
};

// Changes between 50 and 60 Hz on a console with the European video modes.
void RS_screenSet60Hz(ScreenMode *mode, int is_on)
{
    if (mode->is_60hz != (u8)is_on) {
        mode->is_60hz = is_on;
        mode->format = mode->is_60hz ? SCREEN_FORMAT_PAL_60HZ : SCREEN_FORMAT_PAL;
        RS_setScreenSize(mode, mode->width, mode->height, mode->border_top, mode->border_bottom, mode->picture_height, mode->frame_count,
            mode->has_strips ? SCREEN_HAS_STRIPS : 0);
    }
}

// Copies the finished picture into a frame for the TV, stretched to its height and with the filter against flicker. A picture that is higher than the
// graphics chip's memory is drawn in two halves, which are copied one after the other: strip 1 is the upper half, strip 2 the lower one, 0 is the whole
// picture. If the half is an odd number of lines, the upper one gets one more and the lower one has one less. Both are drawn with some lines of the other
// half at the seam (RS_viewportApply): the filter needs them, but they don't go into the frame.
void RS_screenCopyPicture(ScreenMode *mode, void *frame, int strip)
{
    unsigned char filter[FILTER_SIZE];

    RS_shadingResetMaterial(shading_state);
    GXSetPixelFmt(mode->pixel_format, DEPTH_LINEAR);
    if (mode->pixel_format == PIXELS_RGBA6_DEPTH_24)
        fn_7F63BF04(1); // only what is written is cleared, so the alpha has to be, too
    GXSetZMode(0, PASSES_ALWAYS, 1);
    RS_memCopy(filter, mode->is_progressive ? mode->progressive_filter : mode->filter, sizeof(filter));
    if (mode->brightness < 1.0f) {
        // The numbers of the filter are 64 together. With less, the picture gets darker: this much is taken away, from the first ones on.
        unsigned int rest = (unsigned int)((1.0f - mode->brightness) * 64.0f);

        for (unsigned int i = 0; i < FILTER_SIZE; i++) {
            if (filter[i] <= rest) {
                rest -= filter[i];
                filter[i] = 0;
            } else {
                filter[i] -= rest;
                break;
            }
        }
    }
    fn_7F638B60(0, 0, 1, filter);

    int height;

    if (strip)
        height = mode->height >> 1;
    else
        height = mode->height;

    float scale;
    unsigned int line_count;

    // A picture of 304 lines in the frame of 352 lines for PAL is stretched by one line more.
    if (mode->height == 304 && mode->frame_height == 352 && mode->aligned_height == 356) {
        scale = fn_7F6387E4(304, 353);
        line_count = fn_7F638754(mode->height, scale);
    } else {
        scale = fn_7F6387E4(mode->height, mode->frame_height);
        line_count = fn_7F638754(mode->height, scale);
    }

    int is_odd = height & 1;

    fn_7F638A1C(scale);
    fn_7F638574(mode->width, line_count);
    switch (strip) {
    case 1:
        if (is_odd)
            height++;
        fn_7F6386FC(GX_CLAMP_TOP);
        fn_7F63847C(0, 0, mode->width, height);
        fn_7F638D7C(frame, 1);
        // The first lines of the lower half are not needed: they are only cleared.
        fn_7F6386FC(GX_CLAMP_TOP | GX_CLAMP_BOTTOM);
        fn_7F63847C(0, height, mode->width, SEAM_LINES);
        fn_7F638D7C(mode->seam_pixels, 1);
        break;
    case 2: {
        unsigned char *pixels = (unsigned char *)frame;
        unsigned int upper_size = (mode->frame_height >> 1) * mode->width * 2; // of the upper half, two bytes for each pixel

        if (is_odd) {
            height--;
            upper_size += mode->width * 2;
        }
        fn_7F6386FC(GX_CLAMP_BOTTOM);
        fn_7F63847C(0, SEAM_LINES, mode->width, height);
        fn_7F638D7C(&pixels[upper_size], 1);
        fn_7F6386FC(GX_CLAMP_TOP | GX_CLAMP_BOTTOM);
        fn_7F63847C(0, 0, mode->width, SEAM_LINES);
        fn_7F638D7C(mode->seam_pixels, 1);
        break;
    }
    default:
        fn_7F63847C(0, 0, mode->width, height);
        fn_7F638D7C(frame, 1);
        break;
    }
    fn_7F63BF04(0);
    fn_7F6377FC();
}

static inline void *RS_getPicturePixels(const volatile ScreenMode *mode)
{
    return mode->picture_pixels;
}

// Clears what the graphics chip draws into, and with it memory for a frame, or a buffer that is freed again if memory is 0. The picture is copied twice: the
// first copy still has what was there before, and clears it behind itself.
inline void RS_clearScreen(ScreenMode *mode, void *memory)
{
    void *frame;
    if (!memory)
        frame = RS_memAlloc(TV_WIDTH * TV_HEIGHT * 2, 6);
    else
        frame = memory;

    fn_7F638A1C(1.0f);
    fn_7F638574(TV_WIDTH, TV_HEIGHT);
    GXSetPixelFmt(mode->pixel_format, DEPTH_LINEAR);
    GXSetZMode(false, PASSES_ALWAYS, true);
    fn_7F63BED8(true);
    fn_7F63BF04(true);
    fn_7F638B60(false, 0, false, 0);
    fn_7F63847C(0, 0, TV_WIDTH, TV_HEIGHT);
    fn_7F638D7C(frame, true);
    fn_7F638D7C(frame, true);
    fn_7F63BF04(false);
    RS_frameQueueWaitForIdle();
    if (!memory)
        RS_memFree(frame);
}

// Clears the screen, and places the frames of a screen mode in its memory. The texture for effects over the whole picture comes after them.
void RS_screenPlaceFrames(ScreenMode *mode)
{
    mode->aligned_height = (mode->frame_height + 3) & ~3;
    if (mode->aligned_height == 352)
        mode->aligned_height += 4; // for the line more in RS_screenCopyPicture
    mode->frame_size = mode->aligned_height * mode->width * 2;

    char *memory = (char *)mode->memory;
    RS_clearScreen(mode, memory);

    for (unsigned int i = 0; i < mode->frame_count; i++) {
        mode->frames[i] = memory;
        memory += mode->frame_size;
    }
    RS_textureCacheRemoveTexture(&mode->picture);
    if (mode->picture_height) {
        mode->picture_pixels = memory;
        fn_7F63999C(&mode->picture, RS_getPicturePixels(mode), mode->width, mode->picture_height, GX_TF_RGB565, WRAP_CLAMP, WRAP_CLAMP, 0);
    } else {
        mode->picture_pixels = 0;
    }
}

// Sets up the video hardware for the size of the picture. What the borders take is not shown at all.
void RS_screenSetupVideo(ScreenMode *mode)
{
    int kind;

    mode->has_half_lines = (unsigned int)(mode->frame_height + mode->border_top + mode->border_bottom) < 300;
    if (!mode->has_half_lines)
        kind = mode->is_progressive ? 2 : 1;
    else
        kind = 0;
    mode->render_mode = *video_modes[mode->format][kind];

    mode->render_mode.y += mode->border_top;
    int border = mode->border_top + mode->border_bottom;
    mode->render_mode.height -= mode->has_half_lines ? border * 2 : border;
    mode->render_mode.frame_buffer_width = mode->width;
    mode->render_mode.frame_buffer_height = mode->frame_height;

    fn_8002CAAC(&mode->render_mode);
    fn_8002D2D4();
    VIWaitForRetrace();
    VIWaitForRetrace();
}

// Returns the picture on the TV.
ScreenMode *RS_screenGet()
{
    return current_screen;
}

// Sets up the picture on the TV. Progressive mode only exists for NTSC.
ScreenMode::ScreenMode(int video_format, int most_width, int most_height, bool starts_progressive)
{
    RS_memClear(this, sizeof(ScreenMode));
    current_screen = this;
    if (video_format == SCREEN_FORMAT_PAL || video_format == SCREEN_FORMAT_PAL_60HZ)
        starts_progressive = false;

    RS_screenMakeFilter(this, filter, 0.35f);
    RS_screenMakeFilter(this, progressive_filter, 0.25f);
    RS_memCopy(sample_pattern, antialiasing_pattern, sizeof(sample_pattern));
    is_progressive = starts_progressive;
    max_width = most_width;
    max_height = most_height;
    pixel_format = PIXELS_RGB8_DEPTH_24;
    format = video_format;
    unk_10 = frame_count = 2;
    is_60hz = video_format == SCREEN_FORMAT_PAL_60HZ;
    border_top = border_bottom = 0;
    aspect = 4.0f / 3.0f;
    brightness = 1.0f;
    memory_size = max_width * max_height * 4; // two frames with two bytes for each pixel
    memory = RS_memAlloc(memory_size, 14);
    seam_pixels = RS_memAlloc(SEAM_SIZE, 6);
    queue = RS_frameQueueCreate(this);
    viewport = new Viewport;
    viewport->has_dither = true;
}

// The same for the other parts of the game.
void RS_screenClear(ScreenMode *mode, void *memory)
{
    RS_clearScreen(mode, memory);
}

// Gives the picture another size.
void RS_screenSetSize(ScreenMode *mode, u16 width, u16 height, u16 border_top, u16 border_bottom, int picture_height, u8 frame_count,
    int flags)
{
    RS_setScreenSize(mode, width, height, border_top, border_bottom, picture_height, frame_count, flags);
}

// Called before a frame is drawn: waits until the commands for the next picture may be made. Its lower half (strip 2) goes on without that.
void RS_screenStartFrame(ScreenMode *mode, unsigned int strip)
{
    if (strip <= 1)
        RS_frameQueueWaitForRoom(mode->queue);
}

// The commands of a picture or of a half are made: the upper half is only copied into the frame, else the frame is complete and gets shown.
void RS_screenEndFrame(ScreenMode *mode, int strip)
{
    if (strip == 1)
        RS_screenCopyPicture(mode, RS_screenGetCurrentFrame(mode), 1);
    else
        RS_frameQueueEndPicture(mode->queue);
}

// Returns the memory of the frame that is made now.
void *RS_screenGetCurrentFrame(ScreenMode *mode)
{
    return mode->queue->frames[mode->queue->current].pixels;
}

// Sets the shape of the TV: 4:3 or 16:9. The game only uses 4:3.
void RS_screenSetWide(ScreenMode *mode, int is_wide)
{
    if (!is_wide)
        mode->aspect = 4.0f / 3.0f;
    else
        mode->aspect = 16.0f / 9.0f;
}

// Sets what the graphics chip keeps for each pixel, for clearing the screen and copying it.
void RS_screenSetPixelFormat(ScreenMode *mode, int pixel_format)
{
    mode->pixel_format = pixel_format;
}

// Sets how bright the picture on the TV is: 0 is black, 1 as it was drawn.
void RS_screenSetBrightness(ScreenMode *mode, float brightness)
{
    mode->brightness = brightness;
}

// Turns progressive mode on or off.
void RS_screenSetProgressive(ScreenMode *mode, int is_on)
{
    if (mode->is_progressive != (u8)is_on) {
        mode->is_progressive = is_on;
        RS_screenSetupVideo(mode);
    }
}

// Makes the filter that mixes every line with the ones above and below, so that thin lines don't flicker. Its first two numbers are for the line above, the
// middle three for the line itself and the last two for the line below: these outer four get this part of 64 together, the middle ones the rest. What
// rounding loses is added to filter[4], so that all seven are 64 together, which keeps the picture as bright as it is: 5 5 13 13 18 5 5 with the game's 0.35.
void RS_screenMakeFilter(ScreenMode *, u8 *filter, float strength)
{
    // 64 / 3 and 64 / 4
    filter[2] = filter[3] = filter[4] = (u8)((1.0f - strength) * 21.333334f);
    filter[0] = filter[1] = filter[5] = filter[6] = (u8)(strength * 16.0f);

    u8 sum = 0;
    for (u8 i = 0; i < FILTER_SIZE; i++)
        sum += filter[i];
    filter[4] += 64 - sum;
}
