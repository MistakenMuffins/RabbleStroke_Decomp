#include "graphics/display_list.h"
#include "graphics/image.h"
#include "main/saved_game.h"
#include "objects/object_table.h"
#include "objects/scroller.h"
#include "shading/tev.h"
#include "shading/text_images.h"
#include "shading/texts.h"
#include "stdarg.h"
#include "stdlib.h"
#include "graphics_numbers.h"

// Works out where each letter of a text is, before it is drawn or measured. The characters from 1 to 4 and from 16 to 27 are not letters: the first ones change
// the color, the others put one of the font's pictures into the text. A line feed starts a new line, and so does a space if its line is too long already.
void RS_textImagePlaceLetters(TextImage *image)
{
    int length = image->text_length;
    float x = image->x;
    float y = image->y;
    int line_start = 0;
    const unsigned short *text = image->text;
    int count = 0;
    TextLetter *letter;
    float scale;
    float stretch;

    RS_textImageGetScale(image, &scale, &stretch);
    unsigned char color = 0;
    if (!image->letters || image->letter_capacity < length) {
        if (image->letters)
            RS_memFree(image->letters);
        image->letter_capacity = length;
        image->letters = (TextLetter *)RS_memAlloc(length * sizeof(TextLetter), 0);
    }
    for (int i = 0; i < length; i++) {
        unsigned short character = *text++;

        switch (character) {
        case TEXT_FIRST_COLOR ... TEXT_FIRST_COLOR + TEXT_COLOR_COUNT - 1:
            color = character - TEXT_FIRST_COLOR;
            break;
        case TEXT_FIRST_PICTURE ... TEXT_FIRST_PICTURE + FONT_PICTURE_COUNT - 1: {
            int number = character - TEXT_FIRST_PICTURE;
            const FontPicture *picture = RS_fontGetLetterPicture(image->font, number);

            x += picture->before;
            letter = &image->letters[count++];
            letter->x = (short)(x * TEXT_LETTER_UNIT);
            letter->y = (short)(y * TEXT_LETTER_UNIT);
            letter->number = number | TEXT_LETTER_PICTURE;
            letter->color = color;
            x += picture->after;
            break;
        }
        case '\r':
            break;
        case ' ':
            if (image->is_wrapped && x - image->x > image->wrap_width) {
        case '\n':
        case 0: // the end of the text ends its last line
                if (image->alignment >= TEXT_IMAGE_CENTER) { // the line is over and its length known: it moves to the left by half of it, or by all of it
                    float distance = x - image->x;

                    if (image->alignment == TEXT_IMAGE_CENTER)
                        distance *= TEXT_LETTER_UNIT / 2;
                    else
                        distance *= TEXT_LETTER_UNIT;
                    for (int j = line_start; j < count; j++)
                        image->letters[j].x -= (short)distance;
                }
                line_start = count;
                if (character != 0) {
                    y += ((float)image->font->file->line_height + image->line_space) * scale;
                    x = image->x;
                }
                break;
            }
            // else the space is a letter like all others
        default: {
            letter = &image->letters[count++];

            letter->number = RS_fontFindLetterNumber(image->font, character);
            const FontLetter *info = RS_fontGetLetter(image->font, letter->number);
            x += info->before * scale * stretch;
            letter->x = (short)(x * TEXT_LETTER_UNIT);
            letter->y = (short)(y * TEXT_LETTER_UNIT);
            letter->color = color;
            x += (info->width + info->after + image->letter_space) * scale * stretch;
            if (info->first_pair != -1 && *text != 0)
                x += RS_fontGetKerning(image->font, info, *text) * scale * stretch;
            break;
        }
        }
    }
    image->letter_count = count;
}

// Works out how much room a text takes, from 0 to 1 over the viewport that it is drawn in. The pictures in it don't count. A pointer for a result can be 0.
void RS_textImageMeasure(TextImage *image, float *low_x, float *high_x, float *low_y, float *high_y)
{
    RS_textImagePlaceLetters(image);

    float left, right, top, bottom;
    float scale;
    float stretch;
    TextLetter *letter = image->letters;

    left = top = 1000000000.0f;
    right = bottom = -1000000000.0f;

    RS_getTextScale(image, &scale, &stretch);
    for (int i = 0; i < image->letter_count; i++, letter++) {
        if (letter->number & TEXT_LETTER_PICTURE)
            continue;

        const FontLetter *info = RS_fontGetLetter(image->font, letter->number);
        int x = letter->x;
        int y = letter->y;
        int width = (int)((info->right - info->left) * scale * stretch * TEXT_LETTER_UNIT) + TEXT_LETTER_UNIT;
        int height = (int)((info->bottom - info->top) * scale * TEXT_LETTER_UNIT) + TEXT_LETTER_UNIT;

        y -= (int)(scale * info->rise * TEXT_LETTER_UNIT);

        int end_x = x + width;
        int end_y = y + height;

        if (x < left)
            left = x;
        if (end_x > right)
            right = end_x;
        if (y < top)
            top = y;
        if (end_y > bottom)
            bottom = end_y;
    }
    if (low_x)
        *low_x = left * (1.0f / (640 * TEXT_LETTER_UNIT));
    if (high_x)
        *high_x = right * (1.0f / (640 * TEXT_LETTER_UNIT));
    if (low_y)
        *low_y = top * (1.0f / (480 * TEXT_LETTER_UNIT));
    if (high_y)
        *high_y = bottom * (1.0f / (480 * TEXT_LETTER_UNIT));
}

// Destructor of a picture of a text: stops its animations, takes it out of the list of all of them, and frees its text and letters.
TextImage::~TextImage()
{
    RS_removeTextImage(this);
}

// Updates an animation of a text. progress goes from 0 to 1, once or all the time, and what it changes goes there and back in that time, along a cosine.
// Another text fades in only once: at the end the text takes over everything from it, and the other one is deleted.
void RS_textAnimationUpdate(TextImage *image, TextAnimation *animation, float seconds)
{
    int is_done = 0;

    animation->progress += seconds * animation->speed;
    if (animation->progress > 1.0f) {
        if (animation->flags & TEXT_ANIMATION_REPEATS) {
            animation->progress -= 1.0f;
        } else {
            animation->progress = 1.0f;
            is_done = 1;
        }
    }

    float shown = 0.5f + 0.5f * cosf(animation->progress * 2.0f * 3.14159274f); // how much is there of what the text started with: 1, 0 halfway, 1 again
    float end = 1.0f - shown;

    switch (animation->kind) {
    case TEXT_ANIMATION_COLOR:
        image->colors[animation->color].r = (u8)(animation->end_color.r * end + animation->start_color.r * shown);
        image->colors[animation->color].g = (u8)(animation->end_color.g * end + animation->start_color.g * shown);
        image->colors[animation->color].b = (u8)(animation->end_color.b * end + animation->start_color.b * shown);
        image->colors[animation->color].a = (u8)(animation->end_color.a * end + animation->start_color.a * shown);
        break;
    case TEXT_ANIMATION_SIZE:
        image->size = animation->smallest_size + end * animation->size_change;
        break;
    case TEXT_ANIMATION_OTHER_TEXT: {
        shown = RS_smoothStep(animation->progress); // of the other text

        RS_copyTextImage(animation->other_image, image, 0);
        animation->other_image->opacity = shown;
        image->opacity = 1.0f - shown;
        if (is_done) {
            RS_copyTextImage(image, animation->other_image, 1);
            delete animation->other_image;
        }
        break;
    }
    }
    if (is_done) {
        animation->image = 0;
        animation->id = 0;
    }
}

// Draws the letters of a text, or its shadow, which is black. Every one is a rectangle; the pictures among them have a texture of their own.
void RS_textImageDrawLetters(TextImage *image, float x, float y, int is_shadow)
{
    TextLetter *letter = image->letters;
    float scale;
    float stretch;

    RS_getTextScale(image, &scale, &stretch);
    for (int i = 0; i < image->letter_count; i++, letter++) {
        int color_number = letter->color;
        int width, height, left, top, right, bottom;

        if (color_number != -1) { // always true: TextLetter::color has no sign
            Color color;

            if (is_shadow) {
                color.r = color.g = color.b = 0;
                color.a = (u8)(image->shadow_opacity * image->colors[letter->color].a);
            } else {
                color = image->colors[color_number];
                if (RS_saveIsFlagOn(&current_saved_game, PROFILE_BLACK_AND_WHITE)) // the game is shown in black and white
                    color.r = color.g = color.b = 128;
            }
            color.a = (u8)(color.a * image->opacity);
            setTevRegister(GX_TEVREG0, color);
            GXSetClipMode(CLIPPING_ON);
        }
        if (letter->number & TEXT_LETTER_PICTURE) {
            const FontPicture *picture = RS_fontGetLetterPicture(image->font, letter->number & 15); // without TEXT_LETTER_PICTURE

            if (!is_shadow || picture->has_shadow) {
                fn_7F63A210(picture->texture, 0);

                width = (int)(picture->width * picture->scale * scale * stretch * TEXT_LETTER_UNIT);
                width += TEXT_LETTER_UNIT;
                height = (int)(picture->height * picture->scale * scale * TEXT_LETTER_UNIT);
                height += TEXT_LETTER_UNIT;
                left = (int)(letter->x + x * TEXT_LETTER_UNIT - width / 2);
                top = (int)(letter->y + (y + picture->drop) * TEXT_LETTER_UNIT - height / 2);
                right = left + width;
                bottom = top + height;

                GXBegin(PRIMITIVE_QUADS, 0, 4);
                RS_writePosition((short)left, (short)top);
                RS_writePosition((short)0, (short)0);
                RS_writePosition((short)right, (short)top);
                RS_writePosition((short)TEXT_TEXTURE_UNIT, (short)0);
                RS_writePosition((short)right, (short)bottom);
                RS_writePosition((short)TEXT_TEXTURE_UNIT, (short)TEXT_TEXTURE_UNIT);
                RS_writePosition((short)left, (short)bottom);
                RS_writePosition((short)0, (short)TEXT_TEXTURE_UNIT);
                fn_7F63A210(text_images->texture, 0); // that of the font again
            }
        } else {
            const FontLetter *info = RS_fontGetLetter(image->font, letter->number);
            width = (int)((info->right - info->left) * scale * stretch * TEXT_LETTER_UNIT);
            width += TEXT_LETTER_UNIT;
            height = (int)((info->bottom - info->top) * scale * TEXT_LETTER_UNIT);
            height += TEXT_LETTER_UNIT;
            short texture_top = info->top * image->font->texture_ratio; // the height of the texture is 1 as well, though it has fewer pixels
            short texture_bottom = info->bottom * image->font->texture_ratio;
            left = (int)(letter->x + x * TEXT_LETTER_UNIT);
            top = (int)(letter->y + y * TEXT_LETTER_UNIT);

            top -= (int)(scale * info->rise * TEXT_LETTER_UNIT);
            right = left + width;
            bottom = top + height;

            GXBegin(PRIMITIVE_QUADS, 0, 4);
            RS_writePosition((short)left, (short)top);
            RS_writePosition(info->left, texture_top);
            RS_writePosition((short)right, (short)top);
            RS_writePosition(info->right, texture_top);
            RS_writePosition((short)right, (short)bottom);
            RS_writePosition(info->right, texture_bottom);
            RS_writePosition((short)left, (short)bottom);
            RS_writePosition(info->left, texture_bottom);
        }
    }
}

// Sets up the graphics chip for drawing texts: rectangles with places in 16ths of a pixel (TEXT_LETTER_UNIT) and places in the texture of a font in 1024ths of it
// (TEXT_TEXTURE_UNIT). The color comes from a register and is multiplied with the texture.
void RS_textImagesSetupDraw()
{
    RS_shadingResetMaterial(shading_state);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxDesc(ATTRIBUTE_TEXTURE_0, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_S16, 4);
    GXSetVtxAttrFmt(0, ATTRIBUTE_TEXTURE_0, TEXTURE_ST, NUMBER_U16, 10); // these two: TEXT_LETTER_UNIT and TEXT_TEXTURE_UNIT as bits behind the point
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
    text_images->texture = 0;
}

// Puts numbers and other texts into a text of 16-bit letters: %d stands for an int, %f for a double, %s for another text of 16-bit letters. Any other letter
// behind a % disappears with it.
void RS_textFormat(u16 *result, const u16 *format, ...)
{
    u16 *next = result;
    char number[128];
    va_list arguments;

    va_start(arguments, format);
    while (*format) {
        if (*format == '%') {
            format++;
            switch (*format) {
            case 'd':
                sprintf(number, "%d", va_arg(arguments, int));
                for (int i = 0; number[i]; i++)
                    *next++ = number[i];
                break;
            case 'f':
                sprintf(number, "%f", va_arg(arguments, double));
                for (int i = 0; number[i]; i++)
                    *next++ = number[i];
                break;
            case 's': {
                const u16 *text = va_arg(arguments, const u16 *);

                for (int i = 0; text[i]; i++)
                    *next++ = text[i];
                break;
            }
            }
            format++;
        } else {
            *next++ = *format++;
        }
    }
    *next = 0;
    va_end(arguments);
}

// Makes the list of all texts on the screen.
void RS_textImagesInit()
{
    TextImages *all = (TextImages *)RS_memAlloc(sizeof(TextImages), 0x100);

    RS_mtx44Ortho(all->projection, 0.0f, 480.0f, 0.0f, 640.0f, -1000.0f, 1000.0f);
    all->next_id = 1;
    text_images = all;
}

// Copies a text of normal letters into one of 16-bit letters.
void RS_textToWide(u16 *result, const char *text)
{
    RS_copyText(result, text);
}

// Constructor of a picture of a text: white, not hidden, and in the list of all of them. Without a view (-1) its letters can't keep their size in pixels.
TextImage::TextImage(int view, int keeps_pixel_size)
{
    if (view == -1)
        keeps_pixel_size = 0;
    TextImages *all = text_images;
    RS_memClear(this, sizeof(TextImage));
    is_visible = 1;
    self_check = (u32)this;
    stretch = 1.0f;
    opacity = 1.0f;
    size = 1.0f;
    this->view = view;
    this->keeps_pixel_size = keeps_pixel_size;
    for (int i = 0; i < TEXT_COLOR_COUNT; i++) {
        colors[i].r = 255;
        colors[i].g = 255;
        colors[i].b = 255;
        colors[i].a = 255;
    }
    all->RS_add(this);
}

// Gives a picture of a text another text, of normal letters.
void RS_textImageSetNarrowText(TextImage *image, const char *text)
{
    RS_textImageSetText(image, RS_textToWideBuffer(text));
}

// Gives a picture of a text another text; 0: none. It keeps a copy, and gets new memory for that only if there is not enough room.
void RS_textImageSetText(TextImage *image, const unsigned short *text)
{
    if (!image)
        return;
    if (text) {
        image->text_length = 0;
        while (text[image->text_length])
            image->text_length++;
        image->text_length++;
        if (!image->text || image->text_capacity < image->text_length) {
            if (image->text)
                RS_memFree(image->text);
            image->text_capacity = image->text_length;
            image->text = (unsigned short *)RS_memAlloc(image->text_length * sizeof(unsigned short), 0);
        }
        for (int i = 0; i < image->text_length; i++)
            image->text[i] = text[i];
    } else {
        image->text_length = 0;
    }
}

// Returns how large the letters of a text are, and how many times as wide as high.
void RS_textImageGetScale(const TextImage *image, float *scale, float *stretch)
{
    RS_getTextScale(image, scale, stretch);
}

// Sets the matrix that moves and turns a text, or 0. The text does not keep a copy of it.
void RS_textImageSetMatrix(TextImage *image, Matrix34 *matrix)
{
    image->matrix = matrix;
}

// Sets the space between the letters and the lines of a text, from 0 to 1 over the whole screen.
void RS_textImageSetSpacing(TextImage *image, float letter_space, float line_space)
{
    image->letter_space = letter_space * 640.0f;
    image->line_space = line_space * 480.0f;
}

// Sets the place of a text, from 0 to 1 over the whole screen.
void RS_textImageSetPosition(TextImage *image, float x, float y)
{
    image->x = x * 640.0f;
    image->y = y * 480.0f;
}

// Sets the layer of a text, see RS_textImagesDraw.
void RS_textImageSetLayer(TextImage *image, int layer)
{
    image->layer = layer;
}

// Shows or hides a picture of a text.
void RS_textImageSetVisible(TextImage *image, int is_visible)
{
    image->is_visible = is_visible;
}

// Sets how a text lies next to its place: TEXT_IMAGE_...
void RS_textImageSetAlignment(TextImage *image, int alignment)
{
    image->alignment = alignment;
}

// Says whether a text goes on in a new line when a line is longer than wrap_width.
void RS_textImageSetWrap(TextImage *image, int is_wrapped, float wrap_width)
{
    image->is_wrapped = is_wrapped;
    image->wrap_width = wrap_width * 640.0f;
}

// Gives a text a shadow, or takes it away.
void RS_textImageSetShadow(TextImage *image, int has_shadow, float x, float y, float opacity)
{
    if (has_shadow) {
        image->shadow_x = x;
        image->shadow_y = y;
        image->shadow_opacity = opacity;
    } else {
        image->shadow_opacity = 0.0f;
    }
}

// Sets the opacity of a whole text, from 0 to 1.
void RS_textImageSetOpacity(TextImage *image, float opacity)
{
    image->opacity = opacity;
}

// Sets one of the colors of a text.
void RS_textImageSetColor(TextImage *image, int color, u8 r, u8 g, u8 b, u8 a)
{
    image->colors[color].r = r;
    image->colors[color].g = g;
    image->colors[color].b = b;
    image->colors[color].a = a;
}

// Sets how large a text is; 1: as its font is.
void RS_textImageSetSize(TextImage *image, float size)
{
    image->size = size;
}

// Sets how many times as wide the letters of a text are drawn.
void RS_textImageSetStretch(TextImage *image, float stretch)
{
    image->stretch = stretch;
}

// Sets the font of a text.
void RS_textImageSetFont(TextImage *image, Font *font)
{
    image->font = font;
}

// Moves a text on the screen by a distance from 0 to 1.
void RS_textImageMove(TextImage *image, float x, float y)
{
    image->x += x * 640.0f;
    image->y += y * 480.0f;
}

// Returns whether a text is shown.
int RS_textImageIsVisible(const TextImage *image)
{
    return image->is_visible != 0;
}

// Returns where a text is on the screen, from 0 to 1, after its matrix has moved it.
void RS_textImageGetPosition(TextImage *image, float *x, float *y)
{
    if (image->matrix) {
        Vec3 position;

        position.RS_set(image->x, image->y, 0.0f);
        PSMTXMultVec(&position, *image->matrix, &position);
        *x = position.u.values[0] * (1.0f / 640.0f);
        *y = position.u.values[1] * (1.0f / 480.0f);
    } else {
        *x = image->x * (1.0f / 640.0f);
        *y = image->y * (1.0f / 480.0f);
    }
}

// Returns one of the colors of a text.
void RS_textImageGetColor(const TextImage *image, int color, u8 *r, u8 *g, u8 *b, u8 *a)
{
    *r = image->colors[color].r;
    *g = image->colors[color].g;
    *b = image->colors[color].b;
    *a = image->colors[color].a;
}

// Returns how a text lies next to its place: TEXT_IMAGE_...
int RS_textImageGetAlignment(const TextImage *image)
{
    return image->alignment;
}

// Starts an animation of a text: one of its colors turns into another one and back. Returns the animation's id.
// BUG: if all TEXT_ANIMATION_COUNT animations are in use, the id is read through a pointer that is 0.
int RS_textImageStartColorAnimation(TextImage *image, int color, const Color *start_color, const Color *end_color, int flags, float speed)
{
    TextAnimation *animation = text_images->RS_newAnimation(image, flags);

    if (animation) {
        animation->speed = speed;
        animation->kind = TEXT_ANIMATION_COLOR;
        animation->end_color = *end_color;
        animation->start_color = *start_color;
        animation->color = color;
    }
    return animation->id;
}

// Stops an animation of a text from repeating, by its id. It runs to its end, or jumps there at once.
void RS_textAnimationStopById(int id, int runs_to_end)
{
    TextAnimation *animation = RS_textAnimationFind(id);

    if (animation)
        RS_textAnimationStop(animation, runs_to_end);
}

// Stops an animation of a text from repeating. It runs to its end, or jumps there at once.
void RS_textAnimationStop(TextAnimation *animation, int runs_to_end)
{
    animation->flags &= ~TEXT_ANIMATION_REPEATS;
    if (!runs_to_end) {
        animation->progress = 1.001f;
        RS_textAnimationUpdate(animation->image, animation, 0.0f);
    }
}

// Draws the texts of a view (-1: of the whole screen) with a layer from first_layer to last_layer. The graphics chip is only set up if there is one to draw.
// Without keeps_projection the picture is 640 x 480 large, whatever the size of the viewport is.
// keeps_projection: the viewport's own projection is used, for texts that stand in the world.
void RS_textImagesDraw(Viewport *viewport, int view, unsigned int first_layer, unsigned int last_layer, int keeps_projection)
{
    TextImages *all = text_images;

    if (all->count == 0)
        return;
    int is_set_up = 0;
    for (unsigned int i = 0; i < all->count; i++) {
        TextImage *image = all->images[i];

        if (image->view == view && image->layer >= first_layer && image->layer <= last_layer && RS_isTextDrawn(image)) {
            if (!is_set_up) {
                RS_textImagesSetupDraw();
                if (!keeps_projection)
                    RS_viewportPushProjection(viewport, text_images->projection, 1, 1);
                is_set_up = 1;
            }
            RS_textImagePlaceLetters(image);
            RS_textImageDraw(image);
        }
    }
    if (is_set_up && !keeps_projection)
        RS_viewportPopProjection(viewport, 1);
}

// Updates the animations of all texts.
void RS_textImagesUpdateAnimations(float seconds)
{
    TextImages *all = text_images;

    if (all->count == 0)
        return;
    for (unsigned int i = 0; i < TEXT_ANIMATION_COUNT; i++) {
        if (all->animations[i].image)
            RS_textAnimationUpdate(all->animations[i].image, &all->animations[i], seconds);
    }
}

// Draws a text: first its shadow, if it can be seen, then its letters. With a matrix they are moved and turned by that.
void RS_textImageDraw(TextImage *image)
{
    if (image->font->texture != text_images->texture) {
        fn_7F63A210(image->font->texture, 0);
        text_images->texture = image->font->texture;
    }

    float alpha = image->opacity * 255.0f;
    unsigned char shadow_alpha = (unsigned char)(image->shadow_opacity * alpha);

    if (image->matrix) {
        GXLoadPosMtxImm(*image->matrix, POSITION_MATRIX_0);
        GXSetCurrentMtx(POSITION_MATRIX_0);
    }
    if (shadow_alpha)
        RS_textImageDrawLetters(image, image->shadow_x, image->shadow_y, 1);
    RS_textImageDrawLetters(image, 0.0f, 0.0f, 0);
    if (image->matrix)
        GXSetCurrentMtx(TEXTURE_MATRIX_NONE);
}

// Finds an animation of a text by its id, or returns 0.
TextAnimation *RS_textAnimationFind(int id)
{
    if (id == 0)
        return 0;

    TextAnimation *animation = text_images->animations;

    for (int i = 0; i < TEXT_ANIMATION_COUNT; i++, animation++) {
        if (animation->id == id)
            return animation;
    }
    return 0;
}

// Turns a text of normal letters into one of 16-bit letters, as TextImage needs them. The next call overwrites it.
// Returns 0 for a text of more than 511 letters.
u16 *RS_textToWideBuffer(const char *text)
{
    if (text && RS_gsysStrlen(text) < 512) {
        RS_copyText(wide_text_buffer, text);
        return wide_text_buffer;
    }
    return 0;
}
