#ifndef CONSOLE_MEMORY_H
#define CONSOLE_MEMORY_H

#include "common.h"

// The memory is seen in three places: by its physical address (from 0, as the graphics chip and the disc drive use it), through the processor's cache
// (from 0x80000000), and past the cache (from 0xC0000000).
enum { OS_BASE_CACHED = 0x80000000, OS_BASE_UNCACHED = 0xC0000000 };

#define OSPhysicalToCached(address) ((void *)((unsigned int)(address) + OS_BASE_CACHED))
#define OSPhysicalToUncached(address) ((void *)((unsigned int)(address) + OS_BASE_UNCACHED))
#define OSCachedToPhysical(address) ((unsigned int)(address) - OS_BASE_CACHED)

// What stands at the start of the memory when the game begins.
typedef struct BootMemory {
    u8 unk_0[0xf8];
    u32 bus_clock; // in Hz
} BootMemory;

// The clock of OSGetTick and OSGetTime counts once in four of the bus.
#define OS_BUS_CLOCK (((BootMemory *)OSPhysicalToCached(0))->bus_clock)
#define OS_TIMER_CLOCK (OS_BUS_CLOCK / 4)
#define OSMillisecondsToTicks(time) ((time) * (OS_TIMER_CLOCK / 1000))
#define OSTicksToMilliseconds(ticks) ((ticks) / (OS_TIMER_CLOCK / 1000))

#endif
