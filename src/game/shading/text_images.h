#ifndef TEXT_IMAGES_H
#define TEXT_IMAGES_H

// The list of all texts on the screen, and their animations.

#include "graphics/image.h"
#include "objects/object_table.h"
#include "shading/texts.h"
#include "graphics/view.h"
#include "graphics/viewport.h"

// A change of a text that takes some time.
enum {
    TEXT_ANIMATION_COLOR = 0, // one of its colors turns into another one and back
    TEXT_ANIMATION_SIZE = 1, // it becomes smaller and larger
    TEXT_ANIMATION_OTHER_TEXT = 2 // it fades into another text
};

enum { TEXT_ANIMATION_REPEATS = 1 };

enum { TEXT_TEXTURE_UNIT = 1024 }; // the width and the height of a texture in the texture coordinates of letters

struct TextAnimation {
    int kind; // TEXT_ANIMATION_...
    int flags; // TEXT_ANIMATION_REPEATS or 0
    TextImage *image; // 0: this one is not used
    float speed; // how many times in a second
    float progress; // 0 to 1. In the middle the text has the end color or the largest size, and at 1 it looks as at 0; only with another text 1 is the end
    Color end_color; // that it has in the middle of the animation
    Color start_color;
    int color; // which one of the text's colors
    float size_change;
    float smallest_size;
    TextImage *other_image;
    int id; // never 0 while it is used
};

enum { TEXT_IMAGE_COUNT = 224, TEXT_ANIMATION_COUNT = 64 };

// All texts that are drawn.
struct TextImages {
    int count;
    TextImage *images[TEXT_IMAGE_COUNT];
    TextAnimation animations[TEXT_ANIMATION_COUNT];
    float projection[4][4]; // for a screen of 640 x 480
    TextureObject *texture; // that of the font that was drawn last
    int next_id; // for the next animation

    void RS_add(TextImage *image) // if there is still room
    {
        if (count < TEXT_IMAGE_COUNT)
            images[count++] = image;
    }
    TextAnimation *RS_newAnimation(TextImage *image, int flags) // one that is not used, or 0
    {
        TextAnimation *animation = animations;

        for (int i = 0; i < TEXT_ANIMATION_COUNT; i++, animation++) {
            if (!animation->image) {
                animation->image = image;
                animation->flags = flags;
                animation->progress = 0.0f;
                animation->id = next_id++;
                if (next_id == 0)
                    next_id = 1;
                return animation;
            }
        }
        return 0;
    }
};

extern "C" {

extern TextImages *text_images;
extern u16 wide_text_buffer[512]; // the last result of RS_textToWideBuffer

// Makes a color of a text turn into another one and back, all the time with TEXT_ANIMATION_REPEATS; returns the animation's id.
int RS_textImageStartColorAnimation(TextImage *image, int color, const Color *start_color, const Color *end_color, int flags, float speed);
void RS_textImagesUpdateAnimations(float seconds); // updates all animations
void RS_textAnimationStopById(int id, int runs_to_end); // an animation doesn't repeat any more; without runs_to_end it also jumps to its end at once
void RS_textAnimationStop(TextAnimation *animation, int runs_to_end); // likewise
TextAnimation *RS_textAnimationFind(int id); // finds an animation, or returns 0
void RS_textAnimationUpdate(TextImage *image, TextAnimation *animation, float seconds); // updates an animation
void RS_textImagesInit(); // makes the list
void RS_textImagePlaceLetters(TextImage *image); // works out where each of its letters is
void RS_textImageDrawLetters(TextImage *image, float x, float y, int is_shadow); // draws its letters, moved by x and y
void RS_textImagesSetupDraw(); // sets up the graphics chip for drawing texts
void RS_textImageGetScale(const TextImage *image, float *scale, float *stretch); // RS_getTextScale
void RS_textImageDraw(TextImage *image); // draws one, with its shadow
void RS_textImageSetNarrowText(TextImage *image, const char *text); // copies a text of normal letters
u16 *RS_textToWideBuffer(const char *text); // the same text as RS_textImageSetText needs it, in wide_text_buffer; 0 if it is too long

}

// How large the letters of a text are, and how many times as wide as high. Texts are drawn in a projection of 640 x 480 that is laid over their viewport. With
// keeps_pixel_size the size is multiplied by the height of the screen / that of the viewport, and the stretch does the same for the width: so the letters keep
// their size in pixels when the screen is divided. Without it they shrink with the viewport.
inline void RS_getTextScale(const TextImage *image, float *scale, float *stretch)
{
    if (image->keeps_pixel_size) {
        Viewport *viewport = RS_viewGet(image->view)->viewport;
        ScreenMode *mode = RS_screenGet();
        unsigned int height = mode->height;
        float height_ratio = (float)height / (float)viewport->RS_getHeight();
        unsigned int width = mode->width;
        float width_ratio = (float)width / (float)viewport->RS_getWidth();

        *scale = image->size * height_ratio;
        *stretch = image->stretch * width_ratio / height_ratio;
    } else {
        *scale = image->size;
        *stretch = image->stretch;
    }
    *scale *= RS_fontGetScale(image->font);
}

// Whether there is something to see of a text.
inline int RS_isTextDrawn(const TextImage *image)
{
    return image->is_visible && image->font && image->text_length && image->opacity > 0.0f;
}

// Gives a text everything that belongs to the look of another one, but not its wrapping and its matrix. copies_text: also what it says.
inline void RS_copyTextImage(TextImage *image, const TextImage *other, int copies_text)
{
    image->layer = other->layer;
    image->is_visible = other->is_visible;
    image->font = other->font;
    image->alignment = other->alignment;
    image->x = other->x;
    image->y = other->y;
    image->opacity = other->opacity;
    image->letter_space = other->letter_space;
    image->line_space = other->line_space;
    image->size = other->size;
    image->stretch = other->stretch;
    image->shadow_x = other->shadow_x;
    image->shadow_y = other->shadow_y;
    image->shadow_opacity = other->shadow_opacity;
    image->view = other->view;
    image->keeps_pixel_size = other->keeps_pixel_size;
    for (unsigned int i = 0; i < TEXT_COLOR_COUNT; i++)
        image->colors[i] = other->colors[i];
    if (copies_text) {
        image->text_capacity = other->text_capacity;
        image->text_length = other->text_length;
        if (image->text)
            RS_memFree(image->text);
        image->text = (unsigned short *)RS_memAlloc(image->text_capacity * sizeof(unsigned short), 0);
        RS_memCopy(image->text, other->text, image->text_capacity * sizeof(unsigned short));
    }
}

// What the destructor of a text does: stops its animations, takes it out of the list of all texts (the last one gets its place), and frees its memory.
inline void RS_removeTextImage(TextImage *image)
{
    TextImages *all = text_images;
    int i;

    for (i = 0; i < TEXT_ANIMATION_COUNT; i++) {
        TextAnimation *animation = &all->animations[i];

        if (animation->image == image)
            RS_textAnimationStop(animation, 0);
    }
    for (i = 0; i < all->count; i++) {
        if (all->images[i] == image) {
            all->images[i] = i == all->count - 1 ? 0 : all->images[all->count - 1];
            break;
        }
    }
    if (i != all->count)
        all->count--;
    if (image->text) {
        RS_memFree(image->text);
        image->text = 0;
    }
    if (image->letters) {
        RS_memFree(image->letters);
        image->letters = 0;
    }
    image->self_check = 0xdeadbeef;
}

#endif
