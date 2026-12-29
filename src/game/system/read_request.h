#ifndef READ_REQUEST_H
#define READ_REQUEST_H

#include "stdlib.h"
#include "movie/video.h"

// What the functions that fill in a ReadRequest share.

enum { READ_MEMORY_SIZE = 0x1800000 }; // how large the memory is taken to be when nobody says it: 24 MB, all that the console has
enum { READ_PRIORITY = 32 }; // of a request, unless RS_readRequestSetPriority gives it another

// Sets all fields to 0, a group of them at a time. The sizes are those of the groups: up to loop_count, up to ring_position, one field each, and has_steps with step.
inline void RS_clearRequest(ReadRequest *request)
{
    RS_memClear(&request->file, 28);
    RS_memClear(&request->memory, 16);
    RS_memClear(&request->rate, 4);
    RS_memClear(&request->priority, 4);
    RS_memClear(&request->wanted_buffer_size, 4);
    RS_memClear(&request->user, 4);
    RS_memClear(&request->has_steps, 8);
}

// A request to read a part of a file once, as fast as it goes. file_kind: READ_..., what file is.
inline void RS_fillRequest(ReadRequest *request, void *file, int file_kind, unsigned int offset, unsigned int size, void *memory)
{
    request->file = file;
    request->file_kind = file_kind;
    request->offset = offset;
    request->size = size;
    request->loops = 0;
    request->memory = memory;
    request->memory_size = READ_MEMORY_SIZE;
    request->is_ring = 0;
    request->priority = READ_PRIORITY;
    request->wanted_buffer_size = 0;
    request->rate = 0;
    request->step = 0;
    request->has_steps = 0;
    request->user = 0;
}

#endif
