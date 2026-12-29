#include "globals.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "hud/hud.h"
#include "objects/object_table.h"
#include "shading/tev.h"
#include "graphics_numbers.h"
#include "system/memory_heap.h"

// Sets the place and the size of a glow's texture, with its border. The texture is made again if it is too small.
void RS_hudGlowSetRect(HudGlow *glow, int x, int y, int width, int height)
{
    int left;
    int top;

    x -= glow->border;
    y -= glow->border;
    width += glow->border << 1;
    height += glow->border << 1;
    if (x < 0) {
        left = 0;
        width += x;
        if (width <= 0) {
            glow->height = 0;
            glow->width = 0;
            return;
        }
    } else {
        left = x;
    }
    if (left & 1) {
        left--;
        width++;
    }
    if (y < 0) {
        top = 0;
        height += y;
        if (height <= 0) {
            glow->height = 0;
            glow->width = 0;
            return;
        }
    } else {
        top = y;
    }
    if (top & 1) {
        top--;
        height++;
    }

    // The texture has 8 bits for a pixel, in blocks of 8 x 4.
    unsigned int new_width = (width + 7) & ~7;
    unsigned int new_height = (height + 3) & ~3;

    if (new_width != glow->width || new_height != glow->height || display_change_count != glow->display_changes) {
        if (glow->pixels && (glow->largest_width < new_width || glow->largest_height < new_height)) {
            RS_frameQueueWaitForLastPicture();
            RS_memFree(glow->pixels);
            glow->pixels = 0;
        }
        if (!glow->pixels) {
            glow->pixels = RS_memAlloc(new_width * new_height,
                MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4 | MEMORY_FLAG_FLUSH | MEMORY_FLAG_CLEAR);
            glow->largest_width = new_width;
            glow->largest_height = new_height;
        }
        RS_textureCacheRemoveTexture(&glow->texture);
        fn_7F63999C(&glow->texture, glow->pixels, new_width, new_height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
        glow->width = new_width;
        glow->height = new_height;
        glow->display_changes = display_change_count;
    }
    glow->x = left;
    glow->y = top;
}

// Ends what RS_hudGlowBegin began: takes what was drawn since then from the alpha of the picture, as a texture, and blurs it.
void RS_hudGlowEnd(HudGlow *glow, int is_hidden)
{
    Vec2 low;
    Vec2 high;

    RS_hudEndDrawnArea();
    RS_hudGetDrawnArea(&low, &high, 1);
    RS_hudGlowSetRect(glow, (int)low.values[0], (int)low.values[1], (int)(high.values[0] - low.values[0]),
        (int)(high.values[1] - low.values[1]));
    if (glow->width && glow->height) {
        RS_viewportSetRect(&glow->viewport, glow->x, glow->y, glow->width, glow->height, 0);
        RS_viewportPush(&glow->viewport, 0, 0);
        RS_viewportCopyToTexture(&glow->viewport, &glow->texture, 0, GX_CTF_A8, 0);
        RS_viewportBlurTexture(&glow->viewport, &glow->texture, glow->blur, glow->blur_count);
        RS_viewportCopyToTexture(&glow->viewport, &glow->texture, COPY_CLEARS_ALPHA, GX_CTF_A8, 0);
        RS_viewportPop(&glow->viewport);
    }

    Viewport *viewport = RS_screenGet()->viewport;

    if (!glow->was_writing_alpha)
        RS_viewportSetWritesAlpha(viewport, 0);
    if (is_hidden)
        RS_viewportSetWritesColor(viewport, 1);
}

// Adds the glow of a part of the HUD to the picture: its texture is drawn over the place that it was copied from, in the color of the glow.
void RS_hudGlowDraw(HudGlow *glow)
{
    if (!glow->width || !glow->height || !glow->pixels)
        return;

    Viewport *viewport = RS_screenGet()->viewport;
    float width = viewport->RS_getWidth();
    float height = viewport->RS_getHeight();
    Vec2 place; // from -1 to 1
    Vec2 size;

    place.values[0] = glow->x / width * 2.0f - 1.0f;
    place.values[1] = 1.0f - glow->y / height * 2.0f;
    size.values[0] = glow->width / width * 2.0f;
    size.values[1] = glow->height / height * 2.0f;

    fn_7F63A210(&glow->texture, 0);
    setTevRegister(GX_TEVREG0, glow->color);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    GXSetNumTexGens(1);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_C0, GX_CC_TEXC, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0, 0, 0, 1, 0, GX_TEVPREV);
    GXSetNumTevStages(1);
    GXSetNumChans(0);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    fn_7F63965C(CHANNEL_BOTH_1, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_NONE, FALLOFF_NONE);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, LOGIC_BLACK);
    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(HIDE_NO_SIDES);
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_S8, 0);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writeFlatPosition(place.values[0], place.values[1]);
    RS_writeTexCoord(0, 0);
    RS_writeFlatPosition(place.values[0] + size.values[0], place.values[1]);
    RS_writeTexCoord(1, 0);
    RS_writeFlatPosition(place.values[0] + size.values[0], place.values[1] - size.values[1]);
    RS_writeTexCoord(1, 1);
    RS_writeFlatPosition(place.values[0], place.values[1] - size.values[1]);
    RS_writeTexCoord(0, 1);
}

// Destructor of a glow of the HUD: frees its texture.
HudGlow::~HudGlow()
{
    height = 0;
    width = 0;
    RS_textureCacheRemoveTexture(&texture);
    if (pixels)
        RS_memFree(pixels);
}

// What the HUD draws from now on glows. The alpha of the picture says where something was drawn, so it has to be written until then.
void RS_hudGlowBegin(HudGlow *glow, int is_hidden)
{
    Viewport *viewport = RS_screenGet()->viewport;

    RS_hudBeginDrawnArea();
    glow->was_writing_alpha = viewport->RS_isWritingAlpha();
    if (!glow->was_writing_alpha)
        RS_viewportSetWritesAlpha(viewport, 1);
    if (is_hidden)
        RS_viewportSetWritesColor(viewport, 0);
}

// Says whether a glow has nothing to show, because nothing was drawn for it.
int RS_hudGlowIsEmpty(const HudGlow *glow)
{
    if (glow->width == 0 || glow->height == 0)
        return 1;
    return 0;
}

// White, and not brighter than it was.
inline void RS_resetLight(HudGlow *glow)
{
    glow->blur = 1.0f;
    glow->color.r = glow->color.g = glow->color.b = glow->color.a = 255;
}

// Constructor of the glow of a part of the HUD: a white one with the settings that most parts use, and a texture that is made later.
HudGlow::HudGlow()
{
    RS_clear();
    largest_width = largest_height = 0;
    pixels = 0;
    border = 2;
    blur_count = 8;
    RS_resetLight(this);
    display_changes = 0;
    RS_viewportCopy(&viewport, RS_screenGet()->viewport);
    RS_viewportSetWritesColor(&viewport, false);
    RS_viewportSetWritesAlpha(&viewport, true);
    RS_memClear(&texture, sizeof(texture));
    highest_alpha = 255;
    lowest_alpha = 255;
}

// Changes how bright a glow is, at random between its two limits. Without room between them it stays as it is.
void RS_hudGlowUpdate(HudGlow *glow, float seconds)
{
    if (glow->lowest_alpha < glow->highest_alpha)
        glow->color.a = RS_randIntRange(glow->lowest_alpha, glow->highest_alpha);
}

// Sets the limits between which the alpha of a glow changes at random.
void RS_hudGlowSetAlphaRange(HudGlow *glow, int lowest_alpha, int highest_alpha)
{
    glow->lowest_alpha = lowest_alpha;
    glow->highest_alpha = highest_alpha;
}
