#include "arcade/arcade.h"
#include "graphics/cache_stream.h"
#include "graphics/view.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "weapons/laser.h"

// Prepares a list for writing. If it is not new, the half that was not full at the end comes back into the cache.
int RS_cacheStreamBeginWrite(CacheStream *stream, unsigned int part_count, int is_new)
{
    if (!is_new) {
        u16 size = stream->item - stream->halves[stream->half];
        if (size) {
            LCQueueWait(0);
            LCLoadBlocks(stream->halves[stream->half], stream->cursor, (size + CACHE_BLOCK_SIZE - 1) / CACHE_BLOCK_SIZE);
        }
        return stream->step > 0 ? 1 : 0;
    }

    int has_room;
    if (part_count > 1) {
        unsigned int size = stream->size;
        unsigned int left = RS_frameMemoryGetFreeSize(frame_memory);
        unsigned int largest = RS_frameMemoryGetLargestFree(frame_memory);

        // What is free at once is taken if it is nearly enough; for more, RS_frameMemoryAlloc may have to wait for the graphics chip.
        if ((float)left >= size * 0.9f && left < size)
            size = left;
        else if (size > largest)
            size = largest;
        stream->memory = 0;
        size = size / stream->half_size * stream->half_size + CACHE_BLOCK_SIZE;
        if (size > CACHE_BLOCK_SIZE) {
            unsigned int frame;
            stream->memory = (u8 *)RS_frameMemoryAlloc(frame_memory, size, &frame);
        }
        stream->end = stream->memory + size;
        stream->cursor = stream->memory;
        has_room = stream->memory ? 1 : 0;
    } else {
        has_room = 1;
        stream->cursor = stream->memory + stream->part * stream->size;
        stream->end = stream->cursor + stream->size;
    }
    stream->half = 0;
    stream->item = stream->halves[0];
    stream->step = stream->item_size;
    stream->limit = stream->halves[0] + stream->half_size;
    return has_room;
}

// The half of the cache that is being filled is full: copies it to memory and goes on in the other one. If the last item goes past the end,
// its rest is copied to the start of the other half. If the list itself is full, the item was lost.
void RS_cacheStreamFlushHalf(CacheStream *stream)
{
    if (stream->step == 0) {
        RS_cacheStreamsDropItem(stream->owner, stream);
        return;
    }
    RS_cacheStreamsWaitForCopies(stream->owner, stream); // the other half has to be in memory before it is filled again
    u16 size = stream->item - stream->halves[stream->half];
    LCStoreBlocks(stream->cursor, stream->halves[stream->half], stream->block_count);
    stream->half ^= 1;
    stream->cursor += stream->half_size;

    u32 end = ((u32)stream->item + 3) & ~3;
    const u32 *rest = (const u32 *)stream->limit;
    unsigned int count = (const u32 *)end - rest;
    stream->item = stream->halves[stream->half];
    stream->limit = stream->item + stream->half_size;
    for (unsigned int i = 0; i < count; i++) {
        u32 *to = (u32 *)stream->item;
        to[i] = rest[i];
    }
    stream->item += size - stream->half_size;
    RS_cacheStreamsNoteCopy(stream->owner, stream);
    if (stream->cursor >= stream->end - stream->spare_size)
        RS_cacheStreamsSetFull(stream->owner, stream);
}

// Reading has come to the end of a part: starts to load the one after the next, and waits until the next one is there. The parts go around the
// cache, 128 blocks at a time.
// BUG: only lists that fit in the cache are read right. Where a longer one starts again at the cache's other end, only cache_cursor is set back
// and not item, so item never gets to limit. Backwards, the test for that end also comes one part too late.
int RS_cacheStreamLoadNext(CacheStream *stream)
{
    if (stream->blocks_left == 0) {
        u8 *cursor = stream->cache_cursor;
        int step = stream->step;
        u8 *end;
        if (stream->is_forward)
            end = cursor - (stream->stored_end - stream->last_item) + step;
        else
            end = cursor + step;
        if (stream->item == end)
            return 0;
        stream->limit = end;
        LCQueueWait(0);
        return 1;
    }

    if (stream->is_forward) {
        if (stream->cache_cursor >= &LOCKED_CACHE->bytes[CACHE_SIZE]) {
            stream->cache_cursor -= CACHE_SIZE;
            stream->cursor -= stream->spare_size;
            stream->blocks_left += stream->spare_size / CACHE_BLOCK_SIZE;
        }
    } else {
        if ((u32)stream->cache_cursor < (u32)LOCKED_CACHE) {
            stream->cache_cursor += CACHE_SIZE;
            stream->cursor += stream->spare_size;
            stream->blocks_left += stream->spare_size / CACHE_BLOCK_SIZE;
        }
    }

    u16 count = stream->blocks_left > CACHE_COPY_BLOCKS ? CACHE_COPY_BLOCKS : stream->blocks_left;
    stream->blocks_left -= count;
    u8 *to;
    const u8 *from;
    if (stream->is_forward) {
        to = stream->cache_cursor;
        from = stream->cursor;
        stream->cache_cursor += count * CACHE_BLOCK_SIZE;
        stream->cursor += count * CACHE_BLOCK_SIZE;
        stream->limit = stream->item + (to - stream->item) / stream->item_size * stream->item_size;
    } else {
        int size = stream->item - stream->cache_cursor + stream->item_size;
        stream->cache_cursor -= count * CACHE_BLOCK_SIZE;
        stream->cursor -= count * CACHE_BLOCK_SIZE;
        to = stream->cache_cursor;
        from = stream->cursor;
        stream->limit = stream->item - size / stream->item_size * stream->item_size;
    }
    LCLoadBlocks(to, from, count % CACHE_COPY_BLOCKS);
    LCQueueWait(1);
    return 1;
}

// Divides the locked cache among the lists: 128 blocks for each half of the main one, the same part of the rest for each other one. Then
// allocates memory for the others; the main one gets its memory from each frame.
void RS_cacheStreamsAlloc(CacheStreams *streams)
{
    unsigned int i;
    CacheStream *stream;
    int blocks_left = CACHE_BLOCK_COUNT;
    streams->main.RS_takeCache(CACHE_COPY_BLOCKS, blocks_left);
    unsigned int blocks = (unsigned int)blocks_left / (streams->count * 2) - 1; // one block of each half is the spare one
    for (i = 0; i < streams->count; i++)
        streams->streams[i]->RS_takeCache(blocks, blocks_left);

    unsigned int main_size = 0;
    unsigned int size = 0;
    u16 half_size;
    for (i = 0; i < streams->count; i++) {
        stream = streams->streams[i];
        half_size = stream->half_size;
        if (stream->adds_main_items)
            main_size += streams->main.item_size * stream->max_count;
        size += stream->RS_getSize();
    }
    half_size = streams->main.half_size;
    streams->main.size = streams->main.spare_size + (main_size + half_size - 1) / half_size * half_size;

    u8 *memory = (u8 *)RS_memAlloc(size, 14);
    streams->main.memory = 0;
    streams->main.part = 0;
    streams->memory = memory;
    for (i = 0; i < streams->count; i++) {
        stream = streams->streams[i];
        stream->memory = memory;
        stream->part = 0;
        half_size = stream->half_size;
        stream->size = (stream->item_size * stream->max_count + half_size - 1) / half_size * half_size + stream->spare_size;
        memory += stream->size;
    }
}

// Writing is done: copies what is still in the cache to memory. gives_back: the frame's memory that the main list has not needed.
void RS_cacheStreamsEndWrite(CacheStreams *streams, int gives_back)
{
    streams->main.RS_storeRest();
    if (gives_back)
        RS_frameMemoryShrinkLast(frame_memory, streams->main.memory, streams->main.stored_end);
    for (unsigned int i = 0; i < streams->count; i++)
        streams->streams[i]->RS_storeRest();
}

// Whether the list is empty.
int RS_cacheStreamIsEmpty(const CacheStream *stream)
{
    return stream->memory + stream->part * stream->size == stream->stored_end;
}

// Prepares a list for reading, from the start or from the end. If all of it fits in the cache and it is not new, it is still there from the last
// time, which has to have gone the same way.
void RS_cacheStreamBeginRead(CacheStream *stream, int is_forward, int is_new)
{
    if (!is_new && stream->fits) {
        if (is_forward)
            stream->item = LOCKED_CACHE->bytes;
        else
            stream->item = &LOCKED_CACHE->bytes[CACHE_SIZE] - (stream->stored_end - stream->last_item);
        return;
    }

    int size = stream->stored_end - (stream->memory + stream->part * stream->size);
    stream->is_forward = is_forward;
    stream->fits = size <= CACHE_SIZE;
    stream->blocks_left = size / CACHE_BLOCK_SIZE;
    if (is_forward) {
        stream->cursor = stream->memory;
        stream->step = stream->item_size;
        stream->cache_cursor = LOCKED_CACHE->bytes;
        stream->item = LOCKED_CACHE->bytes;
    } else {
        stream->cursor = stream->stored_end;
        stream->step = -stream->item_size;
        stream->cache_cursor = &LOCKED_CACHE->bytes[CACHE_SIZE];
        stream->item = stream->cache_cursor - (stream->stored_end - stream->last_item);
    }
    LCQueueWait(0);
    // Two parts: the first is there when the second call returns, and the second one is on its way.
    RS_cacheStreamLoadNext(stream);
    RS_cacheStreamLoadNext(stream);
}

// A group of lists that has no others yet than the main one.
CacheStreams::CacheStreams(u8 item_size) : main(item_size)
{
    main.owner = this;
    main.max_count = 0;
    main.adds_main_items = 0;
    count = 0;
}

// Frees all lists.
CacheStreams::~CacheStreams()
{
    for (unsigned int i = 0; i < count; i++)
        delete streams[i];
    RS_memFree(memory);
}

// Adds a list to the others. adds_main_items: each item comes with one in the main list.
CacheStream *RS_cacheStreamsAdd(CacheStreams *streams, u8 item_size, u16 max_count, u8 adds_main_items)
{
    CacheStream *stream = new CacheStream(item_size);
    streams->streams[streams->count++] = stream;
    stream->max_count = max_count;
    stream->adds_main_items = adds_main_items;
    stream->owner = streams;
    return stream;
}

// Prepares all lists for writing. is_new: they are empty; else only the main one goes on where it was, the others are emptied all the same.
void RS_cacheStreamsBeginWrite(CacheStreams *streams, int is_new)
{
    int has_room = RS_cacheStreamBeginWrite(&streams->main, 3, is_new);
    if (is_new)
        streams->main_count = 0;
    for (unsigned int i = 0; i < streams->count; i++)
        RS_cacheStreamBeginWrite(streams->streams[i], 1, 1);
    if (!has_room)
        RS_cacheStreamsSetFull(streams, &streams->main);
    LCQueueWait(0);
    streams->copy_count = 0;
    streams->first_copy = 0;
}

// Waits until the copies from this list to memory are done, but not for the ones that were started later.
void RS_cacheStreamsWaitForCopies(CacheStreams *streams, const CacheStream *stream)
{
    u32 length = fn_80021CF8();
    while (length < streams->copy_count) {
        streams->copy_count--;
        streams->first_copy = streams->first_copy == CACHE_STREAM_COPY_COUNT - 1 ? 0 : streams->first_copy + 1;
    }
    for (unsigned int i = 0; i < streams->copy_count; i++) {
        unsigned int place = streams->first_copy + i;
        if (place >= CACHE_STREAM_COPY_COUNT)
            place -= CACHE_STREAM_COPY_COUNT;
        if (streams->copies[place] == stream) {
            LCQueueWait(streams->copy_count - i - 1);
            break;
        }
    }
}

// Remembers that a copy from this list to memory has been started.
void RS_cacheStreamsNoteCopy(CacheStreams *streams, CacheStream *stream)
{
    unsigned int place = streams->first_copy + streams->copy_count;
    if (place >= CACHE_STREAM_COPY_COUNT)
        place -= CACHE_STREAM_COPY_COUNT;
    streams->copies[place] = stream;
    streams->copy_count++;
}

// The list is full: its items stay in the same place from now on, so that each new one replaces the last one.
// With the main one, the lists whose items need one in it are full as well. With another one, every new item ends in RS_cacheStreamFlushHalf.
void RS_cacheStreamsSetFull(CacheStreams *streams, CacheStream *stream)
{
    stream->step = 0;
    if (stream == &streams->main) {
        for (unsigned int i = 0; i < streams->count; i++) {
            if (streams->streams[i]->adds_main_items)
                streams->streams[i]->step = 0;
        }
    } else {
        stream->limit = stream->item;
    }
}

// An item was lost because its list is full. If it was one of another list than the main one, the item of the main one that follows is not
// needed: it is lost, too, and brings the main one here, which then goes on as before.
void RS_cacheStreamsDropItem(CacheStreams *streams, CacheStream *stream)
{
    if (stream == &streams->main) {
        streams->main_count--;
        streams->main.step = streams->main.item_size;
        streams->main.limit += streams->main.half_size;
    } else {
        streams->main.step = 0;
        streams->main.limit -= streams->main.half_size;
    }
}

// Where the main list of a group is, and how large its items are: what the graphics chip has to know about an array.
void RS_cacheStreamsGetMainArray(CacheStreams *streams, u8 **memory, u8 *item_size)
{
    *memory = streams->main.memory + streams->main.part * streams->main.size;
    *item_size = streams->main.item_size;
}

static inline float RS_getSquaredDistance(const Vec3 &a, const Vec3 &b)
{
    return RS_vec3DistanceSquared(&a, &b);
}

// How far the camera is from the nearest of 13 points of a box: its corners, its middle, and the middles of the four sides that face along x and y.
// matrix: from the box to the world.
float RS_boxDistanceToCamera(Matrix34 matrix, const BoundingBox *box)
{
    float nearest = 1e37f;

    for (unsigned int i = 0; i < 13; i++) {
        const Vec3 *part = &box_points[i];
        Vec3 point;

        point.u.values[0] = box->minimum.u.values[0] * part->u.values[0] + box->maximum.u.values[0] * (1.0f - part->u.values[0]);
        point.u.values[1] = box->minimum.u.values[1] * part->u.values[1] + box->maximum.u.values[1] * (1.0f - part->u.values[1]);
        point.u.values[2] = box->minimum.u.values[2] * part->u.values[2] + box->maximum.u.values[2] * (1.0f - part->u.values[2]);
        PSMTXMultVec(&point, matrix, &point);

        float distance_squared = RS_getSquaredDistance(point, current_view->camera->draw_position);

        if (distance_squared < nearest)
            nearest = distance_squared;
    }
    return RS_estimateSqrt(nearest);
}
