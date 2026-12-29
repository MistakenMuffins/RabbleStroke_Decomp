#include "cutscene/cutscene.h"
#include "models/model.h"
#include "shading/texts.h"
#include "stdlib.h"

// Gets the texts of the game ready, whose files are loaded already: turns the places in txtData into addresses, and loads the font for most of them.
void RS_textsLoad()
{
    int i;

    RS_gsysStrcpy(game_texts.unknown.name, "unknown");
    game_texts.unknown.font = 0;
    game_texts.unknown.size = 1.0f;
    game_texts.unknown.alignment = 0;
    game_texts.unknown.unk_86 = 0;
    game_texts.unknown.unk_88 = 0;
    game_texts.unknown.unk_8a = 0;
    game_texts.unknown.unk_8b = 1;
    game_texts.unknown.length = RS_gsysStrlen(game_texts.unknown.name);
    game_texts.unknown.unk_8e = 0;
    game_texts.unknown.unk_90 = 0;
    RS_textToWide(game_texts.unknown.text, game_texts.unknown.name);

    for (i = 0; i < FONT_COUNT; i++)
        game_texts.fonts[i].font = 0;
    for (i = 0; i < FONT_COUNT; i++)
        game_texts.font_slots[i] = -1;

    game_texts.font_names = (FontNames *)RS_textureFind("txtTables", 0);
    game_texts.texts = (TextEntry *)game_texts.font_names->names[game_texts.font_names->count];
    game_texts.data = (char *)RS_textureFind("txtData", 0);
    game_texts.text_count = game_texts.texts->number;
    game_texts.texts++;
    for (i = 0; i < game_texts.text_count; i++)
        game_texts.texts[i].text = (Text *)&game_texts.data[game_texts.texts[i].number];
    game_texts.is_loaded = 1;

    if (RS_gamehubGetLanguage(SETTING_LANGUAGE) != LANGUAGE_JAPANESE)
        RS_fontMoveLetter(RS_fontLoadByFamily("FranklinGotCdITC", 24, 400, 0, 0, 0), 'j', 4);
    else
        RS_fontScaleLetters(RS_fontLoadByFamily("DFHSGothic-W7", 19, 400, 0, 0, 0), 29.0f / 23.0f);
}

inline int RS_upperCase(const char *letter)
{
    if (*letter >= 'a' && *letter <= 'z')
        return *letter - ('a' - 'A');
    return *letter;
}

// Compares two names; 0: they are the same. Small and capital letters count as the same, and so do / and _.
inline int RS_compareTextNames(const char *a, const char *b)
{
    while (1) {
        if (!*a && !*b)
            return 0;
        if (*a != *b) {
            int letter_a = RS_upperCase(a);
            int letter_b = RS_upperCase(b);

            if (letter_a == '/')
                letter_a = '_';
            if (letter_b == '/')
                letter_b = '_';
            if (letter_a != letter_b)
                return letter_a < letter_b ? -1 : 1;
        }
        a++;
        b++;
    }
}

// Finds the number of a text of the game by its name, or returns -1.
int RS_textFindNumber(const char *name)
{
    if (name) {
        for (int i = 0; i < game_texts.text_count; i++) {
            if (RS_compareTextNames(game_texts.texts[i].text->name, name) == 0)
                return i;
        }
    }
    return -1;
}

// Loads a font, or counts one more use of it if it is loaded already. Without info its two files are looked for by its name.
// BUG: nothing checks whether one of the FONT_COUNT places is free, or whether the font is among the names of txtTables.
Font *RS_fontLoad(const char *name, FontFile *info, TextureFile *map)
{
    int slot;
    int i;

    for (slot = 0; slot < FONT_COUNT; slot++) {
        if (game_texts.fonts[slot].font && fn_8003D4C8(game_texts.fonts[slot].font->name, name) == 0) {
            game_texts.fonts[slot].use_count++;
            return game_texts.fonts[slot].font;
        }
    }

    for (slot = 0; slot < FONT_COUNT && game_texts.fonts[slot].font; slot++)
        ;

    if (!info) {
        char path[128];

        sprintf(path, "%s/info", name);
        info = (FontFile *)RS_textureFind(path, 0);
        sprintf(path, "%s/map", name);
        map = RS_textureFind(path, 0);
    }

    game_texts.fonts[slot].font = RS_fontCreate(name, info, map);
    game_texts.fonts[slot].use_count = 1;
    for (i = 0; i < game_texts.font_names->count && RS_stringCompareNoCase(name, game_texts.font_names->names[i]) != 0; i++)
        ;
    game_texts.font_slots[i] = slot;
    return game_texts.fonts[slot].font;
}

// Counts one use less of every font, and removes those that nothing uses any more.
void RS_fontsReleaseAll()
{
    for (int i = 0; i < FONT_COUNT; i++) {
        if (game_texts.fonts[i].font)
            RS_releaseFont(game_texts.fonts[i].font);
    }
}

// Returns a text of the game by its number, or "unknown".
// BUG: here and in RS_findText the number text_count gets through, though it is one too many.
const Text *RS_textGetByNumber(int number)
{
    if (number < 0 || number > game_texts.text_count)
        return &game_texts.unknown;
    return game_texts.texts[number].text;
}

// Finds a text of the game by its name, or returns "unknown".
const Text *RS_textFind(const char *name)
{
    return RS_findText(name);
}

// Makes a picture of a text of the game.
TextImage *RS_textImageCreate(const Text *text, float x, float y)
{
    TextImage *image = new TextImage(-1, 1);

    RS_textShowInImage(text, x, y, image, 0, 0);
    return image;
}

// Shows a text of the game in a picture, with the font, the size and the alignment that the text asks for.
void RS_textShowInImage(const Text *text, float x, float y, TextImage *image, int mirrors_top, int keeps_y)
{
    RS_textImageSetFont(image, RS_textFont(text));
    if (text->alignment & TEXT_LEFT)
        RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);
    else if (text->alignment & TEXT_RIGHT)
        RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);
    else
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
    RS_textImageSetSize(image, text->size);
    RS_textImageSetText(image, text->text);
    RS_textPlaceNextTo(image, text, x, y, mirrors_top, keeps_y);
}

// Makes a picture of a text of the game that starts exactly at a place, whatever the text itself asks for.
TextImage *RS_textImageCreateAt(const Text *text, float x, float y, int alignment)
{
    TextImage *image = new TextImage(-1, 1);

    RS_textImageSetFont(image, RS_textFont(text));
    RS_textImageSetAlignment(image, alignment);
    RS_textImageSetSize(image, text->size);
    RS_textImageSetText(image, text->text);
    RS_textPlaceAt(image, text, x, y, alignment);
    return image;
}

// Returns the font of a text.
Font *RS_textGetLoadedFont(const Text *text)
{
    return RS_textFont(text);
}

// Returns the font of the text with a name.
Font *RS_textGetFont(const char *name)
{
    return RS_textFont(RS_findText(name));
}

// Returns the name of the font of a text.
const char *RS_textGetFontName(const Text *text)
{
    return game_texts.font_names->names[text->font];
}

// Moves the picture of a text, so that it lies next to a place in the way that the text asks for: it is measured at (0, 0) first.
void RS_textPlaceNextTo(TextImage *image, const Text *text, float x, float y, int mirrors_top, int keeps_y)
{
    float low_x;
    float high_x;
    float low_y;
    float high_y;

    RS_textImageSetPosition(image, 0.0f, 0.0f);
    RS_textImageMeasure(image, &low_x, &high_x, &low_y, &high_y);

    if (text->alignment & TEXT_CENTER)
        x = x - low_x - (high_x - low_x) * 0.5f;
    else if (text->alignment & TEXT_RIGHT)
        x -= high_x;

    if (!keeps_y) {
        if (mirrors_top) {
            if (text->alignment & TEXT_TOP)
                y -= low_y + high_y;
        } else if (text->alignment & TEXT_MIDDLE) {
            y = y - low_y - (high_y - low_y) * 0.5f;
        } else if (text->alignment & TEXT_BOTTOM) {
            y -= high_y;
        }
    }
    RS_textImageSetPosition(image, x, y);
}

// Moves the image of a text to a place on the screen. The text and its alignment are not used here: RS_textImageCreateAt calls this for texts that stand exactly there.
void RS_textPlaceAt(TextImage *image, const Text *, float x, float y, int)
{
    RS_textImageSetPosition(image, x, y);
}

// Loads a font by the name of its family, its size and its weight, which together are the name of its files.
Font *RS_fontLoadByFamily(const char *family, int size, int weight, int is_italic, FontFile *info, TextureFile *map)
{
    char name[64];

    sprintf(name, "%s_%ld_%ld_%c", family, size, weight, is_italic ? 'I' : 'N');
    return RS_fontLoad(name, info, map);
}

// Finds a font that is loaded, or returns 0.
Font *RS_fontFind(const char *name)
{
    for (int i = 0; i < FONT_COUNT; i++) {
        if (game_texts.fonts[i].font && RS_stringCompareNoCase(game_texts.fonts[i].font->name, name) == 0)
            return game_texts.fonts[i].font;
    }
    return 0;
}

// Counts one use less of a font, and removes it after the last one.
void RS_fontRelease(Font *font)
{
    RS_releaseFont(font);
}

// Loads all fonts that the texts of the game use.
void RS_fontsLoadAll()
{
    for (int i = 0; i < game_texts.font_names->count; i++)
        RS_fontLoad(game_texts.font_names->names[i], 0, 0);
}
