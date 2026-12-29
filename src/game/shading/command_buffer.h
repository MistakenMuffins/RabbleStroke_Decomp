#ifndef COMMAND_BUFFER_H
#define COMMAND_BUFFER_H

// The buffer for the commands of the graphics chip while a level runs. The game takes memory for copies of the screen from the end of it, and goes
// on with what is left.

#include "graphics_library.h"

enum { STARTUP_BUFFER_SIZE = 0x10000, STARTUP_BUFFER_MEMORY = STARTUP_BUFFER_SIZE + 0x200 };
enum { BUFFER_SPACE = 64 }; // stays free behind the commands
// The processor waits when less than BUFFER_RESERVE of the buffer is free. It goes on when WHOLE_BUFFER_RESUME of the whole one is free, or half of the
// shortened one.
enum { BUFFER_RESERVE = 0x4000, WHOLE_BUFFER_RESUME = 0x10000 };
enum { SCREEN_COPY_COUNT = 4 };

// level_fifo_state
enum { BUFFER_NONE = 0, BUFFER_WHOLE = 1, BUFFER_SHORTENED = 2 };

extern "C" {

extern GXFifoObj *startup_fifo; // the buffer from before, that of the start of the game
extern unsigned char *level_fifo_memory; // the memory of the buffer
extern unsigned int level_fifo_size; // its size
extern unsigned int shortened_fifo_size; // and what is left of it, while memory has been taken
extern int level_fifo_state; // BUFFER_...
extern GXFifoObj whole_fifo; // the whole buffer
extern GXFifoObj shortened_fifo; // the shortened one
extern unsigned char *taken_fifo_memory[SCREEN_COPY_COUNT]; // the memory that has been taken; 0: none

void RS_gfxFifoSwitch(GXFifoObj *fifo); // changes over to another buffer

}

#endif
