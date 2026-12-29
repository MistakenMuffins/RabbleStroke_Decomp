#include "graphics_library.h"
#include "hud/hud.h"
#include "hud/pause_memory.h"
#include "levels/level.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "shading/command_buffer.h"
#include "shading/renderer_init.h"

// Gives back memory from RS_gfxFifoTakeMemory. The buffer for the commands of the graphics chip only gets it if nothing below it is in use.
void RS_gfxFifoGiveBackMemory(void *pixels)
{
    int found = -1;
    unsigned char *lowest = (unsigned char *)-1;

    for (int i = 0; i < SCREEN_COPY_COUNT; i++) {
        if (taken_fifo_memory[i] && taken_fifo_memory[i] < lowest)
            lowest = taken_fifo_memory[i];
        if (taken_fifo_memory[i] == pixels)
            found = i;
    }
    taken_fifo_memory[found] = 0;

    if (pixels == lowest) {
        lowest = (unsigned char *)-1;
        for (int i = 0; i < SCREEN_COPY_COUNT; i++) {
            if (taken_fifo_memory[i] && taken_fifo_memory[i] < lowest)
                lowest = taken_fifo_memory[i];
        }
        if (lowest == (unsigned char *)-1) {
            DCInvalidateRange(level_fifo_memory, level_fifo_size);
            RS_gfxFifoSwitch(&whole_fifo);
            level_fifo_state = BUFFER_WHOLE;
        } else {
            shortened_fifo_size = lowest - level_fifo_memory - BUFFER_SPACE;
            DCInvalidateRange(level_fifo_memory, shortened_fifo_size);
            fn_7F6357F8(&shortened_fifo, level_fifo_memory, shortened_fifo_size);
            fn_7F6358D4(&shortened_fifo, shortened_fifo_size - BUFFER_RESERVE, shortened_fifo_size / 2);
            RS_gfxFifoSwitch(&shortened_fifo);
        }
    }
}

// Starts the graphics chip with a first buffer for its commands.
void RS_gfxFifoInit()
{
    fn_7F6345FC(RS_memAlloc(STARTUP_BUFFER_MEMORY, 14), STARTUP_BUFFER_SIZE);
    fn_7F63B384(0);
    RS_memClear(taken_fifo_memory, sizeof(taken_fifo_memory));
    RS_consoleResetOnGraphicsStarted();
}

// Makes the buffer for the commands of the graphics chip for a level. The one from the start of the game is not needed any more: the virtual memory
// gets its place.
void RS_gfxFifoSetup(int size)
{
    startup_fifo = fn_7F6360A0();
    RS_vmAddPool(fn_7F635D44(startup_fifo), STARTUP_BUFFER_MEMORY);
    RS_memClear(&whole_fifo, sizeof(whole_fifo));
    RS_memClear(&shortened_fifo, sizeof(shortened_fifo));
    size = (size + 31) & ~31;
    level_fifo_memory = (unsigned char *)RS_memAlloc(size + BUFFER_SPACE, 14);
    fn_7F6357F8(&whole_fifo, level_fifo_memory, size);
    fn_7F6358D4(&whole_fifo, size - BUFFER_RESERVE, size - WHOLE_BUFFER_RESUME);
    RS_gfxFifoSwitch(&whole_fifo);
    level_fifo_size = size;
    level_fifo_state = BUFFER_WHOLE;
}

// Frees the buffer for the commands of the graphics chip after a level, and goes back to the one from the start of the game.
void RS_gfxFifoFree()
{
    RS_memFree(level_fifo_memory);
    RS_vmRemovePool(fn_7F635D44(startup_fifo));
    DCInvalidateRange(fn_7F635D44(startup_fifo), STARTUP_BUFFER_MEMORY);
    RS_gfxFifoSwitch(startup_fifo);
    level_fifo_memory = 0;
    startup_fifo = 0;
    level_fifo_size = 0;
    level_fifo_state = BUFFER_NONE;
}

// Takes memory for a copy of the screen from the end of the buffer for the commands of the graphics chip. Returns 0 if there are SCREEN_COPY_COUNT already.
void *RS_gfxFifoTakeMemory(unsigned int size)
{
    void *result;

    for (unsigned int i = 0; i < SCREEN_COPY_COUNT; i++) {
        if (!taken_fifo_memory[i]) {
            unsigned char *buffer;
            unsigned char *memory;

            // The memory comes from the end, and the commands get what is left, without BUFFER_SPACE.
            if (level_fifo_state == BUFFER_WHOLE) {
                unsigned int offset = level_fifo_size;
                unsigned int left = offset - size;

                offset = left;
                left -= BUFFER_SPACE - 31;
                shortened_fifo_size = left & ~31;
                buffer = level_fifo_memory;
                memory = buffer + offset;
            } else {
                unsigned int offset = shortened_fifo_size;
                unsigned int left = offset - size;

                offset = left;
                left -= BUFFER_SPACE - 31;
                shortened_fifo_size = left & ~31;
                buffer = level_fifo_memory;
                memory = buffer + offset;
            }
            fn_7F6357F8(&shortened_fifo, level_fifo_memory, shortened_fifo_size);
            fn_7F6358D4(&shortened_fifo, shortened_fifo_size - BUFFER_RESERVE, shortened_fifo_size / 2);
            RS_gfxFifoSwitch(&shortened_fifo);
            level_fifo_state = BUFFER_SHORTENED;
            taken_fifo_memory[i] = memory;
            result = memory;
            goto end;
        }
    }
    result = 0;
end:
    return result;
}

// Returns how large the buffer for the commands of the graphics chip is now.
unsigned int RS_gfxFifoGetSize()
{
    if (level_fifo_state == BUFFER_NONE)
        return 0;
    return level_fifo_state == BUFFER_WHOLE ? level_fifo_size : shortened_fifo_size;
}

// Changes over to another buffer for the commands of the graphics chip: waits until it has done the ones in the old buffer.
void RS_gfxFifoSwitch(GXFifoObj *fifo)
{
    LCQueueWait(0);
    void *base = fn_7F635D44(fifo);
    DCInvalidateRange(base, fn_7F635D4C(fifo));
    RS_frameQueueWaitForIdle();
    GXFifoObj *cpu_fifo = fn_7F6360A0();
    GXFifoObj *gp_fifo = fn_7F6360A8();
    fn_7F635B80(cpu_fifo);
    fn_7F635C7C(gp_fifo);
    fn_7F6358E0(fifo);
    fn_7F635A08(fifo);
}

// Clears what is added for the smaller pictures of textures.
void RS_lodBiasesClear()
{
    RS_memClear(&lod_biases, sizeof(lod_biases));
}

// Sets what is added for the smaller pictures of textures.
void RS_lodBiasesSet(const TextureLodBiases *biases)
{
    RS_memCopy(&lod_biases, biases, sizeof(lod_biases));
}

// Returns what is added for the smaller pictures of textures.
TextureLodBiases *RS_lodBiasesGet()
{
    return &lod_biases;
}
