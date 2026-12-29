#ifndef CAPTIONS_H
#define CAPTIONS_H

// The texts of what is said in the game and in its movies, which appear at the bottom of the screen: at most two at a time, in lines of their
// own. The game calls them subtitles (by the message in RS_captionsAdd). New ones can come from another thread, so interrupts are off while the
// lists change.

#include "graphics/image.h"

struct Caption;
struct CaptionQueue;

extern "C" {

// A caption is in one of two lists: those that wait and those that are shown. first and last are the ends of its list.
void RS_captionLink(Caption *caption, Caption **first, Caption **last); // puts it at the end
void RS_captionUnlink(Caption *caption, Caption **first, Caption **last); // takes it out

}

struct Caption {
    Caption *next;
    CaptionQueue *queue;
    TextImage image; // of the part that is shown
    u16 *text; // its own copy
    const u16 *rest; // what has not been shown yet
    u16 length; // of text
    u8 unk_7e[0x80 - 0x7e];
    float time; // how long all of it is shown, in seconds
    float rest_time; // how long the parts are that have not been shown yet
    float part_time_left; // until the next part
    float part_time; // how long this part is shown
    float time_left; // UNUSED: starts as time and counts down, but nothing reads it
    int handle; // of the speech it belongs to; -1: none
    float y; // from 0 to 1 over the whole screen
    int is_word_wrapped; // lines end between words; not in Japanese
    int is_listed;
    int is_shown; // which list it is in

    Caption(CaptionQueue *queue, int length, const u16 *text, float seconds, int handle) NAMED(Caption__ctor);
    ~Caption();
};

// One that was asked for but not made yet.
struct NewCaption {
    int length;
    u16 text[1024];
    float seconds;
    int handle;
};

enum { NEW_CAPTION_COUNT = 2 };

struct CaptionQueue {
    Caption *first_waiting;
    Caption *last_waiting;
    Caption *first_shown;
    Caption *last_shown;
    unsigned int shown_count;
    NewCaption new_captions[NEW_CAPTION_COUNT];
    unsigned int new_count;
    unsigned int line; // where the next one appears: 0 or 1
    int is_on;

    CaptionQueue() : is_on(0) {}
};

// The same as RS_captionLink and RS_captionUnlink, which use them.
inline void RS_linkCaption(Caption *caption, Caption **first, Caption **last)
{
    caption->next = 0;
    if (*last)
        (*last)->next = caption;
    else
        *first = caption;
    *last = caption;
}

inline void RS_unlinkCaption(Caption *caption, Caption **first, Caption **last)
{
    if (*first == caption) {
        *first = caption->next;
        if (!*first)
            *last = 0;
    } else {
        Caption *previous = *first;
        Caption *next = caption->next;

        while (previous->next != caption)
            previous = previous->next;
        previous->next = next;
        if (!next)
            *last = previous;
    }
}

extern "C" {

extern CaptionQueue caption_queue;

void RS_captionsInit(CaptionQueue *captions); // gets them ready for a level
void RS_captionsFree(CaptionQueue *captions);
void RS_captionsUpdate(CaptionQueue *captions, float seconds);
void RS_captionsRemoveByHandle(CaptionQueue *queue, int handle); // takes texts away: -1: all that were shown without a handle
void RS_captionsAdd(CaptionQueue *queue, int length, const u16 *text, float seconds, int handle);
void RS_captionsRemoveAll(CaptionQueue *queue);

void RS_captionShow(Caption *caption); // shows one that waits
void RS_captionShowNextPart(Caption *caption); // shows its next part
int RS_captionUpdate(Caption *caption, float seconds); // updates one that is shown; returns 0 when it is over
void RS_captionFadeOut(Caption *caption); // lets one that is shown end now

}

#endif
