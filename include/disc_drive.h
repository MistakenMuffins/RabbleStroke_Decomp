#ifndef DISC_DRIVE_H
#define DISC_DRIVE_H

// What the game calls in the console's library for the disc drive.

#include "common.h"

typedef struct DVDCommandBlock {
    u32 unk_0[12];
} DVDCommandBlock;

// A file that is open
typedef struct DVDFileInfo {
    DVDCommandBlock cb; // what the drive does for it
    u32 startAddr; // on the disc
    u32 length;
    u32 unk_38;
} DVDFileInfo;

typedef struct DVDDir {
    u32 unk_0[3];
} DVDDir;

typedef struct DVDDirEntry {
    u32 unk_0;
    s32 isDir;
    char *name;
} DVDDirEntry;

// What DVDGetCommandBlockStatus and DVDGetDriveStatus return
enum {
    DVD_STATE_FATAL_ERROR = -1,
    DVD_STATE_END = 0,
    DVD_STATE_BUSY = 1,
    DVD_STATE_NO_DISK = 4,
    DVD_STATE_COVER_OPEN = 5,
    DVD_STATE_WRONG_DISK = 6,
    DVD_STATE_CANCELED = 10,
    DVD_STATE_RETRY = 11
};

extern "C" {

void fn_80027D34(void); // starts the library
s32 DVDOpen(const char *name, DVDFileInfo *info);
s32 DVDClose(DVDFileInfo *info);
s32 fn_80027A14(DVDFileInfo *info, void *memory, s32 size, s32 offset, void (*callback)(s32 result, DVDFileInfo *info), s32 priority); // reads
s32 fn_80027B04(DVDFileInfo *info, s32 offset, void (*callback)(s32 result, DVDFileInfo *info), s32 priority); // moves the drive's head there
s32 DVDOpenDir(const char *path, DVDDir *dir);
s32 DVDReadDir(DVDDir *dir, DVDDirEntry *entry); // the next one in it. Returns 0 if there is none left
s32 DVDGetCommandBlockStatus(const DVDCommandBlock *block);
s32 DVDGetDriveStatus(void);
s32 DVDSetAutoInvalidation(s32 is_on); // whether the cache forgets the memory that is read into
s32 DVDCancelAll(void);

}

#endif
