#include "cutscene/cutscene.h"
#include "effects/effect.h"
#include "graphics/view.h"
#include "graphics/viewport.h"
#include "graphics_library.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "main/message_box.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "player/input.h"
#include "shading/tev.h"
#include "shading/texts.h"
#include "stdlib.h"
#include "system/pad.h"
#include "graphics_numbers.h"


// Gives the message box its first values. It is closed and shows nothing.
void RS_messageBoxInit()
{
    message_box.is_open = 0;
    message_box.is_time_stopped = 0;
    message_box.has_disc_error = 0;
    message_box.is_waiting = 0;
    message_box.has_card_error = 0;
    message_box.is_asking_video_mode = 0;
    message_box.can_ask_video_mode = 0;
    message_box.video_mode = 0;
    message_box.fade = 0.0f;
    message_box.lines_fade = 0.0f;
    message_box.lines = 0;
    message_box.next_lines = 0;
    message_box.card_icon_fade = 0.0f;
    message_box.picture_brightness = 1.0f;
    message_box.mode = MESSAGE_BOX_NO_LEVEL;
    for (unsigned int i = 0; i < MESSAGE_LINE_COUNT; i++)
        message_box.images[i] = 0;
    message_box.has_asked_video_mode = !RS_videoIsStandardMode();
}

// Whether the disc can't be read, so that the player has to do something.
inline int RS_isDiscError(int disc_status)
{
    switch (disc_status) {
    case DVD_STATE_FATAL_ERROR:
    case DVD_STATE_NO_DISK:
    case DVD_STATE_COVER_OPEN:
    case DVD_STATE_WRONG_DISK:
    case DVD_STATE_RETRY:
        return 1;
    }
    return 0;
}

// Updates the box for messages about the disc and the memory card. It also asks once whether to use progressive mode or 60 Hz.
// Returns whether the box is open: the game has to wait then.
int RS_messageBoxUpdate(float seconds)
{
    // The question about the video mode comes if the mode is on in the console's settings, or if the player holds B.
    if (!message_box.has_asked_video_mode && message_box.can_ask_video_mode) {
        if (RS_videoIsEuropean()) {
            message_box.is_video_mode_on = OSGetEuRgb60Mode() == 1;

            int is_wanted = !message_box.is_video_mode_on ? RS_inputIsBHeld() : 0;

            if (message_box.is_video_mode_on || is_wanted) {
                message_box.is_asking_video_mode = 1;
                message_box.time_left = 12.0f;
                RS_messageBoxOpen();
                message_box.last_selected = message_box.selected;
            }
            message_box.has_asked_video_mode = 1;
        } else {
            message_box.has_progressive_mode = VIGetDTVStatus() != 0;
            message_box.is_video_mode_on = OSGetProgressiveMode() == 1;

            int is_wanted = !message_box.is_video_mode_on && message_box.has_progressive_mode ? RS_inputIsBHeld() : 0;

            if (message_box.has_progressive_mode && (message_box.is_video_mode_on || is_wanted)) {
                message_box.is_asking_video_mode = 1;
                message_box.time_left = 10.0f;
                RS_messageBoxOpen();
                message_box.last_selected = message_box.selected;
            }
            message_box.has_asked_video_mode = 1;
            if (!message_box.has_progressive_mode)
                RS_videoSetProgressive(0);
        }
    }

    // Problems with the disc. When it is there again, the box asks the player to wait until something could be read.
    message_box.disc_status = RS_ioCheckDrive();
    message_box.disc_status = DVDGetDriveStatus();

    int is_disc_error = RS_isDiscError(message_box.disc_status);

    if (is_disc_error)
        RS_musicOnDiscError();

    if ((!message_box.has_disc_error & !message_box.is_asking_video_mode) && is_disc_error) {
        message_box.has_disc_error = 1;
        message_box.is_waiting = 0;
        RS_messageBoxOpen();
    } else if (message_box.has_disc_error) {
        if (!is_disc_error) {
            if (!message_box.is_waiting) {
                message_box.is_waiting = 1;
                RS_messageBoxShow(disc_wait_message);
            } else if (!RS_ioHasDiscError()) {
                message_box.has_disc_error = 0;
                RS_musicOnDiscErrorOver();
                if (message_box.has_card_error)
                    RS_messageBoxOpen();
            }
        } else if (message_box.is_waiting) {
            switch (message_box.disc_status) {
            case DVD_STATE_COVER_OPEN:
                RS_messageBoxShow(disc_cover_open_message);
                break;
            case DVD_STATE_NO_DISK:
            case DVD_STATE_WRONG_DISK:
                RS_messageBoxShow(no_disc_message);
                break;
            case DVD_STATE_RETRY:
                RS_messageBoxShow(disc_retry_message);
                break;
            case DVD_STATE_FATAL_ERROR:
                RS_messageBoxShow(disc_fatal_message);
                break;
            }
            message_box.is_waiting = 0;
        }
    }

    // Problems with the memory card
    message_box.card_result = RS_memCardGetResult();
    if (!message_box.has_card_error && (!message_box.has_disc_error & !message_box.is_asking_video_mode)) {
        switch (message_box.card_result) {
        case CARD_RESULT_OK:
        case CARD_RESULT_BUSY:
            break;
        case CARD_RESULT_NO_CARD:
        case CARD_RESULT_NO_SPACE:
        case CARD_RESULT_INCOMPATIBLE:
        case CARD_RESULT_FOREIGN:
        case CARD_RESULT_BROKEN:
        case CARD_RESULT_CORRUPT:
        case CARD_RESULT_FILE_EXISTS:
        case CARD_RESULT_FILE_CORRUPT:
            message_box.has_card_error = 1;
            RS_messageBoxOpen();
            break;
        }
    }

    message_box.card_icon_fade = RS_memCardIsBusy() ? RS_min(message_box.card_icon_fade + seconds * 8.0f, 1.0f)
                                                : RS_max(message_box.card_icon_fade - seconds * 8.0f, 0.0f);

    // The time for the question about the video mode runs out: the line that is selected counts.
    if (message_box.is_asking_video_mode) {
        message_box.time_left -= seconds;
        if (message_box.time_left <= 0.0f) {
            message_box.time_left = 0.0f;
            message_box.is_asking_video_mode = 0;
            message_box.video_mode = message_box.lines[message_box.selected].action == MESSAGE_ACTION_VIDEO_YES;
            RS_videoOptionSet(message_box.video_mode);
        }
    }

    // Whoever chooses another line has at least five seconds left.
    if (message_box.is_asking_video_mode && message_box.last_selected != message_box.selected) {
        message_box.last_selected = message_box.selected;
        if (message_box.time_left < 5.0f)
            message_box.time_left = 5.0f;
    }

    // The box and its lines fade in or out, each in a quarter of a second.
    if (message_box.is_open && !message_box.is_asking_video_mode && !message_box.has_disc_error
        && !message_box.has_card_error && message_box.fade > 0.0f) {
        message_box.fade -= seconds * 4.0f;
        if (message_box.fade <= 0.0f) {
            RS_messageBoxClear();
            message_box.is_open = 0;
        }
    } else if (message_box.is_open
        && (message_box.is_asking_video_mode || message_box.has_disc_error || message_box.has_card_error)
        && message_box.fade < 1.0f) {
        message_box.fade += seconds * 4.0f;
        if (message_box.fade > 1.0f)
            message_box.fade = 1.0f;
    } else if (message_box.is_open && message_box.next_lines && message_box.lines_fade < 1.0f) {
        message_box.lines_fade += seconds * 4.0f;
        if (message_box.lines_fade >= 1.0f) {
            message_box.lines_fade = 1.0f;
            RS_messageBoxShow(message_box.next_lines);
        }
    } else if (message_box.is_open && !message_box.next_lines && message_box.lines_fade > 0.0f) {
        message_box.lines_fade -= seconds * 4.0f;
        if (message_box.lines_fade <= 0.0f)
            message_box.lines_fade = 0.0f;
    }

    // The player can only do something when everything is there. START counts like A if there is nothing to choose.
    if (message_box.is_open && message_box.fade == 1.0f && message_box.lines_fade == 0.0f) {
        if (message_box.lines[message_box.selected].action != MESSAGE_ACTION_NONE) {
            int is_chosen;

            if (!(message_box.lines[message_box.selected].flags & MESSAGE_LINE_CHOICE))
                is_chosen = (RS_padGet(0)->new_buttons & (PAD_BUTTON_A | PAD_BUTTON_START)) != 0;
            else
                is_chosen = (RS_padGet(0)->new_buttons & PAD_BUTTON_A) != 0;

            if (is_chosen) {
                switch (message_box.lines[message_box.selected].action) {
                case MESSAGE_ACTION_NONE:
                    break;
                case MESSAGE_ACTION_NO_SPACE:
                    RS_messageBoxShow(RS_memCardCanManage() ? card_continue_or_manage_message : card_continue_message);
                    break;
                case MESSAGE_ACTION_NO_CARD:
                    RS_messageBoxShow(card_continue_message);
                    break;
                case MESSAGE_ACTION_ASK_FORMAT:
                    RS_messageBoxShow(card_format_message);
                    break;
                case MESSAGE_ACTION_RETRY:
                    RS_messageBoxShow(empty_message);
                    if (RS_memCardIsSaving())
                        RS_memCardSave();
                    else
                        RS_saveLoad(&current_saved_game);
                    break;
                case MESSAGE_ACTION_CONFIRM_FORMAT:
                    RS_messageBoxShow(card_confirm_format_message);
                    break;
                case MESSAGE_ACTION_FORMAT:
                    RS_messageBoxShow(card_formatting_message);
                    RS_memCardFormat();
                    break;
                case MESSAGE_ACTION_MANAGE:
                    RS_consoleReset(1, 1);
                    break;
                case MESSAGE_ACTION_OVERWRITE:
                    RS_messageBoxShow(empty_message);
                    RS_memCardAllowOverwrite();
                    RS_memCardSave();
                    break;
                case MESSAGE_ACTION_CONTINUE:
                    RS_memCardIgnoreProblem();
                    message_box.has_card_error = 0;
                    break;
                case MESSAGE_ACTION_VIDEO_YES:
                    message_box.is_asking_video_mode = 0;
                    message_box.video_mode = 1;
                    RS_videoOptionSet(1);
                    break;
                case MESSAGE_ACTION_VIDEO_NO:
                    message_box.video_mode = 0;
                    message_box.is_asking_video_mode = 0;
                    RS_videoOptionSet(0);
                    break;
                }
            }
        }

        if (message_box.lines[message_box.selected].flags & MESSAGE_LINE_DOWN) {
            if (RS_inputIsMovedDown(seconds))
                message_box.selected++;
        }
        if (message_box.lines[message_box.selected].flags & MESSAGE_LINE_RIGHT) {
            if (RS_inputIsMovedRight(seconds))
                message_box.selected++;
        }
        if (message_box.lines[message_box.selected].flags & MESSAGE_LINE_UP) {
            if (RS_inputIsMovedUp(seconds))
                message_box.selected--;
        }
        if (message_box.lines[message_box.selected].flags & MESSAGE_LINE_LEFT) {
            if (RS_inputIsMovedLeft(seconds))
                message_box.selected--;
        }

        // While the memory card is used: shows what has come out. After formatting, the game is saved or loaded at last.
        if (message_box.lines == empty_message || message_box.lines == card_formatting_message) {
            switch (message_box.card_result) {
            case CARD_RESULT_BUSY:
                break;
            case CARD_RESULT_NO_CARD:
                RS_messageBoxShow(no_card_message);
                break;
            case CARD_RESULT_NO_SPACE:
                RS_messageBoxShow(card_no_space_message);
                break;
            case CARD_RESULT_INCOMPATIBLE:
                RS_messageBoxShow(card_incompatible_message);
                break;
            case CARD_RESULT_BROKEN:
                RS_messageBoxShow(card_broken_message);
                break;
            case CARD_RESULT_CORRUPT:
                RS_messageBoxShow(card_corrupt_message);
                break;
            case CARD_RESULT_FOREIGN:
                RS_messageBoxShow(card_foreign_message);
                break;
            case CARD_RESULT_FILE_EXISTS:
                RS_messageBoxShow(card_file_exists_message);
                break;
            case CARD_RESULT_FILE_CORRUPT:
                RS_messageBoxShow(card_file_corrupt_message);
                break;
            case CARD_RESULT_OK:
                if (message_box.lines == card_formatting_message) {
                    RS_messageBoxShow(empty_message);
                    if (RS_memCardIsSaving())
                        RS_memCardSave();
                    else
                        RS_saveLoad(&current_saved_game);
                } else {
                    message_box.has_card_error = 0;
                }
                break;
            }
        }
    }

    // While the box is open, the time in the game nearly stands still.
    if (message_box.is_open) {
        RS_gamehubSetTimeScale(0.00001f);
        message_box.is_time_stopped = 1;
    } else if (message_box.is_time_stopped) {
        RS_gamehubSetTimeScale(1.0f);
        message_box.is_time_stopped = 0;
    }
    return message_box.is_open;
}

// Draws the box for messages about the disc and the memory card, over a darker picture, and the icon for the use of the card.
void RS_messageBoxDraw(Viewport *viewport)
{
    Color color;
    float x;
    float y;
    float first_height = 0.0f;
    float height;
    float width;

    if (message_box.card_icon_fade > 0.0f) {
        ScreenImage *icon = RS_memCardGetIcon();

        if (icon) {
            RS_shadingResetMaterial(shading_state);
            color.r = color.g = color.b = 255;
            color.a = (u8)(message_box.card_icon_fade * 255.0f);

            // In the upper left corner, in its own size on a screen of 640 x 480
            x = -0.9f;
            y = 0.9f;
            RS_imageDraw(icon, x, y, RS_textureGetWidth(icon) / 320.0f, RS_textureGetHeight(icon) / 240.0f, 0, &color, 0);
        }
    }

    if (!message_box.is_open)
        return;

    RS_screenSetBrightness(RS_screenGet(), 1.0f);
    color.r = color.g = color.b = 0;
    x = (1.0f - message_box.picture_brightness) * 255.0f + message_box.fade * 192.0f;
    x = RS_min(x, 255.0f);
    color.a = (u8)x;
    RS_viewportDrawColor(viewport, &color, 1);

    int i;
    Vec2 low;
    Vec2 high;
    Vec2 box_low;
    Vec2 box_high;

    // How high all lines are together, how far the first one reaches above its place, and how wide the widest of the aligned ones is
    first_height = 0.0f;
    height = 0.0f;
    width = 0.0f;

    for (i = 0; i < MESSAGE_LINE_COUNT && message_box.lines[i].text; i++) {
        if (!RS_textImageIsVisible(message_box.images[i]))
            continue;

        RS_textImageSetPosition(message_box.images[i], 0.0f, 0.0f);
        RS_textImageMeasure(message_box.images[i], &low.values[0], &high.values[0], &low.values[1], &high.values[1]);
        if (first_height == 0.0f)
            first_height = -low.values[1];
        if (!(message_box.lines[i].flags & MESSAGE_LINE_SAME_HEIGHT))
            height += high.values[1] - low.values[1] + (float)message_box.lines[i].space / 480.0f;
        if (message_box.lines[i].flags & MESSAGE_LINE_ALIGNED) {
            float line_width = high.values[0] - low.values[0];

            if (line_width > width)
                width = line_width;
        }
    }

    // All of them stand in the middle of the screen. A text's x is the middle of its line, and its y the line on which its letters stand.
    y = 0.5f - height * 0.5f + first_height;
    float left = 0.5f;

    if (width > 0.0f)
        left -= width * 0.5f;

    for (i = 0; i < MESSAGE_LINE_COUNT && message_box.lines[i].text; i++) {
        if (!RS_textImageIsVisible(message_box.images[i]))
            continue;

        RS_textImageMeasure(message_box.images[i], &low.values[0], &high.values[0], &low.values[1], &high.values[1]);
        color.r = color.g = color.b = 255;

        float alpha = (1.0f - message_box.lines_fade) * 255.0f;

        color.a = (u8)(message_box.fade * alpha);

        if (message_box.lines[i].flags & MESSAGE_LINE_LEFT_HALF)
            x = 0.5f - (high.values[0] - low.values[0]) - 0.05f;
        else if (message_box.lines[i].flags & MESSAGE_LINE_RIGHT_HALF)
            x = 0.55f;
        else if (message_box.lines[i].flags & MESSAGE_LINE_ALIGNED)
            x = (high.values[0] - low.values[0]) * 0.5f + left;
        else
            x = 0.5f;

        RS_textImageSetPosition(message_box.images[i], x, y);
        RS_textImageSetColor(message_box.images[i], 0, color.r, color.g, color.b, color.a);
        if (i == message_box.selected)
            RS_textImageMeasure(message_box.images[i], &box_low.values[0], &box_high.values[0], &box_low.values[1], &box_high.values[1]);
        if (!(message_box.lines[i].flags & MESSAGE_LINE_SAME_HEIGHT))
            y += high.values[1] - low.values[1] + (float)message_box.lines[i].space / 480.0f;
    }

    RS_textImagesDraw(viewport, -1, MESSAGE_LAYER, MESSAGE_LAYER, 0);
    RS_shadingResetMaterial(shading_state);
    if (!(message_box.lines[message_box.selected].flags & MESSAGE_LINE_CHOICE))
        return;

    // The frame around the line that is selected, two pixels away from it on a screen of 640 x 480. The places go from -1 to 1 here, and upwards.
    box_low.values[0] = box_low.values[0] * 2.0f - 1.0f - 2.0f / 320.0f;
    box_low.values[1] = (1.0f - box_low.values[1]) * 2.0f - 1.0f + 2.0f / 240.0f;
    box_high.values[0] = box_high.values[0] * 2.0f - 1.0f + 2.0f / 320.0f;
    box_high.values[1] = (1.0f - box_high.values[1]) * 2.0f - 1.0f - 2.0f / 240.0f;

    GXSetNumChans(1);
    fn_7F63965C(CHANNEL_BOTH_0, 0, COLOR_OF_REGISTER, COLOR_OF_REGISTER, 0, DIFFUSE_CLAMPED, FALLOFF_SPOT);
    GXClearVtxDesc();
    GXSetVtxDesc(ATTRIBUTE_POSITION, STORED_DIRECTLY);
    GXSetVtxAttrFmt(0, ATTRIBUTE_POSITION, POSITION_XY, NUMBER_F32, 0);
    fn_7F63B978(0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, CHANNEL_BOTH_0);
    setTevColor(0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    setTevAlpha(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0, BIAS_NONE, GX_TEV_ADD, 1, SCALE_BY_1, GX_TEVPREV);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetLineWidth(6, LINE_TEXTURE_SAME);
    GXSetChanMatColor(CHANNEL_BOTH_0, color);
    setTevRegister(GX_TEVREG0, color);
    GXSetCullMode(HIDE_NO_SIDES);
    GXBegin(PRIMITIVE_LINE_STRIP, 0, 5);
    RS_writeFlatPosition(box_low.values[0], box_low.values[1]);
    RS_writeFlatPosition(box_high.values[0], box_low.values[1]);
    RS_writeFlatPosition(box_high.values[0], box_high.values[1]);
    RS_writeFlatPosition(box_low.values[0], box_high.values[1]);
    RS_writeFlatPosition(box_low.values[0], box_low.values[1]);
}

// Whether an input counts in this frame: when it starts, a second later, and then four times in a second (more slowly if the stick is only moved a little).
// strength: how far it is moved, from 0 to 1. wait: until it repeats.
inline int RS_repeatInput(float strength, float &wait, float seconds)
{
    if (strength != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return 1;
        }
        wait -= strength * seconds;
        if (wait <= 0.0f) {
            wait = 0.25f;
            return 1;
        }
    }
    return 0;
}

// Whether the first controller was moved down in this frame, with the control pad or the stick. While it is held, this repeats.
int RS_inputIsMovedDown(float seconds)
{
    float value;
    float strength = 0.0f;

    RS_padGetAxis(0, &value, PAD_STICK_Y);
    if (RS_padGet(0)->buttons & PAD_BUTTON_DOWN)
        strength = 1.0f;
    else if (value > 0.25f)
        strength = RS_abs(value);
    else
        input_down_wait = -1.0f;
    return RS_repeatInput(strength, input_down_wait, seconds);
}

// Whether the first controller was moved to the right in this frame, with the control pad or the stick. While it is held, this repeats.
int RS_inputIsMovedRight(float seconds)
{
    float value;
    float strength = 0.0f;

    RS_padGetAxis(0, &value, PAD_STICK_X);
    if (RS_padGet(0)->buttons & PAD_BUTTON_RIGHT)
        strength = 1.0f;
    else if (value > 0.25f)
        strength = RS_abs(value);
    else
        input_right_wait = -1.0f;
    return RS_repeatInput(strength, input_right_wait, seconds);
}

// Whether the first controller was moved up in this frame, with the control pad or the stick. While it is held, this repeats.
int RS_inputIsMovedUp(float seconds)
{
    float value;
    float strength = 0.0f;

    RS_padGetAxis(0, &value, PAD_STICK_Y);
    if (RS_padGet(0)->buttons & PAD_BUTTON_UP)
        strength = 1.0f;
    else if (value < -0.25f)
        strength = RS_abs(value);
    else
        input_up_wait = -1.0f;
    return RS_repeatInput(strength, input_up_wait, seconds);
}

// Whether the first controller was moved to the left in this frame, with the control pad or the stick. While it is held, this repeats.
int RS_inputIsMovedLeft(float seconds)
{
    float value;
    float strength = 0.0f;

    RS_padGetAxis(0, &value, PAD_STICK_X);
    if (RS_padGet(0)->buttons & PAD_BUTTON_LEFT)
        strength = 1.0f;
    else if (value < -0.25f)
        strength = RS_abs(value);
    else
        input_left_wait = -1.0f;
    return RS_repeatInput(strength, input_left_wait, seconds);
}

// The text of a line, or 0.
inline const Text *RS_messageText(const MessageLine &line)
{
    char path[256];

    sprintf(path, "ErrorMessages/%s", line.text);
    if (RS_stringCompareNoCase(line.text, "MemCard_SlotA") == 0) {
        switch (RS_memCardGetSlot()) {
        case 0:
            RS_gsysStrcpy(path, "ErrorMessages/MemCard_SlotA");
            break;
        case 1:
            RS_gsysStrcpy(path, "ErrorMessages/MemCard_SlotB");
            break;
        default:
            return 0;
        }
    }
    return RS_textFind(path);
}

// Shows other lines in the message box, after the ones before have faded out. Without lines it becomes empty. The first line that does something is
// selected, unless one of them has MESSAGE_LINE_SELECTED.
void RS_messageBoxShow(const MessageLine *lines)
{
    int i;
    bool is_fading = message_box.lines && lines && message_box.lines_fade == 0.0f;

    if (is_fading) {
        message_box.next_lines = lines;
        message_box.lines_fade = 0.0001f;
        return;
    }

    if (message_box.lines) {
        for (i = 0; i < MESSAGE_LINE_COUNT; i++)
            RS_textImageSetVisible(message_box.images[i], 0);
        message_box.lines = message_box.next_lines = 0;
    }

    if (lines) {
        message_box.lines = lines;
        message_box.next_lines = 0;
        message_box.selected = 0;
        for (i = 0; i < MESSAGE_LINE_COUNT && lines[i].text; i++) {
            const Text *text = RS_messageText(lines[i]);

            if (!text) {
                RS_textImageSetVisible(message_box.images[i], 0);
            } else {
                RS_textImageSetSpacing(message_box.images[i], 0.0f, (float)text->line_space / 480.0f);
                RS_textShowInImage(text, 0.0f, 0.0f, message_box.images[i], 0, 0);
                RS_textImageSetVisible(message_box.images[i], 1);
                if (!message_box.selected && lines[i].action)
                    message_box.selected = i;
                if (lines[i].flags & MESSAGE_LINE_SELECTED)
                    message_box.selected = i;
            }
        }
    }
}

// Opens the message box, with the lines that go with what happened. No files are loaded while it is open, and all sounds are off.
void RS_messageBoxOpen()
{
    const MessageLine *lines = 0;

    if (message_box.is_open)
        RS_messageBoxClear();
    RS_dataManSetPaused(1);
    RS_inputClearPressed(&rumble_manager);
    RS_audioSetOff(1);
    for (unsigned int i = 0; i < MESSAGE_LINE_COUNT; i++) {
        message_box.images[i] = new TextImage(-1, 1);
        RS_textImageSetVisible(message_box.images[i], 0);
        RS_textImageSetLayer(message_box.images[i], MESSAGE_LAYER);
    }

    if (message_box.is_asking_video_mode) {
        lines = video_mode_message;
    } else if (message_box.has_disc_error) {
        switch (message_box.disc_status) {
        case DVD_STATE_COVER_OPEN:
            lines = disc_cover_open_message;
            break;
        case DVD_STATE_NO_DISK:
        case DVD_STATE_WRONG_DISK:
            lines = no_disc_message;
            break;
        case DVD_STATE_RETRY:
            lines = disc_retry_message;
            break;
        case DVD_STATE_FATAL_ERROR:
            lines = disc_fatal_message;
            break;
        default:
            lines = 0;
            break;
        }
    } else if (message_box.has_card_error) {
        switch (message_box.card_result) {
        case CARD_RESULT_OK:
        case CARD_RESULT_BUSY:
            break;
        case CARD_RESULT_NO_CARD:
            lines = no_card_message;
            break;
        case CARD_RESULT_NO_SPACE:
            lines = card_no_space_message;
            break;
        case CARD_RESULT_INCOMPATIBLE:
            lines = card_incompatible_message;
            break;
        case CARD_RESULT_BROKEN:
            lines = card_broken_message;
            break;
        case CARD_RESULT_FILE_CORRUPT:
            lines = card_file_corrupt_message;
            break;
        case CARD_RESULT_CORRUPT:
            lines = card_corrupt_message;
            break;
        case CARD_RESULT_FOREIGN:
            lines = card_foreign_message;
            break;
        case CARD_RESULT_FILE_EXISTS:
            lines = card_file_exists_message;
            break;
        }
    }

    RS_messageBoxShow(lines);
    message_box.is_open = 1;
    message_box.picture_brightness = 1.0f;
    RS_gameFlagsSet(1, GAME_FLAG_MESSAGE_BOX);
}

// Says what runs now: a level, the pause screen or none of them. Nothing asks for it.
void RS_messageBoxSetMode(int mode)
{
    message_box.mode = mode;
}

// From now on the message box can ask for the video mode.
void RS_messageBoxAllowVideoQuestion()
{
    message_box.can_ask_video_mode = 1;
}

// Removes the lines of the message box, and undoes what RS_messageBoxOpen has done with the disc and the sounds.
void RS_messageBoxClear()
{
    RS_messageBoxShow(0);
    for (unsigned int i = 0; i < MESSAGE_LINE_COUNT; i++) {
        if (message_box.images[i])
            delete message_box.images[i];
        message_box.images[i] = 0;
    }
    RS_audioSetOff(0);
    RS_dataManSetPaused(0);
    RS_gameFlagsSet(0, GAME_FLAG_MESSAGE_BOX);
}

// Whether B is held on the first controller. It reads the controllers itself, after two pictures. No files are loaded while it waits.
int RS_inputIsBHeld()
{
    int is_held = 0;

    RS_dataManSetPaused(1);

    PADStatus *status = (PADStatus *)RS_memAlloc(PAD_COUNT * sizeof(PADStatus), 0);

    VIWaitForRetrace();
    VIWaitForRetrace();
    PADRead(status);
    if (!status->err && status->button & PAD_BUTTON_B)
        is_held = 1;
    RS_memFree(status);
    RS_dataManSetPaused(0);
    return is_held;
}

// Turns progressive mode on or off, or 60 Hz on a console with the European video modes, and saves that in the console's settings.
void RS_videoOptionSet(int is_on)
{
    ScreenMode *mode = RS_screenGet();

    if (RS_videoIsEuropean()) {
        if (mode->RS_is60Hz() != is_on) {
            RS_frameQueueWaitForLastPicture();
            RS_frameQueueStop(0);
            RS_screenSet60Hz(mode, is_on);
            RS_videoSetFrameRate(is_on ^ 1);
            RS_videoSet60Hz(is_on);
        }
    } else {
        RS_screenSetProgressive(mode, is_on);
        RS_videoSetProgressive(is_on);
    }
}

// Whether progressive mode is on, or 60 Hz on a console with the European video modes.
int RS_videoOptionIsOn()
{
    ScreenMode *mode = RS_screenGet();

    return RS_videoIsEuropean() ? mode->RS_is60Hz() : mode->RS_isProgressive();
}
