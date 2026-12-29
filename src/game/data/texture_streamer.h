#ifndef TEXTURE_STREAMER_H
#define TEXTURE_STREAMER_H

// The two largest sizes of a texture are only in memory while the texture is needed: they are read from one large file in the background.

#include "models/model.h"
#include "shading/texture_priority.h"
#include "system/thread.h"
#include "movie/video.h"

enum {
    STREAM_TEXTURE_COUNT = 127,
    STREAM_SLOT_COUNT = 64, // as the number of a slot: none
    STREAM_BUFFER_SIZE = 0x200000
};

// The priority of a read: the higher one goes first.
enum { READ_PRIORITY_SMALL = 10, READ_PRIORITY_LARGE = 11 };

// One read, in one of the reader's lists.
enum { READ_JOB_FREE = 0, READ_JOB_WAITING = 1, READ_JOB_RUNNING = 2, READ_JOB_DONE = 3, READ_JOB_CANCELLED = 4, READ_JOB_FAILED = 5 };

struct ReadResult;
typedef void (*ReadCallback)(ReadResult *result);

struct ReadJob {
    ReadJob *next;
    ReadJob *previous;
    volatile int state; // READ_JOB_...; the callback of the disc changes it, too
    int handle;
    int priority;
    unsigned char *memory; // where to
    int file; // which of the reader's files
    unsigned int offset; // in the file
    unsigned int size;
    volatile unsigned int done; // bytes that have been read; likewise
    unsigned int part_size; // of the part that is read now
    ReadCallback callback;
    void *user;
    int start_time; // UNUSED: OSGetTick
};

// Puts a read at the start of a list.
inline void RS_addReadJob(ReadJob **list, ReadJob *job)
{
    job->next = *list;
    if (job->next)
        job->next->previous = job;
    job->previous = 0;
    *list = job;
}

// What is told about a read when it is over, and for each part of the one that runs.
struct ReadResult {
    int handle;
    unsigned char is_done;
    unsigned char has_failed;
    unsigned char unk_6[2];
    unsigned int done; // bytes
    unsigned int left;
    void *user;
    ReadCallback callback;
};

// Reads parts of files one after the other. A thread of its own waits for the parts.
struct DiscReader {
    Mutex *mutex; // for the lists
    Mutex *part_mutex;
    Thread *thread;
    MessageQueue *queue;
    int is_waiting; // the thread has nothing to do
    int is_paused;
    int is_held_up; // a part would have been read, but for is_paused
    ReadJob *jobs; // to be done, by priority
    ReadJob *finished_jobs;
    ReadJob *free_jobs;
    ReadJob *all_jobs;
    ReadResult *results;
    unsigned int job_count;
    unsigned int part_size; // the most that is read at a time
    int next_handle;
    void *files[1];
};

// What the pool's file has for one texture.
struct StreamFileEntry {
    int key;
    unsigned int offset; // the largest size of the texture; the smaller one comes after it
    unsigned int large_size; // packed
    unsigned int small_size;
};

// What the texture manager knows about a texture. Sizes are in bytes.
struct TextureStreamInfo {
    unsigned short width;
    unsigned short height;
    unsigned char levels; // how many of its largest sizes are in memory now
    unsigned char level_count; // how many are only in the file
    unsigned char unk_6[2];
    int key; // for StreamFileEntry
    unsigned int small_size; // of the second largest size, or of the only one that is in the file
    unsigned int large_size; // of the largest one if there are two
    unsigned int size; // of all
    const unsigned char *pixels; // of the sizes that are always in memory
};

// How a texture is packed, from the fourth byte of its data. In both forms a byte below 0x80 says how many bytes (less 1) follow as they are, and
// any other byte starts a copy of bytes that are there already: short: in two bytes, 3 to 18 from at most 2048 back; long: in three, 4 to 131
// from at most 65536 back.
enum { STREAM_FORM_UNKNOWN = 0, STREAM_FORM_SHORT = 1, STREAM_FORM_LONG = 2 };

// Unpacks one of the two reads.
struct StreamDecoder {
    const unsigned char *in;
    unsigned char *out;
    unsigned int in_left;
    unsigned int out_left;
    int form; // STREAM_FORM_...
    unsigned int out_total;
    unsigned int in_total;

    // More bytes have been read.
    void RS_addInput(unsigned int size) { in_left += size; }
};

// A texture in the pool. Levels: how many of its two largest sizes are there: 0 to 2.
struct StreamTexture {
    unsigned char levels;
    unsigned char wanted_levels;
    unsigned char unk_2;
    unsigned char unk_3; // 2 when nothing is loaded
    unsigned short priority; // 100 times that of TexturePriorities
    unsigned char unk_6[2];
    unsigned int slot; // STREAM_SLOT_COUNT: none
};

// A part of the buffer.
struct StreamSlot {
    unsigned char is_free;
    unsigned char is_unused; // this struct stands for nothing
    unsigned char time_left; // frames until it gets free; the graphics chip may still use it
    unsigned char unk_3;
    unsigned int offset;
    unsigned int size;
};

// The two reads for a texture: for its largest size and for the one after it.
enum { STREAM_LARGE = 0, STREAM_SMALL = 1, STREAM_PART_COUNT = 2 };

// How a texture is read. One read or two: see STREAM_LARGE.
struct StreamRead {
    unsigned char *pixels[STREAM_PART_COUNT];
    unsigned char *packed[STREAM_PART_COUNT]; // at the end of the place for the pixels
    unsigned int packed_sizes[STREAM_PART_COUNT];
    unsigned int sizes[STREAM_PART_COUNT];
    unsigned int offsets[STREAM_PART_COUNT]; // in the file
    int reads[STREAM_PART_COUNT]; // handles, or 0
    unsigned int done[STREAM_PART_COUNT]; // bytes that have been read and unpacked
    StreamDecoder decoders[STREAM_PART_COUNT];
};

// A place that there will be in the buffer when the slots with a time left are free. The first one after the last has size 0.
struct StreamPlace {
    unsigned int offset;
    unsigned int size;
    unsigned char time_left; // frames until all of it is free
    unsigned char unk_9[3];
};

enum { STREAM_IDLE = 0, STREAM_READING = 1, STREAM_CANCELLING = 2, STREAM_CANCELLED = 3, STREAM_DONE = 4 };

struct DMANtexStreamer {
    Mutex *mutex;
    int unk_4; // 1
    StreamFileEntry *entries;
    unsigned int entry_count;
    DiscFile *file; // only while the entries are read
    StreamTexture textures[STREAM_TEXTURE_COUNT]; // by number, from 1 on
    unsigned char order[STREAM_TEXTURE_COUNT]; // the textures that are wanted or there, the most important ones first; these count from 0
    unsigned char order_count;
    int state; // STREAM_...
    // The texture that is read now.
    unsigned char number;
    unsigned char levels;
    unsigned char unk_68e[2];
    unsigned int slot;
    StreamRead read;
    StreamSlot slots[STREAM_SLOT_COUNT];
    StreamPlace places[STREAM_SLOT_COUNT]; // see RS_texPoolFindComingPlaces
    unsigned char *buffer;
    unsigned int buffer_size;
    unsigned int full_buffer_size;
    int unk_d10;
    int is_paused;
    int is_stolen; // something else uses the buffer
    float idle_time; // since the last read was started
    float wake_time; // time, up to 0.5
};

// A model that was loaded, and the weight that its textures have in the streaming.
struct StreamWeight {
    char name[68]; // of the model; empty: not used
    MaterialList *materials; // of the model; 0 until RS_streamWeightsUpdate has looked for it
    float weight; // 1 if the registry has none for this model
};

enum { STREAM_WEIGHT_COUNT = 192 };

extern "C" {

extern StreamWeight stream_weights[STREAM_WEIGHT_COUNT];
extern int has_new_stream_weights; // whether models were added to these since RS_streamWeightsUpdate ran last
extern const char *disc_reader_files[1]; // the names of the reader's files
extern DiscReader disc_reader;
extern DMANtexStreamer texture_streamer;

// The texture manager
void RS_texMgrGetStreamInfo(TextureManager *manager, TextureStreamInfo *info, int number);
void RS_texMgrDropLoadedLevels(TextureManager *manager, unsigned char number); // goes back to the sizes that are always in memory
void RS_texMgrUseLoadedLevels(TextureManager *manager, unsigned char number, unsigned char *pixels, unsigned char levels); // uses these pixels from now on
unsigned int RS_texMgrGetDiscLevelCount(TextureManager *manager, unsigned char number); // TextureStreamInfo::level_count

void RS_texturePrioritiesSetModelWeight(TexturePriorities *priorities, const MaterialList *materials, float weight); // sets the weight of every texture that the materials use

// Reads a part of an open file and waits for it.
void RS_dataManReadOpenFile(void *memory, void *file, unsigned int offset, unsigned int size, int flags, void (*done)(void *user), void *user);
void RS_texPoolInitGlobal(); // gets the streaming ready
void RS_streamPrioritiesAdd(void (*changed)(int priority)); // sets what is called when the priority of the disc's reads changes
void RS_discReaderReadCallback(int result, int handle); // called when a part has been read
void RS_lockedCacheCopy(u8 *to, const u8 *from, unsigned int size); // copies through the locked cache

// The reader
void RS_discReaderInit(DiscReader *reader); // gets it ready and starts its thread
int RS_discReaderAdd(DiscReader *reader, void *memory, unsigned int offset, unsigned int size, int priority, ReadCallback callback, void *user); // returns a handle
int RS_discReaderCancel(DiscReader *reader, int handle); // cancels a read: 0: done; 1: it runs, and ends after this part; -1: there is no such read
int RS_discReaderGetResults(DiscReader *reader, ReadResult **results, int has_callbacks); // tells about the reads that are over; returns how many results there are
float RS_textureStreamingGetIdleTime(void); // how long ago the last read for a texture was started, in seconds
void RS_discReaderRun(DiscReader *reader); // the thread: reads what is in the list, forever
void RS_discReaderSetPaused(DiscReader *reader, int is_paused);
int RS_discReaderReadNextPart(DiscReader *reader, ReadJob *job); // reads the next part; returns 0 if there is none
void RS_discReaderThread(void *reader); // what the thread runs

// The streamer
void RS_texPoolInit(DMANtexStreamer *streamer);
int RS_texPoolFlush(DMANtexStreamer *streamer, unsigned char **buffer, unsigned int *size); // stealBuffer: something else may use the buffer
int RS_textureStreamingStealBuffer(unsigned char **buffer, unsigned int *size); // the same for texture_streamer; returns 0 if a texture is read now
void RS_texPoolAgeSlots(DMANtexStreamer *streamer); // once per frame
void RS_texPoolFreeSlot(DMANtexStreamer *streamer, unsigned int slot);
int RS_texPoolRequest(DMANtexStreamer *streamer, int number, int levels); // starts to read a texture; returns 0 if there is no place
void RS_texPoolReadCallback(ReadResult *result);
unsigned int RS_texPoolMakeRoom(DMANtexStreamer *streamer, int number, unsigned int size); // finds a place for a texture, or makes some for the next time
StreamPlace *RS_texPoolFindComingPlaces(DMANtexStreamer *streamer); // works out DMANtexStreamer::places and returns them
void RS_dataManWakeThread(); // called twice per second
unsigned int RS_texPoolTakeSlot(DMANtexStreamer *streamer, unsigned int size); // takes a place of this size
unsigned int RS_texPoolSplitSlot(DMANtexStreamer *streamer, unsigned int slot, unsigned int size, int keeps_end); // splits a slot, which keeps this size; returns the other one
void RS_texPoolFreeSlotLater(DMANtexStreamer *streamer, unsigned int slot, int time); // sets when it gets free
unsigned char *RS_texPoolGetSlotMemory(DMANtexStreamer *streamer, unsigned int slot); // its memory
int RS_texPoolChooseNext(DMANtexStreamer *streamer, unsigned char *number, unsigned char *levels); // what to read next; returns 0 if nothing
void RS_texPoolSetTextureLevels(DMANtexStreamer *streamer, unsigned char number, unsigned char levels, unsigned int slot); // changes how many sizes of a texture are used
void RS_texPoolUpdate(DMANtexStreamer *streamer); // once per frame
void RS_texPoolForgetTexture(DMANtexStreamer *streamer, int number); // forgets a texture
void RS_textureStreamingForget(int number); // the same for texture_streamer
void RS_streamDecoderInit(StreamDecoder *decoder, const unsigned char *in, unsigned char *out);
// Unpacks what has been read, at most out_max bytes. Returns 0 if the start of the data is not known.
int RS_texPoolLZDecode(StreamDecoder *decoder, unsigned int out_max);
// Copies up to 4096 bytes into the locked cache and sets staged_size to how many. Returns where they are.
const unsigned char *RS_texPoolStageInput(StreamDecoder *decoder, const unsigned char *in, unsigned int size, int *staged_size);
void RS_texPoolOnReadPriority(int priority); // called when another read starts
void RS_textureStreamingSetPaused(int is_paused); // stops all reading for the pool, or goes on
void RS_streamWeightsAddModel(const char *name); // a model was loaded: adds it to the weights
void RS_streamWeightsRemoveModel(const char *name); // a model is gone: takes it out again
void RS_streamWeightsUpdate(); // sets the weights of the textures of new models

}

// Changes how many of the two largest sizes of a texture are used. The pixels are in the slot already; the smaller sizes are copied behind them.
inline void RS_setStreamTexture(DMANtexStreamer *streamer, unsigned char number, unsigned char levels, unsigned int slot)
{
    StreamTexture *texture = &streamer->textures[number - 1];

    if (levels == 0) {
        if (texture->levels) {
            RS_texMgrDropLoadedLevels(texture_manager, number);
            RS_texPoolFreeSlotLater(streamer, texture->slot, 3);
            texture->levels = levels;
            texture->slot = STREAM_SLOT_COUNT;
        }
    } else {
        TextureStreamInfo info;
        RS_texMgrGetStreamInfo(texture_manager, &info, number);
        if (levels == 1 && texture->levels == 2) {
            // Only the largest size goes away.
            RS_texPoolFreeSlotLater(streamer, RS_texPoolSplitSlot(streamer, texture->slot, info.size - info.large_size, 1), 3);
            texture->levels = levels;
            RS_texMgrUseLoadedLevels(texture_manager, number, RS_texPoolGetSlotMemory(streamer, slot), levels);
        } else {
            unsigned int offset = info.small_size;
            if (levels == 2)
                offset += info.large_size;
            unsigned int size = info.size - info.small_size - info.large_size;
            RS_lockedCacheCopy(RS_texPoolGetSlotMemory(streamer, slot) + offset, info.pixels, size);
            RS_texMgrUseLoadedLevels(texture_manager, number, RS_texPoolGetSlotMemory(streamer, slot), levels);
            texture->levels = levels;
            texture->slot = slot;
        }
    }
}

// Cancels what is read now.
inline void RS_cancelStream(DMANtexStreamer *streamer)
{
    int is_cancelled = 1;

    if (streamer->read.reads[STREAM_LARGE] && RS_discReaderCancel(&disc_reader, streamer->read.reads[STREAM_LARGE]) > 0)
        is_cancelled = 0;
    else
        streamer->read.reads[STREAM_LARGE] = 0;
    if (streamer->read.reads[STREAM_SMALL] && RS_discReaderCancel(&disc_reader, streamer->read.reads[STREAM_SMALL]) > 0)
        is_cancelled = 0;
    else
        streamer->read.reads[STREAM_SMALL] = 0;
    if (is_cancelled) {
        streamer->state = STREAM_IDLE;
        RS_texPoolFreeSlot(streamer, streamer->slot);
    } else {
        streamer->state = STREAM_CANCELLING;
    }
}

// Starts to read the next part of a file. Returns 0 if there is nothing left to read. RS_discReaderReadNextPart does the same.
inline int RS_readNextPart(DiscReader *reader, ReadJob *job)
{
    if (job->state == READ_JOB_CANCELLED)
        return 0;
    if (job->done >= job->size)
        return 0;
    if (reader->is_paused) {
        reader->is_held_up = 1;
        return 1;
    }

    ReadRequest request;
    int handle;
    unsigned int size = job->size - job->done;
    if (size > reader->part_size)
        size = reader->part_size;
    RS_readRequestFromFile(&request, reader->files[job->file], job->offset + job->done, size, job->memory + job->done);
    RS_readRequestSetUser(&request, reader);
    RS_readRequestSetPriority(&request, 16);
    RS_gsysstreamStart(&handle, &request, RS_discReaderReadCallback, READ_DIRECT);
    job->part_size = size;
    return 1;
}

inline void RS_pauseStreamer(DMANtexStreamer *streamer, int is_paused)
{
    if (!is_paused) {
        streamer->is_paused = 0;
    } else {
        streamer->is_paused = 1;
        RS_gsysLockMutex(streamer->mutex);
        if (streamer->state == STREAM_READING)
            RS_cancelStream(streamer);
        RS_gsysUnlockMutex(streamer->mutex);
    }
}

// All of the buffer is one free part.
inline void RS_clearSlots(DMANtexStreamer *streamer)
{
    for (unsigned int i = 0; i < STREAM_SLOT_COUNT; i++)
        streamer->slots[i].is_unused = 1;
    streamer->slots[0].is_unused = 0;
    streamer->slots[0].is_free = 1;
    streamer->slots[0].offset = 0;
    streamer->slots[0].size = streamer->buffer_size;
}

#endif
