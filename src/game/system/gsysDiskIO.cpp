#include "models/model.h"
#include "movie/video.h"
#include "console.h"
#include "system/disc_file.h"

// Reads whole blocks of a file into memory that begins at a whole block, and waits for them. Returns how much was read, or 0. It stays at the same place in the
// file.
//
// Virtual memory is read page by page: each has to stay in main memory while the drive writes to it.
int RS_gsysFReadBlocks(void *memory, int size, DiscFile *file)
{
    if (((unsigned int)memory & 0xf0000000) == OS_BASE_CACHED) { // in main memory, not at 0x7Exxxxxx (see disc_file.h)
        DCInvalidateRange(memory, size);
        return RS_readDisc(memory, size, file->position, file);
    }

    int total = 0;
    unsigned char *page = (unsigned char *)((unsigned int)memory & ~(VIRTUAL_PAGE_SIZE - 1));
    int place = (unsigned int)memory & (VIRTUAL_PAGE_SIZE - 1);
    int position = file->position;

    while (size) {
        unsigned int part = VIRTUAL_PAGE_SIZE - place;
        if (part > (unsigned int)size)
            part = size;

        unsigned char *real = (unsigned char *)RS_vmLockPage(page, part == VIRTUAL_PAGE_SIZE);
        page[place] = 0xff; // the processor doesn't see what the drive writes: this tells it that the page is changed, so that it is written back to ARAM later
        DCInvalidateRange(page + place, part);

        int read = RS_readDisc(OSPhysicalToCached(real + place), part, position, file);
        total += read;
        RS_vmUnlockPage(page);
        if (!read) {
            total = 0;
            break;
        }
        page += VIRTUAL_PAGE_SIZE;
        place = 0;
        position += part;
        size -= part;
    }
    return total;
}

// Reads from a file into any memory and waits for it: count things of a size. Returns count, or 0 if that failed; then the file is at the same
// place as before. What doesn't start or end at a whole block goes through the buffer.
//
// The drive can only start at a multiple of 4 in the file, and only write to a multiple of 32 in memory. There are three cases:
// - the memory begins at a block, and the file is at a multiple of 4: all whole blocks are read straight to their place, only the rest goes through the buffer.
// - both are equally far behind a multiple of 4: a few bytes go through the buffer, then the function calls itself for the rest. It takes as many bytes as the
//   memory is behind a block, which doubles that distance each time, until it is a whole block after five times at the most.
// - else all goes through the buffer.
int RS_gsysFRead(unsigned char *memory, int size, int count, DiscFile *file)
{
    unsigned int total = size * count;
    unsigned int part;

    if (!total)
        return 0;
    disc_files.status = 0;
    disc_files.result = 0;

    int start = file->position;

    if (!((unsigned int)memory % DISC_BLOCK_SIZE) && !(start & (DISC_OFFSET_STEP - 1))) {
        if (!(total % DISC_BLOCK_SIZE)) {
            part = RS_gsysFReadBlocks(memory, total, file);
            if (!part)
                return 0;
            file->position += part;
            return count;
        }
        part = total & ~(DISC_BLOCK_SIZE - 1);
        if (part) {
            part = RS_gsysFReadBlocks(memory, part, file);
            if (!part)
                return 0;
            memory += part;
            file->position += part;
        }
        part = total % DISC_BLOCK_SIZE;
        if (!RS_gsysFReadBlocks(disc_files.buffer, DISC_BLOCK_SIZE, file)) {
            file->position = start;
            return 0;
        }
        file->position += part;
        RS_memCopy(memory, disc_files.buffer, part);
        return count;
    }

    unsigned int before = file->position & (DISC_OFFSET_STEP - 1); // how many bytes the drive has to start earlier

    if (((unsigned int)memory & (DISC_OFFSET_STEP - 1)) == before) {
        // BUG: if this is 31, both are 3 bytes behind a multiple of 4, and the last two bytes would have to come from the next block. They are what was in
        // the buffer before.
        part = (unsigned int)memory % DISC_BLOCK_SIZE;
        if (part > total)
            part = total;
        if (!RS_gsysFReadBlocks(disc_files.buffer, DISC_BLOCK_SIZE, file))
            return 0;
        RS_memCopy(memory, disc_files.buffer + (file->position & (DISC_OFFSET_STEP - 1)), part);
        memory += part;
        file->position += part;
        total -= part;
        if (!total)
            return count;
        if (!RS_gsysFRead(memory, 1, total, file)) {
            file->position = start;
            return 0;
        }
        return count;
    }
    if (before) {
        unsigned int until_step = DISC_OFFSET_STEP - before;

        if (!RS_gsysFReadBlocks(disc_files.buffer, DISC_BLOCK_SIZE, file))
            return 0;
        part = until_step;
        if (part > total)
            part = total;
        RS_memCopy(memory, disc_files.buffer + before, part);
        total -= part;
        memory += part;
        file->position += part;
    }
    while (total >= DISC_BUFFER_SIZE) {
        part = RS_gsysFReadBlocks(disc_files.buffer, DISC_BUFFER_SIZE, file);
        if (!part) {
            file->position = start;
            return 0;
        }
        RS_memCopy(memory, disc_files.buffer, DISC_BUFFER_SIZE);
        memory += part;
        total -= DISC_BUFFER_SIZE;
        file->position += part;
    }
    if (total) {
        part = total & ~(DISC_BLOCK_SIZE - 1);
        if (part) {
            part = RS_gsysFReadBlocks(disc_files.buffer, part, file);
            if (!part) {
                file->position = start;
                return 0;
            }
            RS_memCopy(memory, disc_files.buffer, part);
            memory += part;
            file->position += part;
        }
        part = total % DISC_BLOCK_SIZE;
        if (!RS_gsysFReadBlocks(disc_files.buffer, DISC_BLOCK_SIZE, file)) {
            file->position = start;
            return 0;
        }
        file->position += part;
        RS_memCopy(memory, disc_files.buffer, part);
    }
    return count;
}

// Gets the files ready, once. The functions here take care of the processor's cache themselves.
int RS_gsysInitFileSystem()
{
    if (!disc_files.is_ready) {
        RS_memSet(&disc_files, 0, sizeof(disc_files));
        disc_files.free_count = DISC_FILE_COUNT;
        disc_files.mutex = RS_gsysCreateMutex(true);
        disc_files.buffer = (unsigned char *)RS_memAlloc(DISC_BUFFER_SIZE, 6);
        disc_files.is_ready = true;
        DVDSetAutoInvalidation(false);
    }
    return true;
}

// Closes a file of RS_gsysFOpenDvdFile, but not what it borrowed.
void RS_gsysFCloseDvdFile(DiscFile *file)
{
    file->is_borrowed = false;
    file->is_used = false;
    disc_files.free_count++;
}

// Closes a file. One that somebody else has opened stays open for them.
void RS_gsysFClose(DiscFile *file)
{
    if (!file->is_borrowed)
        DVDClose(file->info);
    file->is_used = false;
    disc_files.free_count++;
}

// Returns the size of a file.
int RS_gsysFGetSize(DiscFile *file)
{
    return file->info->length;
}

// Goes to a place in a file. Places before its start or behind its end count as those. With FROM_END offset counts back from the end. Returns 0.
int RS_gsysFSeek(DiscFile *file, int offset, int origin)
{
    int size = file->info->length;

    switch (origin) {
    case FROM_START:
        if (offset > size)
            offset = size;
        else if (offset < 0)
            offset = 0;
        file->position = offset;
        break;
    case FROM_HERE:
        file->position += offset;
        if (file->position < 0)
            file->position = 0;
        else if (file->position > size)
            file->position = size;
        break;
    case FROM_END:
        file->position = size - offset;
        if (file->position < 0)
            file->position = 0;
        else if (file->position > size)
            file->position = size;
        break;
    }
    return 0;
}

// Called when the disc has been read: keeps the result, and lets the thread that waits in RS_readDisc go on.
void RS_gsysFReadDone(int result, DVDFileInfo *info)
{
    disc_files.result = result;
    if (disc_files.result < 0)
        disc_files.status = DVDGetCommandBlockStatus(&info->cb);
    else
        disc_files.status = 0;
    RS_gsysUnlockMutex(disc_files.mutex);
}

// Returns what the library for the drive knows of a file.
DVDFileInfo *RS_gsysFGetDvdInfo(DiscFile *file)
{
    return file->info;
}
