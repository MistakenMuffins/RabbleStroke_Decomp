#include "data/texture_streamer.h"
#include "number_formats.h"
#include "movie/video.h"
#include "console.h"
#include "system/disc_thread.h"
#include "system/memory_heap.h"
#include "system/read_request.h"

// The requests by how much they need to be read, the most urgent one first; for RS_ioSortSlots.
struct SlotListItem {
    SlotListItem *next;
    ReadSlot *slot;
    unsigned int urgency;
};

enum { TIME_WHOLE = 0x3fff }; // what the parts of a time are counted in, for the urgency

// Fills in the two numbers that the disc thread measures its time with, when the game starts.
u32 ticks_per_second = OS_TIMER_CLOCK; // ticks of OSGetTick in a second

u32 ticks_per_millisecond = OS_TIMER_CLOCK / 1000; // and in a millisecond

// Gets a slot of the disc thread ready for a new request.
void RS_ioSlotReset(ReadSlot *slot)
{
    slot->loops = 0;
    slot->is_ring = 0;
    slot->memory_left = 0;
    slot->has_steps = 0;
    slot->step = 0;
    slot->error_told = 0;
    slot->flags = 0;
    slot->is_busy = 0;
    slot->is_over = 0;
    slot->is_paused = 0;
    slot->is_cancelled = 0;
    slot->is_done = 0;
    slot->size = 0;
    slot->offset = 0;
    slot->loop_number = 0;
    slot->memory = 0;
    slot->memory_size = 0;
    slot->next_memory = 0;
    slot->memory_end = 0;
    slot->next_memory_left = 0;
    slot->is_first = 1;
    slot->delivered = 0;
    slot->next_step = -1;
    slot->cancel_semaphore = 0;
    slot->cancel_result = 0;
    slot->cancel_requested = 0;
    slot->cancel_is_for_all = 0;
    slot->pause_semaphore = 0;
    slot->pause_result = 0;
    slot->pause_requested = 0;
    slot->had_error = 0;
    slot->unk_e0 = 0;
    slot->disc_position = -1;
    slot->read_start = OSGetTime() - OSMillisecondsToTicks(10000);
    slot->is_new = 1;
    slot->waited = 0;
    slot->allowance = 0;
    slot->time = OSGetTime();
    slot->turn_time = 0;
    slot->history_count = 0;
    slot->history_index = 0;
    slot->speed = READ_SPEED_UNKNOWN;
}

// Starts a request to read from the disc: works out where in the file it begins, and makes the buffer that it is read through, if it has one.
//
// If the request doesn't say how large the buffer is to be, it gets one for up to 1.1 seconds at its rate: half of that with one active request, two thirds with
// two, and so on.
void RS_ioSlotStart(ReadSlot *slot)
{
    slot->size_left = slot->size;
    slot->position = slot->file_start + slot->offset;
    slot->direct_memory = slot->memory;
    slot->start_time = OSGetTime();
    if (!(slot->flags & READ_DIRECT)) {
        disc_thread.rate_sum += slot->rate;
        if (disc_thread.rate_sum > DISC_RATE_LIMIT)
            RS_debugPrint("\x1b[31mWARNING: gsysstream(), combined jobs exceed total physical DVD transferrate!\n\x1b[30m");
        if (slot->rate > (DISC_RATE - disc_thread.active_count * DISC_RATE_LOSS) / disc_thread.active_count)
            RS_debugPrint("\x1b[31mWARNING: gsysstream(), new job probably exceeds theoretical stream maximum!\n\x1b[30m");

        int size;

        if (slot->wanted_buffer_size) {
            size = (slot->wanted_buffer_size + 31) & ~31;
        } else {
            int more = disc_thread.active_count * 11;
            size = slot->rate * more / ((disc_thread.active_count + 1) * 10);
            size = (size + READ_BUFFER_STEP - 1) & ~(READ_BUFFER_STEP - 1);
            if (size < READ_BUFFER_MIN)
                size = READ_BUFFER_MIN;
        }
        disc_thread.RS_makeBuffer(slot, size);
        slot->is_filling = true;
    } else {
        slot->buffer = 0;
        slot->buffer_size = 0;
        slot->is_filling = false;
    }
}

// How fast a request is read, in bytes a second: from the last pieces, how large they were and how long they took. At most 3 MB. Returns 0 if
// nothing has been read yet.
int RS_ioSlotGetSpeed(ReadSlot *slot)
{
    if (slot->speed != READ_SPEED_UNKNOWN)
        return slot->speed;

    long long time = 0;
    long long size = 0;

    for (int i = 0; i < slot->history_count; i++) {
        size += slot->read_sizes[i];
        time += slot->read_times[i];
    }
    if (time == 0)
        return 0;

    int speed = size * ticks_per_second / time;

    if (speed > DISC_RATE_LIMIT)
        speed = DISC_RATE_LIMIT;
    slot->speed = speed;
    return speed;
}

// How much of its buffer a request may hand over now.
inline int RS_getReadySize(ReadSlot *slot)
{
    int size = 0;

    if (!slot->is_paused) {
        if (slot->is_filling) {
            if (!slot->buffer_free) {
                if (slot->flags & READ_TELLS_FULL)
                    slot->done(READ_EVENT_BUFFER_FULL, slot->handle);
                slot->is_filling = false;
                return RS_getReadySize(slot);
            }
        } else if (!slot->rate) {
            size = slot->buffered;
        } else if (slot->allowance > 0) {
            size = slot->allowance;
            if (size > slot->buffered)
                size = slot->buffered;
        }
    }
    return size;
}

// Hands over what is in the buffer of a request: copies it to where it belongs, and tells the one who asked for it. With a rate only as much as is
// due by now, and nothing until the buffer has been full once.
void RS_ioSlotDeliver(ReadSlot *slot)
{
    if (!slot->buffer)
        return;

    int left = RS_getReadySize(slot);

    if (left > slot->buffered)
        left = slot->buffered;

    int total = left;

    if (total > 0) {
        if (!slot->is_ring) {
            if (total > slot->buffer_out_left) {
                RS_memCopy(slot->next_memory, slot->buffer_out, slot->buffer_out_left);
                if (slot->flags & READ_FLUSHES)
                    DCStoreRangeNoSync(slot->next_memory, slot->buffer_out_left);
                RS_tellDelivered(slot, slot->buffer_out_left);
                left -= slot->buffer_out_left;
                slot->next_memory += slot->buffer_out_left;
                slot->buffer_out = slot->buffer;
                slot->buffered -= slot->buffer_out_left;
                slot->buffer_free += slot->buffer_out_left;
                slot->buffer_out_left = slot->buffer_size;
            }
            if (left) {
                RS_memCopy(slot->next_memory, slot->buffer_out, left);
                if (slot->flags & READ_FLUSHES)
                    DCStoreRangeNoSync(slot->next_memory, left);
                RS_tellDelivered(slot, left);
                slot->next_memory += left;
                slot->buffered -= left;
                slot->buffer_free += left;
                slot->buffer_out_left -= left;
                if (!slot->buffer_out_left) {
                    slot->buffer_out_left = slot->buffer_size;
                    slot->buffer_out = slot->buffer;
                } else {
                    slot->buffer_out += left;
                }
            }
            if (slot->flags & READ_FLUSHES)
                fn_8001FFE8();
        } else {
            do {
                int part = slot->next_memory_left;

                if (part > slot->buffer_out_left)
                    part = slot->buffer_out_left;
                part = part < slot->memory_left ? part : slot->memory_left;
                part = RS_getSmaller(left, part);
                RS_memCopy(slot->next_memory, slot->buffer_out, part);
                if (slot->flags & READ_FLUSHES)
                    DCStoreRangeNoSync(slot->next_memory, part);
                RS_tellDelivered(slot, part);
                left -= part;
                slot->buffered -= part;
                slot->buffer_out_left -= part;
                if (!slot->buffer_out_left) {
                    slot->buffer_out = slot->buffer;
                    slot->buffer_out_left = slot->buffer_size;
                } else {
                    slot->buffer_out += part;
                }
                slot->buffer_free += part;
                slot->next_memory_left -= part;
                if (!slot->next_memory_left) {
                    slot->next_memory = slot->memory;
                    slot->next_memory_left = slot->memory_size;
                } else {
                    slot->next_memory += part;
                }
                slot->memory_left -= part;
                if (!slot->memory_left) {
                    if (slot->flags & READ_FLUSHES)
                        fn_8001FFE8();
                    slot->done(READ_EVENT_MEMORY_FULL, slot->handle);
                    if (!slot->memory_left)
                        break;
                }
            } while (left > 0);
        }
    }
    if (slot->rate)
        slot->allowance -= total;
}

// Reads the next piece of a request, 64 KB at most: into its buffer, or straight to where it belongs. Returns whether that worked.
int RS_ioSlotReadPiece(ReadSlot *slot)
{
    int size = DISC_PIECE_SIZE < slot->size_left ? DISC_PIECE_SIZE : slot->size_left;

    slot->unk_e0 = slot->read_size = slot->piece_size = size;
    if (!(slot->flags & READ_DIRECT)) {
        if (slot->piece_size > slot->buffer_free)
            slot->piece_size = slot->buffer_free;
        while (slot->piece_size > 0) {
            int part = RS_getSmaller(slot->buffer_in_left, slot->piece_size);

            slot->block_left = part;
            slot->block_memory = slot->buffer_in;
            slot->block_position = slot->position;
            if (!RS_ioSlotReadBlock(slot))
                return false;
            slot->size_left -= part;
            slot->position += part;
            slot->buffer_free -= part;
            slot->buffered += part;
            slot->buffer_in_left -= part;
            if (!slot->buffer_in_left) {
                slot->buffer_in_left = slot->buffer_size;
                slot->buffer_in = slot->buffer;
            } else {
                slot->buffer_in += part;
            }
            slot->piece_size -= part;
        }
    } else {
        slot->block_left = size;
        slot->block_memory = slot->direct_memory;
        slot->block_position = slot->position;
        if (!RS_ioSlotReadBlock(slot))
            return false;
        if (slot->flags & READ_FLUSHES)
            DCStoreRange(slot->direct_memory, slot->piece_size);
        RS_tellDelivered(slot, slot->piece_size);
        slot->size_left -= slot->piece_size;
        slot->direct_memory = slot->block_memory;
        slot->position = slot->block_position;
    }
    return true;
}

// Reads the block of a request that RS_ioSlotReadPiece has set, 4096 bytes at a time. Between these the slots are free for others. Returns whether it
// worked.
int RS_ioSlotReadBlock(ReadSlot *slot)
{
    OSLockMutex(&disc_thread.read_mutex);
    do {
        int left = slot->block_left;

        if (left > DISC_PIECE_SIZE)
            left = DISC_PIECE_SIZE;
        while (left > 0) {
            int size = left;

            if (size > VIRTUAL_PAGE_SIZE)
                size = VIRTUAL_PAGE_SIZE;
            OSUnlockMutex(&disc_thread.mutex);
            RS_gsysFSeek(slot->file, slot->block_position, FROM_START);
            if (!RS_gsysFRead(slot->block_memory, 1, size, slot->file)) {
                OSLockMutex(&disc_thread.mutex);
                OSUnlockMutex(&disc_thread.read_mutex);
                return false;
            }
            OSLockMutex(&disc_thread.mutex);
            slot->block_left -= size;
            slot->block_position += size;
            slot->block_memory += size;
            left -= size;
        }
    } while (slot->block_left > 0);
    OSUnlockMutex(&disc_thread.read_mutex);
    return true;
}

// Cancels a request if somebody has asked for that, and wakes whoever waits for it. Returns whether it did.
int RS_ioSlotCheckCancel(ReadSlot *slot)
{
    if (slot->cancel_requested) {
        slot->cancel_requested = false;
        RS_cancelSlot(slot);
        if (slot->cancel_result)
            *slot->cancel_result = DISC_RESULT_OK;
        if (slot->cancel_semaphore)
            OSSignalSemaphore(slot->cancel_semaphore);
        return true;
    }
    return false;
}

// Gives a request its turn: cancels or pauses it if that has been asked for, else reads its next piece and hands over what is due. At its end it
// starts again or is over. Returns 0 if the disc can't be read.
//
// BUG: when a request with a buffer is over, what is still in there is thrown away. If it is smaller than its buffer, that is everything, because nothing is handed
// over before the buffer is full. The requests of the game have no buffer.
int RS_ioSlotRun(ReadSlot *slot)
{
    if (RS_ioSlotCheckCancel(slot)) {
        disc_thread.active_count--;
        return true;
    }
    if (RS_pauseSlot(slot))
        return true;

    u32 time = OSGetTick();
    int is_read = RS_ioSlotReadPiece(slot);

    time = OSGetTick() - time;

    if (is_read) {
        slot->read_times[slot->history_index] = time;
        slot->read_sizes[slot->history_index] = slot->read_size;
        if (slot->history_count < READ_HISTORY_COUNT)
            slot->history_count++;
        slot->history_index = (slot->history_index + 1) % READ_HISTORY_COUNT;
        slot->speed = READ_SPEED_UNKNOWN;
    }
    if (!is_read)
        return false;
    RS_ioSlotDeliver(slot);
    if (slot->size_left <= 0) {
        if (slot->loops && (slot->loop_number + 1 <= slot->loop_count || slot->loop_count == 0)) {
            slot->done(READ_EVENT_LOOP, slot->handle);
            if (slot->loops) { // done may have ended that
                slot->position = slot->file_start + slot->loop_offset;
                slot->loop_number++;
                slot->size_left = slot->size - (slot->loop_offset - slot->offset);
            }
            if (!slot->loops) {
                slot->is_done = true;
                slot->is_over = true;
                slot->done(READ_EVENT_DONE, slot->handle);
                RS_endSlot(slot);
                disc_thread.active_count--;
            }
        } else {
            slot->is_done = true;
            slot->is_over = true;
            slot->done(READ_EVENT_DONE, slot->handle);
            RS_endSlot(slot);
            disc_thread.active_count--;
        }
    }
    return true;
}

// Whether reading as much as the allowance takes more than a third of what is left of the second. speed: in bytes a second.
inline int RS_takesTooLong(ReadSlot *slot, unsigned int second, int speed)
{
    unsigned int left = second - slot->waited;
    long long whole = second;
    unsigned int needed = slot->allowance * whole / speed;

    return needed * 3 > left;
}

// Whether all that is due is in the buffer, and there is time enough to read as much again.
inline int RS_hasTime(ReadSlot *slot, unsigned int second)
{
    int has_time = false;

    if (slot->allowance <= slot->buffered) {
        int speed = RS_ioSlotGetSpeed(slot);

        if (!speed || RS_takesTooLong(slot, second, speed))
            return false;
        has_time = true;
    }
    return has_time;
}

// Whether a request with a rate can wait: more than 10 ms are left until a second is over since its allowance was raised, all that is due is in its
// buffer already, and reading as much again takes at most a third of the time that is left.
int RS_ioSlotCanWait(ReadSlot *slot)
{
    int can_wait = false;

    if (slot->rate > 0 && slot->buffer_size) {
        unsigned int second = ticks_per_second;

        can_wait = slot->waited < second - ticks_per_millisecond * 10;
        if (!can_wait)
            return false;
        can_wait = RS_hasTime(slot, second);
    }
    return can_wait;
}

// Puts one into a list that is sorted by urgency.
inline void RS_insert(SlotListItem *&first, SlotListItem *item, ReadSlot *slot, unsigned int urgency)
{
    SlotListItem *next = first;

    if (!next) {
        first = item;
        item->next = next;
        item->slot = slot;
        item->urgency = urgency;
        return;
    }

    SlotListItem *before = 0;

    while (next && next->urgency > urgency) {
        before = next;
        next = next->next;
    }
    if (!before) {
        first = item;
        item->next = next;
        item->slot = slot;
        item->urgency = urgency;
    } else {
        item->slot = slot;
        item->urgency = urgency;
        item->next = next;
        before->next = item;
    }
}

// How large a part of the whole time has passed: 0 to TIME_WHOLE.
#define TIME_PART(time, whole) ((time) < (whole) ? (unsigned long long)(time) * TIME_WHOLE / (whole) : TIME_WHOLE)

// Puts the active requests in the order in which they are read. Those that wait to be cancelled come first. Those with a rate go by how late they are, how empty
// their buffer is, and their rate; they come last while they can wait. Those without a rate go by their priority, then by how long ago it was their turn.
// Also works out how much of the disc's speed is left for each.
void RS_ioSortSlots()
{
    SlotListItem *list = 0;
    int i;
    int count;
    SlotListItem items[disc_thread.slot_count];

    disc_thread.free_rate = (DISC_RATE - disc_thread.active_count * DISC_RATE_LOSS) / disc_thread.active_count;

    long long now = OSGetTime();
    disc_thread.paused_count = 0;
    for (i = 0, count = 0; i < disc_thread.slot_count; i++) {
        ReadSlot *slot = &disc_thread.slots[i];

        if (slot->is_active) {
            if (slot->is_paused)
                disc_thread.paused_count++;

            int room = slot->buffer_size ? (unsigned long long)slot->buffer_free * TIME_WHOLE / slot->buffer_size : 0;
            int waited = TIME_PART(slot->waited, ticks_per_second);
            unsigned int since = now - slot->turn_time;
            int age = TIME_PART(since, ticks_per_second);
            int rate = slot->rate / 1024;
            unsigned int urgency;

            if (slot->rate > 0) {
                urgency = waited * 4;
                urgency += room;
                urgency += rate * 32;
                urgency <<= 15;
                if (RS_ioSlotCanWait(slot))
                    urgency = 0;
            } else {
                urgency = slot->priority << 14;
                urgency += age;
            }
            if (slot->cancel_requested)
                urgency = 0xffffffff;
            RS_insert(list, &items[count], slot, urgency);
            count++;
        }
    }
    RS_memClear(disc_thread.order, disc_thread.slot_count * sizeof(ReadSlot *));
    for (i = 0; i < count; i++) {
        ReadSlot *slot = list->slot;

        disc_thread.order[i] = slot;
        if (i == 0)
            slot->turn_time = now;
        list = list->next;
    }
}

// Gives the request that needs it most its turn, and counts how long all of them have waited. Returns 0 if the disc can't be read.
int RS_ioRunMostUrgent()
{
    ReadSlot *slot = disc_thread.order[0];

    if (slot) {
        long long now = OSGetTime();

        if (slot->is_new) {
            slot->time = now;
            slot->is_new = false;
        }
        slot->is_busy = true;
        slot->unk_e0 = 0;
        slot->read_start = OSGetTime();
        if (slot->waited >= ticks_per_second) {
            slot->waited -= ticks_per_second;
            slot->allowance += slot->rate;
        }
        if (!RS_ioSlotRun(slot))
            return false;
        OSGetTime();
        if (slot->is_active) {
            RS_addWaited(slot);

            int start = slot->disc_start;

            slot->disc_position = start + slot->position;
            if (disc_thread.has_error)
                slot->unk_e0 = -1;
        }
        slot->is_busy = false;
        for (int i = 1; i < disc_thread.active_count; i++) {
            slot = disc_thread.order[i];
            RS_addWaited(slot);
        }
    }
    return true;
}

// The thread that reads from the disc in the background. It takes the messages that others send it (a new request, cancel, pause, go on), and
// when there are none it gives the most urgent request its turn. When all of them can wait, it sleeps until the first one can't any more.
void RS_ioThreadMain(void *)
{
    RS_setUpNumberFormats();
    disc_thread.thread = (Thread *)RS_getCurrentThread();
    RS_gsysUnlockMutex((Mutex *)RS_gsysGetThreadArgument());
    for (;;) {
        DiscMessage *message = (DiscMessage *)RS_gsysReceiveMsgCurrentThread();
        ReadSlot *slot;

        if (disc_thread.alarm) {
            // BUG: the pointer is cleared first, so that 0 is given to OSCancelAlarm and the alarm stays on. When it goes off, RS_ioWakeThread does nothing,
            // unless the thread has gone to sleep again by then.
            disc_thread.alarm = 0;
            OSCancelAlarm(disc_thread.alarm);
            for (int i = 0; i < disc_thread.slot_count; i++) {
                slot = &disc_thread.slots[i];
                if (slot->is_active)
                    RS_addWaited(slot);
            }
        }
        if (message) {
            switch (message->kind) {
            case DISC_NEW_REQUEST:
                slot = message->u.slot;
                disc_thread.active_count++;
                disc_thread.request_count--;
                if (slot->rate > 0)
                    disc_thread.rate_count++;
                RS_ioSlotStart(slot);
                slot->is_taken = false;
                slot->is_active = true;
                break;
            case DISC_CANCEL:
                RS_findSlot(slot, message->u.handle);
                if (slot) {
                    if (!disc_thread.has_error) {
                        if (!RS_requestCancel(slot, message->tells == 1, message->semaphore, message->result, false)) {
                            if (message->result)
                                *message->result = DISC_RESULT_OK;
                            if (message->semaphore)
                                OSSignalSemaphore(message->semaphore);
                        }
                    } else {
                        RS_requestCancel(slot, message->tells == 1, 0, 0, false);
                        RS_cancelSlot(slot);
                        disc_thread.active_count--;
                        if (message->result)
                            *message->result = DISC_RESULT_OK;
                        if (message->semaphore)
                            OSSignalSemaphore(message->semaphore);
                        continue;
                    }
                } else if (message->semaphore) {
                    if (message->result)
                        *message->result = DISC_NO_REQUEST;
                    OSSignalSemaphore(message->semaphore);
                }
                break;
            case DISC_CANCEL_ALL: {
                int count = 0;

                for (int i = 0; i < disc_thread.slot_count; i++) {
                    if (disc_thread.slots[i].is_active) {
                        ReadSlot *slot = &disc_thread.slots[i];

                        if (!disc_thread.has_error) {
                            if (RS_requestCancel(slot, message->tells == 1, 0, 0, true))
                                count++;
                        } else {
                            RS_cancelSlot(slot);
                            disc_thread.active_count--;
                        }
                    }
                }
                if (!count) {
                    if (message->semaphore)
                        OSSignalSemaphore(message->semaphore);
                    if (disc_thread.has_error)
                        continue;
                } else {
                    disc_thread.is_cancelling = true;
                    disc_thread.cancel_semaphore = message->semaphore;
                    disc_thread.cancel_result = message->result;
                    disc_thread.cancel_count = count;
                }
                break;
            }
            case DISC_PAUSE:
                RS_findSlot(slot, message->u.handle);
                if (slot) {
                    if (!RS_requestPause(slot, message->tells == 1, message->semaphore, message->result)) {
                        if (message->result)
                            *message->result = DISC_RESULT_OK;
                        if (message->semaphore)
                            OSSignalSemaphore(message->semaphore);
                    }
                } else if (message->semaphore) {
                    if (message->result)
                        *message->result = DISC_NO_REQUEST;
                    OSSignalSemaphore(message->semaphore);
                }
                break;
            case DISC_RESUME:
                RS_findSlot(slot, message->u.handle);
                if (slot) {
                    int was_paused = RS_resumeSlot(slot);

                    if (message->result) {
                        int result = DISC_NOT_PAUSED;

                        if (was_paused)
                            result = DISC_RESULT_OK;
                        *message->result = result;
                    }
                    if (message->semaphore)
                        OSSignalSemaphore(message->semaphore);
                } else if (message->semaphore) {
                    if (message->result)
                        *message->result = DISC_NO_REQUEST;
                    OSSignalSemaphore(message->semaphore);
                }
                break;
            case DISC_ERROR_OVER: {
                long long now = OSGetTime();

                // BUG: the times are to be moved by as long as the error took, but the differences are added to now, not taken away. So both are
                // usually later than now.
                for (int i = 0; i < disc_thread.slot_count; i++) {
                    slot = &disc_thread.slots[i];
                    if (slot->is_active) {
                        slot->time = now + (disc_thread.error_time - slot->time);
                        slot->turn_time = now + (disc_thread.error_time - slot->turn_time);
                    }
                }
                disc_thread.is_waiting = false;
                break;
            }
            }
            // An empty message to itself: then it goes on with reading, if no other message is there.
            if (!RS_gsysHasMsgCurrentThread())
                RS_gsysSendMsgThread(disc_thread.thread, 0, 0);
        } else {
            if (RS_isDriveInTrouble(RS_getDriveStatus()) || disc_thread.is_waiting) {
                disc_thread.is_waiting = true;
            } else if (disc_thread.active_count) {
                OSLockMutex(&disc_thread.mutex);
                RS_ioSortSlots();
                if (RS_ioRunMostUrgent()) {
                    unsigned int time = RS_getSleepTime();

                    if (!time) {
                        OSUnlockMutex(&disc_thread.mutex);
                        if (disc_thread.is_cancelling && !disc_thread.cancel_count) {
                            disc_thread.is_cancelling = false;
                            if (disc_thread.cancel_result)
                                *disc_thread.cancel_result = DISC_RESULT_OK;
                            if (disc_thread.cancel_semaphore)
                                OSSignalSemaphore(disc_thread.cancel_semaphore);
                        }
                        if (disc_thread.active_count != disc_thread.paused_count && !RS_gsysHasMsgCurrentThread())
                            RS_gsysSendMsgThread(disc_thread.thread, 0, 0);
                    } else {
                        OSUnlockMutex(&disc_thread.mutex);
                        disc_thread.alarm = &disc_thread.alarm_room;
                        disc_thread.alarm_start = OSGetTime();
                        disc_thread.alarm_time = time;
                        fn_80020E68(disc_thread.alarm, time, RS_ioWakeThread);
                    }
                } else {
                    disc_thread.is_waiting = true;
                    OSUnlockMutex(&disc_thread.mutex);
                }
            }
        }
    }
}

// Gets the thread that reads from the disc ready, and starts it.
void RS_gsysstreamInit(const DiscThreadSettings *settings)
{
    int message_count = CANCEL_MESSAGE_COUNT;

    RS_memClear(&disc_thread, sizeof(disc_thread));
    cancel_messages = (DiscMessage *)RS_memAlloc(message_count * sizeof(DiscMessage), MEMORY_FLAG_CLEAR);
    next_cancel_message = 0;
    cancel_message_count = message_count;
    disc_thread.main_thread = OSGetCurrentThread();
    RS_gsysInitFileSystem();
    disc_thread.slot_count = settings->slot_count;
    disc_thread.slots = new ReadSlot[disc_thread.slot_count];
    disc_thread.order = new ReadSlot *[disc_thread.slot_count];
    disc_thread.message_count = DISC_MESSAGE_COUNT;
    disc_thread.next_message = 0;
    disc_thread.messages = new DiscMessage[DISC_MESSAGE_COUNT];
    disc_thread.tells_errors = true;
    disc_thread.status = DVDGetDriveStatus();
    OSInitMutex(&disc_thread.mutex);
    OSInitMutex(&disc_thread.read_mutex);
    disc_thread.unk_14 = 0;
    disc_thread.is_ending = false;
    disc_thread.memory_left = settings->memory_size;
    disc_thread.test_file = &disc_thread.test_info;
    disc_thread.test_offset = 0;
    DVDOpen("/Rogue3/resource.inf", disc_thread.test_file);
    disc_thread.free_rate = DISC_RATE;

    Mutex *mutex = RS_gsysCreateMutex(1);

    RS_gsysStartThread(RS_gsysCreateThread(16, 0x4000, 10, RS_ioThreadMain), mutex);
    RS_gsysLockMutex(mutex);
    RS_gsysDeleteMutex(mutex);
    disc_thread.is_ready = true;
}

// Looks after the disc drive, once in every frame. While the disc can't be read, all requests wait, and those who want to know are told; as soon as
// the drive has found its place again, the thread goes on. Returns the drive's status.
int RS_ioCheckDrive()
{
    int status = RS_getDriveStatus();

    if (status == DVD_STATE_FATAL_ERROR)
        return DVD_STATE_FATAL_ERROR;
    switch (status) {
    case DVD_STATE_NO_DISK:
    case DVD_STATE_COVER_OPEN:
    case DVD_STATE_WRONG_DISK:
    case DVD_STATE_RETRY:
        if (!disc_thread.has_error) {
            disc_thread.has_error = true;
            disc_thread.error_time = OSGetTime();
            DVDCancelAll();
            disc_thread.is_error_over = false;
            fn_80027B04(disc_thread.test_file, disc_thread.test_offset, RS_ioDiscReadyAgain, 2);
        }
        for (int i = 0; i < disc_thread.slot_count; i++) {
            disc_thread.slots[i].had_error = true;
            if (disc_thread.tells_errors) {
                if (disc_thread.slots[i].is_active && disc_thread.slots[i].flags & READ_TELLS_ERROR && !disc_thread.slots[i].error_told) {
                    disc_thread.slots[i].error_told = true;
                    disc_thread.slots[i].done(READ_EVENT_DISC_ERROR, disc_thread.slots[i].handle);
                }
            }
        }
        break;
    case DVD_STATE_CANCELED:
        break;
    case DVD_STATE_END:
    case DVD_STATE_BUSY:
        if (disc_thread.has_error && disc_thread.is_error_over) {
            disc_thread.has_error = false;
            disc_thread.is_error_over = false;

            DiscMessage *message = RS_nextCancelMessage();

            message->kind = DISC_ERROR_OVER;
            message->semaphore = 0;
            RS_gsysSendMsgThread(disc_thread.thread, message, 0);
        }
        break;
    }
    disc_thread.status = status;
    return status;
}

extern "C" {

// Starts to read from the disc in the background. Returns 0, or what is wrong: READ_...
int RS_gsysstreamStart(int *handle, const ReadRequest *request, void (*done)(int event, int handle), int flags)
{
    if (disc_thread.active_count + disc_thread.request_count >= disc_thread.slot_count)
        return READ_TOO_MANY;
    if (disc_thread.is_ending)
        return READ_THREAD_ENDS;

    int were_enabled = OSDisableInterrupts();
    int index = 0;

    disc_thread.unk_14++;
    while (index < disc_thread.slot_count && (disc_thread.slots[index].is_active || disc_thread.slots[index].is_taken))
        index++;

    ReadSlot *slot = &disc_thread.slots[index];
    slot->is_taken = true;
    int message_index = disc_thread.next_message;
    disc_thread.next_message = (message_index + 1) % disc_thread.message_count;
    disc_thread.request_count++;
    DiscMessage *message = &disc_thread.messages[message_index];
    disc_thread.unk_14--;
    OSRestoreInterrupts(were_enabled);

    message->kind = DISC_NEW_REQUEST;
    message->semaphore = 0;
    message->u.slot = slot;
    RS_ioSlotReset(slot);
    slot->offset = request->offset;
    slot->size = request->size;
    slot->loops = request->loops;
    if (slot->loops) {
        slot->loop_offset = request->loop_offset;
        slot->loop_count = request->loop_count;
        slot->loop_number = 0;
    }
    slot->memory = (unsigned char *)request->memory;
    slot->memory_size = request->memory_size;
    slot->next_memory = slot->memory;
    slot->memory_left = slot->memory_size;
    slot->memory_end = slot->memory + slot->memory_size;
    slot->next_memory_left = slot->memory_left;
    slot->is_ring = request->is_ring;
    if (slot->is_ring) {
        slot->ring_position = request->ring_position;
        slot->memory_left = slot->ring_position - (int)slot->memory;
    }
    slot->is_first = true;
    slot->wanted_buffer_size = request->wanted_buffer_size;
    slot->rate = request->rate;
    slot->priority = request->priority;
    slot->user = request->user;
    slot->allowance = slot->rate;
    slot->has_steps = request->has_steps;
    if (slot->has_steps) {
        slot->step = request->step;
        slot->delivered = 0;
        slot->next_step = slot->step;
    }
    slot->done = done;
    slot->flags = flags;
    if (!++slot->number)
        slot->number = 1;
    slot->handle = *handle = index << 16 | slot->number;
    slot->file_kind = request->file_kind;
    switch (slot->file_kind) {
    case READ_BY_NAME:
        slot->file = RS_gsysFOpen((const char *)request->file, "rb");
        slot->file_start = 0;
        slot->file_size = RS_gsysFGetSize(slot->file);
        break;
    case READ_FROM_PACKAGE:
        RS_gsysGetResourcePlace((Resource *)request->file, &slot->file, &slot->file_start, &slot->file_size);
        break;
    case READ_OPEN_FILE:
        slot->file = (DiscFile *)request->file;
        slot->file_start = 0;
        slot->file_size = RS_gsysFGetSize(slot->file);
        break;
    case READ_BY_DISC_FILE:
        slot->file = RS_gsysFOpenDvdFile((DVDFileInfo *)request->file);
        slot->file_start = 0;
        slot->file_size = RS_gsysFGetSize(slot->file);
        break;
    }
    slot->disc_start = RS_gsysFGetDvdInfo(slot->file)->startAddr;
    RS_gsysSendMsgThread(disc_thread.thread, message, 0);
    return READ_OK;
}

}

// Tells how far a request to read from the disc is. Returns 0 if there is no such request (any more).
ReadState *RS_gsysstreamGetState(int handle, ReadState *state)
{
    ReadSlot *slot = RS_lockSlot(handle);

    if (!slot) {
        OSUnlockMutex(&disc_thread.mutex);
        return 0;
    }
    RS_memClear(state, sizeof(ReadState));
    state->user = slot->user;
    state->is_busy = slot->is_busy;
    state->is_done = slot->is_done || slot->is_cancelled;
    state->is_paused = slot->is_paused;
    if (slot->buffer) {
        state->buffered = slot->buffered;
        state->buffer_size = slot->buffer_size;
    }
    state->position = slot->position - slot->file_start;
    if (slot->loops)
        state->loop_number = slot->loop_number;
    if (slot->has_steps)
        state->delivered = slot->delivered;
    state->memory = (char *)slot->memory;
    state->next_memory = (char *)slot->next_memory;
    OSUnlockMutex(&disc_thread.mutex);
    return state;
}

// Closes the file of a request that is over, unless it was open before.
void RS_ioSlotCloseFile(ReadSlot *slot)
{
    switch (slot->file_kind) {
    case READ_BY_NAME:
        RS_gsysFClose(slot->file);
        break;
    case READ_BY_DISC_FILE:
        RS_gsysFCloseDvdFile(slot->file);
        break;
    }
}

// Wakes the thread that reads from the disc. Called by its alarm, when a request that could wait gets its next allowance.
void RS_ioWakeThread(OSAlarm *, OSContext *)
{
    if (disc_thread.alarm) {
        disc_thread.alarm = 0;
        for (int i = 0; i < disc_thread.slot_count; i++) {
            ReadSlot *slot = &disc_thread.slots[i];

            if (slot->is_active)
                RS_addWaited(slot);
        }
        if (!RS_gsysHasMsgThread(disc_thread.thread))
            RS_gsysSendMsgThread(disc_thread.thread, 0, 0);
    }
}

// Called when the disc has moved to a place again after an error: it can be read again.
void RS_ioDiscReadyAgain(int, DVDFileInfo *)
{
    disc_thread.is_error_over = true;
}

// Whether the disc can't be read at the moment. For other threads.
int RS_ioHasDiscError()
{
    const volatile DiscThread &thread = disc_thread;

    return thread.has_error;
}

// Takes a request to read from the disc back. waits: until the thread has done it; then it returns what came out, else 0. tells: whether done of the request is
// called.
//
// BUG: without waits the result of the message is not cleared. The messages are used again and again, so the thread would write to where the result of an older call
// was that did wait. No call in the game waits.
int RS_gsysstreamCancel(int handle, int waits, int tells)
{
    volatile int result;
    OSSemaphore semaphore;

    OSInitSemaphore(&semaphore, 0);

    DiscMessage *message = RS_nextCancelMessage();

    message->kind = DISC_CANCEL;
    message->semaphore = 0;
    message->u.handle = handle;
    if (waits) {
        message->tells = tells;
        message->result = &result;
        message->semaphore = &semaphore;
    } else {
        message->tells = tells;
        result = 0;
    }
    RS_gsysSendMsgThread(disc_thread.thread, message, 1);
    if (waits)
        OSWaitSemaphore(&semaphore);
    return result;
}

// Clears a request to read from a file.
void RS_readRequestClear(ReadRequest *request)
{
    RS_clearRequest(request);
}

// Fills in a request to read a part of an open file.
void RS_readRequestFromFile(ReadRequest *request, void *file, unsigned int offset, unsigned int size, void *memory)
{
    RS_clearRequest(request);
    RS_fillRequest(request, file, READ_OPEN_FILE, offset, size, memory);
}

// Fills in a request to read a part of a file in a package.
void RS_readRequestFromResource(ReadRequest *request, Resource *resource, unsigned int offset, unsigned int size, void *memory)
{
    RS_clearRequest(request);
    RS_fillRequest(request, resource, READ_FROM_PACKAGE, offset, size, memory);
}

// Fills in a request to read a part of a file that DVDOpen has opened. file: its DVDFileInfo.
void RS_readRequestFromDvdFile(ReadRequest *request, void *file, unsigned int offset, unsigned int size, void *memory)
{
    RS_clearRequest(request);
    RS_fillRequest(request, file, READ_BY_DISC_FILE, offset, size, memory);
}

// Sets how urgent a request to read is: of those without a rate the ones with a higher number come first.
void RS_readRequestSetPriority(ReadRequest *request, int priority)
{
    request->priority = priority;
}

// Sets what the function gets that is called when the request is done.
void RS_readRequestSetUser(ReadRequest *request, void *user)
{
    request->user = user;
}
