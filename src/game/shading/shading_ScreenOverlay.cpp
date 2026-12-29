#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "main/saved_game.h"
#include "objects/object_table.h"
#include "objects/scroller.h"
#include "shading/tev.h"
#include "graphics_numbers.h"

// One corner. In the texture 1024 is 1.
inline void RS_writeCorner(short x, short y, short z, int s, int t)
{
    RS_writePosition(x, y, z);
    GXWGFifo[0].as_s16 = s;
    GXWGFifo[0].as_s16 = t;
}

extern "C" {

// Draws a color or picture over the screen, moved by x and y pixels. is_shadow: in black instead, with the alpha of its shadow.
void RS_screenColorDrawSquare(ScreenColor *color, int is_shadow, float x, float y)
{
    int depth = -500;
    Color shown;

    if (is_shadow) {
        shown.r = shown.g = shown.b = 0;
        shown.a = (u8)(color->shadow_alpha * color->color.a);
    } else {
        shown = color->color;
    }
    shown.a = (u8)(shown.a * color->alpha);
    setTevRegister(GX_TEVREG0, shown);
    fn_7F63A210(color->texture, 0);

    // In sixteenths of a pixel; it is a little larger than the texture.
    int width = (int)(color->width * color->size * color->stretch * 16.0f) + 16;
    int height = (int)(color->height * color->size * 16.0f) + 16;
    int left = (int)((color->x + x) * 16.0f - width / 2);
    int top = (int)((color->y + y) * 16.0f - height / 2);
    int right = left + width;
    int bottom = top + height;

    GXSetClipMode(CLIPPING_ON);
    GXBegin(PRIMITIVE_QUADS, 0, 4);
    RS_writeCorner(left, top, depth, 0, 0);
    RS_writeCorner(right, top, depth, 1024, 0);
    RS_writeCorner(right, bottom, depth, 1024, 1024);
    RS_writeCorner(left, bottom, depth, 0, 1024);
}

// Sets the graphics chip up for the colors and pictures over the screen.
void RS_screenColorsSetupDraw()
{
    RS_shadingResetMaterial(shading_state);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XYZ, NUMBER_S16, 4);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_U16, 10);
    GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, COORDS_BY_2X4, COORDS_OF_TEXTURE_0, TEXTURE_MATRIX_NONE, 0, SECOND_MATRIX_NONE);
    GXSetNumChans(0);
    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, CHANNEL_NONE);
    setTevColor(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO, 0, 0, 1, 0, GX_TEVPREV);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
    GXSetZMode(0, PASSES_ALWAYS, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(HIDE_NO_SIDES);
    GXSetAlphaCompare(PASSES_ALWAYS, 0, ALPHA_TESTS_BOTH, PASSES_ALWAYS, 0);
}

// Makes the list of the colors and pictures over the screen.
void RS_screenColorsInit()
{
    ScreenColors *colors = (ScreenColors *)RS_memAlloc(sizeof(ScreenColors), 256);

    RS_mtx44Ortho(colors->projection, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 1000.0f);
    screen_colors = colors;
}

}

// Makes a color or picture over the screen: white, visible, without a texture yet.
ScreenColor::ScreenColor()
{
    ScreenColors *colors = screen_colors;

    RS_memClear(this, sizeof(ScreenColor));
    is_visible = true;
    stretch = 1.0f;
    alpha = 1.0f;
    size = 1.0f;
    color.r = 255;
    color.g = 255;
    color.b = 255;
    color.a = 255;
    if (colors->count < SCREEN_COLOR_COUNT)
        colors->all[colors->count++] = this;
}

// Takes it out of the list; the last one gets its place.
ScreenColor::~ScreenColor()
{
    ScreenColors *colors = screen_colors;
    unsigned int i;

    RS_textureCacheRemoveTexture(texture);
    for (i = 0; i < colors->count; i++) {
        if (colors->all[i] == this) {
            colors->all[i] = i == colors->count - 1 ? 0 : colors->all[colors->count - 1];
            break;
        }
    }
    if (i != colors->count)
        colors->count--;
}

extern "C" {

// Sets the texture.
void RS_screenColorSetTexture(ScreenColor *color, TextureObject *texture)
{
    color->texture = texture;
    color->width = fn_7F639E64(texture);
    color->height = fn_7F639E74(texture);
}

// Sets where it is.
void RS_screenColorSetPosition(ScreenColor *color, float x, float y)
{
    color->x = x;
    color->y = y;
}

// Shows or hides it.
void RS_screenColorSetVisible(ScreenColor *color, int is_visible)
{
    color->is_visible = is_visible;
}

// Sets its color.
void RS_screenColorSetColor(ScreenColor *color, unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    color->color.r = r;
    color->color.g = g;
    color->color.b = b;
    color->color.a = a;
}

// Sets how large it is; 1 is the size of its texture.
void RS_screenColorSetSize(ScreenColor *color, float size)
{
    color->size = size;
}

// Sets how many times as wide it is drawn.
void RS_screenColorSetStretch(ScreenColor *color, float stretch)
{
    color->stretch = stretch;
}

// Draws all colors and pictures over the screen. has_projection: the graphics chip is already set up for the 640 by 480 of the picture.
void RS_screenColorsDraw(int has_projection)
{
    ScreenColors *colors = screen_colors;

    if (colors->count) {
        Viewport *viewport = current_view->viewport;
        int is_set_up = 0;

        for (unsigned int i = 0; i < colors->count; i++) {
            ScreenColor *color = colors->all[i];

            if (color->RS_isDrawn()) {
                if (!is_set_up) {
                    if (!has_projection)
                        RS_viewportPushProjection(viewport, screen_colors->projection, 1, 1);
                    RS_screenColorsSetupDraw();
                    is_set_up = 1;
                }
                RS_screenColorDraw(color);
            }
        }
        if (is_set_up && !has_projection)
            RS_viewportPopProjection(viewport, 1);
    }
}

// Draws one, after its shadow if it has one.
void RS_screenColorDraw(ScreenColor *color)
{
    float alpha = color->alpha * 255.0f;

    if ((u8)(color->shadow_alpha * alpha))
        RS_screenColorDrawSquare(color, 1, color->shadow_x, color->shadow_y);
    RS_screenColorDrawSquare(color, 0, 0.0f, 0.0f);
}

// Sets up the swap tables of the stages: 0 leaves everything as it is, 1 has green as the alpha, 2 has red as the alpha and 3 has green for all colors.
// tables: one bit for each that is set up. With bit 10 of the saved game, green is used for all colors everywhere, so that the picture is black and white.
void RS_gfxSetSwapTables(int tables)
{
    if (RS_saveIsFlagOn(&current_saved_game, PROFILE_BLACK_AND_WHITE)) {
        if (tables & 1)
            fn_7F63B828(0, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
        if (tables & 2)
            fn_7F63B828(1, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN);
        if (tables & 4)
            fn_7F63B828(2, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_RED);
    } else {
        if (tables & 1)
            fn_7F63B828(0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        if (tables & 2)
            fn_7F63B828(1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_GREEN);
        if (tables & 4)
            fn_7F63B828(2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_RED);
        if (tables & 8)
            fn_7F63B828(3, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
    }
}

}
