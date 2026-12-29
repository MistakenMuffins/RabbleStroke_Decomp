#ifndef MESSAGE_BOX_H
#define MESSAGE_BOX_H

// The box for messages about the disc and the memory card, which also asks for progressive mode or 60 Hz.

#include "disc_drive.h"
#include "graphics/image.h"
#include "main/saved_game.h"
#include "shading/texture_priority.h"

// What happens when a line is chosen.
enum {
    MESSAGE_ACTION_NONE = 0,
    MESSAGE_ACTION_RETRY = 1,
    MESSAGE_ACTION_CONTINUE = 2, // without a memory card
    MESSAGE_ACTION_NO_SPACE = 3, // asks whether to go on without saving, or whether to go to the console's own menu if that can help
    MESSAGE_ACTION_NO_CARD = 4, // asks whether to go on without saving
    MESSAGE_ACTION_MANAGE = 5, // ends the game and goes to the console's own menu
    MESSAGE_ACTION_ASK_FORMAT = 6, // shows card_format_message
    MESSAGE_ACTION_CONFIRM_FORMAT = 7, // asks once more
    MESSAGE_ACTION_FORMAT = 8,
    MESSAGE_ACTION_OVERWRITE = 9, // saves over the file that is there
    MESSAGE_ACTION_VIDEO_YES = 10,
    MESSAGE_ACTION_VIDEO_NO = 11
};

enum {
    MESSAGE_LINE_UP = 0x1, // up on the controller goes to the line before this one
    MESSAGE_LINE_DOWN = 0x2, // down goes to the next one
    MESSAGE_LINE_RIGHT = 0x4, // so does right
    MESSAGE_LINE_LEFT = 0x8, // to the line before
    MESSAGE_LINE_CHOICE = 0xf, // any of the four
    MESSAGE_LINE_ALIGNED = 0x10, // all of these start at the same place; without it and the next two, a line is in the middle
    MESSAGE_LINE_LEFT_HALF = 0x20, // left of the middle
    MESSAGE_LINE_RIGHT_HALF = 0x40, // right of the middle
    MESSAGE_LINE_SAME_HEIGHT = 0x80, // the next line is beside it, not below
    MESSAGE_LINE_SELECTED = 0x200 // this one is selected when the box opens
};

// A list of them ends with one without a text.
struct MessageLine {
    const char *text; // its name, without the folder ErrorMessages
    signed char space; // the room below it, on a screen of 480 lines
    unsigned char unk_5[3];
    int action;
    unsigned short flags;
    unsigned char unk_e[2];
};

enum { MESSAGE_LINE_COUNT = 5 };
enum { MESSAGE_LAYER = 100 }; // the layer of the texts in the box, see RS_textImagesDraw

// How the last thing that was done with the memory card went.
enum {
    CARD_RESULT_OK = 0,
    CARD_RESULT_NO_CARD = 1,
    CARD_RESULT_BUSY = 2, // still at work: nothing is shown
    CARD_RESULT_NO_SPACE = 3,
    CARD_RESULT_INCOMPATIBLE = 4, // no memory card, or one with other sectors
    CARD_RESULT_FOREIGN = 5, // formatted for another language
    CARD_RESULT_BROKEN = 6,
    CARD_RESULT_CORRUPT = 7, // it has to be formatted
    CARD_RESULT_FILE_EXISTS = 8, // a file that is not the one from before
    CARD_RESULT_FILE_CORRUPT = 9
};

// In MessageBox::mode.
enum {
    MESSAGE_BOX_IN_LEVEL = 0, // a level runs
    MESSAGE_BOX_IN_PAUSE = 2, // the pause screen is open
    MESSAGE_BOX_NO_LEVEL = 3 // before and after a level
};

struct MessageBox {
    int mode; // UNUSED: MESSAGE_BOX_..., which nothing reads
    int is_open;
    int is_time_stopped;
    int disc_status; // DVD_STATE_...
    int has_disc_error;
    int is_waiting; // for the disc, after an error
    int card_result; // see RS_memCardGetResult
    int has_card_error;
    int can_ask_video_mode; // whether to ask for progressive mode or 60 Hz
    int is_asking_video_mode;
    int has_asked_video_mode;
    int has_progressive_mode; // the cable for it is there
    int is_video_mode_on; // progressive mode or 60 Hz, in the console's settings
    int video_mode; // the answer: 1: on
    unsigned char last_selected; // while it asks for the video mode: to see whether the player chooses another line
    unsigned char unk_39[3];
    float time_left; // for the answer
    const MessageLine *lines;
    const MessageLine *next_lines; // shown when the others have faded out
    TextImage *images[MESSAGE_LINE_COUNT];
    unsigned char selected;
    unsigned char unk_5d[3];
    float fade; // 1: the box is there
    float lines_fade; // 1: its lines are not there
    float card_icon_fade; // 1: the icon for the use of the memory card is there
    float picture_brightness; // always 1; if it were less, the picture behind the box would be darker
};

struct Viewport;

extern "C" {

extern MessageBox message_box;

// Until these inputs repeat, in seconds; below 0: it wasn't moved in the last frame.
extern float input_down_wait;
extern float input_right_wait;
extern float input_up_wait;
extern float input_left_wait;

// The messages; the comment has the texts that they are made of.
extern const MessageLine disc_cover_open_message[]; // DVD_CoverOpen
extern const MessageLine disc_fatal_message[]; // DVD_Fatal
extern const MessageLine no_disc_message[]; // DVD_NoDisk
extern const MessageLine disc_retry_message[]; // DVD_Retry
extern const MessageLine disc_wait_message[]; // DVD_Wait
extern const MessageLine no_card_message[]; // MemCard_NoCard
extern const MessageLine card_no_space_message[]; // MemCard_NoSpace
extern const MessageLine card_incompatible_message[]; // MemCard_Incompatible
extern const MessageLine card_broken_message[]; // MemCard_Broken
extern const MessageLine card_foreign_message[]; // MemCard_Foreign
extern const MessageLine card_format_message[]; // MemCard_Format: retry, continue or format
extern const MessageLine card_corrupt_message[]; // MemCard_Corrupt: the same
extern const MessageLine card_file_exists_message[]; // MemCard_Exist: retry, continue or overwrite
extern const MessageLine card_file_corrupt_message[]; // MemCard_FileCorrupt: retry, continue or delete
extern const MessageLine card_continue_or_manage_message[]; // MemCard_Continue: the console's own menu, retry or continue
extern const MessageLine card_continue_message[]; // MemCard_Continue: retry or continue
extern const MessageLine card_confirm_format_message[]; // MemCard_ConfirmFormat: yes or no
extern const MessageLine empty_message[]; // empty: while the card is used
extern const MessageLine card_formatting_message[]; // MemCard_AskFormat: while it is formatted
extern const MessageLine video_mode_message[]; // asks for progressive mode or 60 Hz

ScreenImage *RS_memCardGetIcon(); // the icon for the use of the memory card, or 0
void RS_messageBoxDraw(Viewport *viewport); // draws the box and the icon
int RS_messageBoxUpdate(float seconds); // updates them; returns whether the box is open
void RS_messageBoxInit(); // gives the box its first values
void RS_messageBoxShow(const MessageLine *lines); // shows other lines; the ones before fade out first
void RS_messageBoxOpen(); // opens the box with the lines that go with what happened
void RS_messageBoxSetMode(int mode); // sets MessageBox::mode
void RS_messageBoxAllowVideoQuestion(); // from now on it can ask for the video mode
void RS_messageBoxClear(); // removes its lines
int RS_inputIsBHeld(); // whether B is held on the first controller: then the game asks for the video mode again
void RS_videoOptionSet(int is_on); // sets progressive mode or 60 Hz
int RS_videoOptionIsOn(); // whether that is on
int RS_dataManSetPaused(int is_locked); // keeps the thread that reads the disc from working, or lets it go on; the calls are counted
// Whether the first controller was moved in one direction, with the control pad or the stick. While it is held, this repeats.
int RS_inputIsMovedDown(float seconds);
int RS_inputIsMovedRight(float seconds);
int RS_inputIsMovedUp(float seconds);
int RS_inputIsMovedLeft(float seconds);

// The memory card
int RS_memCardGetResult(); // what happened last: CARD_RESULT_...
int RS_memCardGetSlot(); // in which slot it is: 0 or 1, or -1 if that is not known
int RS_memCardIsBusy(); // whether it is used now
int RS_memCardCanManage(); // whether the console's own menu can help
int RS_memCardIsSaving(); // whether the game was to be saved, not loaded
void RS_memCardSave(); // has the game saved
void RS_memCardFormat(); // formats the card
void RS_memCardAllowOverwrite(); // allows that a file of another game is overwritten
void RS_memCardIgnoreProblem(); // goes on without it
void RS_saveLoad(SavedGame *saved_game); // has the game loaded

int RS_videoIsEuropean(); // whether the console is a European one
bool RS_videoIsStandardMode(); // whether the player may be asked for the display mode: not if progressive mode or 60 Hz is on from the start
void RS_videoSetProgressive(int is_on); // sets progressive mode
void RS_videoSet60Hz(int is_on); // sets 60 Hz
void RS_videoSetFrameRate(int is_50hz); // else 59.94
void RS_frameQueueStop(int is_black); // stops showing frames; is_black: and makes the TV black
bool RS_frameQueueIsBlack(); // whether the TV is kept black at the moment
int VIGetDTVStatus(); // whether the cable for progressive mode is there
unsigned int OSGetProgressiveMode(); // these two: whether the mode is on in the console's settings
unsigned int OSGetEuRgb60Mode();

int RS_ioCheckDrive(); // stops reading while the disc can't be read; returns the drive's status: DVD_STATE_...
int RS_ioHasDiscError(); // whether it still waits for that
void RS_musicOnDiscError(); // called in each frame while the disc can't be read: if the music is silent, it stays so for three more seconds
void RS_musicOnDiscErrorOver(); // called when the disc can be read again; does nothing
void RS_gamehubSetTimeScale(float time_scale); // how fast the time in the game goes
enum { GAME_FLAG_MESSAGE_BOX = 2 }; // for RS_gameFlagsSet: this box is open
void RS_gameFlagsSet(int is_set, int flags); // sets flags of the game or clears them
void RS_audioSetOff(int is_off); // while a message is shown, all sounds are off (SoundVolumes::is_off in audio.h)
void RS_consoleReset(int is_reset, int to_menu); // resets the console; to_menu: into its own menu. Without is_reset only the game starts again

}

#endif
