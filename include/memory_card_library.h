#ifndef MEMORY_CARD_LIBRARY_H
#define MEMORY_CARD_LIBRARY_H

// What the game calls for the memory cards.

#include "common.h"

enum {
    CARD_ERROR_READY = 0, // no error
    CARD_ERROR_BUSY = -1,
    CARD_ERROR_WRONGDEVICE = -2,
    CARD_ERROR_NOCARD = -3,
    CARD_ERROR_NOFILE = -4,
    CARD_ERROR_IOERROR = -5,
    CARD_ERROR_BROKEN = -6,
    CARD_ERROR_INSSPACE = -9,
    CARD_ERROR_NOPERM = -10,
    CARD_ERROR_LIMIT = -11,
    CARD_ERROR_ENCODING = -13,
    CARD_ERROR_CANCELED = -14,
    CARD_ERROR_FATAL_ERROR = -128
};

typedef struct CARDFileInfo {
    s32 unk_0;
    s32 fileNo;
    s32 unk_8[3];
} CARDFileInfo;

enum { CARD_ICON_MAX = 8 };
enum { CARD_STAT_BANNER_C8 = 1, CARD_STAT_ANIM_LOOP = 0, CARD_STAT_ICON_C8 = 1, CARD_STAT_SPEED_FAST = 1 };

// What the console's menu shows of a file: a banner and a row of icons, whose format and speed have two bits each.
typedef struct CARDStat {
    u32 unk_0[11];
    u16 unk_2c;
    u8 banner_and_order; // the format of the banner in two bits, then the order of the icons
    u32 pictures; // where they are in the file
    u16 icon_formats;
    u16 icon_speeds;
    u32 title; // where the two lines of text are in the file
    u32 unk_3c[12];
} CARDStat;

#define SET_CARD_BITS(field, type, mask, value) ((field) = (type)(((field) & ~(mask)) | (value)))
#define CARDSetBannerFormat(stat, format) SET_CARD_BITS((stat)->banner_and_order, u8, 3, format)
#define CARDSetIconAnim(stat, order) SET_CARD_BITS((stat)->banner_and_order, u8, 4, order)
#define CARDSetIconFormat(stat, icon, format) SET_CARD_BITS((stat)->icon_formats, u16, 3 << (2 * (icon)), (format) << (2 * (icon)))
#define CARDSetIconSpeed(stat, icon, speed) SET_CARD_BITS((stat)->icon_speeds, u16, 3 << (2 * (icon)), (speed) << (2 * (icon)))
#define CARDSetIconAddress(stat, place) ((stat)->pictures = (place))
#define CARDSetCommentAddress(stat, place) ((stat)->title = (place))

// They return a CARD_ERROR_. slot: 0 or 1.
extern "C" {

void CARDInit();
s32 CARDProbeEx(s32 slot, s32 *size, s32 *block_size); // whether there is a card
s32 CARDMount(s32 slot, void *work_area, void (*removed)(s32 slot, s32 result)); // begins to use it
s32 CARDUnmount(s32 slot);
s32 CARDCheck(s32 slot);
s32 CARDFormat(s32 slot);
s32 CARDFreeBlocks(s32 slot, s32 *free_bytes, s32 *free_files);
s32 CARDCreate(s32 slot, const char *name, u32 size, CARDFileInfo *file);
s32 CARDOpen(s32 slot, const char *name, CARDFileInfo *file);
s32 CARDClose(CARDFileInfo *file);
s32 CARDRead(CARDFileInfo *file, void *memory, s32 size, s32 offset);
s32 CARDWrite(CARDFileInfo *file, const void *memory, s32 size, s32 offset);
s32 CARDDelete(s32 slot, const char *name);
s32 CARDGetStatus(s32 slot, s32 number, CARDStat *stat);
s32 CARDSetStatus(s32 slot, s32 number, CARDStat *stat);

}

#endif
