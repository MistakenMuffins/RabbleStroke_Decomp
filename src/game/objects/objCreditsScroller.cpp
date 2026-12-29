
class type_info;
#pragma implementation "OBJcredits"

#include "globals.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "math_asm.h"
#include "objects/object_table.h"
#include "objects/scroller.h"
#include "system/pad.h"

// Sets the credits up: which text they show, room for the text that scrolls, their font and texts, and the black circle that covers the picture
// behind them at first.
int OBJcredits::RS_init(unsigned char is_single_player)
{
    unsigned int i;

    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_FX_POST_RENDER);
    text_opacity = 1.0f;
    state = CREDITS_FADING_IN;
    page_state = CREDITS_PAGE_NEXT;
    is_finished = false;
    is_text_finished = false;
    scroll = 0.0f;
    if (is_single_player == 1) {
        first_text = credits_text;
        scroll_speed = 14.5208f;
    } else {
        first_text = coop_credits_text;
        scroll_speed = 14.527f;
    }
    text = first_text;
    cover = 1.0f;
    button_time = -1.0f;

    for (i = 0; i < CREDITS_LINES; i++)
        lines[i] = (unsigned short *)RS_memAlloc(128 * sizeof(unsigned short), 0);
    left_text = (unsigned short *)RS_memAlloc(4096 * sizeof(unsigned short), 0);
    right_text = (unsigned short *)RS_memAlloc(4096 * sizeof(unsigned short), 0);

    font = RS_fontLoadByFamily("FranklinGothicNo2", 24, 400, false, 0, 0);
    for (i = 0; i < CREDITS_TEXTS; i++) {
        TextImage *image = new TextImage(-1, 1);

        images[i] = image;
        RS_textImageSetFont(image, font);
        RS_textImageSetStretch(image, 1.045f);
        RS_textImageSetColor(image, 0, 122, 178, 255, 255);
        RS_textImageSetShadow(image, 1, 2.0f, 2.0f, 0.9f);
        RS_textImageSetSpacing(image, 3.25f / 640.0f, 0.0f);
        RS_textImageSetLayer(image, 1);
    }

    RS_textureInitFromFile(&cover_texture, 0, RS_textureFind("circle", 0), 0, 0, 0.0f);
    cover_circle = new ScreenColor;
    RS_screenColorSetPosition(cover_circle, 320.0f, 132.0f);
    RS_screenColorSetTexture(cover_circle, &cover_texture);
    RS_screenColorSetColor(cover_circle, 0, 0, 0, 255);
    RS_screenColorSetStretch(cover_circle, 4.0f / 3.0f);
    return 1;
}

// Updates the credits for one frame. They end after their last page, or when a button is held down for a moment.
void OBJcredits::RS_update()
{
    switch (state) {
    case CREDITS_FADING_IN:
        cover -= frame_seconds * 1.5f;
        if (cover < 0.0f)
            cover = 0.0f;
        if (is_text_finished)
            state = CREDITS_FADING_OUT;
        break;
    case CREDITS_FADING_OUT:
        text_opacity -= frame_seconds;
        if (text_opacity < 0.0f) {
            text_opacity = 0.0f;
            is_finished = true;
        }
        break;
    }

    if (button_time < 0.0f) {
        button_time = RS_min(button_time + frame_seconds, 0.0f);
    } else {
        Pad *pad = RS_padGet(0);

        if (pad->is_connected && pad->is_status_valid) {
            if (pad->buttons & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_START))
                button_time += frame_seconds;
            else
                button_time = 0.0f;
        } else {
            button_time = 0.0f;
        }
        if (button_time > 0.1f)
            is_finished = true;
    }

    RS_creditsUpdatePages(this, text_opacity, frame_seconds);
    if (cover > 0.05f)
        RS_screenColorSetSize(cover_circle, RS_smoothStep(cover) * 2.35f);
    else
        RS_screenColorSetVisible(cover_circle, false);
}

// Shows the pages of the credits one after the other: each appears, stays as long as the text says and disappears. After the last one comes the text
// that scrolls; when that is over, the pages after it are next. opacity is for all of the text.
void RS_creditsUpdatePages(OBJcredits *credits, float opacity, float seconds)
{
    int i;

    switch (credits->page_state) {
    case CREDITS_PAGE_NEXT:
        credits->text_opacity = 0.0f;
        if (RS_creditsReadPage(credits)) {
            for (i = 0; i < 16; i++)
                RS_textImageSetVisible(credits->images[i], credits->RS_usesImage(i) ? true : false);
            credits->page_state = CREDITS_PAGE_APPEARS;
        } else {
            credits->page_state = CREDITS_SCROLL;
            break;
        }
        // falls through
    case CREDITS_PAGE_APPEARS:
        credits->text_opacity += seconds * 3.0f;
        if (credits->text_opacity > 1.0f) {
            credits->text_opacity = 1.0f;
            credits->page_state = CREDITS_PAGE_STAYS;
        }
        break;
    case CREDITS_PAGE_STAYS:
        credits->page_time_left -= seconds;
        if (credits->page_time_left < 0.0f && !credits->is_text_finished)
            credits->page_state = CREDITS_PAGE_DISAPPEARS;
        break;
    case CREDITS_PAGE_DISAPPEARS:
        credits->text_opacity -= seconds * 3.0f;
        if (credits->text_opacity < 0.0f) {
            credits->text_opacity = 0.0f;
            credits->page_state = CREDITS_PAGE_NEXT;
        }
        break;
    case CREDITS_SCROLL:
        credits->text_opacity += seconds * 0.333f;
        if (credits->text_opacity > 1.0f)
            credits->text_opacity = 1.0f;
        if (RS_creditsScroll(credits, seconds)) {
            while (*credits->text++ != '~') {
            }
            credits->text_opacity = 0.0f;
            credits->page_state = CREDITS_PAGE_NEXT;
        }
        break;
    }

    for (i = 0; i < 16; i++) {
        if (credits->RS_usesImage(i))
            RS_textImageSetOpacity(credits->images[i], credits->text_opacity * opacity);
    }
}

// Reads the next page of the credits and puts it into their texts. The text consists of lines with commands between them, which start with a #:
//   #s:0 to #s:2   a new line starts, in this size of letters
//   #p:5           some more distance to the next line, 12 pixels for each
//   #g:2           from here on there are two (or three) columns
//   #e:1           the next column starts, at the same height as the first one
//   #l #c #r       the lines that follow stand to the left of their place, around it or to the right
//   ##:5           the end of the page, and for how many seconds it is shown
//   #q             the credits end with this page
//   #m:1           from here on the text scrolls; #m:0 goes back to pages
// The page is moved up or down in the end so that its middle is at that of the screen. Returns 0 if the text that scrolls comes next.
int RS_creditsReadPage(OBJcredits *credits)
{
    unsigned short line[256];
    float bottom;
    float y = 0.0f;
    float columns_y = -1.0f;
    int is_complete = false;
    int number = -1; // of the line
    int length = -1;
    int columns = -1;
    int size = 0;
    int old_size;
    int column = 0;
    int alignment = TEXT_IMAGE_CENTER;
    int i;

    while (!is_complete) {
        unsigned short letter = (unsigned char)*credits->text++;

        if (letter == 0) {
            credits->text = credits->first_text;
            credits->page_time_left = 5.0f;
            credits->state = CREDITS_FADING_IN;
            credits->page_state = CREDITS_PAGE_NEXT;
            break;
        }
        if (letter == '#') {
            letter = (unsigned char)*credits->text++;
            switch (letter) {
            case 's':
                old_size = size;
                credits->text++;
                size = *credits->text++ - '0';
            finish_line:
                if (number != -1) {
                    TextImage *image = credits->images[number];
                    float x = 320.0f;

                    if (columns == 2) {
                        if (column == 1)
                            x -= 128.0f;
                        if (column == 2)
                            x += 128.0f;
                    }
                    if (columns == 3) {
                        if (column == 1)
                            x -= 640.0f / 3.0f;
                        if (column == 3)
                            x += 640.0f / 3.0f;
                    }
                    RS_textImageSetAlignment(image, alignment);
                    RS_textImageSetPosition(image, x / 640.0f, y / 480.0f);
                    RS_textImageSetSize(image, credits_text_sizes[old_size]);
                    RS_textImageSetText(image, line);
                    RS_textImageMeasure(image, 0, 0, 0, &bottom);
                    y = bottom + credits->font->file->line_height * credits_text_sizes[size];
                }
                number++;
                length = 0;
                break;
            case 'p':
                credits->text++;
                y += (*credits->text++ - '0') * 12.0f;
                break;
            case 'g':
                columns_y = y;
                credits->text++;
                columns = *credits->text++ - '0';
                break;
            case 'e':
                y = columns_y;
                credits->text++;
                column = *credits->text++ - '0';
                break;
            case 'l':
                alignment = TEXT_IMAGE_LEFT;
                column = 0;
                break;
            case 'c':
                alignment = TEXT_IMAGE_CENTER;
                column = 0;
                break;
            case 'r':
                alignment = TEXT_IMAGE_RIGHT;
                column = 0;
                break;
            case 'q':
                credits->is_text_finished = true;
                break;
            case 'm':
                credits->text++;
                if (*credits->text++ == '1') {
                    credits->used_images = 0;
                    return 0;
                }
                break;
            case '#': {
                int seconds = 0;
                credits->text++;
                while (1) {
                    letter = *credits->text++;
                    if (letter < '0' || letter > '9') {
                        credits->text--;
                        break;
                    }
                    seconds = seconds * 10 + (unsigned char)(letter - '0');
                }
                credits->page_time_left = seconds;
                is_complete = true;
                old_size = size;
                goto finish_line;
            }
            }
        } else {
            line[length++] = letter;
            line[length] = 0;
        }
    }

    if ((unsigned int)(number + 1) > 1)
        credits->used_images = (1 << number) - 1;
    else
        credits->used_images = 0;

    float top = 1e9f;
    bottom = -1e9f;
    for (i = 0; i < 16; i++) {
        if (credits->RS_usesImage(i)) {
            float low_y;
            float high_y;

            RS_textImageMeasure(credits->images[i], 0, 0, &low_y, &high_y);
            if (low_y < top)
                top = low_y;
            if (high_y > bottom)
                bottom = high_y;
        }
    }
    for (i = 0; i < 16; i++) {
        if (credits->RS_usesImage(i))
            RS_textImageMove(credits->images[i], 0.0f, (132.0f - (bottom - top) * 0.5f) / 480.0f);
    }
    return 1;
}

// Shows the part of the credits that scrolls. All of the text that is on the screen now goes into the images: those on both sides of a tabulator into two
// columns, each of a single image with many lines, and lines that start with a # into images of their own, in the middle of the screen. Returns 1 when
// the text has reached its end, a ~.
int RS_creditsScroll(OBJcredits *credits, float seconds)
{
    unsigned short *texts[2 + CREDITS_LINES];
    int lengths[2 + CREDITS_LINES];
    float middle_y[2 + CREDITS_LINES];
    unsigned int i;
    int is_complete;

    texts[0] = credits->left_text;
    texts[1] = credits->right_text;
    for (i = 0; i < CREDITS_LINES; i++)
        texts[2 + i] = credits->lines[i];
    for (i = 0; i < 2 + CREDITS_LINES; i++) {
        *texts[i] = 0;
        lengths[i] = 0;
        RS_textImageSetVisible(credits->images[i], false);
    }

    const char *text = credits->text;
    float first_y = 0.0f;
    float y = -credits->scroll;
    unsigned int used = 2;
    unsigned int current = 0;
    unsigned int count = 2;
    int is_shown = false;
    int has_first = false;
    is_complete = false;
    do {
        unsigned short letter = (unsigned char)*text++;

        switch (letter) {
        case '~':
            return 1;
        case '\t':
            current = 1;
            break;
        case '#':
            current = count;
            if (is_shown) {
                used = count + 1;
                count = used;
            }
            middle_y[current] = y;
            break;
        case '\n':
            if (is_shown) {
                for (i = 0; i < 2; i++) {
                    texts[i][lengths[i]++] = '\n';
                    texts[i][lengths[i]] = 0;
                }
            }
            current = 0;
            y += credits->font->file->line_height * 0.26775f;
            if (y >= 0.0f && y <= 284.0f) {
                if (!has_first) {
                    first_y = y;
                    has_first = true;
                }
                is_shown = true;
            } else {
                is_shown = false;
                if (y > 284.0f)
                    is_complete = true;
            }
            break;
        case 0:
            break;
        default:
            if (is_shown) {
                texts[current][lengths[current]++] = letter;
                texts[current][lengths[current]] = 0;
            }
            break;
        }
    } while (!is_complete);

    TextImage *image = credits->images[0];
    RS_textImageSetAlignment(image, TEXT_IMAGE_RIGHT);
    RS_textImageSetPosition(image, 313.0f / 640.0f, first_y / 480.0f);
    RS_textImageSetSize(image, 0.26775f);
    RS_textImageSetVisible(image, true);
    RS_textImageSetText(image, credits->left_text);

    image = credits->images[1];
    RS_textImageSetAlignment(image, TEXT_IMAGE_LEFT);
    RS_textImageSetPosition(image, 327.0f / 640.0f, first_y / 480.0f);
    RS_textImageSetSize(image, 0.26775f);
    RS_textImageSetVisible(image, true);
    RS_textImageSetText(image, credits->right_text);

    for (i = 2; i < count; i++) {
        image = credits->images[i];
        RS_textImageSetAlignment(image, TEXT_IMAGE_CENTER);
        RS_textImageSetSize(image, 0.95f * 0.45f);
        RS_textImageSetPosition(image, 0.5f, middle_y[i] / 480.0f);
        RS_textImageSetVisible(image, true);
        RS_textImageSetText(image, credits->lines[i - 2]);
    }

    credits->used_images = (1 << used) - 1;
    credits->scroll += seconds * credits->scroll_speed * 1.1775f;
    return 0;
}

// Constructor of a text that fills the whole screen, here the credits.
OBJcredits::OBJcredits(int type) : R3Object(type)
{
}

// Removes the credits and what they have.
void OBJcredits::RS_delete()
{
    unsigned int i;

    for (i = 0; i < CREDITS_TEXTS; i++)
        delete images[i];
    RS_textureCacheRemoveTexture(&cover_texture);
    RS_memFree(left_text);
    RS_memFree(right_text);
    for (i = 0; i < CREDITS_LINES; i++)
        RS_memFree(lines[i]);
    RS_fontRelease(font);
    delete cover_circle;
    delete this;
}

// Draws the texts of the credits and the circle that covers the picture behind them, for a screen of 640 x 264 pixels.
void OBJcredits::RS_draw(int mode)
{
    if (mode == 2) {
        Viewport *viewport = current_view->viewport;
        float projection[4][4];

        RS_mtx44Ortho(projection, 0.0f, 264.0f, 0.0f, 640.0f, -1000.0f, 1000.0f);
        RS_viewportPushProjection(viewport, projection, 1, true);
        RS_textImagesDraw(viewport, -1, 1, 1, 1);
        RS_screenColorsDraw(true);
        RS_viewportPopProjection(viewport, true);
    }
}
