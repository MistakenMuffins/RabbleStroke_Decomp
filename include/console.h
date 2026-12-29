#ifndef CONSOLE_H
#define CONSOLE_H

// What the game calls in the console's operating system: threads, interrupts, alarms, the caches and the memory.

#include "common.h"
#include "console_memory.h"

// ---- Threads ----

typedef struct OSContext {
    u32 unk_0[102];
    u32 srr0; // the instruction that was interrupted
} OSContext;

typedef struct OSThread {
    double unk_0[99];
} OSThread;

typedef struct OSMutex {
    u32 unk_0[6];
} OSMutex;

typedef struct OSMessageQueue {
    u32 unk_0[7];
    s32 usedCount; // how many messages wait
} OSMessageQueue;

typedef struct OSSemaphore {
    u32 unk_0[3];
} OSSemaphore;

// Calls a function after some time.
typedef struct OSAlarm {
    long long unk_0[5];
} OSAlarm;

enum { OS_MESSAGE_NOBLOCK = 0, OS_MESSAGE_BLOCK = 1 }; // whether to wait for room, or for a message
enum { OS_ERROR_DSI = 2, OS_ERROR_ISI = 3 }; // the first argument of a function for exceptions
#define OS_RESETCODE_RESTART 0x80000000 // a program has started the console again

// ---- The locked cache ----

// The processor can lock half of its data cache and use it as 16 KB of fast memory. It copies blocks of 32 bytes between that and main memory in the
// background.
enum {
    CACHE_SIZE = 0x4000,
    CACHE_BLOCK_SIZE = 32,
    CACHE_BLOCK_COUNT = CACHE_SIZE / CACHE_BLOCK_SIZE,
    CACHE_COPY_BLOCKS = 128 // the most that one copy can take; the processor wants 0 for it
};

// The locked cache as plain memory. Most functions that use it have a struct of their own for what they keep there.
typedef struct LockedCache {
    u8 bytes[CACHE_SIZE];
} LockedCache;

#define LOCKED_CACHE ((LockedCache *)0xe0000000) // the processor's address, not an offset

extern "C" {

int OSDisableInterrupts(); // returns whether they were enabled
int OSRestoreInterrupts(int is_enabled);
int OSEnableInterrupts();

void fn_80020C08(OSAlarm *alarm); // makes one
void fn_80020E68(OSAlarm *alarm, long long time, void (*handler)(OSAlarm *alarm, OSContext *context)); // starts it
void OSCancelAlarm(OSAlarm *alarm);

OSThread *OSGetCurrentThread(void);
s32 OSResumeThread(OSThread *thread);
s32 OSSuspendThread(OSThread *thread); // stops it until OSResumeThread
s32 OSDisableScheduler(void); // no other thread goes on until OSEnableScheduler
s32 OSEnableScheduler(void);
void OSYieldThread(void); // lets another thread of the same priority go on

// The caches. A range is given to main memory (Store), forgotten (Invalidate) or both (Flush); NoSync: without waiting for the end.
void DCInvalidateRange(void *memory, u32 size);
void DCFlushRange(void *memory, u32 size);
void DCStoreRangeNoSync(const void *memory, unsigned int size);
void DCFlushRangeNoSync(void *memory, unsigned int size);
void DCZeroRange(void *memory, u32 size); // clears it in the cache
void ICInvalidateRange(void *memory, unsigned int size); // for instructions

void LCDisable(void); // the locked cache is an ordinary part of the cache again
void LCLoadBlocks(void *cache, const void *memory, u32 count); // main memory to locked cache
void LCStoreBlocks(void *memory, const void *cache, u32 count); // the other way round
u32 fn_80021BA0(void *cache, const void *memory, u32 size); // the same two for any size
u32 fn_80021C4C(void *memory, const void *cache, u32 size); // from the locked cache to memory
int LCQueueWait(int count); // waits until at most this many copies are left
u32 fn_80021CF8(); // how many copies are not done yet

// The memory that nobody has yet goes from fn_80021604 to fn_800215FC; the other two set these ends.
void *fn_800215FC(void); // the upper end
void *fn_80021604(void); // the lower end
void fn_8002160C(void *address);
void fn_80021614(void *address);
extern u32 _stack_end[]; // where the first thread's stack ends
void *OSAllocFromHeap(s32 heap, u32 size);
void OSFreeToHeap(s32 heap, void *memory);

void PPCDisableSpeculation(void);
void PPCHalt(void); // stops the processor for good
void OSDumpContext(OSContext *context); // prints the registers
void OSReport(const char *format, ...); // prints a message for the developers
void OSPanic(const char *file, int line, const char *format, ...); // prints a message and stops the game
u32 fn_8002471C(void); // how the console was started

}

#endif
