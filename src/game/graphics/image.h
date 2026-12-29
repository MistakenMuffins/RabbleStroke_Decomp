#ifndef IMAGE_H
#define IMAGE_H

#include "graphics_numbers.h"
#include "common.h"
#include "shading/texture_priority.h"
#include "math/vector.h"

// Pictures and texts that are drawn over everything.

// A texture in a file of the game.
struct TextureFile {
    unsigned short width;
    unsigned short height;
    unsigned short format; // the lower byte: see TEXTURE_FILE_...
    unsigned short unk_6; // 0 in the ones of RS_imageCreateBlank
    unsigned short unk_8; // 1
    unsigned short mipmap_count; // how many sizes of the picture there are; more than 1: mipmaps
    int unk_c;
    unsigned short unk_10;
    unsigned char unk_12[0x20 - 0x12];
    union {
        unsigned short colors[256]; // its palette, if it has one
        unsigned char pixels[512]; // else the picture starts here; the real length depends on its size
    };
};

enum { TEXTURE_FILE_HEAD_SIZE = 0x20 }; // the bytes in front of the palette or the pixels

// TextureFile::format. RS_textureInitFromFile makes the graphics chip's formats of them.
enum {
    TEXTURE_FILE_I4 = 0,
    TEXTURE_FILE_IA4 = 1,
    TEXTURE_FILE_I8 = 2,
    TEXTURE_FILE_IA8 = 3,
    TEXTURE_FILE_C4 = 4, // these three have a palette
    TEXTURE_FILE_C8 = 5,
    TEXTURE_FILE_C14 = 6,
    TEXTURE_FILE_RGB5A3 = 7,
    TEXTURE_FILE_RGB565 = 8,
    TEXTURE_FILE_RGB5A3_B = 9, // the same as 7; what is different has not been worked out
    TEXTURE_FILE_RGBA8 = 10,
    TEXTURE_FILE_RGBA8_B = 11, // the same as 10
    TEXTURE_FILE_CMPR = 12
};

// The flags of a LoadedTexture; those from IMAGE_ADDITIVE on are only for a ScreenImage.
enum {
    IMAGE_IS_LOADED = 1,
    IMAGE_HAS_PALETTE = 2,
    IMAGE_IS_CLAMPED = 4, // its textures do not repeat
    IMAGE_ADDITIVE = 8, // its light is added to what is there
    IMAGE_HAS_ALPHA_TEXTURE = 0x10,
    IMAGE_OWNS_FILE = 0x20, // file is only for this picture (RS_imageCreateBlank), and is freed with it
    IMAGE_ONLY_SHAPE = 0x40, // drawn in one color, without those of the texture
    IMAGE_TWICE_AS_BRIGHT = 0x80, // these two: also twice or four times as opaque
    IMAGE_FOUR_TIMES_AS_BRIGHT = 0x100
};

// How RS_imageDraw and RS_imageDrawInWorld draw a picture.
enum {
    IMAGE_DRAW_MIRROR_X = 1,
    IMAGE_DRAW_MIRROR_Y = 2,
    IMAGE_DRAW_CENTERED = 4, // its place is that of its center,
    IMAGE_DRAW_FROM_RIGHT = 8, // its right edge
    IMAGE_DRAW_FROM_BOTTOM = 0x10, // and its lower edge; otherwise the upper left corner
    IMAGE_DRAW_HIDDEN_BY_THINGS = 0x100 // only in the world
};

// The colors of a texture, changed by the game.
struct ImagePalette {
    unsigned short colors[256];
    PaletteObject object; // the same for the graphics chip
};

// A picture made of a texture.
struct ScreenImage : public LoadedTexture {
    TextureObject alpha_texture; // a second texture for its opacity, if there is IMAGE_HAS_ALPHA_TEXTURE: RS_imageFree frees it as well
    TextureFile *alpha_file;

    unsigned short *RS_getColors() { return file->colors; }
    void RS_init(const char *name, int is_clamped) NAMED(IMGextended__RS_init); // loads its texture
    void RS_setBrightness(int flag) // one of the two, or 0
    {
        int others = flags & ~(IMAGE_TWICE_AS_BRIGHT | IMAGE_FOUR_TIMES_AS_BRIGHT);

        flags = others | flag;
    }
    void RS_addFlag(int flag) { flags |= flag; }
    void RS_clearFlag(int flag) { flags &= ~flag; }
    void RS_setPalette(ImagePalette *other) { used_palette = !other ? &palette : &other->object; } // 0: its own again
};

extern "C" void RS_imageFree(ScreenImage *image); // frees its textures, and its file if it is only for this picture

// A picture that is drawn on the screen.
struct IMGextended : public ScreenImage {
    // The part of the picture that is drawn, in pixels; a width or height of 0: up to the end.
    short part_x;
    short part_y;
    short part_width;
    short part_height;
    float scale; // how large RS_hudElementDraw draws it; 1 at first
    unsigned char uses_screen_pixels; // 1: RS_hudElementDraw makes each of its pixels as wide as one of the screen (hud_pixel_ratio), not as one of a screen with 640

    void RS_setScale(float value) { scale = value; }
    void RS_useScreenPixels() { uses_screen_pixels = 1; }

    IMGextended(); // see hud.h
    ~IMGextended()
    {
        RS_imageFree(this);
        RS_textureFree(this);
    }
    void RS_setPart(int x, int y, int width, int height) NAMED(IMGextended__RS_setPart); // sets the part that is drawn
};

struct Font;

// How a text lies next to its place.
enum { TEXT_IMAGE_LEFT = 0, TEXT_IMAGE_CENTER = 2, TEXT_IMAGE_RIGHT = 3 };

// Where one letter of a text is drawn.
struct TextLetter {
    short x;
    short y;
    unsigned short number; // of the letter in its font
    unsigned char color; // number in the text's colors
    unsigned char unk_7;
};

enum { TEXT_LETTER_PICTURE = 0x8000 }; // added to TextLetter::number: it is one of Font::pictures
enum { TEXT_LETTER_UNIT = 16 }; // so many of the units of TextLetter::x and y are one pixel

enum { TEXT_COLOR_COUNT = 4 };

// Characters of a text that are not letters.
enum {
    TEXT_FIRST_COLOR = 1, // the ones after this one are drawn in one of the text's colors
    TEXT_FIRST_PICTURE = 16 // one of Font::pictures
};

struct TextImage {
    unsigned char layer; // RS_textImagesDraw draws only the texts between two layers
    unsigned char is_visible;
    signed char view; // which part of a divided screen it belongs to; -1: the whole screen
    unsigned char keeps_pixel_size; // whether its letters keep their size in pixels when the screen is divided (RS_getTextScale); 0 if there is no view
    u32 self_check; // its own address, or 0xdeadbeef when it has been removed
    Font *font;
    int alignment; // TEXT_IMAGE_...
    unsigned char is_wrapped; // a new line starts at a space when a line is longer than wrap_width
    float wrap_width; // in pixels, on a screen of 640 x 480, like x and y
    float x;
    float y;
    Color colors[TEXT_COLOR_COUNT]; // a character from 1 to 4 in the text chooses one of them
    float opacity;
    float letter_space; // in pixels, on a screen of 640 x 480
    float line_space;
    float size;
    float stretch; // the letters are so many times as wide
    float shadow_x;
    float shadow_y;
    float shadow_opacity; // 0: no shadow
    TextLetter *letters;
    int letter_capacity;
    int letter_count;
    unsigned short *text; // its own copy
    int text_capacity;
    int text_length; // with the 0 at the end
    Matrix34 *matrix; // turns it, or 0

    TextImage(int view = -1, int keeps_pixel_size = 1) NAMED(TextImage__ctor);
    ~TextImage();

    void RS_setView(signed char view)
    {
        this->view = view;
        keeps_pixel_size = view >= 0;
    }
};

struct Viewport;

extern "C" {

extern Font *versus_mode_font;

TextureFile *RS_textureFind(const char *name, unsigned int *size); // finds a loaded texture; size can be 0
void RS_textImageSetText(TextImage *image, const unsigned short *text); // copies the text
void RS_textImageSetPosition(TextImage *image, float x, float y); // from 0 to 1 over the whole screen
// Works out the place of the text on the screen, from 0 to 1.
void RS_textImageMeasure(TextImage *image, float *low_x, float *high_x, float *low_y, float *high_y);
void RS_textImageSetColor(TextImage *image, int color, u8 r, u8 g, u8 b, u8 a);
void RS_textImageGetColor(const TextImage *image, int color, u8 *r, u8 *g, u8 *b, u8 *a);
int RS_textImageIsVisible(const TextImage *image);
void RS_textImagesDraw(Viewport *viewport, int view, unsigned int first_layer, unsigned int last_layer, int keeps_projection);
void RS_textImageSetVisible(TextImage *image, int is_visible);
void RS_textImageSetWrap(TextImage *image, int is_wrapped, float wrap_width); // sets them; wrap_width: from 0 to 1 over the whole screen
void RS_textImageSetOpacity(TextImage *image, float opacity);
void RS_textImageSetStretch(TextImage *image, float stretch);
void RS_textImageSetShadow(TextImage *image, int has_shadow, float x, float y, float opacity); // sets the shadow
void RS_textImageMove(TextImage *image, float x, float y); // moves it, from 0 to 1 over the whole screen
void RS_textImageGetPosition(TextImage *image, float *x, float *y); // its place, from 0 to 1 over the whole screen
void RS_textImageSetSize(TextImage *image, float size);
void RS_textImageSetSpacing(TextImage *image, float letter_space, float line_space); // from 0 to 1 over the whole screen
void RS_textImageSetLayer(TextImage *image, int layer);
int RS_textImageGetAlignment(const TextImage *image); // its alignment: TEXT_IMAGE_...
void RS_textImageSetMatrix(TextImage *image, Matrix34 *matrix);
void RS_textImageSetAlignment(TextImage *image, int alignment);
void RS_textImageSetFont(TextImage *image, Font *font);

ImagePalette *RS_imageCopyPalette(ScreenImage *image); // a copy of its colors; 0 if it has none
void RS_imageCreateBlank(ScreenImage *image, int width, int height, int format, int unk_r7, int is_clamped); // makes it with pixels of its own. format: TEXTURE_FILE_...
void RS_imageSetAlphaTexture(ScreenImage *image, const char *name); // gives it a second texture, the one for its opacity

int RS_textureGetWidth(const LoadedTexture *texture); // in pixels
int RS_textureGetHeight(const LoadedTexture *texture);
// Draws a picture flat on the screen. flags: IMAGE_DRAW_...; color: 0 for white. keeps_matrix: with the matrix that is set already, else at the place itself.
void RS_imageDraw(ScreenImage *image, float x, float y, float width, float height, int flags, const Color *color, int keeps_matrix);

// The same with a part of the picture. low and high: which part, from 0 to 1.
void RS_imageDrawPart(ScreenImage *image, const Vec2 *place, const Vec2 *size, const Vec2 *low, const Vec2 *high, int flags, const Color *color, int keeps_matrix);

// Sets up the graphics chip for drawing a picture. is_in_world: at a place in the camera's space, not flat on the screen; keeps_matrix is only for the screen, see above.
void RS_imageSetupDraw(ScreenImage *image, int keeps_matrix, int is_in_world, int is_hidden_by_things);
// Draws one at a place in the camera's space. low and high: which part of it, from 0 to 1. Without a color it is white.
void RS_imageDrawInWorld(ScreenImage *image, const Vec3 *place, const Vec2 *size, const Vec2 *low, const Vec2 *high, int flags, const Color *color);
extern const Color image_default_color; // white, for RS_imageDraw without a color
extern const Color image_part_default_color; // for RS_imageDrawPart
extern const Color image_in_world_default_color; // for RS_imageDrawInWorld
extern const Vec2 whole_image_low; // (0, 0): the lower corner of a whole picture
extern const Vec2 whole_image_high; // (1, 1): the upper one

// The dither texture: a small pattern that hides the steps between similar colors.
extern TextureObject dither_texture_object;
extern TextureFile *dither_file; // its file
extern float dither_repeats; // how often it repeats across the picture
TextureFile *RS_textureGetBuiltIn(int number); // one of the two textures that are part of the program: 0: the dither pattern, 1: that of lines
extern TextureFile built_in_dither_texture; // these two
extern TextureFile built_in_line_texture;
void RS_ditherInit(); // makes the texture
// Makes a texture ready for drawing. palette: is only used for a texture with one. pixels: 0 for those of the file (they begin with the palette).
void RS_textureInitFromFile(TextureObject *texture, PaletteObject *palette, TextureFile *file, void *pixels, int wrap, float lod_bias);

}

#endif
