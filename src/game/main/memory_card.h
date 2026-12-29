#ifndef MEMORY_CARD_H
#define MEMORY_CARD_H

// The thread that loads and saves the game on a memory card, and its file there.

#include "memory_card_library.h"
#include "graphics/image.h"
#include "main/message_box.h"
#include "objects/object_table.h"
#include "system/thread.h"

enum {
    CARD_SLOT_COUNT = 2,
    CARD_SECTOR_SIZE = 8192, // the only one that the game can use
    CARD_FILE_SIZE = 40960,
    CARD_WORK_AREA_SIZE = 40960, // as much as the SDK wants
    CARD_BANNER_SIZE = 3072, // 96 x 32 pixels
    CARD_BANNER_COLOR_COUNT = 256,
    CARD_ICONS_SIZE = 12288 // the banner, its colors and the icons
};

// How reading or writing the file went. From this comes what the game shows: CARD_RESULT_...
enum CardFileResult {
    CARD_FILE_OK = 0,
    CARD_FILE_NO_CARD = 1,
    CARD_FILE_NO_SPACE = 2,
    CARD_FILE_UNFORMATTED = 3, // CARDCheck says that the card is broken
    CARD_FILE_FOREIGN = 4, // formatted for another language
    CARD_FILE_FAILED = 5, // while writing
    CARD_FILE_INCOMPATIBLE = 6, // no memory card, or one with other sectors
    CARD_FILE_CARD_BROKEN = 7,
    CARD_FILE_NONE = 8, // there is no file of this game
    CARD_FILE_CORRUPT = 9,
    CARD_FILE_OTHER = 10 // it is not the one that was loaded or saved last
};

// Which game a file has: when the program was started that saved it for the first time, and how often it has been saved since.
struct SaveId {
    unsigned char bytes[12]; // the time (OSGetTime), and from SAVE_ID_COUNT on the number
};

enum { SAVE_ID_COUNT = 8 };

// What is saved.
struct SaveData {
    unsigned short version; // SaveFile::version
    unsigned short size; // how much of data is used
    unsigned int checksum; // of data, all of it
    SaveId id;
    unsigned char data[12204]; // a SaveFile
};

// The file. It has the data twice, in different sectors, so that one of them stays good if the card is taken out while the other is written.
struct CardFile {
    char title[32]; // these two are shown by the console's own menu, like the pictures
    char comment[32];
    unsigned char banner[CARD_BANNER_SIZE];
    unsigned short banner_colors[CARD_BANNER_COLOR_COUNT];
    unsigned char icons[CARD_ICONS_SIZE - CARD_BANNER_SIZE - CARD_BANNER_COLOR_COUNT * sizeof(unsigned short)];
    SaveData save;
    unsigned char unk_6000[4160];
    SaveData copy;
};

// What the thread is to do.
enum { CARD_REQUEST_LOAD = 0, CARD_REQUEST_SAVE = 1, CARD_REQUEST_FORMAT = 2, CARD_REQUEST_PROBE = 3 };

struct CardRequest {
    int command; // CARD_REQUEST_...
    int is_kept; // else the thread frees it
    void (*loaded)(void *data, void *user); // called with the data when it has been loaded, or 0
    void *user;
};

struct MemoryCard {
    CardFile *file; // to read it from the card or write it there
    TextureFile *icons; // banner and icons for the file
    void *work_area; // for the SDK
    SaveData save;
    MessageQueue *requests;
    MessageQueue *unused_queue; // UNUSED: made, but nothing uses it
    int unk_2fd4; // UNUSED
    int result; // CARD_RESULT_...
    int busy_count; // above 0 while the card is used
    int slot; // the one that was used last, or -1
    int save_slot; // the one with the game, or -1 before it is known
    int missing_count; // how often in a row the card with the game was not there
    int can_overwrite; // the next save may replace a file that is not the one from before, or a broken one
    int is_saving; // the game is to be saved, and that hasn't worked yet
    // What the player has chosen to go on without, until the card with the game is taken out. The first one is set with each of the others.
    int ignores_no_card;
    int ignores_unformatted;
    int ignores_no_space;
    int ignores_foreign;
    int ignores_file;
    int ignores_broken;
    int can_manage; // whether the console's own menu can help
    int is_new_id; // the next save gets a new id; 0 if the last try has failed: then it keeps the one that it has got
    int probe_wait; // until the slots are looked at again
    volatile int probe_count; // requests for that which are not done yet; both threads change it
    TextureFile *image_files[2];
    ScreenImage images[2]; // the icon while the card is used, for slot 0 and 1
    SaveId id;
    SaveId saved_id; // that of the file as it was loaded or saved last
};

extern "C" {

extern MemoryCard memory_card;
extern CardRequest card_probe_request; // for CARD_REQUEST_PROBE
extern int has_card_thread; // the thread is there

void RS_memCardSetup(); // gets the memory, and starts the thread
void RS_memCardThread(void *); // what the thread runs
int RS_memCardReadFile(int slot, int can_create, int is_loading, int is_patient); // looks for the file and reads it. Returns a CardFileResult
int RS_memCardWriteFile(int slot, int can_create); // writes the file. Returns a CardFileResult
int RS_memCardFindSlot(int is_loading); // finds the slot to use, and reads the file. Returns a CardFileResult
void RS_memCardThreadLoad(const CardRequest *request); // loads
void RS_memCardThreadSave(); // saves
int RS_memCardThreadFormat(); // formats the card. Returns a CardFileResult
int RS_memCardTakeSave(); // takes the data out of the file that was read; returns 0 if it is broken
int RS_memCardIsOwnFile(); // whether the file is the one from before: 1 or 0; -1 if it is broken
void RS_memCardSetData(const void *data, int size, int version); // sets what is to be saved
void RS_memCardLoad(void (*loaded)(void *data, void *user), void *user); // loads the game

}

// Remembers what went wrong, or that all is well if the player has chosen to go on without the card.
inline void RS_setCardResult(int result, int is_ignored)
{
    if (is_ignored)
        result = CARD_RESULT_OK;
    memory_card.result = result;
}

// Waits for the next thing to do.
inline void RS_getCardRequest(CardRequest *request)
{
    CardRequest *message = (CardRequest *)RS_gsysReceiveMsgQueue(memory_card.requests);
    *request = *message;
    if (!message->is_kept)
        RS_memFree(message);
    request->is_kept = 1; // it is a copy
}

#endif
