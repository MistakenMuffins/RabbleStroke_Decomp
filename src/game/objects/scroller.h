#ifndef SCROLLER_H
#define SCROLLER_H

// Texts that fill the whole screen.

#include "objects/object.h"
#include "shading/texts.h"
#include "shading/texture_priority.h"

struct Font;
struct Text;

// A letter of the text.
struct ScrollerLetter {
    Vec3 corners[4]; // left and right at the top, then right and left at the bottom
    unsigned short map[4][2]; // the same corners in the texture of the font
};

// The text that scrolls into the distance at the start of the game. Before it come "A long time ago" and the name of the films, which flies away.
struct OBJscroller : R3Object {
    int is_finished;
    unsigned int letter_count;
    ScrollerLetter *letters;
    Font *font;
    float text_y; // how far the text has moved up
    float logo_z; // where the name of the films is, ahead of the camera
    float time; // in seconds
    float duration;
    TextureObject logo;
    TextureObject long_time; // "A long time ago", in the language of the game
    unsigned char alpha;
    unsigned char has_own_lines; // lines only end where the text says so: in Japanese

    OBJscroller(int type) NAMED(OBJscroller__ctor);
    virtual void RS_draw(int mode) NAMED(OBJscroller__RS_draw);
    int RS_init(int is_rebel_strike) NAMED(OBJscroller__RS_init); // starts it; returns 1
    virtual void RS_delete();
    virtual void RS_update();
};

// A picture over the screen, or a color with a white picture.
struct ScreenColor {
    int is_visible;
    float x; // its middle, in pixels
    float y;
    Color color;
    float alpha; // 0 to 1
    float size; // 1 is that of the texture
    float stretch; // it is so many times as wide
    float shadow_x; // how far its shadow is away, in pixels
    float shadow_y;
    float shadow_alpha; // 0: it has none
    TextureObject *texture; // or 0; then it is not drawn
    float width; // of the texture, in pixels
    float height;

    ScreenColor() NAMED(ScreenColor__ctor); // also puts it on the list of all that are drawn
    ~ScreenColor();
    int RS_isDrawn() const { return is_visible && texture && alpha > 0.0f; }
};

// All of them, and how they are put on the picture.
enum { SCREEN_COLOR_COUNT = 32 };

struct ScreenColors {
    int count;
    ScreenColor *all[SCREEN_COLOR_COUNT];
    float projection[4][4];
};

enum { CREDITS_FADING_IN, CREDITS_FADING_OUT };

// In page_state.
enum { CREDITS_PAGE_NEXT = 0, CREDITS_PAGE_APPEARS = 1, CREDITS_PAGE_STAYS = 2, CREDITS_PAGE_DISAPPEARS = 3, CREDITS_SCROLL = 4 };

enum { CREDITS_LINES = 14, CREDITS_TEXTS = 18 };

struct OBJcredits : R3Object {
    int state;
    int page_state; // CREDITS_PAGE_... or CREDITS_SCROLL
    int is_text_finished;
    int is_finished; // all of it, or a button was held
    float scroll; // how far the text that scrolls has moved up, in pixels
    float scroll_speed;
    const char *text; // what is still to come; see RS_creditsReadPage
    const char *first_text;
    float page_time_left;
    float text_opacity;
    Font *font;
    int used_images; // one bit for each of images
    TextImage *images[CREDITS_TEXTS];
    unsigned short *left_text; // the two columns of the text that scrolls
    unsigned short *right_text;
    unsigned short *lines[CREDITS_LINES]; // and its lines in the middle
    float cover; // how much of the picture behind the text is still hidden, 1 to 0
    TextureObject cover_texture;
    ScreenColor *cover_circle; // a black circle that becomes smaller
    float button_time; // how long a button has been down; starts at -1, so that nothing happens in the first second

    OBJcredits(int type) NAMED(OBJcredits__ctor);

    int RS_usesImage(int number) const { return used_images & 1 << number; }
    int RS_init(unsigned char is_single_player) NAMED(OBJcredits__RS_init); // starts them; returns 1
    virtual void RS_update() NAMED(OBJcredits__RS_update);
    virtual void RS_delete();
    virtual void RS_draw(int mode);
};

extern "C" {

float RS_scrollerMakeLetters(OBJscroller *scroller, const Text *text); // makes the letters; returns where the line after the last one is
// Makes one letter; returns how far away the next one is.
float RS_scrollerLetterInit(Font *font, ScrollerLetter *letter, unsigned short code, float x, float y, float x_scale, float y_scale);
void RS_scrollerLetterMove(ScrollerLetter *letter, float distance); // moves it to the right
void RS_scrollerSetupDraw(TextureObject *texture); // sets up the graphics chip for all that a scroller draws, with its first texture
float RS_smoothStep(float t); // from 0 to 1
float RS_scrollerGetTimeLeft(OBJscroller *scroller); // how many seconds are left
void RS_creditsUpdatePages(OBJcredits *credits, float opacity, float seconds); // shows one page of the text after the other
int RS_creditsReadPage(OBJcredits *credits); // reads the next page; returns 0 where the text that scrolls starts
int RS_creditsScroll(OBJcredits *credits, float seconds); // shows the text that scrolls; returns 1 after its end
void RS_screenColorSetVisible(ScreenColor *color, int is_visible);
void RS_screenColorSetSize(ScreenColor *color, float size);
void RS_screenColorSetStretch(ScreenColor *color, float stretch);
void RS_screenColorSetPosition(ScreenColor *color, float x, float y); // sets them
void RS_screenColorSetColor(ScreenColor *color, unsigned char r, unsigned char g, unsigned char b, unsigned char a);
void RS_screenColorSetTexture(ScreenColor *color, TextureObject *texture);
void RS_screenColorsDraw(int has_projection); // draws all of them; 0: with a projection of their own
void RS_screenColorDraw(ScreenColor *color);
void RS_screenColorDrawSquare(ScreenColor *color, int is_shadow, float x, float y); // draws it moved by this
void RS_screenColorsSetupDraw(); // the settings of the graphics chip that all of them need
extern ScreenColors *screen_colors;
extern const char *credits_text; // the text of the credits
extern const char *coop_credits_text; // the same for the game of two players
extern float credits_text_sizes[3]; // the sizes of letters that it can choose

}

#endif
