#include "cutscene/cutscene.h"
#include "data/registry.h"
#include "data/steal_buffer.h"
#include "data/texture_streamer.h"
#include "number_formats.h"
#include "globals.h"
#include "console.h"
#include "models/model.h"

enum {
    STAGE_SIZE = 4096 // of the locked cache
};

// Gets the streaming of textures ready: its buffer and the list of what the file has.
void RS_texPoolInit(DMANtexStreamer *streamer)
{
    streamer->unk_4 = 1;
    RS_memClear(streamer->textures, sizeof(streamer->textures));
    for (int i = 0; i < STREAM_TEXTURE_COUNT; i++) {
        streamer->textures[i].unk_3 = 2;
        streamer->textures[i].slot = STREAM_SLOT_COUNT;
    }
    streamer->state = STREAM_IDLE;
    streamer->buffer_size = STREAM_BUFFER_SIZE;
    streamer->full_buffer_size = STREAM_BUFFER_SIZE;
    streamer->buffer = (unsigned char *)RS_memAlloc(STREAM_BUFFER_SIZE, 6);
    streamer->is_stolen = 0;
    streamer->is_paused = 0;
    RS_clearSlots(streamer);
    streamer->mutex = RS_gsysCreateMutex(0);
    streamer->unk_d10 = 0;
    RS_streamPrioritiesAdd(RS_texPoolOnReadPriority);
    RS_memClear(&streamer->read, sizeof(StreamRead));

    streamer->entry_count = 0;
    streamer->entries = 0;
    streamer->file = RS_gsysFOpen("Rogue3/gTexPool.cData", "rb");
    RS_dataManReadOpenFile(&streamer->entry_count, streamer->file, 4, 4, 0, 0, 0);
    streamer->entries = new StreamFileEntry[streamer->entry_count];
    RS_dataManReadOpenFile(streamer->entries, streamer->file, 8, streamer->entry_count * sizeof(StreamFileEntry), 0, 0, 0);
    RS_gsysFClose(streamer->file);
    streamer->file = 0;
    streamer->idle_time = 0.0f;
    streamer->wake_time = 0.0f;
}

// Updates the streaming of textures: works out what is wanted and starts the next read.
void RS_texPoolUpdate(DMANtexStreamer *streamer)
{
    const unsigned char *order = texture_priorities->order;
    const float *priorities = texture_priorities->priorities;
    unsigned int count = texture_priorities->order_count;
    float seconds = frame_seconds;
    unsigned char number;
    unsigned char levels;
    unsigned int i;
    StreamTexture *texture;

    RS_texPoolAgeSlots(streamer);
    streamer->wake_time += seconds;
    if (streamer->wake_time >= 0.5f) {
        streamer->wake_time = 0.0f;
        RS_dataManWakeThread();
    }

    RS_gsysLockMutex(streamer->mutex);
    // BUG: this fills the entries 1 to STREAM_TEXTURE_COUNT, one too far: entry 0 is left out.
    for (i = STREAM_TEXTURE_COUNT, texture = streamer->textures; i > 0; i--, texture++) {
        texture->priority = 0;
        streamer->order[i] = i;
    }
    for (i = 0; i < count; i++) {
        unsigned int index = order[i];
        float priority = priorities[index];
        texture = &streamer->textures[index];
        texture->priority = (unsigned short)(priority * 100.0f);
        levels = texture->levels;
        if (texture->levels && priority < 0.9f)
            levels = 0;
        else if (texture->levels > 1 && priority < 1.9f)
            levels = 1;
        if (texture->levels == 0 && priority >= 1.0f)
            levels = 1;
        if (texture->levels <= 1 && priority >= 2.0f)
            levels = 2;
        if (levels > 1 && levels > RS_texMgrGetDiscLevelCount(texture_manager, index + 1))
            levels--;
        texture->wanted_levels = levels;
        streamer->order[i] = index;
    }
    texture = streamer->textures;
    for (unsigned int j = 0; j < STREAM_TEXTURE_COUNT; j++, texture++) {
        if (texture->priority == 0 && texture->levels)
            streamer->order[i++] = j;
    }
    streamer->order_count = i;

    if (streamer->state == STREAM_DONE) {
        if (streamer->number == 0) {
            streamer->state = STREAM_CANCELLED;
        } else {
            texture = &streamer->textures[streamer->number - 1];
            if (texture->slot < STREAM_SLOT_COUNT)
                RS_texPoolFreeSlotLater(streamer, texture->slot, 4);
            RS_texPoolSetTextureLevels(streamer, streamer->number, streamer->levels, streamer->slot);
            streamer->state = STREAM_IDLE;
        }
    }
    if (streamer->state == STREAM_CANCELLED) {
        RS_texPoolFreeSlot(streamer, streamer->slot);
        streamer->state = STREAM_IDLE;
    }
    if (streamer->state == STREAM_IDLE && !streamer->is_paused) {
        if (RS_texPoolChooseNext(streamer, &number, &levels) && RS_texPoolRequest(streamer, number, levels))
            streamer->idle_time = 0.0f;
        else
            streamer->idle_time += seconds;
    } else {
        streamer->idle_time += seconds;
    }
    RS_gsysUnlockMutex(streamer->mutex);
}

// Starts to read the two largest sizes of a texture, or only the smaller one of them. Returns 0 if there is no place for it.
int RS_texPoolRequest(DMANtexStreamer *streamer, int number, int levels)
{
    TextureStreamInfo info;
    unsigned int i;
    unsigned int size;
    const StreamFileEntry *entry;

    if (streamer->buffer_size && !streamer->is_paused) {
        RS_texMgrGetStreamInfo(texture_manager, &info, number);
        for (i = 0, entry = streamer->entries; i < streamer->entry_count; i++, entry++) {
            if (info.key == entry->key)
                break;
        }
        if (i < streamer->entry_count) {
            streamer->read.offsets[STREAM_LARGE] = entry->offset;
            streamer->read.offsets[STREAM_SMALL] = entry->offset + ((entry->large_size + 31) & ~31);
            streamer->read.packed_sizes[STREAM_LARGE] = entry->large_size;
            streamer->read.packed_sizes[STREAM_SMALL] = entry->small_size;
            streamer->read.sizes[STREAM_LARGE] = info.large_size;
            streamer->read.sizes[STREAM_SMALL] = info.small_size;
            streamer->read.pixels[STREAM_SMALL] = 0;
            streamer->read.pixels[STREAM_LARGE] = 0;
            streamer->read.packed[STREAM_SMALL] = 0;
            streamer->read.packed[STREAM_LARGE] = 0;
            streamer->read.reads[STREAM_SMALL] = 0;
            streamer->read.reads[STREAM_LARGE] = 0;
            streamer->read.done[STREAM_SMALL] = 0;
            streamer->read.done[STREAM_LARGE] = 0;

            if (levels == 1)
                size = info.size - info.large_size;
            else if (levels == 2)
                size = info.size;
            else
                return 0;
            unsigned int slot = RS_texPoolMakeRoom(streamer, number, size);
            if (slot < STREAM_SLOT_COUNT) {
                streamer->state = STREAM_READING;
                streamer->number = number;
                streamer->levels = levels;
                streamer->slot = slot;

                if (levels == 1) {
                    streamer->read.pixels[STREAM_SMALL] = RS_texPoolGetSlotMemory(streamer, slot);
                    streamer->read.packed[STREAM_SMALL] =
                        streamer->read.pixels[STREAM_SMALL] + (streamer->read.sizes[STREAM_SMALL] - streamer->read.packed_sizes[STREAM_SMALL]);
                } else if (levels == 2) {
                    streamer->read.pixels[STREAM_LARGE] = RS_texPoolGetSlotMemory(streamer, slot);
                    streamer->read.packed[STREAM_LARGE] =
                        streamer->read.pixels[STREAM_LARGE] + (streamer->read.sizes[STREAM_LARGE] - streamer->read.packed_sizes[STREAM_LARGE]);
                    streamer->read.pixels[STREAM_SMALL] = streamer->read.pixels[STREAM_LARGE] + streamer->read.sizes[STREAM_LARGE];
                    streamer->read.packed[STREAM_SMALL] =
                        streamer->read.pixels[STREAM_SMALL] + (streamer->read.sizes[STREAM_SMALL] - streamer->read.packed_sizes[STREAM_SMALL]);
                } else {
                    return 0;
                }

                if (streamer->read.packed[STREAM_LARGE]) {
                    StreamDecoder *decoder = &streamer->read.decoders[STREAM_LARGE];
                    RS_streamDecoderInit(decoder, streamer->read.packed[STREAM_LARGE], streamer->read.pixels[STREAM_LARGE]);
                    decoder->out_left += streamer->read.sizes[STREAM_LARGE];
                    streamer->read.reads[STREAM_LARGE] = RS_discReaderAdd(&disc_reader, streamer->read.packed[STREAM_LARGE],
                        streamer->read.offsets[STREAM_LARGE], streamer->read.packed_sizes[STREAM_LARGE], READ_PRIORITY_LARGE, RS_texPoolReadCallback, streamer);
                }
                if (streamer->read.packed[STREAM_SMALL]) {
                    StreamDecoder *decoder = &streamer->read.decoders[STREAM_SMALL];
                    RS_streamDecoderInit(decoder, streamer->read.packed[STREAM_SMALL], streamer->read.pixels[STREAM_SMALL]);
                    decoder->out_left += streamer->read.sizes[STREAM_SMALL];
                    streamer->read.reads[STREAM_SMALL] = RS_discReaderAdd(&disc_reader, streamer->read.packed[STREAM_SMALL],
                        streamer->read.offsets[STREAM_SMALL], streamer->read.packed_sizes[STREAM_SMALL], READ_PRIORITY_SMALL, RS_texPoolReadCallback, streamer);
                }
                return 1;
            }
        }
    }
    return 0;
}

// Finds a place in the texture buffer. If there is none, takes the memory of something that matters less, so that there is one in a few
// frames: of a texture that is no longer wanted, then the largest size of the least important texture, then all of that texture.
// Returns STREAM_SLOT_COUNT if there is none now.
unsigned int RS_texPoolMakeRoom(DMANtexStreamer *streamer, int number, unsigned int size)
{
    StreamTexture *texture = &streamer->textures[number - 1];
    unsigned int slot = RS_texPoolTakeSlot(streamer, size);
    if (slot < STREAM_SLOT_COUNT)
        return slot;

    // Nothing has to be done if there will be a place soon.
    const StreamPlace *places = RS_texPoolFindComingPlaces(streamer);
    for (int j = 0; places[j].size; j++) {
        if (places[j].size >= size)
            return STREAM_SLOT_COUNT;
    }

    int i;
    const StreamTexture *other;
    for (i = streamer->order_count - 1; i >= 0; i--) {
        other = &streamer->textures[streamer->order[i]];
        if (other->priority)
            break;
        if (streamer->order[i] + 1 != number && other->levels) {
            RS_setStreamTexture(streamer, streamer->order[i] + 1, 0, STREAM_SLOT_COUNT);
            return STREAM_SLOT_COUNT;
        }
    }
    if (texture->levels == 0) {
        for (i = streamer->order_count - 1; i >= 0; i--) {
            other = &streamer->textures[streamer->order[i]];
            if (other->levels > 1) {
                RS_setStreamTexture(streamer, streamer->order[i] + 1, 1, other->slot);
                return STREAM_SLOT_COUNT;
            }
        }
        for (i = streamer->order_count - 1; i >= 0; i--) {
            other = &streamer->textures[streamer->order[i]];
            if (other->priority >= texture->priority)
                break;
            if (streamer->order[i] + 1 != number && other->levels) {
                RS_setStreamTexture(streamer, streamer->order[i] + 1, 0, STREAM_SLOT_COUNT);
                return STREAM_SLOT_COUNT;
            }
        }
    }
    return STREAM_SLOT_COUNT;
}

// Forgets a texture, for when it is deleted. If it is read now, that is cancelled.
void RS_texPoolForgetTexture(DMANtexStreamer *streamer, int number)
{
    RS_gsysLockMutex(streamer->mutex);
    if (streamer->state == STREAM_READING && streamer->number == number)
        RS_cancelStream(streamer);
    if (streamer->state == STREAM_DONE && streamer->number == number)
        streamer->number = 0;

    int index = number - 1;
    if (streamer->textures[index].levels) {
        RS_texPoolFreeSlot(streamer, streamer->textures[index].slot);
        streamer->textures[index].levels = 0;
        streamer->textures[index].priority = 0;
        streamer->textures[index].slot = STREAM_SLOT_COUNT;
    }
    streamer->textures[index].unk_2 = 0;
    streamer->textures[index].unk_3 = 2;
    RS_gsysUnlockMutex(streamer->mutex);
}

// Takes a part of the texture buffer with this size, from the free one that fits best. Returns STREAM_SLOT_COUNT if there is none.
unsigned int RS_texPoolTakeSlot(DMANtexStreamer *streamer, unsigned int size)
{
    unsigned int slot;

    for (slot = 0; slot < STREAM_SLOT_COUNT; slot++) {
        if (streamer->slots[slot].is_unused)
            break;
    }
    if (slot >= STREAM_SLOT_COUNT)
        return STREAM_SLOT_COUNT;

    unsigned int best = STREAM_SLOT_COUNT;
    for (unsigned int i = 0; i < STREAM_SLOT_COUNT; i++) {
        if (streamer->slots[i].is_unused || !streamer->slots[i].is_free)
            continue;
        if (streamer->slots[i].size >= size
            && (best == STREAM_SLOT_COUNT || streamer->slots[i].size - size < streamer->slots[best].size - size))
            best = i;
    }
    if (best == STREAM_SLOT_COUNT)
        return STREAM_SLOT_COUNT;

    streamer->slots[slot].is_unused = 0;
    streamer->slots[slot].is_free = 0;
    streamer->slots[slot].time_left = 0;
    streamer->slots[slot].offset = streamer->slots[best].offset;
    streamer->slots[slot].size = size;
    streamer->slots[best].offset += size;
    streamer->slots[best].size -= size;
    if (streamer->slots[best].size == 0)
        streamer->slots[best].is_unused = 1;
    return slot;
}

// Frees a part of the texture buffer and joins it with free ones next to it.
void RS_texPoolFreeSlot(DMANtexStreamer *streamer, unsigned int slot)
{
    streamer->slots[slot].is_free = 1;
    for (unsigned int i = 0; i < STREAM_SLOT_COUNT; i++) {
        if (streamer->slots[i].is_unused || !streamer->slots[i].is_free)
            continue;
        for (unsigned int j = 0; j < STREAM_SLOT_COUNT; j++) {
            if (i == j || streamer->slots[j].is_unused || !streamer->slots[j].is_free)
                continue;
            if (streamer->slots[i].offset + streamer->slots[i].size == streamer->slots[j].offset) {
                streamer->slots[i].size += streamer->slots[j].size;
                streamer->slots[j].is_unused = 1;
            } else if (streamer->slots[i].offset == streamer->slots[j].offset + streamer->slots[j].size) {
                streamer->slots[i].offset = streamer->slots[j].offset;
                streamer->slots[i].size += streamer->slots[j].size;
                streamer->slots[j].is_unused = 1;
            }
        }
    }
}

// Works out which places there will be in the texture buffer as soon as the parts that nothing uses any more are free.
StreamPlace *RS_texPoolFindComingPlaces(DMANtexStreamer *streamer)
{
    unsigned int slots[STREAM_SLOT_COUNT];
    unsigned int count = 0;
    unsigned int i;
    unsigned int j; // later on the number of the place

    for (i = 0; i < STREAM_SLOT_COUNT; i++) {
        if (!streamer->slots[i].is_unused && (streamer->slots[i].is_free || streamer->slots[i].time_left))
            slots[count++] = i;
    }
    // BUG: this sorts them from the end of the buffer to its start, so that the loop below never finds two parts next to each other.
    for (i = 0; i < count; i++) {
        for (j = 0; j < i; j++) {
            if (streamer->slots[slots[j]].offset < streamer->slots[slots[i]].offset) {
                unsigned int slot = slots[i];
                slots[i] = slots[j];
                slots[j] = slot;
            }
        }
    }

    j = 0;
    i = 0;
    while (i < count) {
        unsigned int next;
        streamer->places[j].offset = streamer->slots[slots[i]].offset;
        streamer->places[j].size = streamer->slots[slots[i]].size;
        streamer->places[j].time_left = streamer->slots[slots[i]].time_left;
        for (next = i + 1; next < count; next++) {
            if (streamer->slots[slots[next]].offset != streamer->places[j].offset + streamer->places[j].size)
                break;
            streamer->places[j].size += streamer->slots[slots[next]].size;
            if (streamer->slots[slots[next]].time_left > streamer->places[j].time_left)
                streamer->places[j].time_left = streamer->slots[slots[next]].time_left;
        }
        j++;
        i = next;
    }
    streamer->places[j].offset = 0;
    streamer->places[j].size = 0;
    return streamer->places;
}

// Called while a texture is read, and at the end: unpacks what is there of one of its two sizes. When both are done, the texture is ready
// (STREAM_DONE), or gone if it was cancelled in the meantime.
void RS_texPoolReadCallback(ReadResult *result)
{
    DMANtexStreamer *streamer = (DMANtexStreamer *)result->user;
    unsigned int part;

    RS_gsysLockMutex(streamer->mutex);
    for (part = 0; part < STREAM_PART_COUNT; part++) {
        if (result->handle == streamer->read.reads[part])
            break;
    }
    if (part >= STREAM_PART_COUNT) {
        RS_gsysUnlockMutex(streamer->mutex);
        return;
    }

    switch (streamer->state) {
    case STREAM_READING:
        if (result->done > streamer->read.done[part]) {
            // Data of the same size as the pixels isn't packed: it is in its place already.
            if (streamer->read.packed_sizes[part] != streamer->read.sizes[part]) {
                streamer->read.decoders[part].RS_addInput(result->done - streamer->read.done[part]);
                RS_texPoolLZDecode(&streamer->read.decoders[part], 100000000);
            }
            streamer->read.done[part] = result->done;
        }
        if (result->is_done) {
            streamer->read.reads[part] = 0;
            DCStoreRange(streamer->read.pixels[part], streamer->read.sizes[part]);
        }
        if (!streamer->read.reads[STREAM_LARGE] && !streamer->read.reads[STREAM_SMALL])
            streamer->state = STREAM_DONE;
        break;
    case STREAM_CANCELLING:
        if (result->is_done || result->has_failed)
            streamer->read.reads[part] = 0;
        if (!streamer->read.reads[STREAM_LARGE] && !streamer->read.reads[STREAM_SMALL])
            streamer->state = STREAM_CANCELLED;
        break;
    }
    RS_gsysUnlockMutex(streamer->mutex);
}

// Sets the weights of the textures of models that were loaded since the last call. The registry has them, each under the name of its model.
void RS_streamWeightsUpdate()
{
    if (has_new_stream_weights) {
        for (int i = 0; i < STREAM_WEIGHT_COUNT; i++) {
            if (stream_weights[i].name[0] && !stream_weights[i].materials) {
                stream_weights[i].materials = RS_modelGetMaterials(stream_weights[i].name);
                if (stream_weights[i].materials) {
                    char key[256];
                    RS_gsysStrcpy(key, "OpkgTweaks/");
                    RS_gsysStrcat(key, stream_weights[i].name);
                    RegistryKey *node = RS_regFind(level_registry, key);
                    if (node && RS_regGetFloat(node, "Texture Weight", &stream_weights[i].weight))
                        RS_texturePrioritiesSetModelWeight(texture_priorities, stream_weights[i].materials, stream_weights[i].weight);
                }
            }
        }
        has_new_stream_weights = 0;
    }
}

// Gets the reader ready and starts its thread.
void RS_discReaderInit(DiscReader *reader)
{
    reader->job_count = 32;
    reader->part_size = 32768;
    reader->next_handle = 1;
    reader->free_jobs = 0;
    reader->finished_jobs = 0;
    reader->jobs = 0;
    reader->all_jobs = new ReadJob[reader->job_count];
    reader->results = new ReadResult[reader->job_count];
    for (unsigned int i = 0; i < reader->job_count; i++) {
        reader->all_jobs[i].state = READ_JOB_FREE;
        if ((reader->all_jobs[i].next = reader->free_jobs) != 0)
            reader->free_jobs->previous = &reader->all_jobs[i];
        reader->all_jobs[i].previous = 0;
        reader->free_jobs = &reader->all_jobs[i];
    }
    reader->is_waiting = 0;
    reader->is_held_up = 0;
    reader->is_paused = 0;
    reader->mutex = RS_gsysCreateMutex(0);
    reader->part_mutex = RS_gsysCreateMutex(1);
    reader->queue = RS_gsysCreateMsgQueue(1);
    reader->thread = RS_gsysCreateThread(2, 16384, 12, RS_discReaderThread);
    RS_gsysStartThread(reader->thread, reader);
}

// Cancels a read. Returns 0 if it was still waiting, 1 if it runs or is over, and -1 if there is no such read.
int RS_discReaderCancel(DiscReader *reader, int handle)
{
    RS_gsysLockMutex(reader->mutex);
    for (unsigned int i = 0; i < 2; i++) {
        ReadJob *job = i == 0 ? reader->jobs : reader->finished_jobs;
        for (; job; job = job->next) {
            if (job->handle == handle) {
                if (job->state == READ_JOB_WAITING) {
                    if (!job->previous) {
                        if (i == 0)
                            reader->jobs = job->next;
                        else
                            reader->finished_jobs = job->next;
                    } else {
                        job->previous->next = job->next;
                    }
                    if (job->next)
                        job->next->previous = job->previous;
                    RS_addReadJob(&reader->free_jobs, job);
                    RS_gsysUnlockMutex(reader->mutex);
                    return 0;
                }
                if (job->state == READ_JOB_RUNNING)
                    job->state = READ_JOB_CANCELLED;
                RS_gsysUnlockMutex(reader->mutex);
                return 1;
            }
        }
    }
    RS_gsysUnlockMutex(reader->mutex);
    return -1;
}

// Tells about the reads that are over and the one that runs. has_callbacks: also calls the callbacks, and the reads that are over are forgotten.
// Returns how many results there are.
int RS_discReaderGetResults(DiscReader *reader, ReadResult **results, int has_callbacks)
{
    unsigned int count = 0;
    ReadJob *job;

    RS_gsysLockMutex(reader->mutex);
    for (job = reader->finished_jobs; job; job = job->next) {
        reader->results[count].handle = job->handle;
        reader->results[count].is_done = job->state == READ_JOB_DONE;
        reader->results[count].has_failed = job->state == READ_JOB_FAILED;
        reader->results[count].done = job->done;
        reader->results[count].left = job->size - job->done;
        reader->results[count].user = job->user;
        reader->results[count].callback = job->callback;
        count++;
    }
    if (reader->jobs && reader->jobs->state == READ_JOB_RUNNING) {
        reader->results[count].handle = reader->jobs->handle;
        reader->results[count].is_done = reader->jobs->state == READ_JOB_DONE;
        reader->results[count].has_failed = reader->jobs->state == READ_JOB_FAILED;
        reader->results[count].done = reader->jobs->done;
        reader->results[count].left = reader->jobs->size - reader->jobs->done;
        reader->results[count].user = reader->jobs->user;
        reader->results[count].callback = reader->jobs->callback;
        count++;
    }
    if (has_callbacks) {
        while ((job = reader->finished_jobs) != 0) {
            reader->finished_jobs = job->next;
            if (reader->finished_jobs)
                reader->finished_jobs->previous = 0;
            RS_addReadJob(&reader->free_jobs, job);
            job->state = READ_JOB_FREE;
        }
    }
    RS_gsysUnlockMutex(reader->mutex);

    if (has_callbacks) {
        for (unsigned int i = 0; i < count; i++) {
            if (reader->results[i].callback)
                reader->results[i].callback(&reader->results[i]);
        }
    }
    *results = reader->results;
    return count;
}

// The reader's thread: opens the files, then goes through the list of reads, forever. It waits until all parts of a read are over: the callback of
// the disc (RS_discReaderReadCallback) starts the later parts and unlocks part_mutex after the last one.
void RS_discReaderRun(DiscReader *reader)
{
    for (unsigned int i = 0; i < 1; i++)
        reader->files[i] = RS_gsysFOpen(disc_reader_files[i], "rb");

    for (;;) {
        RS_gsysLockMutex(reader->mutex);
        if (!reader->jobs) {
            reader->is_waiting = 1;
            RS_gsysUnlockMutex(reader->mutex);
            RS_gsysReceiveMsgCurrentThread();
            continue;
        }

        reader->jobs->state = READ_JOB_RUNNING;
        reader->jobs->start_time = OSGetTick();
        if (RS_discReaderReadNextPart(reader, reader->jobs)) {
            RS_gsysUnlockMutex(reader->mutex);
            RS_gsysLockMutex(reader->part_mutex);
        } else {
            RS_gsysUnlockMutex(reader->mutex);
        }

        RS_gsysLockMutex(reader->mutex);
        if (reader->jobs->state == READ_JOB_CANCELLED)
            reader->jobs->state = READ_JOB_FAILED;
        else if (reader->jobs->done >= reader->jobs->size)
            reader->jobs->state = READ_JOB_DONE;

        // It moves to the finished ones.
        ReadJob *next = reader->jobs->next;
        if (next)
            next->previous = 0;
        if ((reader->jobs->next = reader->finished_jobs) != 0)
            reader->jobs->next->previous = reader->jobs;
        reader->finished_jobs = reader->jobs;
        reader->jobs = next;
        RS_gsysUnlockMutex(reader->mutex);
    }
}

// Called when the disc has read a part of a file: starts the next part, or lets the reader's thread go on if that was the last one.
void RS_discReaderReadCallback(int result, int handle)
{
    ReadState state;

    RS_gsysstreamGetState(handle, &state);
    DiscReader *reader = (DiscReader *)state.user;
    if (result == READ_EVENT_DONE) {
        DCStoreRange(state.memory, reader->jobs->part_size);
        RS_gsysLockMutex(reader->mutex);
        reader->jobs->done += reader->jobs->part_size;
        reader->jobs->part_size = 0;
        if (!RS_readNextPart(reader, reader->jobs)) {
            RS_gsysUnlockMutex(reader->mutex);
            RS_gsysUnlockMutex(reader->part_mutex);
        } else {
            RS_gsysUnlockMutex(reader->mutex);
        }
    }
}

// Unpacks what has been read of a texture, at most out_max bytes at a time, and stops where the next piece isn't complete yet. The packed data goes
// through the locked cache, 4096 bytes at a time. Returns 0 if there is not even enough to see how it is packed.
int RS_texPoolLZDecode(StreamDecoder *decoder, unsigned int out_max)
{
    int staged_left;
    int is_incomplete;
    int used;
    int distance;
    const unsigned char *from;

    if (decoder->form == STREAM_FORM_UNKNOWN) {
        if (decoder->in_left < 4)
            return 0;
        if (decoder->in[3] == 0)
            decoder->form = STREAM_FORM_SHORT;
        else if (decoder->in[3] == 1)
            decoder->form = STREAM_FORM_LONG;
        else
            return 0;
        decoder->in += 4;
        decoder->in_left -= 4;
    }

    do {
        const unsigned char *in = decoder->in;
        unsigned char *out = decoder->out;
        int out_left = decoder->out_left;
        staged_left = decoder->in_left;
        if (out_left > out_max)
            out_left = out_max;
        int out_size = out_left;

        in = RS_texPoolStageInput(decoder, in, staged_left, &staged_left);
        int staged_size = staged_left;
        is_incomplete = 0;
        if (decoder->form == STREAM_FORM_SHORT) {
            while (staged_left > 0 && out_left > 0) {
                int length = in[0];
                if (!(length & 0x80)) {
                    if (length + 2 > staged_left) {
                        is_incomplete = 1;
                        break;
                    }
                    if (length + 1 > out_left)
                        break;
                    staged_left -= length + 2;
                    out_left -= length + 1;
                    in++;
                    for (; length >= 0; length--)
                        *out++ = *in++;
                } else {
                    if (staged_left < 2) {
                        is_incomplete = 1;
                        break;
                    }
                    distance = (length & 7) << 8;
                    distance |= in[1];
                    length = (length >> 3 & 15) + 2;
                    if (length + 1 > out_left)
                        break;
                    staged_left -= 2;
                    out_left -= length + 1;
                    from = out - distance - 1;
                    in += 2;
                    for (; length >= 0; length--)
                        *out++ = *from++;
                }
            }
        } else if (decoder->form == STREAM_FORM_LONG) {
            while (staged_left > 0 && out_left > 0) {
                int length = in[0];
                if (!(length & 0x80)) {
                    if (length + 2 > staged_left) {
                        is_incomplete = 1;
                        break;
                    }
                    if (length + 1 > out_left)
                        break;
                    staged_left -= length + 2;
                    out_left -= length + 1;
                    in++;
                    for (; length >= 0; length--)
                        *out++ = *in++;
                } else {
                    if (staged_left < 3) {
                        is_incomplete = 1;
                        break;
                    }
                    distance = in[1];
                    distance = distance << 8 | in[2];
                    length = (length & 127) + 3;
                    if (length + 1 > out_left)
                        break;
                    staged_left -= 3;
                    out_left -= length + 1;
                    from = out - distance - 1;
                    in += 3;
                    for (; length >= 0; length--)
                        *out++ = *from++;
                }
            }
        }

        decoder->in += staged_size - staged_left;
        used = staged_size - staged_left;
        decoder->out = out;
        decoder->in_total += used;
        decoder->out_total += out_size - out_left;
        decoder->in_left -= used;
        decoder->out_left -= out_size - out_left;
    } while ((staged_left == 0 || is_incomplete) && decoder->in_left != 0 && used > 0);
    return 1;
}

// Changes how many of the two largest sizes of a texture are used. The pixels are in the slot already; the smaller sizes are copied behind them.
void RS_texPoolSetTextureLevels(DMANtexStreamer *streamer, unsigned char number, unsigned char levels, unsigned int slot)
{
    RS_setStreamTexture(streamer, number, levels, slot);
}

// Chooses which texture is read next, and up to which size. First come those of which nothing is there, then those without the largest size.
int RS_texPoolChooseNext(DMANtexStreamer *streamer, unsigned char *number, unsigned char *levels)
{
    int i;
    int without_any = -1;
    int without_large = -1;

    for (i = streamer->order_count - 1; i >= 0; i--) {
        const StreamTexture *texture = &streamer->textures[streamer->order[i]];
        if (texture->wanted_levels > texture->levels) {
            if (texture->levels == 0)
                without_any = i;
            if (texture->levels == 1)
                without_large = i;
        }
    }

    i = without_any;
    if (i < 0) {
        i = without_large;
        if (i < 0)
            return 0;
    }
    int index = streamer->order[i];
    const StreamTexture *texture = &streamer->textures[index];
    *number = index + 1;
    *levels = texture->levels + 1;
    return 1;
}

// Splits a part of the texture buffer: it keeps this size, at its end or at its start. Returns the slot for the rest.
unsigned int RS_texPoolSplitSlot(DMANtexStreamer *streamer, unsigned int slot, unsigned int size, int keeps_end)
{
    unsigned int rest;

    for (rest = 0; rest < STREAM_SLOT_COUNT; rest++) {
        if (streamer->slots[rest].is_unused)
            break;
    }
    if (rest >= STREAM_SLOT_COUNT)
        return STREAM_SLOT_COUNT;

    streamer->slots[rest].is_unused = 0;
    streamer->slots[rest].is_free = 0;
    streamer->slots[rest].time_left = 0;
    streamer->slots[rest].size = streamer->slots[slot].size - size;
    if (keeps_end) {
        streamer->slots[rest].offset = streamer->slots[slot].offset;
        streamer->slots[slot].offset += streamer->slots[slot].size - size;
    } else {
        streamer->slots[rest].offset = streamer->slots[slot].offset + size;
    }
    streamer->slots[slot].size = size;
    return rest;
}

// Sets after how many frames a part of the texture buffer gets free.
void RS_texPoolFreeSlotLater(DMANtexStreamer *streamer, unsigned int slot, int time)
{
    streamer->slots[slot].time_left = time;
}

// Returns the memory of a part of the texture buffer.
unsigned char *RS_texPoolGetSlotMemory(DMANtexStreamer *streamer, unsigned int slot)
{
    return streamer->buffer + streamer->slots[slot].offset;
}

// Counts down the time of the parts of the texture buffer that nothing uses any more, and frees them.
void RS_texPoolAgeSlots(DMANtexStreamer *streamer)
{
    unsigned int i;

    // A free part may be joined with others: then all of them are looked at again.
    do {
        for (i = 0; i < STREAM_SLOT_COUNT; i++) {
            if (streamer->slots[i].is_unused)
                continue;
            if (!streamer->slots[i].is_free && streamer->slots[i].time_left && --streamer->slots[i].time_left == 0) {
                RS_texPoolFreeSlot(streamer, i);
                break;
            }
        }
    } while (i < STREAM_SLOT_COUNT);
}

// Lets the reads for the textures wait while something more important is read.
void RS_texPoolOnReadPriority(int priority)
{
    if (priority > 15)
        RS_discReaderSetPaused(&disc_reader, 1);
    else
        RS_discReaderSetPaused(&disc_reader, 0);
}

// Gets the streaming of textures and the reader for it ready. It starts paused.
void RS_texPoolInitGlobal()
{
    RS_texPoolInit(&texture_streamer);
    RS_discReaderInit(&disc_reader);
    RS_textureStreamingSetPaused(1);
    RS_memClear(stream_weights, sizeof(stream_weights));
    has_new_stream_weights = 0;
}

extern "C" {

// Updates the streaming of textures, once per frame.
void RS_textureStreamingUpdate()
{
    ReadResult *results;

    RS_discReaderGetResults(&disc_reader, &results, 1);
    RS_texPoolUpdate(&texture_streamer);
    RS_streamWeightsUpdate();
}

// Makes a new buffer for textures, of another size or none.
void RS_texPoolSetBufferSize(unsigned int size)
{
    DMANtexStreamer *streamer = &texture_streamer;
    unsigned char *old_buffer;
    unsigned int old_size;

    streamer->idle_time = 0.0f;
    if (RS_texPoolFlush(streamer, &old_buffer, &old_size)) {
        RS_memFree(streamer->buffer);
        streamer->buffer = 0;
        streamer->buffer_size = size;
        streamer->full_buffer_size = size;
        if (size)
            streamer->buffer = (unsigned char *)RS_memAlloc(size, 6);
        RS_clearSlots(streamer);
        streamer->is_stolen = 0;
    }
}

// DMANtexStreamer::stealBuffer: gives the buffer for textures to something else.
int RS_texPoolFlush(DMANtexStreamer *streamer, unsigned char **buffer, unsigned int *size)
{
    return RS_stealBuffer(streamer, buffer, size);
}

// Stops the streaming of textures, or goes on with it. What is read now is cancelled.
void RS_textureStreamingSetPaused(int is_paused)
{
    RS_pauseStreamer(&texture_streamer, is_paused);
}

// Whether a texture is read now.
int RS_textureStreamingIsReading()
{
    int is_busy = 1;

    RS_gsysLockMutex(texture_streamer.mutex);
    if (texture_streamer.state == STREAM_IDLE)
        is_busy = 0;
    RS_gsysUnlockMutex(texture_streamer.mutex);
    return is_busy;
}

// The streaming of textures forgets a texture.
void RS_textureStreamingForget(int number)
{
    RS_texPoolForgetTexture(&texture_streamer, number);
}

// Gives the buffer for textures to something else. Returns 0 if a texture is read now.
int RS_textureStreamingStealBuffer(unsigned char **buffer, unsigned int *size)
{
    return RS_stealBuffer(&texture_streamer, buffer, size);
}

// The buffer of the texture streaming belongs to the streaming again. RS_stealBuffer in steal_buffer.h takes it.
void RS_textureStreamingGiveBackBuffer(void)
{
    texture_streamer.is_stolen = 0;
}

}

inline float RS_getIdleTime(const DMANtexStreamer *streamer)
{
    if (disc_reader.is_paused)
        return 0.0f;
    return streamer->idle_time;
}

// How long ago the last read for a texture was started, in seconds; 0 while the reader is paused.
float RS_textureStreamingGetIdleTime(void)
{
    return RS_getIdleTime(&texture_streamer);
}

// A model was loaded: puts its name into the first free place of the weights. RS_streamWeightsUpdate finds the weight for it later.
void RS_streamWeightsAddModel(const char *name)
{
    for (int i = 0; i < STREAM_WEIGHT_COUNT; i++) {
        if (stream_weights[i].name[0] == 0) {
            RS_gsysStrcpy(stream_weights[i].name, name);
            stream_weights[i].weight = 1.0f;
            stream_weights[i].materials = 0;
            has_new_stream_weights = 1;
            break;
        }
    }
}

// A model is gone: takes it out of the weights.
void RS_streamWeightsRemoveModel(const char *name)
{
    for (int i = 0; i < STREAM_WEIGHT_COUNT; i++) {
        if (RS_stringCompareNoCase(stream_weights[i].name, name) == 0) {
            stream_weights[i].name[0] = 0;
            stream_weights[i].materials = 0;
        }
    }
}

// Adds a read. It comes after all others with the same priority or a higher one, and after the one that runs. Returns its handle.
int RS_discReaderAdd(DiscReader *reader, void *memory, unsigned int offset, unsigned int size, int priority, ReadCallback callback, void *user)
{
    RS_gsysLockMutex(reader->mutex);
    ReadJob *job = reader->free_jobs;
    reader->free_jobs = job->next;
    if (reader->free_jobs)
        reader->free_jobs->previous = 0;

    job->state = READ_JOB_WAITING;
    job->memory = (unsigned char *)memory;
    job->offset = offset;
    job->size = size;
    job->file = 0;
    job->done = 0;
    job->part_size = 0;
    job->priority = priority;
    job->handle = reader->next_handle;
    job->callback = callback;
    job->user = user;

    if (!reader->jobs || (reader->jobs->state == READ_JOB_WAITING && reader->jobs->priority < priority)) {
        job->next = reader->jobs;
        if (job->next)
            job->next->previous = job;
        reader->jobs = job;
        job->previous = 0;
    } else {
        ReadJob *before = reader->jobs;
        while (before->next && (before->next->priority >= priority || before->state != READ_JOB_WAITING))
            before = before->next;
        job->next = before->next;
        if (job->next)
            job->next->previous = job;
        job->previous = before;
        before->next = job;
    }
    if (reader->is_waiting) {
        reader->is_waiting = 0;
        RS_gsysSendMsgThread(reader->thread, 0, 1);
    }
    RS_gsysUnlockMutex(reader->mutex);
    return reader->next_handle++;
}

// Lets the reader wait, or go on. What would have been read meanwhile is started now.
void RS_discReaderSetPaused(DiscReader *reader, int is_paused)
{
    if (is_paused) {
        reader->is_paused = 1;
    } else {
        if (reader->is_paused && reader->is_held_up) {
            reader->is_held_up = 0;
            reader->is_paused = 0;
            RS_discReaderReadNextPart(reader, reader->jobs);
        }
        reader->is_held_up = 0;
        reader->is_paused = 0;
    }
}

// What the thread of the texture streamer's reader starts with: it goes on in RS_discReaderRun with the reader that the thread was given.
void RS_discReaderThread(void *)
{
    DiscReader *reader = (DiscReader *)RS_gsysGetThreadArgument();

    RS_setUpNumberFormats();
    RS_discReaderRun(reader);
}

// Starts to read the next part of a file. Returns 0 if there is nothing left to read.
int RS_discReaderReadNextPart(DiscReader *reader, ReadJob *job)
{
    if (job->state == READ_JOB_CANCELLED || job->done >= job->size)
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

// Gets a decoder ready for a read.
void RS_streamDecoderInit(StreamDecoder *decoder, const unsigned char *in, unsigned char *out)
{
    decoder->in = in;
    decoder->out = out;
    decoder->in_left = 0;
    decoder->out_left = 0;
    decoder->form = 0;
    decoder->in_total = 0;
    decoder->out_total = 0;
}

// Copies up to 4096 bytes of what is packed into the locked cache, from where RS_texPoolLZDecode reads them, and returns that place.
const unsigned char *RS_texPoolStageInput(StreamDecoder *decoder, const unsigned char *in, unsigned int size, int *staged_size)
{
    LCQueueWait(0);
    if (size > STAGE_SIZE)
        size = STAGE_SIZE;
    const unsigned char *end = in + size;
    RS_memCopy(LOCKED_CACHE->bytes, in, end - in);
    *staged_size = end - in;
    return LOCKED_CACHE->bytes;
}
