#ifndef PAUSE_MEMORY_H
#define PAUSE_MEMORY_H

// The memory of the pause screen: the end of the buffer for the commands of the graphics chip, the buffer that textures are read from the disc into, and
// two textures of the level. What was in the textures is saved before and put back at the end.

// Stands in front of the memory that was given away and of that which is free; they lie one after the other.
struct PauseBlock {
    union {
        struct {
            PauseBlock *previous;
            PauseBlock *next;
            unsigned int size; // in bytes, with this header
            int is_free;
            int is_last;
        };
        unsigned char bytes[0x20];
    };
};

// What was in a part of the memory before.
struct SavedMemory {
    SavedMemory *next;
    SavedMemory *previous;
    unsigned int size; // of data
    void *place;
    unsigned char data[1]; // the real length is size
};

struct PausePool {
    union {
        PauseBlock *blocks;
        unsigned char *memory;
    };
    unsigned int used_size; // so much is divided into blocks
    unsigned int size;
    SavedMemory *saved;
    int is_on;
};

enum { PAUSE_POOL_COUNT = 4 };

struct PausePools {
    PausePool pools[PAUSE_POOL_COUNT]; // the texture streaming's buffer, the graphics chip's, the texture tpool00 and that of the level's part
    void *pixels; // the memory of the second one, from RS_gfxFifoTakeMemory
};

extern "C" {

extern PausePools pause_pools;

int RS_pausePoolGrow(PausePool *pool, unsigned int size); // divides more of the memory into blocks; returns 0 if there is not enough
void RS_pausePoolsAddTextureMemory(); // takes the buffer of the texture streaming, if that can give it away
unsigned int RS_gfxFifoGetSize(); // how large the buffer for the commands of the graphics chip is now
void *RS_gfxFifoTakeMemory(unsigned int size); // takes some of it, from its end; 0 if it was taken too often

}

#endif
