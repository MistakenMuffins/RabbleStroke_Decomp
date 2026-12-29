// Viewports: the part of the screen a view is drawn to.
#ifndef VIEWPORT_H
#define VIEWPORT_H

#include "common.h"
#include "graphics_library.h"
#include "graphics/picture_settings.h"
#include "shading/texture_priority.h"

struct FrameQueue; // frame_queue.h

struct ViewCamera;
struct Viewport;

extern "C" void RS_viewportUpdatePixels(Viewport *viewport); // works out x, y, width and height

// ScreenMode::format
enum {
    SCREEN_FORMAT_NTSC = 0,
    SCREEN_FORMAT_PAL = 1, // 50 Hz, with more lines
    SCREEN_FORMAT_PAL_60HZ = 2
};

struct ScreenMode;

enum {
    TV_WIDTH = 640, // the most that a TV shows
    TV_HEIGHT = 528,
    PAL_LINES = 48, // so many lines are added to the picture for PAL
    SEAM_SIZE = 640 * 2 * 2 // two lines
};

// The flags of RS_screenSetSize.
enum {
    SCREEN_HAS_STRIPS = 1,
    SCREEN_KEEPS_SIZE = 2 // the size is the same, so the frames and the video mode can stay
};

// The picture on the TV, and the memory for its frames (0xd8 bytes).
struct ScreenMode {
    int format; // SCREEN_FORMAT_...
    float aspect; // width of the picture through its height
    unsigned short border_top; // black lines above the picture
    unsigned short border_bottom; // and below it
    unsigned short max_width;
    unsigned short max_height;
    unsigned char unk_10; // always 2, never read
    unsigned char unk_11;
    unsigned short width;
    unsigned short frame_height; // a height as well: that of a frame, which has more lines than the picture for PAL
    unsigned short aligned_height; // that rounded up to a multiple of 4
    unsigned short height;
    unsigned char frame_count;
    unsigned char has_strips; // the picture is drawn in two halves, the upper one first
    unsigned char has_half_lines; // whether the frame has less than 300 lines with its borders
    unsigned char is_progressive;
    unsigned char is_60hz; // on a console with the European video modes
    unsigned char unk_1f;
    int memory_size;
    void *memory; // for the frames
    int frame_size;
    void *frames[2];
    float brightness; // below 1 the two filters are weakened
    unsigned char sample_pattern[12][2]; // for antialiasing
    unsigned char filter[7]; // mixes each line with the ones around it, against flicker
    unsigned char progressive_filter[7]; // the same for progressive mode
    unsigned char unk_5e[2];
    int picture_height; // of the texture; 0: there is none
    void *picture_pixels; // behind the frames
    TextureObject picture; // what is on the screen, for effects over the whole picture
    int pixel_format; // PIXELS_...
    GXRenderModeObj render_mode;
    FrameQueue *queue;
    Viewport *viewport; // the whole screen
    void *seam_pixels; // two lines where the halves of the picture meet, when it is drawn in two parts
    Color impostor_background; // the pictures of small models are cleared with it (RS_impostorUpdatePicture)

    ScreenMode(int video_format, int most_width, int most_height, bool starts_progressive) NAMED(ScreenMode__ctor);

    int RS_isProgressive() { return is_progressive != 0; }
    int RS_is60Hz() { return is_60hz != 0; }
};

// As parts of the screen or viewport, 0 to 1.
struct ScreenArea {
    float y;
    float x;
    float width;
    float height;
};

enum { VIEWPORT_PROJECTION_COUNT = 5, VIEWPORT_FOG_COUNT = 5 }; // how many fit into the two stacks of a viewport

// The kinds of a projection, with the numbers of fn_7F63C390.
enum {
    PROJECTION_PERSPECTIVE = 0, // what is far away looks smaller
    PROJECTION_ORTHOGRAPHIC = 1 // everything keeps its size: for flat pictures
};

struct Viewport {
    unsigned char in_pixels; // the area below is not used
    unsigned char has_dither; // the steps between similar colors are hidden
    unsigned char writes_alpha; // what is drawn also sets the alpha of the picture
    unsigned char writes_color; // the same for its color
    int pixel_format; // PIXELS_...
    int z_format; // how the depth is stored: the second parameter of GXSetPixelFmt
    ScreenArea area; // its part of the screen, unless in_pixels is set
    float near_depth; // what is drawn gets depths from here
    float far_depth; // to here
    unsigned short x;
    unsigned short y;
    unsigned short width;
    unsigned short height;
    unsigned char has_border; // nothing is drawn at its edges
    unsigned char border; // so many pixels wide
    unsigned char unk_2e[2];
    ScreenArea scissor; // the only part of the viewport that is drawn into, with use_scissor
    unsigned char use_scissor;
    unsigned char unk_41;
    unsigned short strip_top; // the first line of the half of the screen that is drawn
    unsigned char has_fixed_alpha; // everything that is drawn leaves the alpha below
    unsigned char fixed_alpha;
    unsigned char is_for_texture; // 1 for viewports whose picture becomes a texture; never read
    unsigned char unk_47;
    float projections[VIEWPORT_PROJECTION_COUNT][4][4]; // a stack
    int projection_types[VIEWPORT_PROJECTION_COUNT]; // PROJECTION_...
    unsigned int projection_count;
    FogSettings fogs[VIEWPORT_FOG_COUNT]; // a stack as well
    unsigned char fog_count;
    unsigned char unk_1f1[0x1f4 - 0x1f1];
    const char *alpha_user; // what writes into the alpha of the picture now ("blooming", "volumetric shadows"), or 0
    unsigned char last_strip; // the half of the screen that it was used for last, see RS_viewportPush
    unsigned char unk_1f9[0x1fc - 0x1f9];
    ScreenMode *mode;
    ViewCamera *camera; // of the view that is drawn into it, can be 0

    Viewport() NAMED(Viewport__ctor);

    void RS_setDither(int is_on) { has_dither = is_on; }
    void RS_setForTexture(int is_on) { is_for_texture = is_on; }
    void RS_setZFormat(int format) { z_format = format; }

    int RS_isWritingAlpha() { return writes_alpha != 0; }

    bool RS_hasFixedAlpha() const
    {
        if (!has_fixed_alpha)
            return false;
        return true;
    }

    unsigned short RS_getX()
    {
        RS_viewportUpdatePixels(this);
        return x;
    }

    unsigned short RS_getY()
    {
        RS_viewportUpdatePixels(this);
        return y;
    }

    unsigned short RS_getWidth()
    {
        RS_viewportUpdatePixels(this);
        return width;
    }

    unsigned short RS_getHeight()
    {
        RS_viewportUpdatePixels(this);
        return height;
    }
};

// A viewport whose picture is copied into textures (0x25c bytes).
struct TextureViewport : Viewport {
    TextureObject textures[2];
    float blur; // these two are for RS_viewportBlurTexture
    unsigned char blur_count; // not a count, but its brightness: how much brighter the blurred picture gets
    unsigned char unk_249;
    unsigned short width; // of the textures
    unsigned short height;
    Color color; // its opacity changes at random between the next two
    unsigned char lowest_alpha;
    unsigned char highest_alpha;
    unsigned char has_colors; // else only 8 bits for each pixel
    unsigned char unk_255[0x258 - 0x255];
    void *pixels;

    TextureViewport() NAMED(TextureViewport__ctor);
    ~TextureViewport();
    void RS_setSize(unsigned short width, unsigned short height, unsigned char has_colors) NAMED(TextureViewport__RS_setSize); // makes the textures
    void RS_setHalfSize(unsigned char has_colors) NAMED(TextureViewport__RS_setHalfSize); // half as wide and high as the screen
    void RS_setFullSize(unsigned char has_colors) NAMED(TextureViewport__RS_setFullSize);
    void RS_update(float seconds) NAMED(TextureViewport__RS_update);
    void RS_setAlphas(unsigned char lowest, unsigned char highest) NAMED(TextureViewport__RS_setAlphas);
    void RS_setBlur(float new_blur, unsigned char count)
    {
        blur = new_blur;
        blur_count = count;
    }
};

// A color over the whole picture of a view, see RS_screenTintSet and RS_screenTintFlash.
struct ScreenTint {
    Color color;
    float opacity; // 0: there is none
    float speed; // how much of it goes away in a second
    unsigned char fades_away; // it is a flash (RS_screenTintFlash), which is added to the picture
    unsigned char unk_d[0x10 - 0xd];
};

// What the effects need that change the finished picture (shading/).
struct PictureMemory {
    void *pixels_copy; // the memory that RS_postFxAllocCopyBuffer takes, one or three bytes for each pixel
    int pixels_copy_size;
    int pixel_count;
    unsigned char has_three_bytes; // for each pixel, else one
    unsigned char unk_d[0x10 - 0xd];
    // From here on to alpha_texture: what RS_postFxCreateViewTextures makes of pixels_copy. "Half": half as wide and high as a view.
    unsigned char *view_pixels[2]; // for each view, if has_three_bytes; else both are the same as pixels
    unsigned char *pixels; // for pictures that are only needed for a short time
    unsigned char *half_pixels;
    TextureObject motion_blur_textures[2]; // for each view: its view_pixels
    TextureObject half_texture; // half_pixels
    TextureObject unk_80; // half_pixels as well, of 128 x 128; never drawn with
    TextureObject picture_texture; // the picture as it is before the simple shapes are drawn (RS_postInstanceRenderViewport)
    TextureObject depth_texture; // half_pixels, with two bytes for each pixel: brightness and alpha
    TextureObject alpha_texture; // the alpha of the picture, for a short time: distances for volumetric fogs (RS_volumetricFogDrawInside), volumetric shadows (RS_volumetricShadowsDarken)
    Viewport *small_viewport;
    TextureObject motion_mask; // the higher its alpha is, the more one sees of the last picture there
    int motion_blur_frames[2]; // for each view: ShadingState::frame_count when motion_blur_textures got its picture
    ScreenTint tints[2]; // for each view
    unsigned short blur_table_width; // the size of the next texture
    unsigned short blur_table_height;
    int blur_table_size; // how many bytes it has
    unsigned char *blur_table_pixels; // its pixels
    TextureObject blur_table; // of 8 bit greys
    float blur_near; // the depths that blur_table was made for, see RS_postFxFillDepthOfFieldTexture
    float blur_far;
    float blur_indirect_matrix[2][3]; // for the indirect stage that looks the depth up in blur_table
    int unk_198; // always 0, never read
};

// One use of a viewport, in a stack.
struct ViewportUse {
    Viewport *viewport;
    unsigned char strip; // which half of the screen: 1 or 2, 0 if it is drawn at once
    ViewCamera *camera; // or 0
};

extern "C" {

extern PictureMemory *post_fx;
void RS_postFxCreateViewTextures(); // makes the textures of the PictureMemory that need the size of the views
int RS_postFxGetCopyBufferSize(); // how many pixels its copy of the picture has
void RS_postFxDrawOverexposure(const Color *threshold); // makes what is brighter than this glow, by the registry's "overexposure"
void RS_postFxDrawDepthOfField(float distance, float range, unsigned char opacity); // draws the picture out of focus outside of distance +- range
extern const GXRenderModeObj *video_modes[3][3]; // by ScreenMode::format; 0: every second line, 1: all in turns, 2: progressive
extern const u8 antialiasing_pattern[12][2]; // the pattern for antialiasing
extern ScreenMode *current_screen; // there is only one
void RS_frameQueueSetFrames(FrameQueue *queue, int width, int height, int frame_count, void **frames, int has_strips, int keeps_size); // sets it up
FrameQueue *RS_frameQueueCreate(ScreenMode *mode); // makes it
void RS_frameQueueWaitForRoom(FrameQueue *queue); // waits until the commands for the next picture may be made
void RS_frameQueueEndPicture(FrameQueue *queue); // ends the commands of a picture and has it copied into its frame
void fn_8002CAAC(const GXRenderModeObj *mode); // sets the kind of picture for the TV
void fn_8002D2D4(); // all settings since the last call count from the next picture on
u8 RS_animViewAllocate(const char *name); // reserves the first free one of eight numbers, under this name
void RS_animViewFree(u8 number);
extern const char *anim_view_names[8]; // who has them
extern unsigned int used_anim_views; // a bit for each that is taken
extern u8 used_anim_view_count; // how many are taken

extern ViewportUse viewport_stack[4]; // the last one is drawn into
extern int viewport_stack_count; // how many there are

int RS_viewportApply(Viewport *viewport, unsigned char strip, ViewCamera *camera, int is_applied); // gives its settings to the graphics chip
void RS_viewportSetGXViewport(Viewport *viewport, unsigned int width, unsigned int height); // 0: its own size
void RS_viewportSetDepthRange(Viewport *viewport, float near_depth, float far_depth); // which part of the depths, 0 to 1, its picture gets
void RS_viewportSetPixelFormat(Viewport *viewport, int pixel_format);
// Draws with this projection until RS_viewportPopProjection; the viewport keeps a stack of them. type: PROJECTION_...
void RS_viewportPushProjection(Viewport *viewport, const float projection[4][4], int type, int is_applied);
void RS_viewportPopProjection(Viewport *viewport, int is_applied); // goes back to the one before
void RS_viewportSetFixedAlpha(Viewport *viewport, bool has_fixed_alpha, u8 alpha); // whether everything leaves this alpha, if it changes
void RS_viewportApplyFog(Viewport *viewport); // gives its fog to the graphics chip
int RS_viewportOutsideStrip(Viewport *viewport, int strip); // returns whether it is in the other half of the screen
// Prepares drawing one flat thing without a depth test; color can be 0. texture: 0 for none.
void RS_viewportSetupFlat(const Color *color, TextureObject *texture, int has_alpha);
// Draws a texture over a viewport. height: 1 for all of it, less leaves something free above and below. color can be 0.
void RS_viewportDrawPicture(Viewport *viewport, TextureObject *texture, const Color *color, float height);
// Fills a viewport with a color.
void RS_viewportFill(Viewport *viewport, const Color *color, int sets_alpha, int writes_depth, int has_alpha);

void RS_screenPlaceFrames(ScreenMode *mode); // clears the screen and places the frames in memory
void RS_screenSetupVideo(ScreenMode *mode); // sets up the video hardware
// Another size of the picture. Black lines are above and below it.
void RS_screenSetSize(ScreenMode *mode, u16 width, u16 height, u16 border_top, u16 border_bottom, int picture_height, u8 frame_count,
    int flags);
void RS_screenStartFrame(ScreenMode *mode, unsigned int strip); // before a frame or its upper half is drawn
void RS_screenEndFrame(ScreenMode *mode, int strip); // shows it, or keeps the upper half
void RS_screenClear(ScreenMode *mode, void *memory); // makes the screen black
void *RS_screenGetCurrentFrame(ScreenMode *mode); // the frame that is made now
void RS_screenSetWide(ScreenMode *mode, int is_wide); // the shape of the TV
void RS_screenSetPixelFormat(ScreenMode *mode, int pixel_format);
void RS_screenMakeFilter(ScreenMode *mode, u8 *filter, float strength); // makes a filter against flicker
void RS_screenCopyPicture(ScreenMode *mode, void *frame, int strip); // copies the picture into a frame

int RS_viewportPush(Viewport *viewport, unsigned char strip, ViewCamera *camera); // draws into this one until RS_viewportPop
// These change the finished picture, see RS_postFxDraw.
int RS_postFxFillDepthOfFieldTexture(PictureMemory *memory, ViewCamera *camera, float near_distance, float far_distance); // makes blur_table; 0 if that is not possible
void RS_postFxDrawMotionBlur(int view, TextureObject *last_picture, unsigned int scale, unsigned int bias); // motion blur, by the registry's names
void RS_depthPictureRequest(TextureObject *texture); // has a picture of the depth buffer made with 16 bits for each pixel
void RS_postFxDrawColorCorrection(const short change[3]); // adds a color to it
void RS_postFxSetupDraw(); // sets the graphics chip up for drawing over all of it
void RS_postFxDrawSquare(); // draws over all of it with what is set up
void RS_viewportPop(Viewport *viewport); // draws into the one before again
void RS_viewportSetRect(Viewport *viewport, int x, int y, int width, int height, int unk_r8); // its place in pixels; unk_r8 isn't used
float RS_viewportAspect(Viewport *viewport); // its width through its height, with the shape of a pixel
void RS_viewportReset(Viewport *viewport); // gives it its first values
void RS_viewportCopy(Viewport *result, const Viewport *viewport); // copies it
// The flags of RS_viewportCopyToTexture: what of the picture is cleared after it was copied, and how it is copied.
enum {
    COPY_CLEARS_COLOR = 1,
    COPY_CLEARS_ALPHA = 2,
    COPY_CLEARS_DEPTH = 4,
    COPY_CLEARS_ALL = COPY_CLEARS_COLOR | COPY_CLEARS_ALPHA | COPY_CLEARS_DEPTH,
    COPY_FILTERS = 8 // with copy_filter
};
enum { COPY_FORMAT_OF_TEXTURE = -1 }; // in place of a GX_CTF_...

// Copies the picture in a viewport into a texture, which has the same or half the size. format: GX_CTF_... or COPY_FORMAT_OF_TEXTURE. half: 0, or 1 and 2 for
// the halves of a picture that is too high to be drawn at once.
TextureObject *RS_viewportCopyToTexture(Viewport *viewport, TextureObject *texture, int flags, int format, int half); // returns texture
void RS_viewportDrawTextureLevel(Viewport *viewport, TextureObject *texture, unsigned int level); // draws this level of the texture, for the next smaller ones
void RS_viewportPlaceToPixels(Viewport *viewport, int *x, int *y, const Vec2 *place); // where a place in the picture is, in pixels. place: -1 to 1, up is positive
extern const u8 copy_filter[7]; // for COPY_FILTERS
void RS_viewportBlurTexture(Viewport *viewport, TextureObject *texture, float blur, int brightness); // draws a texture blurred into the viewport; brightness: 0 keeps it as bright as it is
void RS_viewportSetProjection(Viewport *viewport); // sets up its projection
void RS_screenSetProgressive(ScreenMode *mode, int is_on); // sets is_progressive, if it changes
void RS_screenSet60Hz(ScreenMode *mode, int is_on); // sets is_60hz, if it changes
void RS_viewportSetAlphaUser(Viewport *viewport, const char *alpha_user);
void RS_viewportClearAlphaUser(Viewport *viewport);
void RS_viewportUseFlatProjection(Viewport *viewport); // uses the first of its projections, the one for flat pictures
void RS_textureViewportStorePicture(TextureViewport *viewport, int texture); // copies the picture into a texture and calls RS_viewportPop
void RS_textureViewportDrawGlow(TextureViewport *viewport, Viewport *target, int texture); // draws a texture over another viewport

}

// The picture gets another size.
inline void RS_setScreenSize(ScreenMode *mode, u16 width, u16 height, u16 border_top, u16 border_bottom, int picture_height,
    u8 frame_count, int flags)
{
    int has_strips = flags & SCREEN_HAS_STRIPS;
    int keeps_size = flags >> 1 & 1;
    unsigned int frame_height = height;

    mode->height = height;
    if (mode->format == SCREEN_FORMAT_PAL)
        frame_height = frame_height > 299 ? frame_height + PAL_LINES : frame_height + PAL_LINES / 2;
    if (!keeps_size) {
        mode->width = width;
        mode->frame_height = frame_height;
        mode->border_top = border_top;
        mode->border_bottom = border_bottom;
        mode->picture_height = picture_height;
        mode->frame_count = frame_count;
        RS_screenPlaceFrames(mode);
        RS_screenSetupVideo(mode);
    }
    mode->has_strips = has_strips;
    RS_frameQueueSetFrames(mode->queue, width, frame_height, mode->frame_count, mode->frames, has_strips, keeps_size);
}

#endif
