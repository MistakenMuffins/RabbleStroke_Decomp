#include "hud/captions.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "models/model.h"
#include "shading/texts.h"

enum {
    CAPTION_LINE_COUNT = 2, // on the screen
    CAPTION_LINE_LENGTH = 128 // letters
};
#define CAPTION_LINE_WIDTH 0.8f // how wide a line can be; 1: the whole screen
#define CAPTION_FADE_TIME 0.05f // for so many seconds each part of a caption fades in, and out again at its end

// A line must not start with one of these: Japanese punctuation, and some of the short words that belong to the one before them.
static const u16 no_line_start[] = {0xff01, 0xff1f, 0x3001, 0x3002, 0x30fb, 0x2026, 0x3092, 0x306f, 0x304c, 0x306e, 0x3067, 0};

// The captions of the game and of its movies. They are off until RS_captionsInit is called.
CaptionQueue caption_queue;

// Updates the captions: makes those that were asked for, shows those that wait as long as fewer than two are on the screen, and removes those
// that are over. When the screen is empty, the next one begins at the first line again.
void RS_captionsUpdate(CaptionQueue *captions, float seconds)
{
    if (!captions->is_on)
        return;

    int were_enabled = OSDisableInterrupts();

    for (unsigned int i = 0; i < captions->new_count; i++) {
        new Caption(captions, captions->new_captions[i].length, captions->new_captions[i].text, captions->new_captions[i].seconds,
            captions->new_captions[i].handle);
    }
    captions->new_count = 0;
    while (captions->first_waiting && captions->shown_count < CAPTION_LINE_COUNT)
        RS_captionShow(captions->first_waiting);
    OSRestoreInterrupts(were_enabled);

    if (captions->shown_count) {
        Caption *next;

        for (Caption *caption = captions->first_shown; caption; caption = next) {
            next = caption->next;
            if (!RS_captionUpdate(caption, seconds)) {
                int were_enabled = OSDisableInterrupts();

                delete caption;
                OSRestoreInterrupts(were_enabled);
            }
        }
    } else {
        captions->line = 0;
    }
}

// Takes the captions with a certain number away: those that are shown fade out.
void RS_captionsRemoveByHandle(CaptionQueue *queue, int handle)
{
    int were_enabled = OSDisableInterrupts();
    Caption *caption;
    Caption *next;

    for (caption = queue->first_shown; caption; caption = next) {
        next = caption->next;
        if (caption->handle == handle)
            RS_captionFadeOut(caption);
    }
    for (caption = queue->first_waiting; caption; caption = next) {
        next = caption->next;
        if (caption->handle == handle)
            delete caption;
    }

    unsigned int count = 0;

    for (unsigned int i = 0; i < queue->new_count; i++) {
        if (queue->new_captions[i].handle != handle)
            queue->new_captions[count++] = queue->new_captions[i];
    }
    queue->new_count = count;
    OSRestoreInterrupts(were_enabled);
}

// Shows the next part of a caption: as much of its text as fits in a line. Words, or in Japanese letters, are added until the line is too wide, then it
// goes back to the last length that fitted. The part is shown for its share of the time, which goes by how many of the letters it has.
void RS_captionShowNextPart(Caption *caption)
{
    u16 line[CAPTION_LINE_LENGTH];
    float low_x;
    float high_x;
    float low_y;
    float high_y;
    unsigned int length = 0;
    unsigned int fitting_length = 0; // the last one with which the line was not too wide
    unsigned int used = 0; // how many letters of the rest that takes, with the spaces that are left out
    unsigned int fitting_used = 0;
    unsigned int shown_length;

    if (caption->is_word_wrapped) {
        for (;;) {
            while (caption->rest[used] != ' ' && caption->rest[used] && length < CAPTION_LINE_LENGTH) {
                line[length] = caption->rest[used];
                length++;
                used++;
            }
            line[length] = 0;
            RS_textImageSetText(&caption->image, line);
            RS_textImageMeasure(&caption->image, &low_x, &high_x, &low_y, &high_y);
            if (high_x - low_x > CAPTION_LINE_WIDTH) {
                line[fitting_length] = 0;
                RS_textImageSetText(&caption->image, line);
                shown_length = fitting_length;
                caption->rest += fitting_used;
                break;
            }
            if (!caption->rest[used]) {
                caption->rest += used;
                shown_length = length;
                break;
            }
            fitting_length = length;
            fitting_used = used;
            line[length++] = caption->rest[used++];
        }
    } else {
        while (caption->rest[used] == ' ')
            used++;
        while (1) {
            if (caption->rest[used] && length < CAPTION_LINE_LENGTH)
                line[length++] = caption->rest[used++];
            line[length] = 0;
            RS_textImageSetText(&caption->image, line);
            RS_textImageMeasure(&caption->image, &low_x, &high_x, &low_y, &high_y);
            if (high_x - low_x > CAPTION_LINE_WIDTH) {
                line[fitting_length] = 0;
                RS_textImageSetText(&caption->image, line);
                shown_length = fitting_length;
                caption->rest += fitting_used;
                break;
            }
            if (!caption->rest[used]) {
                caption->rest += used;
                shown_length = length;
                break;
            }
            fitting_length = length;
            fitting_used = used;
        }
        if (shown_length) {
            // The next line must not start with one of these: it starts with the letter before.
            // BUG: that one stays at the end of this line, too, as the line is not cut in front of it but behind it.
            for (int i = 0; no_line_start[i]; i++) {
                if (*caption->rest == no_line_start[i]) {
                    caption->rest--;
                    while (*caption->rest == ' ')
                        caption->rest--;
                    line[shown_length--] = 0;
                    RS_textImageSetText(&caption->image, line);
                    break;
                }
            }
        }
    }

    if (!*caption->rest) {
        caption->part_time = caption->part_time_left = caption->rest_time;
        caption->rest_time = 0.0f;
    } else {
        float time = caption->time * ((float)shown_length / (float)caption->length);

        caption->part_time_left = time;
        caption->rest_time -= time;
        caption->part_time = time;
    }
}

// How high the next caption stands: the lines take turns.
static inline float RS_nextCaptionY(CaptionQueue *queue)
{
    float y = queue->line * 0.057f + 0.88f;

    queue->line = (queue->line + 1) % CAPTION_LINE_COUNT;
    return y;
}

// Shows a caption that waits: sets up its look and starts with its first part.
void RS_captionShow(Caption *caption)
{
    Font *font;

    if (RS_gamehubGetRegion() != REGION_JAPAN) {
        font = RS_fontFind("FranklinGotCdITC_24_400_N");
        caption->is_word_wrapped = 1;
    } else {
        font = RS_fontFind("DFHSGothic-W7_19_400_N");
        caption->is_word_wrapped = RS_gamehubGetLanguage(SETTING_CAPTIONS) != LANGUAGE_JAPANESE;
    }
    RS_textImageSetFont(&caption->image, font);
    caption->image.RS_setView(-1);
    RS_textImageSetSize(&caption->image, 0.7f);
    RS_textImageSetColor(&caption->image, 0, 255, 255, 255, 255);
    RS_textImageSetShadow(&caption->image, 1, 1.5f, 1.5f, 0.7f);
    RS_textImageSetOpacity(&caption->image, 0.0f);
    RS_textImageSetVisible(&caption->image, 1);
    RS_textImageSetAlignment(&caption->image, TEXT_IMAGE_CENTER);

    RS_unlinkCaption(caption, &caption->queue->first_waiting, &caption->queue->last_waiting);
    RS_linkCaption(caption, &caption->queue->first_shown, &caption->queue->last_shown);
    caption->queue->shown_count++;
    caption->is_shown = 1;

    caption->y = RS_nextCaptionY(caption->queue);
    RS_captionShowNextPart(caption);
}

// How opaque something is that fades in at the start and out at the end of its time.
static inline float RS_fadeInOut(float time_left, float time, float fade_time)
{
    if (time_left > time - fade_time)
        return RS_clamp(1.0f - (time_left - (time - fade_time)) / fade_time, 0.0f, 1.0f);
    if (time_left < fade_time)
        return RS_clamp(time_left / fade_time, 0.0f, 1.0f);
    return 1.0f;
}

// Updates a caption that is shown: it fades in and out, and its next part follows when the time of this one is over. Returns 0 when there is
// none left.
int RS_captionUpdate(Caption *caption, float seconds)
{
    caption->time_left -= seconds;
    if (caption->time_left < 0.0f)
        caption->time_left = 0.0f;

    RS_textImageSetOpacity(&caption->image, RS_fadeInOut(caption->part_time_left, caption->part_time, CAPTION_FADE_TIME));
    RS_textImageSetPosition(&caption->image, 0.5f, caption->y);

    caption->part_time_left -= seconds;
    if (caption->part_time_left <= 0.0f) {
        if (caption->rest_time <= 0.0f)
            return 0;
        RS_captionShowNextPart(caption);
        RS_textImageSetPosition(&caption->image, 0.5f, caption->y);
    }
    return 1;
}

// Gets the captions ready for a level. last_shown is not cleared here, but it is 0 at this point anyway: removing the last caption of a list
// clears it.
void RS_captionsInit(CaptionQueue *captions)
{
    if (captions->is_on)
        RS_captionsFree(captions);
    captions->first_waiting = 0;
    captions->last_waiting = 0;
    captions->shown_count = 0;
    captions->first_shown = 0;
    captions->new_count = 0;
    captions->line = 0;
    captions->is_on = 1;
}

// Removes all captions at the end of a level. Nothing is shown until RS_captionsInit is called again.
void RS_captionsFree(CaptionQueue *captions)
{
    int were_enabled = OSDisableInterrupts();

    if (captions->is_on) {
        while (captions->first_waiting)
            delete captions->first_waiting;
        while (captions->first_shown)
            delete captions->first_shown;
        captions->is_on = 0;
    }
    OSRestoreInterrupts(were_enabled);
}

// Adds a caption, if they are turned on in the settings. It is only written down here, as this can run on another thread: RS_captionsUpdate makes it.
void RS_captionsAdd(CaptionQueue *queue, int length, const u16 *text, float seconds, int handle)
{
    int were_enabled = OSDisableInterrupts();

    if (current_saved_game.settings & GAME_SETTING_CAPTIONS && queue->is_on) {
        if (queue->new_count >= NEW_CAPTION_COUNT) {
            RS_debugPrint("*** Warning: dropping new subtitle due to full queue!");
        } else {
            queue->new_captions[queue->new_count].length = length;
            RS_memCopy(queue->new_captions[queue->new_count].text, text, length * 2);
            queue->new_captions[queue->new_count].seconds = seconds;
            queue->new_captions[queue->new_count].handle = handle;
            queue->new_count++;
        }
    }
    OSRestoreInterrupts(were_enabled);
}

// Takes all captions away: those that are shown fade out.
void RS_captionsRemoveAll(CaptionQueue *queue)
{
    int were_enabled = OSDisableInterrupts();
    Caption *caption;
    Caption *next;

    for (caption = queue->first_shown; caption; caption = next) {
        next = caption->next;
        RS_captionFadeOut(caption);
    }
    for (caption = queue->first_waiting; caption; caption = next) {
        next = caption->next;
        delete caption;
    }
    queue->new_count = 0;
    OSRestoreInterrupts(were_enabled);
}

// Makes a caption that waits until there is room on the screen, with a copy of its text.
Caption::Caption(CaptionQueue *queue, int length, const u16 *text, float seconds, int handle) : image(-1, 1)
{
    this->queue = queue;
    this->handle = handle;
    time = seconds;
    rest_time = seconds;
    time_left = seconds;
    this->text = new u16[length + 1];
    RS_memCopy(this->text, text, length * 2);
    this->text[length] = 0;
    this->length = length;
    rest = this->text;
    RS_captionLink(this, &this->queue->first_waiting, &this->queue->last_waiting);
    is_shown = 0;
    is_listed = 1;
}

// Destructor of a caption: takes it out of its list and frees its text.
Caption::~Caption()
{
    if (is_listed) {
        if (is_shown) {
            RS_captionUnlink(this, &queue->first_shown, &queue->last_shown);
            queue->shown_count--;
        } else {
            RS_captionUnlink(this, &queue->first_waiting, &queue->last_waiting);
        }
        delete[] text;
        is_listed = 0;
    }
}

// Puts a caption at the end of a list.
void RS_captionLink(Caption *caption, Caption **first, Caption **last)
{
    RS_linkCaption(caption, first, last);
}

// Takes a caption out of its list.
void RS_captionUnlink(Caption *caption, Caption **first, Caption **last)
{
    RS_unlinkCaption(caption, first, last);
}

// Lets a caption that is shown end now: it only fades out, and the rest of its text is dropped.
void RS_captionFadeOut(Caption *caption)
{
    if (caption->part_time_left > CAPTION_FADE_TIME)
        caption->part_time_left = CAPTION_FADE_TIME;
    caption->rest_time = 0.0f;
}
