#ifndef DISC_FILE_H
#define DISC_FILE_H

#include "disc_drive.h"
#include "globals.h"
#include "console.h"
#include "system/thread.h"

// Files on the disc.

struct DiscFile {
    DVDFileInfo own_info;
    DVDFileInfo *info; // own_info, or one that belongs to somebody else
    int position; // where to read next
    unsigned char is_used;
    unsigned char is_borrowed; // whether info belongs to somebody else, who closes it
};

// The drive reads whole blocks, to memory that begins at a multiple of DISC_BLOCK_SIZE, from places in a file at a multiple of DISC_OFFSET_STEP.
enum { DISC_FILE_COUNT = 48, DISC_BUFFER_SIZE = 0x8000, DISC_BLOCK_SIZE = 32, DISC_OFFSET_STEP = 4 };
enum { FROM_START = 0, FROM_HERE = 1, FROM_END = 2 }; // for RS_gsysFSeek

struct DiscFiles {
    DiscFile files[DISC_FILE_COUNT];
    unsigned char free_count;
    unsigned char is_ready;
    Mutex *mutex; // always locked: RS_readDisc waits for it, and RS_gsysFReadDone unlocks it when the data is there
    unsigned char *buffer; // for what doesn't start or end at a whole block
    volatile int status; // of the last read: 0, else what is wrong
    volatile int result; // of it: how much was read, or less than 0
};

extern "C" {

extern DiscFiles disc_files;

int RS_gsysInitFileSystem(); // gets the files ready
DiscFile *RS_gsysFOpenDvdFile(DVDFileInfo *info); // a file that is open already
int RS_gsysFReadBlocks(void *memory, int size, DiscFile *file); // reads whole blocks into memory that begins at a whole block; returns how much, or 0
int RS_gsysFRead(unsigned char *memory, int size, int count, DiscFile *file); // reads count things of that size; returns count, or 0
int RS_gsysFGetSize(DiscFile *file); // its size
int RS_gsysFSeek(DiscFile *file, int offset, int origin); // goes to a place in it. origin: FROM_...; with FROM_END offset counts back from the end. Returns 0
void RS_gsysFCloseDvdFile(DiscFile *file); // closes one of RS_gsysFOpenDvdFile, but not what it borrowed
void RS_gsysFReadDone(int result, DVDFileInfo *info); // called when the disc has been read
DVDFileInfo *RS_gsysFGetDvdInfo(DiscFile *file);

}

enum { VIRTUAL_PAGE_SIZE = 4096 };

extern "C" {

// The memory at 0x7Exxxxxx, which is kept in the sound chip's memory.
void *RS_vmLockPage(void *page, int is_new); // brings a page into main memory and keeps it there; is_new: what is in it doesn't matter. Returns its physical address
void RS_vmUnlockPage(void *page); // lets it go again

}

// Starts to read a part of a file, and waits for it. Returns size, or 0 if that failed.
inline int RS_readDisc(void *memory, int size, int position, DiscFile *file)
{
    int read = size;

    if (fn_80027A14(file->info, memory, size, position & ~(DISC_OFFSET_STEP - 1), RS_gsysFReadDone, 2)) {
        RS_gsysLockMutex(disc_files.mutex);
        if (disc_files.status)
            read = 0;
        return read;
    }
    disc_files.status = -1;
    return 0;
}

#endif
