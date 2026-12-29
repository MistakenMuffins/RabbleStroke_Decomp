#include "cutscene/cutscene.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "shading/texts.h"
#include "system/memory_heap.h"

// Makes a font of its two files. Returns 0 if there is one with that name already.
Font *RS_fontCreate(const char *name, FontFile *info, TextureFile *map)
{
    unsigned int i;

    for (i = 0; i < FONT_COUNT; i++) {
        if (all_fonts->fonts[i] && RS_stringCompareNoCase(all_fonts->fonts[i]->name, name) == 0)
            return 0;
    }

    Font *font = (Font *)RS_memAlloc(sizeof(Font), MEMORY_FLAG_CLEAR);
    font->file = info;
    font->texture = &font->own_texture;
    RS_textureInitFromFile(font->texture, 0, map, 0, 0, 0.0f);
    font->texture_width = fn_7F639E64(font->texture);
    font->texture_height = fn_7F639E74(font->texture);
    font->texture_ratio = font->texture_width / font->texture_height;
    RS_gsysStrcpy(font->name, name);
    float max_lod = fn_7F639FF4(font->texture);
    fn_7F639C30(font->texture, FILTER_LINEAR_BOTH_MIPMAPS, FILTER_LINEAR, 0.0f, max_lod, -1.0f, 0, 0, ANISOTROPY_4);

    FontFile *file = font->file;
    for (i = 0; i < file->letter_count; i++) {
        unsigned short code = file->letters[i].character;
        int page = code / FONT_PAGE_SIZE;
        if (!font->pages[page]) {
            font->pages[page] = (unsigned short *)RS_memAlloc(FONT_PAGE_SIZE * sizeof(unsigned short), 0);
            RS_memSet(font->pages[page], 0xff, FONT_PAGE_SIZE * sizeof(unsigned short));
        }
        font->pages[page][code % FONT_PAGE_SIZE] = i;
        file->letters[i].first_pair = -1;
    }
    for (i = 0; i < FONT_COUNT; i++) {
        if (!all_fonts->fonts[i]) {
            all_fonts->fonts[i] = font;
            break;
        }
    }

    // The pairs are sorted by their first letter, so that each letter only has to know where its own ones start.
    file->pairs = (FontPair *)&file->letters[file->letter_count];
    FontPair *pairs = file->pairs;
    unsigned int pair_count = file->pair_count;
    for (i = 0; i < pair_count; i++) {
        for (unsigned int j = i + 1; j < pair_count; j++) {
            if (pairs[i].first > pairs[j].first) {
                FontPair pair = pairs[i];
                pairs[i] = pairs[j];
                pairs[j] = pair;
            }
        }
    }
    unsigned short last = 0;
    for (i = 0; i < file->pair_count; i++, pairs++) {
        unsigned short first = pairs->first;
        if (first > last) {
            last = first;
            if (RS_fontHasLetter(font, first))
                file->letters[RS_fontFindLetterNumber(font, first)].first_pair = i;
        }
    }
    font->scale = 1.0f;
    return font;
}

// Makes the letters of a font larger or smaller. The texture stays as it is.
void RS_fontScaleLetters(Font *font, float scale)
{
    FontFile *file = font->file;
    FontLetter *letter = file->letters;
    FontPair *pair = file->pairs;
    unsigned int i;

    file->line_height = (unsigned int)(file->line_height * scale);
    for (i = 0; i < file->letter_count; i++, letter++) {
        letter->before = (signed char)(letter->before * scale);
        letter->width = (unsigned char)(letter->width * scale);
        letter->after = (signed char)(letter->after * scale);
        letter->rise = (signed char)(letter->rise * scale);
    }
    for (i = 0; i < file->pair_count; i++, pair++)
        pair->distance = (int)(pair->distance * scale);
    font->scale = scale;
}

// Gives the four corners of a letter in the texture of its font, from the upper left one clockwise, in 1024ths of its width and height. The font's file has
// the heights in 1024ths of the width too. A character that the font does not have gets the corners of FONT_UNKNOWN_LETTER.
void RS_fontGetLetterCorners(Font *font, unsigned short code, unsigned short *corners)
{
    const FontLetter *letter = &font->file->letters[RS_fontFindLetterNumber(font, code)];

    // The address is never 0: RS_fontFindLetterNumber has chosen another letter already.
    if (!letter)
        letter = &font->file->letters[RS_fontFindLetterNumber(font, FONT_UNKNOWN_LETTER)];
    if (letter) {
        *corners++ = letter->left;
        *corners++ = letter->top * font->texture_ratio;
        *corners++ = letter->right;
        *corners++ = letter->top * font->texture_ratio;
        *corners++ = letter->right;
        *corners++ = letter->bottom * font->texture_ratio;
        *corners++ = letter->left;
        *corners++ = letter->bottom * font->texture_ratio;
    } else {
        for (int i = 0; i < 8; i++)
            *corners++ = 0;
    }
}

// Makes the list of all fonts.
void RS_fontsInit()
{
    all_fonts = (FontList *)RS_memAlloc(sizeof(FontList), MEMORY_FLAG_CLEAR);
}

// Removes a font. Its two files stay in memory.
void RS_fontFree(Font *font)
{
    unsigned int i;

    RS_textureCacheRemoveTexture(font->texture);
    for (i = 0; i < FONT_PAGE_COUNT; i++) {
        if (font->pages[i])
            RS_memFree(font->pages[i]);
    }
    RS_memFree(font);
    for (i = 0; i < FONT_COUNT; i++) {
        if (all_fonts->fonts[i] == font) {
            all_fonts->fonts[i] = 0;
            break;
        }
    }
}

// Moves a letter of a font to the right, without a change in how much room it takes.
void RS_fontMoveLetter(Font *font, int code, int distance)
{
    FontLetter *letter = font->file->letters;

    for (unsigned int i = 0; i < font->file->letter_count; i++, letter++) {
        if (letter->character == code) {
            letter->before += distance;
            letter->after -= distance;
            break;
        }
    }
}

// Finds the letter of a font for a character.
const FontLetter *RS_fontFindLetter(const Font *font, unsigned short code)
{
    return &font->file->letters[RS_fontFindLetterNumber(font, code)];
}

// Returns a letter of a font by its number.
const FontLetter *RS_fontGetLetter(const Font *font, int number)
{
    return &font->file->letters[number];
}

// Finds the number of the letter for a character: that of FONT_UNKNOWN_LETTER if the font does not have it, and 0 if it does not have that either.
int RS_fontFindLetterNumber(const Font *font, unsigned short code)
{
    int page = code / FONT_PAGE_SIZE;

    if (!font->pages[page] || font->pages[page][code % FONT_PAGE_SIZE] == FONT_NO_LETTER) {
        code = FONT_UNKNOWN_LETTER;
        page = code / FONT_PAGE_SIZE;
        if (!font->pages[page] || font->pages[page][code % FONT_PAGE_SIZE] == FONT_NO_LETTER)
            return 0;
    }
    return font->pages[page][code % FONT_PAGE_SIZE];
}

// Returns whether a font has a letter for a character.
int RS_fontHasLetter(const Font *font, unsigned short code)
{
    if (!font->pages[code / FONT_PAGE_SIZE] || font->pages[code / FONT_PAGE_SIZE][code % FONT_PAGE_SIZE] == FONT_NO_LETTER)
        return 0;
    return 1;
}

// Finds out how much closer together or further apart than usual a letter and the character after it stand. 0 for most.
int RS_fontGetKerning(const Font *font, const FontLetter *letter, unsigned short next)
{
    int number = letter->first_pair;

    if (number != -1) {
        const FontFile *file = font->file;
        const FontPair *pair = &file->pairs[number];
        unsigned short first = pair->first;

        while (pair->first == first) {
            if (pair->second == next)
                return pair->distance;
            number++;
            pair++;
            if ((unsigned int)number >= file->pair_count)
                break;
        }
    }
    return 0;
}

// Lets a font show a picture for one of the characters from TEXT_FIRST_PICTURE on.
void RS_fontSetLetterPicture(Font *font, unsigned short letter, LoadedTexture *picture, int before, int after, int drop, int has_shadow, float scale)
{
    FontPicture *slot = &font->pictures[letter - TEXT_FIRST_PICTURE];

    slot->texture = &picture->texture;
    slot->width = fn_7F639E64(&picture->texture);
    slot->height = fn_7F639E74(&picture->texture);
    slot->drop = drop;
    slot->scale = scale;
    slot->before = before;
    slot->after = after;
    slot->has_shadow = has_shadow;
}

// Takes the picture that a font shows for a character out again.
void RS_fontRemoveLetterPicture(Font *font, unsigned short letter)
{
    FontPicture *slot = &font->pictures[letter - TEXT_FIRST_PICTURE];

    RS_textureCacheRemoveTexture(slot->texture);
    slot->texture = 0;
}

// Returns one of the pictures of a font.
const FontPicture *RS_fontGetLetterPicture(const Font *font, int number)
{
    return &font->pictures[number];
}

// Returns the scale of a font.
float RS_fontGetScale(const Font *font)
{
    return font->scale;
}
