#ifndef TEXTS_H
#define TEXTS_H

// The texts of the game in the language that is used, and the fonts for them. The files are called txtTables and txtData, the
// font files <font>/info and <font>/map.

#include "graphics/image.h"
#include "cutscene/cutscene.h"

// Where a text is placed: a bit for each of nine places, so every bit stands for one of three columns and one of three rows. These are the whole columns and rows.
enum {
    TEXT_LEFT = 1 << 0 | 1 << 3 | 1 << 6,
    TEXT_RIGHT = 1 << 1 | 1 << 4 | 1 << 7,
    TEXT_CENTER = 1 << 2 | 1 << 5 | 1 << 8, // between left and right
    TEXT_TOP = 1 << 0 | 1 << 1 | 1 << 2,
    TEXT_MIDDLE = 1 << 3 | 1 << 4 | 1 << 5, // between top and bottom
    TEXT_BOTTOM = 1 << 6 | 1 << 7 | 1 << 8
};

struct Text {
    char name[127]; // such as "ErrorMessages/DVD_Wait"
    u8 font; // number in FontNames
    float size; // of the letters; 1 for that of the font
    u16 alignment; // TEXT_...: one bit
    u16 unk_86;
    u16 unk_88;
    u8 unk_8a;
    u8 unk_8b;
    u16 length;
    u16 unk_8e;
    u16 unk_90;
    s16 line_space; // for 480 lines
    u16 text[64]; // in the file it is as long as necessary
};

// The end of txtTables: the number of texts, and then where each of them is in txtData. The game puts pointers there.
union TextEntry {
    int number;
    Text *text;
};

// The fonts that the texts use: the start of txtTables.
struct FontNames {
    int count;
    char names[1][60]; // as many as count says
};

// Where one letter is in the texture of its font, and how it is put into a line. The distances are pixels, on a screen of 640 x 480 with a text of size 1.
struct FontLetter {
    short left; // in 1024ths of the texture's width, for the height as well (Font::texture_ratio). The letter is drawn as many pixels large
    short top;
    short right;
    short bottom;
    signed char rise; // how far it stands above its line
    signed char before; // the room on its left
    unsigned char width;
    signed char after; // the room on its right
    unsigned short character;
    short first_pair; // in FontFile::pairs, or -1
};

// Two letters that stand closer together or further apart.
struct FontPair {
    unsigned short first; // these two are characters
    unsigned short second;
    int distance; // what is added to the usual one, as in FontLetter
};

struct FontFile {
    unsigned int line_height; // in pixels
    unsigned short letter_count;
    unsigned short pair_count;
    unsigned short unk_8; // 12: the bar behind a line of the main menu is lower
    unsigned char unk_a[0x3c - 0xa];
    FontPair *pairs; // behind the letters, sorted by their first character
    FontLetter letters[1]; // as many as letter_count says
};

enum { FONT_NO_LETTER = 0xffff, FONT_UNKNOWN_LETTER = 0x2606 }; // the second one, a white star, is shown for what a font does not have
enum { FONT_PAGE_COUNT = 256, FONT_PAGE_SIZE = 256, FONT_PICTURE_COUNT = 12 }; // the pictures: for the characters 16 to 27 of a text

// A picture among the letters of a font, such as a button of the controller.
struct FontPicture {
    TextureObject *texture;
    float scale;
    short drop; // how far its middle is below the line
    unsigned char has_shadow;
    unsigned char unk_b;
    unsigned short width; // in pixels, before scale
    unsigned short height;
    short before; // from the end of the letter before it to its middle
    short after; // from there to the next letter
};

struct Font {
    char name[64];
    FontFile *file; // the places of its letters
    TextureObject *texture;
    unsigned short *pages[FONT_PAGE_COUNT]; // the letters' numbers by their characters: a table for each 256 of them, or 0
    unsigned short texture_width;
    unsigned short texture_height;
    unsigned int texture_ratio; // how many times as wide as high its texture is
    FontPicture pictures[FONT_PICTURE_COUNT]; // of the characters from TEXT_FIRST_PICTURE on
    TextureObject own_texture;
    float scale; // that RS_fontScaleLetters gave its letters
};

struct LoadedFont {
    Font *font; // or 0
    int use_count;
};

enum { FONT_COUNT = 8 };

// All fonts; 0: no font.
struct FontList {
    Font *fonts[FONT_COUNT];
};

struct GameTexts {
    int is_loaded;
    FontNames *font_names;
    int text_count;
    TextEntry *texts;
    char *data; // txtData
    LoadedFont fonts[FONT_COUNT];
    int font_slots[FONT_COUNT]; // for each of the names, where it is in fonts; -1: not loaded
    Text unknown; // used instead of a text that doesn't exist: "unknown"
};

enum { SETTING_LANGUAGE = 0, SETTING_CAPTIONS = 1, SETTING_SPEECH = 2 }; // languages; the last two by what movies do with them
// By what RS_gamehubInit makes of the SDK's OSGetLanguage; Japanese also by the font that is loaded for it.
enum {
    LANGUAGE_US_ENGLISH = 0, // the same texts, for the American version
    LANGUAGE_ENGLISH = 1,
    LANGUAGE_GERMAN = 2,
    LANGUAGE_SPANISH = 3,
    LANGUAGE_FRENCH = 4,
    LANGUAGE_ITALIAN = 5,
    LANGUAGE_JAPANESE = 6,
    LANGUAGE_COMMENTARY = 7 // only of the speech: the developers' commentary (RS_commentaryPrepare)
};
enum { REGION_USA = 0, REGION_JAPAN = 4 }; // 1 to 3 are parts of Europe

extern "C" {

extern GameTexts game_texts;
extern FontList *all_fonts;
void RS_fontsInit(); // makes that list
void RS_fontGetLetterCorners(Font *font, unsigned short code, unsigned short *corners); // where a letter is in the texture of its font: x and y of four corners

int RS_textFindNumber(const char *name); // the number of a text or -1; small and capital letters, / and _ count as the same
const Text *RS_textGetByNumber(int number); // a text by its number
const Text *RS_textFind(const char *name); // finds a text
TextImage *RS_textImageCreate(const Text *text, float x, float y); // makes a picture of a text
// Shows a text in a picture. mirrors_top and keeps_y: see RS_textPlaceNextTo.
void RS_textShowInImage(const Text *text, float x, float y, TextImage *image, int mirrors_top, int keeps_y);
TextImage *RS_textImageCreateAt(const Text *text, float x, float y, int alignment); // makes a picture that starts exactly at that place
Font *RS_textGetLoadedFont(const Text *text); // the font of a text: RS_textFont
Font *RS_textGetFont(const char *name); // the font of the text with that name
const char *RS_textGetFontName(const Text *text); // the name of its font
// Moves a picture of a text, so that x is its left edge, its right one or its middle, as the text says. With TEXT_TOP y is the line that its first letters stand on,
// with TEXT_MIDDLE its middle and with TEXT_BOTTOM its lower edge.
// keeps_y: y is that line for all of them. mirrors_top: also for all but those with TEXT_TOP; these lie as far on the other side of y.
void RS_textPlaceNextTo(TextImage *image, const Text *text, float x, float y, int mirrors_top, int keeps_y);
void RS_textPlaceAt(TextImage *image, const Text *text, float x, float y, int alignment); // moves it exactly there

void RS_dataManPreload(int pack); // preloads the package of the next part of the level (4) or that of the menus (0)
void RS_textsLoad(); // loads the texts and the font for most of them
Font *RS_fontLoad(const char *name, FontFile *info, TextureFile *map); // loads a font; info and map can be 0
// The same, with its name in parts. weight: 400 is normal.
Font *RS_fontLoadByFamily(const char *family, int size, int weight, int is_italic, FontFile *info, TextureFile *map);
Font *RS_fontFind(const char *name); // finds a font that is loaded, or 0
void RS_fontRelease(Font *font); // it is not needed any more
void RS_fontsReleaseAll(); // the same for each loaded font
void RS_fontsLoadAll(); // loads all fonts that texts use
// Puts a picture into a font, for one of its first characters. The rest: see FontPicture.
void RS_fontSetLetterPicture(Font *font, unsigned short letter, LoadedTexture *picture, int before, int after, int drop, int has_shadow, float scale);
void RS_fontRemoveLetterPicture(Font *font, unsigned short letter); // takes it out again
void RS_textFormat(u16 *result, const u16 *format, ...); // puts numbers and other texts into a text: %d, %f, %s

Font *RS_fontCreate(const char *name, FontFile *info, TextureFile *map); // makes a font of its two files
void RS_fontFree(Font *font);
void RS_fontMoveLetter(Font *font, int code, int distance); // moves one of its letters to the right
void RS_fontScaleLetters(Font *font, float scale); // changes the size of its letters
int RS_fontFindLetterNumber(const Font *font, unsigned short code); // the number of the letter for a character; if there is none, that of FONT_UNKNOWN_LETTER, or 0
int RS_fontHasLetter(const Font *font, unsigned short code); // whether it has one
const FontLetter *RS_fontFindLetter(const Font *font, unsigned short code); // the letter for a character, or the one that stands for a character that the font does not have
const FontLetter *RS_fontGetLetter(const Font *font, int number); // a letter by its number
int RS_fontGetKerning(const Font *font, const FontLetter *letter, unsigned short next); // how much further away the next letter is, or 0
const FontPicture *RS_fontGetLetterPicture(const Font *font, int number);
float RS_fontGetScale(const Font *font); // its scale
void RS_textToWide(u16 *result, const char *text); // copies a text of normal letters
int RS_gamehubGetLanguage(int setting); // the language that is chosen for one of SETTING_...
void RS_gamehubSetLanguage(int language, int setting); // sets one of SETTING_... to this language, or to another one if this version of the game doesn't have it
int RS_gamehubGetRegion(); // REGION_...: which version of the game this is

}

// The same as RS_textToWide, which uses it.
inline void RS_copyText(u16 *result, const char *text)
{
    int length = RS_gsysStrlen(text);
    int i;

    for (i = 0; i < length; i++)
        result[i] = text[i];
    result[i] = 0;
}

// The font of a text, or the first one that is loaded.
inline Font *RS_textFont(const Text *text)
{
    int slot = game_texts.font_slots[text->font];

    if (slot < 0) {
        for (slot = 0; slot < FONT_COUNT && game_texts.font_slots[slot] < 0; slot++)
            ;
        slot = game_texts.font_slots[slot];
    }
    return game_texts.fonts[slot].font;
}

// What RS_fontRelease does: counts one use less, and frees the font after the last one.
inline void RS_releaseFont(Font *font)
{
    for (int i = 0; i < FONT_COUNT; i++) {
        if (game_texts.fonts[i].font == font && --game_texts.fonts[i].use_count == 0) {
            game_texts.fonts[i].font = 0;
            RS_fontFree(font);
            for (int j = 0; j < FONT_COUNT; j++) {
                if (game_texts.font_slots[j] == i)
                    game_texts.font_slots[j] = -1;
            }
        }
    }
}

inline const Text *RS_findText(const char *name)
{
    int number = RS_textFindNumber(name);

    if (number < 0 || number > game_texts.text_count)
        return &game_texts.unknown;
    return game_texts.texts[number].text;
}

#endif
