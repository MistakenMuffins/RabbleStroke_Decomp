
class type_info;
#pragma implementation "OBJscroller"

#include "common.h"
#include "cutscene/cutscene.h"
#include "globals.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "hud/hud.h"
#include "main/game_state.h"
#include "math_asm.h"
#include "movie/video.h"
#include "objects/object.h"
#include "objects/scroller.h"
#include "shading/tev.h"
#include "shading/texts.h"

enum { LINE_WIDTH = 640, MAX_SPACES = 16 };

// Starts the text that scrolls into the distance: its letters, and the textures for the name of the films and for what comes before that.
int OBJscroller::RS_init(int is_rebel_strike)
{
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_FX_POST_RENDER);
    if (RS_gamehubGetLanguage(SETTING_LANGUAGE) == LANGUAGE_JAPANESE) {
        font = RS_fontLoadByFamily("DFHSGothic-W7", 23, 400, 0, 0, 0);
        has_own_lines = 1;
    } else {
        font = RS_fontLoadByFamily("FranklinGothicNo2", 24, 400, 0, 0, 0);
        RS_fontMoveLetter(font, 'g', 2);
        has_own_lines = 0;
    }
    RS_scrollerMakeLetters(this, RS_textFind(is_rebel_strike ? "Scrollers/SWScrollerR3" : "Scrollers/SWScroller"));
    is_finished = 0;
    time = 0.0f;
    TextureFile *logo = RS_textureFind("StarWars", 0);
    RS_textureInitFromFile(&this->logo, 0, logo, 0, 0, 0.0f);

    char name[80];
    RS_gsysStrcpy(name, "LongTime_");
    RS_gsysStrcat(name, RS_gamehubGetLanguageCode(SETTING_LANGUAGE));
    if (!RS_textureFind(name, 0))
        RS_gsysStrcpy(name, "LongTime");
    TextureFile *long_time = RS_textureFind(name, 0);
    RS_textureInitFromFile(&this->long_time, 0, long_time, 0, 0, 0.0f);
    alpha = 255;
    duration = 95.0f;
    return 1;
}

// Texture coordinates with two bytes each; 1024 is 1.
inline void RS_writeFineTexCoord(short s, short t)
{
    GXWGFifo[0].as_s16 = s;
    GXWGFifo[0].as_s16 = t;
}

inline void RS_writePictureCorner(float x, float y, short s, short t)
{
    RS_writePosition(x, y, 0.0f);
    RS_writeFineTexCoord(s, t);
}

// Draws the text that scrolls into the distance. First the name of the films flies away, and in front of it stands "A long time ago" for a few
// seconds. Both of them and the text get darker far away, because the fog is black.
void OBJscroller::RS_draw(int mode)
{
    if (mode != 2 || is_finished)
        return;

    Matrix34 matrix;
    float projection[4][4];

    RS_scrollerSetupDraw(&logo);
    ViewCamera *camera = current_view->camera;
    Viewport *viewport = current_view->viewport;
    RS_makePerspective(projection, 40.0f, camera->aspect, camera->near_distance, camera->far_distance);
    RS_viewportPushProjection(viewport, projection, 0, 1);
    GXSetCurrentMtx(0);

    RS_mtxFromTranslation(matrix, 0.0f, 0.0f, logo_z);
    GXLoadPosMtxImm(matrix, 0);
    RS_viewportPushFog(viewport, 4, 2400.0f, 3250.0f, &render_state->black);
    Color color;
    color.r = color.g = color.b = 255;
    color.a = alpha;
    setTevRegister(1, color);
    GXBegin(128, 0, 4);
    RS_writePictureCorner(-210.0f, 100.0f, 0, 0);
    RS_writePictureCorner(210.0f, 100.0f, 1024, 0);
    RS_writePictureCorner(210.0f, -100.0f, 1024, 1024);
    RS_writePictureCorner(-210.0f, -100.0f, 0, 1024);

    float brightness;
    if (time <= 1.0f)
        brightness = time;
    else if (time <= 4.5f)
        brightness = 1.0f;
    else if (time <= 5.5f)
        brightness = 1.0f - (time - 4.5f);
    else
        brightness = 0.0f;
    if (time <= 5.5f) {
        RS_mtxFromScaleFactors(matrix, 1.83f, 1.55f, 1.0f);
        fn_8003ED90(matrix, 0.0f, -4.0f, -300.0f);
        GXLoadPosMtxImm(matrix, 0);
        fn_7F63A210(&long_time, 0);
        color.r = color.g = color.b = (unsigned char)(brightness * 255.0f);
        color.a = alpha;
        setTevRegister(1, color);
        GXBegin(128, 0, 4);
        RS_writePictureCorner(-126.0f, 100.0f, 0, 0);
        RS_writePictureCorner(126.0f, 100.0f, 1024, 0);
        RS_writePictureCorner(126.0f, -100.0f, 1024, 1024);
        RS_writePictureCorner(-126.0f, -100.0f, 0, 1024);
    }

    RS_mtxFromTranslation(matrix, 0.0f, text_y, 0.0f);
    RS_mtxRotX(matrix, -67.7f);
    fn_8003ED90(matrix, 2.7f, 15.0f, -765.0f);
    GXLoadPosMtxImm(matrix, 0);
    fn_7F63A210(font->texture, 0);
    fn_7F63BB3C(4, 1900.0f, 2500.0f, camera->near_distance, camera->far_distance, render_state->black);

    if (time > 90.0f) {
        brightness = 1.0f - (time - 90.0f) * 0.2f;
        brightness = RS_clamp(brightness, 0.0f, 1.0f);
    } else {
        brightness = 1.0f;
    }
    color.r = 199;
    color.g = 183;
    color.b = 105;
    color.a = (unsigned char)(alpha * brightness);
    GXSetTevColor(1, color);

    const ScrollerLetter *letter = letters;
    GXBegin(128, 0, (unsigned short)(letter_count << 2));
    for (unsigned int i = 0; i < letter_count; i++, letter++) {
        RS_writePosition(letter->corners[0].u.values[0], letter->corners[0].u.values[1], letter->corners[0].u.values[2]);
        RS_writeFineTexCoord(letter->map[0][0], letter->map[0][1]);
        RS_writePosition(letter->corners[1].u.values[0], letter->corners[1].u.values[1], letter->corners[1].u.values[2]);
        RS_writeFineTexCoord(letter->map[1][0], letter->map[1][1]);
        RS_writePosition(letter->corners[2].u.values[0], letter->corners[2].u.values[1], letter->corners[2].u.values[2]);
        RS_writeFineTexCoord(letter->map[2][0], letter->map[2][1]);
        RS_writePosition(letter->corners[3].u.values[0], letter->corners[3].u.values[1], letter->corners[3].u.values[2]);
        RS_writeFineTexCoord(letter->map[3][0], letter->map[3][1]);
    }
    RS_viewportPopFog(viewport);
    RS_viewportPopProjection(viewport, 1);
}

// Makes the letters of the text that scrolls into the distance, line by line. The lines are as wide as the picture: the spaces are stretched, and a line
// that has become too long is made again without its last word. In the text, * centers a line, { makes it large and } makes it small.
float RS_scrollerMakeLetters(OBJscroller *scroller, const Text *text)
{
    const u16 *next = text->text;
    const u16 *line_end = 0; // the place for the break when the text gets wider than the column
    unsigned int spaces[MAX_SPACES]; // the first letter after each one

    scroller->letters = (ScrollerLetter *)RS_memAlloc(text->length * sizeof(ScrollerLetter), 0);
    float y = 0.0f;
    unsigned int i;
    scroller->letter_count = 0;
    do {
        float x = 0.0f;
        int is_centered = 0;
        float x_scale = 1.0f;
        unsigned int space_count = 0;
        float y_scale = 1.1f;
        int has_letters = 0;
        unsigned int first = scroller->letter_count;
        const u16 *start = next;

        for (;;) {
            int code = *next++;
            if (code == '\r')
                continue;
            if (code == '\n' || code == 0 || line_end == next || (!scroller->has_own_lines && x > 592.0f && code == ' ')) {
                line_end = 0;
                if (has_letters) {
                    float right = scroller->letters[scroller->letter_count - 1].corners[1].u.values[0];
                    if (is_centered) {
                        x = (LINE_WIDTH - right) * 0.5f;
                        for (i = first; i < scroller->letter_count; i++)
                            RS_scrollerLetterMove(&scroller->letters[i], x);
                    } else {
                        x = (LINE_WIDTH - right) / space_count;
                        if (x < -2.0f) {
                            line_end = next - 2;
                            while (*line_end != ' ')
                                line_end--;
                            line_end++;
                            next = start;
                            scroller->letter_count = first;
                            break;
                        }
                        if (code != '\n' && code != 0) {
                            for (i = 0; i < space_count; i++) {
                                for (unsigned int j = spaces[i]; j < scroller->letter_count; j++)
                                    RS_scrollerLetterMove(&scroller->letters[j], x);
                            }
                        }
                    }
                    for (i = first; i < scroller->letter_count; i++)
                        RS_scrollerLetterMove(&scroller->letters[i], -320.0f);
                }
                y -= 61.0f;
                break;
            }
            switch (code) {
            case ' ':
                spaces[space_count++] = scroller->letter_count;
                x += 20.0f;
                break;
            case '*':
                is_centered = 1;
                break;
            case '{':
                y -= 30.5f;
                x_scale = 1.2f;
                y_scale = 2.7f;
                x = x_scale * 0.5f - 0.5f;
                break;
            case '}':
                x_scale = 0.86956525f;
                y_scale = 0.84615386f;
                x = x_scale * 0.5f - 0.5f;
                break;
            default:
                x += RS_scrollerLetterInit(scroller->font, &scroller->letters[scroller->letter_count++], code, x, y, x_scale, y_scale);
                has_letters = 1;
                x += 4.0f;
                break;
            }
        }
    } while (*next);
    return y;
}

// Sets up the graphics chip for all that a scroller draws: a texture in one color, over what is there already.
void RS_scrollerSetupDraw(TextureObject *texture)
{
    RS_shadingResetMaterial(shading_state);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 13, 1, 2, 10);
    GXSetCurrentMtx(0);
    fn_7F63A210(texture, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 60, 0, 125);
    GXSetNumChans(0);
    GXSetNumTevStages(1);
    fn_7F63B978(0, 0, 0, 255);
    fn_7F63B464(0, 15, 8, 2, 15);
    fn_7F63B4EC(0, 0, 0, 0, 1, 0);
    fn_7F63B4A8(0, 7, 4, 1, 7);
    fn_7F63B554(0, 0, 0, 0, 1, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, LOGIC_OLD);
    GXSetZMode(0, 7, 0);
    GXSetZCompLoc(1);
    GXSetCullMode(0);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
}

// Constructor of a text that fills the whole screen.
OBJscroller::OBJscroller(int type) : R3Object(type)
{
}

// How many seconds a scrolling text still takes.
float RS_scrollerGetTimeLeft(OBJscroller *scroller)
{
    return scroller->duration - scroller->time;
}

// Removes the text that scrolls into the distance and what it has loaded.
void OBJscroller::RS_delete()
{
    RS_textureCacheRemoveTexture(&long_time);
    RS_textureCacheRemoveTexture(&logo);
    RS_fontRelease(font);
    RS_memFreeLater(letters, 5);
    delete this;
}

// Updates the text that scrolls into the distance for one frame.
void OBJscroller::RS_update()
{
    time += frame_seconds;
    logo_z = (5.5f - time) * 300.0f - 150.0f;
    text_y = (time - 16.0f) * 32.5f - 400.0f;
    if (time <= 5.5f)
        logo_z = 500.0f;
    if (time > duration)
        is_finished = 1;
}

// Makes one letter of the text that scrolls into the distance. Returns how far away the next one is.
float RS_scrollerLetterInit(Font *font, ScrollerLetter *letter, unsigned short code, float x, float y, float x_scale, float y_scale)
{
    RS_fontGetLetterCorners(font, code, letter->map[0]);
    const FontLetter *info = RS_fontFindLetter(font, code);
    float width = (info->right - info->left) * x_scale;
    float height = (info->bottom - info->top) * y_scale;

    x += (float)info->before * x_scale;
    y += (float)info->rise * y_scale;
    letter->corners[0].u.values[0] = x;
    letter->corners[0].u.values[1] = y;
    letter->corners[1].u.values[0] = x + width;
    letter->corners[1].u.values[1] = y;
    letter->corners[2].u.values[0] = x + width;
    letter->corners[2].u.values[1] = y - height;
    letter->corners[3].u.values[0] = x;
    letter->corners[3].u.values[1] = y - height;
    letter->corners[0].u.values[2] = letter->corners[1].u.values[2] = letter->corners[2].u.values[2] = letter->corners[3].u.values[2] = 0.0f;
    return (info->width + info->after) * x_scale;
}

// Moves a letter of the text that scrolls into the distance to the right.
void RS_scrollerLetterMove(ScrollerLetter *letter, float distance)
{
    for (int i = 0; i < 4; i++)
        letter->corners[i].u.values[0] += distance;
}
