#include "arcade/arcade.h"
#include "graphics/side_pictures.h"
#include "graphics_library.h"
#include "levels/level.h"

extern "C" {

// Gives out a piece of the memory. If there is not enough, waits until the graphics chip has finished with the frames before; returns 0 if that can't help, because
// of the marks or because the memory is too small. frame: the number of the frame, see FrameMemory::RS_isCurrent.
void *RS_frameMemoryAlloc(FrameMemory *memory, unsigned int size, unsigned int *frame)
{
    void *message;
    unsigned char *piece;
    unsigned int used;
    unsigned int left;
    unsigned char *end;
    bool sends_token;

    if (size >= memory->size)
        return 0;

    int were_enabled = OSDisableInterrupts();

    if (memory->RS_getFree() <= size) {
        if (memory->free_start >= memory->free_end) {
            // The rest up to the end is too small, but there is a second free piece at the start.
            left = memory->free_end - memory->start;
            if (left > size)
                goto from_start;
            if (memory->first_mark) { // more than up to here never gets free
                left = memory->first_mark->position - memory->start;
                if (left <= size) {
give_up:
                    OSRestoreInterrupts(were_enabled);
                    return 0;
                }
            }
            memory->free_start = memory->start;
        } else if (memory->first_mark) {
            unsigned char *mark = memory->first_mark->position;

            if (mark >= memory->free_end) {
                left = mark - memory->free_start;
            } else {
                left = memory->RS_getEnd() - memory->free_start;
                if (left <= size)
                    left = mark - memory->start;
            }
            if (left <= size)
                goto give_up;
        }
        memory->wanted_size = size;
        memory->needs_whole = 1;

        // How much gets free when the chip has finished with the frames that it has. If that is not enough, it also has to tell when it has finished with what this frame
        // has used so far.
        used = 0;
        end = memory->free_end;
        for (int i = memory->first_frame; i != memory->next_frame; i = (unsigned char)((i + 1) % FRAME_MEMORY_FRAMES)) {
            used += memory->frame_ends[i] - end;
            end = memory->frame_ends[i];
        }

        if (used < size) {
            sends_token = true;
            RS_frameMemoryEndFrame(memory);
        } else {
            sends_token = false;
        }
        OSRestoreInterrupts(were_enabled);
        if (sends_token) {
            fn_7F63749C();
            fn_7F637B68(0);
            fn_7F6377FC();
        }
        OSReceiveMessage(&memory->queue, &message, OS_MESSAGE_BLOCK);
        were_enabled = OSDisableInterrupts();
        if (memory->RS_getFree() <= size) {
from_start:
            memory->free_start = memory->start + size;
            piece = memory->start;
            goto done;
        }
    }
    piece = memory->free_start;
    memory->free_start += size;
    if (memory->free_start >= memory->RS_getEnd())
        memory->free_start = memory->start + (memory->free_start - memory->RS_getEnd());
done:
    *frame = memory->frame;
    memory->last = piece;
    OSRestoreInterrupts(were_enabled);
    return piece;
}

// How big the biggest piece can be that RS_frameMemoryAlloc gives out now, less 32 bytes. It may have to wait for that until the graphics chip has finished with the frames
// before: RS_frameMemoryGetFreeSize says how much there is without waiting. What the marks keep is not given out.
unsigned int RS_frameMemoryGetLargestFree(FrameMemory *memory)
{
    if (!memory->first_mark) {
        unsigned char *end = memory->RS_getEnd();
        unsigned char *free_start = memory->free_start;
        int before = free_start - memory->start;
        int behind = end - free_start;

        if (behind > before)
            return behind - 32;
        return before - 32;
    }

    unsigned char *mark = memory->first_mark->position;
    unsigned char *free_start = memory->free_start;

    if (free_start < mark)
        return mark - free_start - 32;

    int behind = memory->RS_getEnd() - free_start;
    int before = mark - memory->start;

    if (behind > before)
        return behind - 32;
    if (mark == memory->start)
        return 0;
    return before - 32;
}

// The graphics chip has finished a frame: what it has used of the memory is free again. If somebody waits for memory and there is enough now, he gets a message.
void RS_frameMemoryOnFrameDone(FrameMemory *memory)
{
    void *message;

    if (memory->first_frame == memory->next_frame)
        return;
    memory->free_end = memory->frame_ends[memory->first_frame];
    memory->first_frame = (memory->first_frame + 1) % FRAME_MEMORY_FRAMES;
    if (!memory->wanted_size)
        return;
    if (memory->needs_whole) {
        unsigned int size = memory->RS_getFree();

        if (size <= memory->wanted_size) {
            if (memory->free_end >= memory->free_start)
                return;
            size = memory->free_end - memory->start; // the piece from the start is larger, perhaps
            if (size <= memory->wanted_size)
                return;
        }
        memory->wanted_size = 0;
        OSSendMessage(&memory->queue, &message, OS_MESSAGE_NOBLOCK);
    } else if (memory->RS_getAllFree() > memory->wanted_size) {
        memory->wanted_size = 0;
        OSSendMessage(&memory->queue, &message, OS_MESSAGE_NOBLOCK);
    }
}

// Empties the memory. The locked cache may still be copying into it, so that has to end first.
void RS_frameMemoryClear(FrameMemory *memory)
{
    LCQueueWait(0);
    memory->free_start = memory->start;
    memory->last = 0;
    memory->taken = 0;
    memory->free_end = memory->free_start;
    memory->first_mark = 0;
    memory->next_frame = 0;
    memory->first_frame = memory->next_frame;
    memory->wanted_size = 0;
}

// Empties the memory and takes the last part of it for something else, until RS_frameMemoryGiveBackEnd. Returns 0 if it is not that large.
void *RS_frameMemoryTakeEnd(FrameMemory *memory, unsigned int size)
{
    if (size >= memory->size)
        return 0;
    LCQueueWait(0);

    unsigned int left = memory->whole_size - size;

    memory->free_start = memory->start;
    memory->last = 0;
    memory->free_end = memory->free_start;
    memory->first_mark = 0;
    memory->next_frame = 0;
    memory->first_frame = memory->next_frame;
    memory->wanted_size = 0;
    memory->size = left;
    return memory->taken = memory->start + left;
}

// Gives back what RS_frameMemoryTakeEnd has taken. start is not used.
// BUG: the size is the distance from what was taken to the end of the memory in front of it, which is 0, so the cache keeps it.
void RS_frameMemoryGiveBackEnd(FrameMemory *memory, void *)
{
    LCQueueWait(0);
    DCInvalidateRange(memory->taken, memory->RS_getEnd() - memory->taken);
    memory->size = memory->whole_size;
    memory->taken = 0;
}

// Gives back what is behind end of a piece, if start is the one that was given out last.
void RS_frameMemoryShrinkLast(FrameMemory *memory, const void *start, void *end)
{
    if (start != memory->last)
        return;
    if (end != memory->RS_getEnd())
        memory->free_start = (unsigned char *)end;
    else
        memory->free_start = memory->start;
}

// How much is free in one piece without waiting: up to what the graphics chip still reads or up to the end, less 32 bytes.
unsigned int RS_frameMemoryGetFreeSize(const FrameMemory *memory)
{
    int were_enabled = OSDisableInterrupts();
    unsigned char *end = memory->free_end;
    unsigned char *start = memory->free_start;

    if (start >= end)
        end = memory->RS_getEnd();

    unsigned int size = end - start;

    OSRestoreInterrupts(were_enabled);
    if (size > 32)
        return size - 32;
    return 0;
}

// Sets a mark: what is given out from now on stays until RS_frameMemoryRemoveMark, even if the graphics chip has finished the frame.
void RS_frameMemorySetMark(FrameMemory *memory, FrameMemoryMark *mark)
{
    int were_enabled = OSDisableInterrupts();

    if (!memory->first_mark) {
        memory->first_mark = mark;
        mark->previous = 0;
    } else {
        memory->last_mark->next = mark;
        mark->previous = memory->last_mark;
    }
    memory->last_mark = mark;
    mark->next = 0;
    mark->position = memory->free_start;
    OSRestoreInterrupts(were_enabled);
}

// Removes a mark.
void RS_frameMemoryRemoveMark(FrameMemory *memory, FrameMemoryMark *mark)
{
    int were_enabled = OSDisableInterrupts();

    if (mark->next)
        mark->next->previous = mark->previous;
    else
        memory->last_mark = mark->previous;
    if (mark->previous)
        mark->previous->next = mark->next;
    else
        memory->first_mark = mark->next;
    OSRestoreInterrupts(were_enabled);
}

// All commands for a frame are made: remembers up to where it has used the memory, or up to the first mark.
void RS_frameMemoryEndFrame(FrameMemory *memory)
{
    int were_enabled = OSDisableInterrupts();
    unsigned char next = (memory->next_frame + 1) % FRAME_MEMORY_FRAMES;

    memory->frame_ends[memory->next_frame] = memory->first_mark ? memory->first_mark->position : memory->free_start;
    memory->next_frame = next;
    if (++memory->frame == NO_FRAME_MEMORY)
        memory->frame = 0;
    OSRestoreInterrupts(were_enabled);
}

// Called when the graphics chip has got to a token, which RS_frameMemoryAlloc sends in the middle of a picture if it has no memory left: what was used before it is free again.
void RS_frameMemoryOnToken(u16)
{
    if (frame_memory)
        RS_frameMemoryOnFrameDone(frame_memory);
}

// Makes the memory for what the graphics chip reads in a frame. size: in bytes.
void RS_frameMemoryCreate(int size)
{
    int were_enabled = OSDisableInterrupts();
    FrameMemory *memory = new FrameMemory;

    memory->start = (unsigned char *)RS_memAlloc(size, 6);
    DCInvalidateRange(memory->start, size);
    memory->size = size;
    memory->whole_size = size;
    OSInitMessageQueue(&memory->queue, memory->messages, 1);
    fn_7F637E20(RS_frameMemoryOnToken);
    memory->frame = 0x5555aaaa; // a number that no old piece has
    RS_frameMemoryClear(memory);
    frame_memory = memory;
    OSRestoreInterrupts(were_enabled);
}

// Removes the memory for what the graphics chip reads in a frame.
void RS_frameMemoryFree()
{
    int were_enabled = OSDisableInterrupts();
    FrameMemory *memory = frame_memory;

    if (memory) {
        fn_7F637E20(0);
        LCQueueWait(0);
        RS_memFree(memory->start);
        delete memory;
    }
    frame_memory = 0;
    OSRestoreInterrupts(were_enabled);
}

}
