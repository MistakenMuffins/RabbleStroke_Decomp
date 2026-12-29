#include "globals.h"
#include "graphics/image.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "math_asm.h"
#include "shading/texts.h"
#include "stdlib.h"

// The texts, counters and timers on the screen. RS_hudTimersInit turns them on.
HudTimers hud_timers;

// Updates the texts, counters and timers of the HUD for one frame: hides those that belong to a part of the HUD that is not shown, lets
// the others fade in and out, and writes the numbers.
void RS_hudTimersUpdate(HudTimers *timers, float seconds)
{
    int is_hidden[2];
    int are_all_hidden = 0;
    int i;

    is_hidden[0] = is_hidden[1] = 0;
    if (RS_viewGetCount() != game_hud.player_count || RS_csServicesIsPlaying(&current_game->cutscenes)) {
        are_all_hidden = 1;
        is_hidden[0] = is_hidden[1] = 1;
    }
    if (game_hud.RS_getOpacity(0) <= 0.0f) {
        is_hidden[0] = 1;
        if (game_hud.player_count == 1)
            are_all_hidden = 1;
    }
    if (game_hud.RS_getOpacity(1) <= 0.0f)
        is_hidden[1] = 1;
    if (game_hud.fade[0] <= 0.0f) {
        are_all_hidden = 1;
        is_hidden[0] = is_hidden[1] = 1;
    }

    // Something has changed since the last frame. The loops inside count with i, too: the one around them ends after the first change that it finds.
    for (i = 0; i < 2; i++) {
        if ((!timers->is_player_hidden[i] && is_hidden[i]) || (!timers->are_all_hidden && are_all_hidden)) {
            for (i = 0; i < HUD_TIMER_COUNT; i++) {
                if (timers->timers[i].state == HUD_TIMER_UNUSED)
                    continue;
                if (!are_all_hidden) { // only the numbers of the player whose part is hidden; the texts stay
                    if (timers->timers[i].kind != 0 && timers->timers[i].kind != 1)
                        continue;
                    if (timers->timers[i].kind == 0 && (!is_hidden[0] || timers->timers[i].number_kind == HUD_TIMER_TEXT))
                        continue;
                    if (timers->timers[i].kind == 1 && (!is_hidden[1] || timers->timers[i].number_kind == HUD_TIMER_TEXT))
                        continue;
                }
                RS_textImageSetVisible(timers->timers[i].image, 0);
                timers->timers[i].is_hidden = 1;
            }
            timers->is_player_hidden[0] = 1;
        } else if (timers->is_player_hidden[i] && !is_hidden[i]) {
            for (i = 0; i < HUD_TIMER_COUNT; i++) {
                if (timers->timers[i].state == HUD_TIMER_UNUSED || !timers->timers[i].is_hidden)
                    continue;
                if ((timers->timers[i].kind == 0 || timers->timers[i].kind == 1) && timers->timers[i].number_kind != HUD_TIMER_TEXT) {
                    if (timers->timers[i].kind == 0 && is_hidden[0])
                        continue;
                    if (timers->timers[i].kind == 1 && is_hidden[1])
                        continue;
                }
                RS_textImageSetVisible(timers->timers[i].image, 1);
                timers->timers[i].is_hidden = 0;
            }
            timers->is_player_hidden[0] = 0;
        }
    }
    timers->is_player_hidden[0] = is_hidden[0];
    timers->is_player_hidden[1] = is_hidden[1];
    timers->are_all_hidden = are_all_hidden;

    for (i = 0; i < HUD_TIMER_COUNT; i++) {
        if (timers->timers[i].state == HUD_TIMER_UNUSED || timers->timers[i].is_hidden)
            continue;
        if (timers->timers[i].state == HUD_TIMER_APPEARS) {
            timers->timers[i].opacity += seconds * 2.0f;
            if (timers->timers[i].opacity >= 1.0f) {
                timers->timers[i].opacity = 1.0f;
                timers->timers[i].state = HUD_TIMER_SHOWN;
            }
        } else if (timers->timers[i].state == HUD_TIMER_DISAPPEARS) {
            timers->timers[i].opacity -= seconds * 2.0f;
            if (timers->timers[i].opacity <= 0.0f) {
                timers->timers[i].opacity = 0.0f;
                timers->timers[i].state = HUD_TIMER_UNUSED;
                RS_textImageSetVisible(timers->timers[i].image, 0);
                timers->timers[i].is_hidden = 0;
            }
        } else if (timers->timers[i].state == HUD_TIMER_SHOWN) {
            if (timers->timers[i].time_left > 0.0f) {
                timers->timers[i].time_left -= seconds * 2.0f;
                if (timers->timers[i].time_left <= 0.0f)
                    timers->timers[i].state = HUD_TIMER_DISAPPEARS;
            }
        }
        RS_textImageSetOpacity(timers->timers[i].image, timers->timers[i].opacity);
    }
    RS_hudCountersUpdate(timers);
    RS_hudTimersWriteTimes(timers);
}

// Shows one of the texts of the group InGame over the picture; those of the same kind that are there already fade out. Without is_on that is all.
// time: in half seconds, then it fades out as well; 0: it stays. kind: 0 and 1 are shown only in the view of that player.
void RS_hudTimersShowText(HudTimers *timers, const char *name, float time, int is_on, int kind)
{
    char text_name[256];
    float low_x;
    float high_x;
    float low_y;
    float high_y;

    if (!timers->is_on)
        return;
    if ((kind == 0 || kind == 1) && RS_viewGetCount() <= 1)
        kind = HUD_TIMER_ALL_PLAYERS;

    for (int i = 0; i < HUD_TIMER_COUNT; i++) {
        if (timers->timers[i].number_kind == HUD_TIMER_TEXT && timers->timers[i].state != HUD_TIMER_UNUSED
            && timers->timers[i].state != HUD_TIMER_DISAPPEARS && (timers->timers[i].kind == kind || kind == HUD_TIMER_ALL_PLAYERS))
            timers->timers[i].state = HUD_TIMER_DISAPPEARS;
    }
    if (!is_on)
        return;

    sprintf(text_name, "InGame/%s", name);

    const Text *text = RS_textFind(text_name);

    if (!text)
        return;
    for (int i = 0; i < HUD_TIMER_COUNT; i++) {
        if (timers->timers[i].state == HUD_TIMER_UNUSED) {
            timers->timers[i].opacity = 0.0f;
            timers->timers[i].text = text->text;
            timers->timers[i].time_left = time;
            timers->timers[i].state = HUD_TIMER_APPEARS;
            timers->timers[i].kind = kind;
            timers->timers[i].number_kind = HUD_TIMER_TEXT;
            timers->timers[i].shown_text = text;
            timers->timers[i].is_hidden = 0;
            timers->timers[i].image->RS_setView(kind == 0 ? 0 : kind == 1 ? 1 : -1);
            RS_textImageSetSize(timers->timers[i].image, text->size);
            RS_textImageSetColor(timers->timers[i].image, 0, hud_text_color.r, hud_text_color.g, hud_text_color.b, hud_text_color.a);
            RS_textImageSetShadow(timers->timers[i].image, 1, 1.5f, 1.0f, 0.5f);
            RS_textImageSetOpacity(timers->timers[i].image, 0.0f);
            RS_textImageSetVisible(timers->timers[i].image, 1);
            RS_textImageSetWrap(timers->timers[i].image, 1, 1.5999999f);
            RS_textImageSetPosition(timers->timers[i].image, 0.0f, 0.0f);
            RS_textImageSetAlignment(timers->timers[i].image, TEXT_IMAGE_CENTER);
            RS_textImageSetText(timers->timers[i].image, text->text);
            RS_textImageMeasure(timers->timers[i].image, &low_x, &high_x, &low_y, &high_y);
            RS_textImageSetPosition(timers->timers[i].image, 0.5f, hud_text_heights[timers->timers[i].kind] - (high_y - low_y) * 0.5f - low_y);
            break;
        }
    }
}

// Shows a counter over the picture: a text of the group InGame with a variable of the level's script in it. The counters of the same kind that are
// there already fade out; without is_on that is all.
void RS_hudTimersShowCounter(HudTimers *timers, const char *name, int variable, int is_on, int kind)
{
    char text_name[256];

    if (!timers->is_on)
        return;
    if ((kind == 0 || kind == 1) && RS_viewGetCount() <= 1)
        kind = HUD_TIMER_ALL_PLAYERS;

    for (int i = 0; i < HUD_TIMER_COUNT; i++) {
        if (timers->timers[i].number_kind == HUD_TIMER_NUMBER_VARIABLE && timers->timers[i].state != HUD_TIMER_UNUSED
            && timers->timers[i].state != HUD_TIMER_DISAPPEARS && (timers->timers[i].kind == kind || kind == HUD_TIMER_ALL_PLAYERS))
            timers->timers[i].state = HUD_TIMER_DISAPPEARS;
    }
    if (!is_on)
        return;

    sprintf(text_name, "InGame/%s", name);

    const Text *text = RS_textFind(text_name);

    if (!text)
        return;
    for (int i = 0; i < HUD_TIMER_COUNT; i++) {
        if (timers->timers[i].state == HUD_TIMER_UNUSED) {
            timers->timers[i].opacity = 0.0f;
            timers->timers[i].text = text->text;
            timers->timers[i].time_left = 0.0f;
            timers->timers[i].state = HUD_TIMER_APPEARS;
            timers->timers[i].kind = kind;
            timers->timers[i].number_kind = HUD_TIMER_NUMBER_VARIABLE;
            timers->timers[i].variable = variable;
            timers->timers[i].size = 0.0f;
            timers->timers[i].is_hidden = 0;
            timers->timers[i].image->RS_setView(kind == 0 ? 0 : kind == 1 ? 1 : -1);
            RS_textImageSetSize(timers->timers[i].image, text->size);
            RS_textImageSetColor(timers->timers[i].image, 0, hud_text_color.r, hud_text_color.g, hud_text_color.b, hud_text_color.a);
            RS_textImageSetShadow(timers->timers[i].image, 1, 1.5f, 1.0f, 0.5f);
            RS_textImageSetOpacity(timers->timers[i].image, 0.0f);
            RS_textImageSetVisible(timers->timers[i].image, 1);
            RS_hudCountersUpdate(timers);
            break;
        }
    }
}

// Shows a timer over the picture: a text of the group InGame with a timer of the level's script in it. The timers of the same kind that are there
// already fade out; without is_on that is all.
void RS_hudTimersShowTimer(HudTimers *timers, const char *name, int variable, int is_on, int kind)
{
    char text_name[256];

    if (!timers->is_on)
        return;
    if ((kind == 0 || kind == 1) && RS_viewGetCount() <= 1)
        kind = HUD_TIMER_ALL_PLAYERS;

    for (int i = 0; i < HUD_TIMER_COUNT; i++) {
        if (timers->timers[i].number_kind == HUD_TIMER_NUMBER_SCRIPT_TIME && timers->timers[i].state != HUD_TIMER_UNUSED
            && timers->timers[i].state != HUD_TIMER_DISAPPEARS && (timers->timers[i].kind == kind || kind == HUD_TIMER_ALL_PLAYERS))
            timers->timers[i].state = HUD_TIMER_DISAPPEARS;
    }
    if (!is_on)
        return;

    sprintf(text_name, "InGame/%s", name);

    const Text *text = RS_textFind(text_name);

    if (!text)
        return;
    for (int i = 0; i < HUD_TIMER_COUNT; i++) {
        if (timers->timers[i].state == HUD_TIMER_UNUSED) {
            timers->timers[i].opacity = 0.0f;
            timers->timers[i].text = text->text;
            timers->timers[i].time_left = 0.0f;
            timers->timers[i].state = HUD_TIMER_APPEARS;
            timers->timers[i].kind = kind;
            timers->timers[i].number_kind = HUD_TIMER_NUMBER_SCRIPT_TIME;
            timers->timers[i].variable = variable;
            timers->timers[i].width = 0.0f;
            timers->timers[i].size = 0.0f;
            timers->timers[i].is_hidden = 0;
            timers->timers[i].image->RS_setView(kind == 0 ? 0 : kind == 1 ? 1 : -1);
            RS_textImageSetSize(timers->timers[i].image, text->size);
            RS_textImageSetColor(timers->timers[i].image, 0, hud_text_color.r, hud_text_color.g, hud_text_color.b, hud_text_color.a);
            RS_textImageSetShadow(timers->timers[i].image, 1, 1.5f, 1.0f, 0.5f);
            RS_textImageSetOpacity(timers->timers[i].image, 0.0f);
            RS_textImageSetVisible(timers->timers[i].image, 1);
            RS_hudTimersWriteTimes(timers);
            break;
        }
    }
}

// Writes the numbers of the counters into their texts and puts them in their places: those that the game has set, or the one of their kind if size
// is 0. Only a size above 0 changes how large the text is.
void RS_hudCountersUpdate(HudTimers *timers)
{
    char number[64];
    u16 text[128];
    float low_x;
    float high_x;
    float low_y;
    float high_y;

    for (int i = 0; i < HUD_TIMER_COUNT; i++) {
        if ((timers->timers[i].number_kind == HUD_TIMER_NUMBER_VARIABLE || timers->timers[i].number_kind == HUD_TIMER_NUMBER_COUNT)
            && timers->timers[i].state != HUD_TIMER_UNUSED && !timers->timers[i].is_hidden) {
            int count;

            if (timers->timers[i].number_kind == HUD_TIMER_NUMBER_VARIABLE || (count = timers->timers[i].count) < 0)
                count = level_counters[timers->timers[i].variable & 127];
            sprintf(number, "%ld", count);
            RS_textInsertNumber(timers, text, timers->timers[i].text, number);
            if (timers->timers[i].size != 0.0f) {
                if (timers->timers[i].size > 0.0f)
                    RS_textImageSetSize(timers->timers[i].image, timers->timers[i].size);
                RS_textImageSetWrap(timers->timers[i].image, 0, 1.0f);
                RS_textImageSetPosition(timers->timers[i].image, 0.0f, 0.0f);
                RS_textImageSetAlignment(timers->timers[i].image, TEXT_IMAGE_LEFT);
                RS_textImageSetText(timers->timers[i].image, text);
                RS_textImageMeasure(timers->timers[i].image, &low_x, &high_x, &low_y, &high_y);
                if (timers->timers[i].x == 0.0f)
                    RS_textImageSetPosition(timers->timers[i].image, 0.5f - (high_x - low_x) * 0.5f, timers->timers[i].y - low_y);
                else
                    RS_textImageSetPosition(timers->timers[i].image, timers->timers[i].x, timers->timers[i].y - low_y);
            } else {
                RS_textImageSetWrap(timers->timers[i].image, 0, 1.0f);
                RS_textImageSetPosition(timers->timers[i].image, 0.0f, 0.0f);
                RS_textImageSetAlignment(timers->timers[i].image, TEXT_IMAGE_CENTER);
                RS_textImageSetText(timers->timers[i].image, text);
                RS_textImageMeasure(timers->timers[i].image, &low_x, &high_x, &low_y, &high_y);
                RS_textImageSetPosition(timers->timers[i].image, 0.5f, hud_counter_heights[timers->timers[i].kind] - low_y);
            }
        }
    }
}

// Writes the times of the timers into their texts and puts them in their places, likewise: minutes, seconds and hundredths, but no hundredths if the
// game has set the place of a timer and the script still sets its time.
void RS_hudTimersWriteTimes(HudTimers *timers)
{
    char number[64];
    u16 text[128];
    float low_x;
    float high_x;
    float low_y;
    float high_y;

    for (int i = 0; i < HUD_TIMER_COUNT; i++) {
        if ((timers->timers[i].number_kind == HUD_TIMER_NUMBER_SCRIPT_TIME || timers->timers[i].number_kind == HUD_TIMER_NUMBER_TIME)
            && timers->timers[i].state != HUD_TIMER_UNUSED && !timers->timers[i].is_hidden) {
            float time;

            if (timers->timers[i].number_kind == HUD_TIMER_NUMBER_SCRIPT_TIME || timers->timers[i].time < 0.0f)
                time = script_timers[timers->timers[i].variable];
            else
                time = timers->timers[i].time;
            if (time < 0.0f)
                time = 0.0f;
            if (timers->timers[i].number_kind == HUD_TIMER_NUMBER_TIME && timers->timers[i].time < 0.0f)
                sprintf(number, "%d:%02d", (int)(time / 60.0f), (int)RS_remainder(time, 60.0f));
            else
                sprintf(number, "%d:%02d.%02d", (int)(time / 60.0f), (int)RS_remainder(time, 60.0f),
                    (int)(RS_remainder(time, 1.0f) * 100.0f));
            RS_textInsertNumber(timers, text, timers->timers[i].text, number);
            if (timers->timers[i].size > 0.0f)
                RS_textImageSetSize(timers->timers[i].image, timers->timers[i].size);
            RS_textImageSetWrap(timers->timers[i].image, 0, 1.0f);
            RS_textImageSetPosition(timers->timers[i].image, 0.0f, 0.0f);
            RS_textImageSetAlignment(timers->timers[i].image, TEXT_IMAGE_LEFT);
            RS_textImageSetText(timers->timers[i].image, text);
            RS_textImageMeasure(timers->timers[i].image, &low_x, &high_x, &low_y, &high_y);

            float width = high_x - low_x;

            if (RS_abs(width - timers->timers[i].width) > 0.02f)
                timers->timers[i].width = width;
            if (timers->timers[i].size != 0.0f) {
                if (timers->timers[i].x >= 0.0f) {
                    RS_textImageSetPosition(timers->timers[i].image,
                        timers->timers[i].x == 0.0f ? timers->timers[i].x - timers->timers[i].width * 0.5f : timers->timers[i].x,
                        timers->timers[i].y);
                } else {
                    RS_textImageSetPosition(timers->timers[i].image, (1.0f - timers->timers[i].width) * 0.5f, timers->timers[i].y);
                }
            } else {
                RS_textImageSetPosition(timers->timers[i].image, (1.0f - timers->timers[i].width) * 0.5f, hud_timer_heights[0] - low_y);
            }
        }
    }
}

// Turns on the texts, counters and timers of the HUD: makes the pictures for them, all with the same font.
void RS_hudTimersInit(HudTimers *timers)
{
    // There is no text of that name, but the font is that of the text that is used then.
    Font *font = RS_textGetFont("FranklinGotCdITC_24_400_N");

    for (int i = 0; i < HUD_TIMER_COUNT; i++) {
        timers->timers[i].image = new TextImage(-1, 1);
        RS_textImageSetFont(timers->timers[i].image, font);
        timers->timers[i].time_left = 0.0f;
        timers->timers[i].state = HUD_TIMER_UNUSED;
        timers->timers[i].width = 0.0f;
        timers->timers[i].is_hidden = 0;
    }
    timers->is_on = 1;
    timers->is_player_hidden[1] = 0;
    timers->is_player_hidden[0] = 0;
    timers->are_all_hidden = 0;
}

// Turns off the texts, counters and timers of the HUD, and removes their pictures.
void RS_hudTimersFree(HudTimers *timers)
{
    timers->is_on = 0;
    for (int i = 0; i < HUD_TIMER_COUNT; i++) {
        if (timers->timers[i].image)
            delete timers->timers[i].image;
    }
}

// Does nothing: the pictures of the timers are drawn with all other texts.
void RS_hudTimersDraw(HudTimers *)
{
}

// Sets the counters of one kind to a number of the game, moves them, and writes their numbers. count: below 0 for the variable of the script. x: 0 for
// the middle. size: below 0, the size stays.
void RS_hudCountersSetCount(HudTimers *timers, int kind, int count, float x, float y, float size)
{
    for (int i = 0; i < HUD_TIMER_COUNT; i++) {
        if ((timers->timers[i].number_kind == HUD_TIMER_NUMBER_VARIABLE || timers->timers[i].number_kind == HUD_TIMER_NUMBER_COUNT)
            && timers->timers[i].state != HUD_TIMER_UNUSED && (kind == HUD_TIMER_ALL_PLAYERS || timers->timers[i].kind == kind)) {
            timers->timers[i].number_kind = HUD_TIMER_NUMBER_COUNT;
            timers->timers[i].count = count;
            timers->timers[i].x = x;
            timers->timers[i].y = y;
            timers->timers[i].size = size;
        }
    }
    RS_hudCountersUpdate(timers);
}

// Sets the timers of one kind to a time of the game, moves them, and writes their times. time: below 0 for the timer of the script. x: below 0 for the
// middle. y: below 0, the height stays. size: likewise.
void RS_hudTimersSetTime(HudTimers *timers, int kind, float time, float x, float y, float size)
{
    for (int i = 0; i < HUD_TIMER_COUNT; i++) {
        if ((timers->timers[i].number_kind == HUD_TIMER_NUMBER_SCRIPT_TIME
                || timers->timers[i].number_kind == HUD_TIMER_NUMBER_TIME)
            && timers->timers[i].state != HUD_TIMER_UNUSED && (kind == HUD_TIMER_ALL_PLAYERS || timers->timers[i].kind == kind)) {
            float old_x;
            float old_y;

            RS_textImageGetPosition(timers->timers[i].image, &old_x, &old_y);
            timers->timers[i].number_kind = HUD_TIMER_NUMBER_TIME;
            timers->timers[i].time = time;
            timers->timers[i].x = x;
            timers->timers[i].y = y >= 0.0f ? y : old_y;
            timers->timers[i].size = size;
        }
    }
    RS_hudTimersWriteTimes(timers);
}

// Copies the text of a timer or counter, with its number in the place of each @.
void RS_textInsertNumber(HudTimers *timers, u16 *result, const u16 *text, const char *number)
{
    for (; *text; text++) {
        if (*text == '@') {
            RS_textToWide(result, number);
            while (*result)
                result++;
        } else {
            *result++ = *text;
        }
    }
    *result = 0;
}
