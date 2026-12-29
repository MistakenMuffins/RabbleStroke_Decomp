#ifndef DISC_THREAD_H
#define DISC_THREAD_H

#include "system/disc_file.h"
#include "console.h"
#include "main/message_box.h"
#include "system/read_request.h"
#include "system/resource.h"
#include "system/thread.h"

// The thread that reads from the disc in the background (RS_ioThreadMain). Each request gets a slot. The request that needs it most is read next, one piece of
// it at a time.
//
// All requests of the game have READ_DIRECT: they are read straight to where they belong. Without that a request is read into a buffer of the thread's own and
// copied from there; with a rate only as fast as it is used.

enum { READ_OK = 0, READ_THREAD_ENDS = 1, READ_TOO_MANY = 4 }; // what RS_gsysstreamStart returns

// All in bytes a second.
enum {
    DISC_RATE_LIMIT = 0x300000, // the drive isn't faster than that
    DISC_RATE = 2250 * 1024, // what can be counted on
    DISC_RATE_LOSS = 250 * 1024 // and what each request costs of it, because the drive has to move
};
enum { DISC_PIECE_SIZE = 0x10000 }; // what is read of a request before it is the turn of another one

enum { READ_BUFFER_MIN = 0x40000, READ_BUFFER_STEP = 0x8000 }; // how large a buffer is at least, and what its size is a multiple of

enum { READ_SPEED_UNKNOWN = -1, READ_HISTORY_COUNT = 10 };

struct ReadSlot {
    int is_done;
    int is_paused; // nothing is handed over from its buffer
    int is_cancelled;
    int is_over; // for whatever reason
    OSSemaphore *cancel_semaphore; // of the message that wants to cancel it, or 0
    volatile int *cancel_result;
    int cancel_requested; // is done when it is its turn
    int cancel_tells; // whether done is called
    int cancel_is_for_all; // it is one of those of DISC_CANCEL_ALL
    OSSemaphore *pause_semaphore; // the same for a pause
    volatile int *pause_result;
    int pause_requested;
    int pause_tells;
    unsigned short number; // of the request, never 0; a part of its handle
    unsigned char unk_36[0x38 - 0x36];
    int handle; // the index of the slot in the upper half, number in the lower
    int is_active; // from the time the thread has started it until it is over
    int is_taken; // from the time it is asked for until the thread has started it
    int flags; // READ_...
    DiscFile *file;
    int file_kind; // READ_BY_...
    unsigned int file_size;
    unsigned int file_start; // where the file is in file, for one in a package
    int disc_start; // where the file is on the disc
    void (*done)(int event, int handle); // READ_EVENT_...
    int allowance; // how many bytes may be handed over by now, for one with a rate
    unsigned int waited; // the time since the allowance was raised, in ticks
    int is_new; // time isn't set yet
    unsigned char unk_6c[0x70 - 0x6c];
    long long time; // when waited was brought up to date
    long long turn_time; // when it was its turn
    unsigned int read_times[READ_HISTORY_COUNT]; // how long the last pieces took, in ticks
    int read_sizes[READ_HISTORY_COUNT]; // and how large they were
    int read_size; // of the last piece
    int speed; // how many bytes a second that makes, or READ_SPEED_UNKNOWN
    short history_count;
    short history_index; // the next one
    unsigned char unk_dc[0xe0 - 0xdc];
    int unk_e0; // how large the last piece was, or -1 after an error of the disc. Nothing reads this and the next three
    int disc_position; // up to where it has been read, on the disc
    long long read_start; // when the last piece was begun; a new request gets a time that is ten seconds ago
    long long start_time;
    int block_left; // what RS_ioSlotReadBlock still has to read
    int block_position; // from where in file
    unsigned char *block_memory; // and to where
    volatile int size_left;
    volatile int position; // up to where it has been read, in file
    unsigned char *direct_memory; // for READ_DIRECT: where the next piece goes
    int piece_size;
    int error_told; // done has been called for the disc's error
    int had_error;
    unsigned int offset; // these as in ReadRequest
    unsigned int size;
    volatile int loops;
    volatile int loop_offset;
    int loop_count; // 0: for ever
    int loop_number;
    unsigned char *memory;
    int memory_size;
    volatile int is_ring; // when the memory is full, it goes on at its start
    int ring_position; // up to where the memory is free
    unsigned char *memory_end;
    unsigned char *next_memory; // where the next bytes go
    int next_memory_left; // up to the end of the memory
    volatile int memory_left;
    int is_first; // done hasn't been called for READ_EVENT_FIRST yet
    unsigned char *buffer; // or 0
    int buffer_size;
    int wanted_buffer_size; // 0: by its rate
    unsigned char *buffer_end;
    unsigned char *buffer_out; // from here it is handed over
    unsigned char *buffer_in; // and here comes what is read
    int buffered; // how many bytes are in it
    int buffer_free;
    int buffer_out_left; // up to its end
    int buffer_in_left;
    int is_filling; // nothing is handed over until the buffer is full
    int rate; // bytes a second, 0: as fast as it can
    int priority; // the ones with a higher one are read sooner, for one without a rate
    volatile int has_steps;
    int delivered; // how many bytes have been handed over
    int next_step; // done is called when so many bytes have been handed over
    volatile int step;
    void *user;
    int is_busy; // it is its turn
    unsigned char unk_1a4[0x1a8 - 0x1a4];

    ReadSlot();
};

// What the thread is asked for. Nothing in the game sends DISC_CANCEL_ALL, DISC_PAUSE and DISC_RESUME.
enum { DISC_NEW_REQUEST = 0, DISC_CANCEL = 1, DISC_CANCEL_ALL = 2, DISC_PAUSE = 3, DISC_RESUME = 4, DISC_ERROR_OVER = 5 };
enum { DISC_MESSAGE_COUNT = 16, CANCEL_MESSAGE_COUNT = 64 }; // in DiscThread::messages and in cancel_messages
enum { DISC_RESULT_OK = 0, DISC_NO_REQUEST = 2, DISC_NOT_PAUSED = 5 }; // what comes back in DiscMessage::result

// What is sent to the thread.
struct DiscMessage {
    int kind; // DISC_...
    union {
        ReadSlot *slot;
        int handle;
    } u;
    OSSemaphore *semaphore; // is signalled when it is done, or 0
    volatile int *result;
    int tells; // 1: calls done of the request, too
};

struct DiscThread {
    int is_ready;
    int memory_left; // for buffers
    int free_rate; // how many bytes a second each request could get. Nothing reads this and main_thread
    OSThread *main_thread;
    Thread *thread;
    volatile int unk_14; // 1 while RS_gsysstreamStart looks for a slot, with the interrupts off; nothing reads it
    int is_ending; // no new requests; nothing sets it
    DiscMessage *messages; // for new requests, used in turn
    int message_count;
    int next_message;
    OSSemaphore *cancel_semaphore; // for DISC_CANCEL_ALL
    volatile int *cancel_result;
    int cancel_count; // how many are left
    int is_cancelling;
    DVDFileInfo *test_file; // test_info
    int status; // see DVDGetDriveStatus
    int test_offset; // where in it: 0
    int is_waiting; // nothing is read until the disc works again
    int has_error; // other threads ask with RS_ioHasDiscError
    volatile int is_error_over;
    long long error_time; // when has_error was set
    DVDFileInfo test_info; // of a file that is used to find out whether the disc can be read again
    unsigned char unk_94[0x98 - 0x94];
    OSMutex mutex;
    OSMutex read_mutex; // whoever reads has it
    int tells_errors;
    ReadSlot *slots;
    ReadSlot **order; // those that are active; what is read next comes first
    int slot_count;
    int active_count;
    int paused_count;
    int rate_count; // how many have a rate
    volatile int request_count; // that the thread hasn't seen yet
    int rate_sum;
    unsigned char unk_ec[0xf0 - 0xec];
    OSAlarm alarm_room;
    OSAlarm *alarm; // alarm_room while the thread sleeps, else 0
    long long alarm_start; // when it was set, and for how long, in ticks; nothing reads them
    unsigned int alarm_time;

    // Makes the buffer of a request, still empty.
    void RS_makeBuffer(ReadSlot *slot, int size)
    {
        slot->buffer_size = size;
        slot->buffer = (unsigned char *)RS_memAlloc(size, 1);
        slot->buffer_end = slot->buffer + slot->buffer_size;
        slot->buffer_out = slot->buffer_in = slot->buffer;
        slot->buffer_out_left = slot->buffer_in_left = slot->buffer_free = slot->buffer_size;
        slot->buffered = 0;
        memory_left -= slot->buffer_size;
    }
};

extern "C" {

extern DiscThread disc_thread;
extern volatile int next_cancel_message; // the next one of cancel_messages to be used
extern int cancel_message_count; // how many there are
extern int last_drive_status; // the last status of the disc drive
extern DiscMessage *cancel_messages; // for DISC_CANCEL and DISC_ERROR_OVER, used in turn, apart from those for new requests
extern unsigned int ticks_per_second; // ticks of OSGetTick in a second
extern unsigned int ticks_per_millisecond; // and in a millisecond

void RS_ioSlotReset(ReadSlot *slot); // gets a slot ready for a new request
void RS_ioSlotStart(ReadSlot *slot); // starts a request
int RS_ioSlotReadBlock(ReadSlot *slot); // reads its next block; returns whether that worked
int RS_ioSlotGetSpeed(ReadSlot *slot); // how many bytes a second it is read with
void RS_ioSlotDeliver(ReadSlot *slot); // hands over what is in its buffer
int RS_ioSlotReadPiece(ReadSlot *slot); // reads its next piece; returns whether that worked
int RS_ioSlotCheckCancel(ReadSlot *slot); // cancels it if that has been asked for; returns whether it did
int RS_ioSlotRun(ReadSlot *slot); // gives it its turn; returns 0 if the disc can't be read
int RS_ioSlotCanWait(ReadSlot *slot); // whether it has enough in its buffer to wait
void RS_ioSortSlots(); // puts them in the order in which they are read
int RS_ioRunMostUrgent(); // gives the first one its turn; returns 0 if the disc can't be read
void RS_ioThreadMain(void *argument);
void RS_ioSlotCloseFile(ReadSlot *slot); // closes its file
void RS_ioWakeThread(OSAlarm *alarm, OSContext *context); // wakes the thread
void RS_ioDiscReadyAgain(int result, DVDFileInfo *info); // called when the disc can be read again

}

inline ReadSlot::ReadSlot()
{
    is_active = 0;
    is_taken = 0;
    number = 0;
    RS_ioSlotReset(this);
}

// What the disc drive does at the moment.
inline int RS_getDriveStatus()
{
    int status = DVDGetDriveStatus();

    if (status != last_drive_status)
        last_drive_status = status;
    return status;
}

// Whether the disc can't be read with this status.
inline int RS_isDriveInTrouble(int status)
{
    switch (status) {
    case DVD_STATE_FATAL_ERROR:
    case DVD_STATE_NO_DISK:
    case DVD_STATE_COVER_OPEN:
    case DVD_STATE_WRONG_DISK:
    case DVD_STATE_CANCELED:
    case DVD_STATE_RETRY:
        return true;
    }
    return false;
}

// The next of the messages in cancel_messages.
inline DiscMessage *RS_nextCancelMessage()
{
    int were_enabled = OSDisableInterrupts();
    int index = next_cancel_message;

    next_cancel_message = (next_cancel_message + 1) % cancel_message_count;
    OSRestoreInterrupts(were_enabled);
    return &cancel_messages[index];
}

// The smaller of two numbers.
inline int RS_getSmaller(int a, int b)
{
    if (a > b)
        a = b;
    return a;
}

// Finds the slot of a request, or 0.
inline void RS_findSlot(ReadSlot *&result, int handle)
{
    result = 0;

    int number = (unsigned short)handle;
    int index = (unsigned int)handle >> 16;

    if (index >= 0 && index < disc_thread.slot_count) {
        if (number == disc_thread.slots[index].number)
            result = &disc_thread.slots[index];
    }
}

// The same; the slots are locked afterwards.
inline ReadSlot *RS_lockSlot(int handle)
{
    ReadSlot *result = 0;

    OSLockMutex(&disc_thread.mutex);

    int number = (unsigned short)handle;
    int index = (unsigned int)handle >> 16;

    if (index >= 0 && index < disc_thread.slot_count) {
        if (number == disc_thread.slots[index].number)
            result = &disc_thread.slots[index];
    }
    return result;
}

// Brings the time that a request has waited up to date.
inline void RS_addWaited(ReadSlot *slot)
{
    long long now = OSGetTime();

    slot->waited += now - slot->time;
    slot->time = now;
}

// Asks for a request to be cancelled when it is its turn. Returns whether that was possible.
inline int RS_requestCancel(ReadSlot *slot, int tells, OSSemaphore *semaphore, volatile int *result, int is_for_all)
{
    if (!slot->cancel_requested && !slot->is_cancelled && !slot->is_over) {
        slot->cancel_tells = tells;
        slot->cancel_requested = true;
        slot->cancel_is_for_all = is_for_all;
        slot->cancel_semaphore = semaphore;
        slot->cancel_result = result;
        return true;
    }
    return false;
}

// The same for a pause.
inline int RS_requestPause(ReadSlot *slot, int tells, OSSemaphore *semaphore, volatile int *result)
{
    if (!slot->pause_requested && !slot->is_paused) {
        slot->pause_tells = tells;
        slot->pause_semaphore = semaphore;
        slot->pause_requested = true;
        slot->pause_result = result;
        return true;
    }
    return false;
}

// Pauses a request if somebody has asked for that. Returns whether it did.
inline int RS_pauseSlot(ReadSlot *slot)
{
    if (slot->pause_requested) {
        slot->is_paused = true;
        slot->pause_requested = false;
        if (slot->pause_tells)
            slot->done(READ_EVENT_PAUSED, slot->handle);
        if (slot->pause_result)
            *slot->pause_result = DISC_RESULT_OK;
        if (slot->pause_semaphore)
            OSSignalSemaphore(slot->pause_semaphore);
        return true;
    }
    return false;
}

// Lets it go on. Returns whether it was paused.
inline int RS_resumeSlot(ReadSlot *slot)
{
    if (slot->pause_requested || slot->is_paused) {
        slot->is_paused = false;
        slot->pause_requested = false;
        return true;
    }
    return false;
}

// Frees what a request that is over has used.
inline void RS_endSlot(ReadSlot *slot)
{
    if (slot->rate > 0) {
        disc_thread.rate_sum -= slot->rate;
        disc_thread.rate_count--;
    }
    slot->is_active = false;
    if (slot->buffer) {
        RS_memFree(slot->buffer);
        disc_thread.memory_left += slot->buffer_size;
    }
    RS_ioSlotCloseFile(slot);
}

// Cancels a request at once.
inline void RS_cancelSlot(ReadSlot *slot)
{
    slot->is_cancelled = true;
    slot->is_over = true;
    if (slot->cancel_tells)
        slot->done(READ_EVENT_CANCELLED, slot->handle);
    if (slot->cancel_is_for_all)
        disc_thread.cancel_count--;
    RS_endSlot(slot);
}

// Whether nothing can be done for a request at the moment: nothing is due, and there is no room in its buffer.
inline int RS_canWait(const ReadSlot *slot)
{
    int can_wait = false;

    if (slot->allowance == 0 && slot->buffer_size)
        can_wait = slot->buffer_free == 0;
    return can_wait;
}

// How long the thread can sleep, in ticks: until the first of the requests that can wait gets its next allowance. 0: not at all.
//
// BUG: a request that can't wait should give 0, but it is passed over. If another one can wait, the thread sleeps although there is something to read. This
// doesn't come up in the game, where all requests have READ_DIRECT: those never wait.
inline unsigned int RS_getSleepTime()
{
    unsigned int longest = 0;

    for (int i = 0; i < disc_thread.slot_count; i++) {
        ReadSlot *slot = &disc_thread.slots[i];

        if (slot->is_active && RS_canWait(slot))
            longest = slot->waited < longest ? longest : slot->waited;
    }
    if (longest) {
        if (longest < ticks_per_second)
            longest = ticks_per_second - longest;
        else
            longest = 0;
    }
    return longest;
}

// Counts bytes that have been handed over, and tells about them if that is wanted.
inline void RS_tellDelivered(ReadSlot *slot, int size)
{
    if (slot->flags & READ_TELLS_FIRST && slot->is_first) {
        slot->is_first = false;
        slot->done(READ_EVENT_FIRST, slot->handle);
    }
    slot->delivered += size;
    if (slot->has_steps && (unsigned int)slot->delivered >= (unsigned int)slot->next_step) {
        slot->done(READ_EVENT_STEP, slot->handle);
        slot->next_step = slot->delivered + slot->step;
    }
}

#endif
