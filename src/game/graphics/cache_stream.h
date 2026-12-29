#ifndef CACHE_STREAM_H
#define CACHE_STREAM_H

// Long lists that are written, and later read, from one end to the other (or backwards) through the locked cache: it holds the part that is
// worked on, while the processor copies the next or last one in the background. The plants are drawn from such lists. A group has a main
// list and up to four others, whose items can refer to items of the main one (for the plants: matrices).

#include "console.h"
#include "math/vector.h"

enum {
    CACHE_STREAM_COUNT = 4,
    CACHE_STREAM_COPY_COUNT = 5
};

struct CacheStreams;
struct CacheStream;

// Both are for when item has reached limit. While writing: copies the half to memory and goes on in the other one.
extern "C" void RS_cacheStreamFlushHalf(CacheStream *stream);
extern "C" int RS_cacheStreamLoadNext(CacheStream *stream); // while reading: starts to load the next part; returns 0 at the end of the list

struct CacheStream {
    CacheStreams *owner;
    u8 item_size;
    u16 max_count; // so many items have room in memory; 0 in the main list, which is as large as the others need it (RS_cacheStreamsAlloc)
    short step; // from one item to the next: item_size, or below 0 when it is read backwards; 0: it is full, new items are lost
    u8 adds_main_items; // each item comes with one in the main list
    u8 *memory; // where the list is; the main one gets it from the frame's memory each time
    u8 *cursor; // the next place there to write to or read from
    u8 *end;
    u32 size;
    u8 part; // memory has room for several lists of this size: which one it is; always 0
    u8 *stored_end; // the end of what has been written, in whole blocks
    u8 *last_item; // that has been written
    u8 *halves[2]; // of its room in the cache: one is filled while the other one is copied to memory
    u8 *item; // the next one, in the cache
    u8 *limit; // when item is here, the next part is needed
    u8 half; // which one is filled now
    u8 block_count; // in a half, as the processor wants it
    u16 half_size; // in bytes
    u16 spare_size; // behind each half, for an item that doesn't end with it
    u8 is_forward; // how it is read
    u8 fits; // all of it is in the cache
    u16 blocks_left; // to read
    u8 *cache_cursor; // where the next ones go

    CacheStream(u8 item_size) : item_size(item_size) {}

    // An item was written.
    void RS_next()
    {
        item += step;
        if (item >= limit)
            RS_cacheStreamFlushHalf(this);
    }

    // The same for an item that was read; returns 0 after the last one.
    int RS_nextToRead()
    {
        item += step;
        if (item == limit)
            return RS_cacheStreamLoadNext(this);
        return 1;
    }

    // One of the words of the item, for items that end with a number of them. offset: in bytes, from the start of the item.
    u32 &RS_getWord(u8 offset) const { return *(u32 *)&item[offset]; }

    // Copies the half that is not full yet to memory.
    void RS_storeRest()
    {
        u16 used = item - halves[half];
        if (used) {
            u32 blocks = (used + CACHE_BLOCK_SIZE - 1) / CACHE_BLOCK_SIZE;
            LCStoreBlocks(cursor, halves[half], blocks);
        }
        stored_end = cursor + ((used + CACHE_BLOCK_SIZE - 1) & ~(CACHE_BLOCK_SIZE - 1));
        last_item = cursor + used - item_size;
    }

    // Takes two halves of so many blocks from the cache, of which blocks_left are still free.
    void RS_takeCache(unsigned int blocks, int &blocks_left)
    {
        int spare_blocks = (item_size + CACHE_BLOCK_SIZE - 1) / CACHE_BLOCK_SIZE;
        if (item_size == 32)
            spare_blocks = 0; // no item goes past the end
        else if (item_size == 48)
            spare_blocks = 1; // each begins at a multiple of 16, so at most 32 bytes of one are past the end
        block_count = blocks;
        block_count &= CACHE_COPY_BLOCKS - 1; // 0 for 128
        half_size = blocks * CACHE_BLOCK_SIZE;
        spare_size = spare_blocks * CACHE_BLOCK_SIZE;
        halves[0] = &LOCKED_CACHE->bytes[(CACHE_BLOCK_COUNT - blocks_left) * CACHE_BLOCK_SIZE];
        halves[1] = halves[0] + (blocks + spare_blocks) * CACHE_BLOCK_SIZE;
        blocks_left -= (blocks + spare_blocks) * 2;
    }

    // How much memory max_count items need, in whole halves.
    int RS_getSize() const { return (item_size * max_count + half_size - 1) / half_size * half_size + spare_size; }
};

struct CacheStreams {
    u8 count;
    CacheStream *streams[CACHE_STREAM_COUNT];
    CacheStream main;
    u16 main_count; // how many items the main one has
    void *memory; // for all lists but the main one
    u8 copy_count; // how many copies to memory are not done yet
    u8 first_copy; // the oldest one, in copies
    CacheStream *copies[CACHE_STREAM_COPY_COUNT]; // which list each of them is from

    CacheStreams(u8 item_size) NAMED(CacheStreams__ctor); // of the main list

    // Adds the product of two matrices to the main list.
    void RS_addMatrix(Matrix34 a, Matrix34 b)
    {
        PSMTXConcat(((MatrixValue *)main.item)->matrix, a, b);
        main.RS_next();
        main_count++;
    }
    ~CacheStreams();
};

extern "C" {

void RS_cacheStreamsGetMainArray(CacheStreams *streams, u8 **memory, u8 *item_size); // where the main list is and how large its items are

// Before writing: is_new: an empty list, else it goes on after the last item. part_count: 1, or more for one that gets its memory from the
// frame's, as much as there is. Returns 0 if there is no room.
int RS_cacheStreamBeginWrite(CacheStream *stream, unsigned int part_count, int is_new);
CacheStream *RS_cacheStreamsAdd(CacheStreams *streams, u8 item_size, u16 max_count, u8 adds_main_items); // adds a list
void RS_cacheStreamsAlloc(CacheStreams *streams); // divides the cache among the lists and allocates memory
void RS_cacheStreamsEndWrite(CacheStreams *streams, int gives_back); // after writing: copies the rest; gives_back: the memory that is left, too
int RS_cacheStreamIsEmpty(const CacheStream *stream); // whether nothing has been written
void RS_cacheStreamBeginRead(CacheStream *stream, int is_forward, int is_new); // before reading. is_new: since it was written
void RS_cacheStreamsBeginWrite(CacheStreams *streams, int is_new); // before writing to all lists
void RS_cacheStreamsWaitForCopies(CacheStreams *streams, const CacheStream *stream); // waits until the copies from this list are done
void RS_cacheStreamsNoteCopy(CacheStreams *streams, CacheStream *stream); // remembers that one has been started
void RS_cacheStreamsSetFull(CacheStreams *streams, CacheStream *stream); // it is full
void RS_cacheStreamsDropItem(CacheStreams *streams, CacheStream *stream); // an item was lost because it is full

}

#endif
