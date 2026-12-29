#ifndef SOUND_HARDWARE_H
#define SOUND_HARDWARE_H

// What the game calls for the memory of the sound chip (ARAM) and the output to the speakers.

#include "console.h"

// A copy between main memory and ARAM that waits for its turn
typedef struct ARQ_REQUEST {
    u32 unk_0;
    u32 owner;
    u32 type; // ARAM_DIR_
    u32 priority; // ARQ_PRIORITY_
    u32 source;
    u32 dest;
    u32 length;
    void (*callback)(struct ARQ_REQUEST *request);
} ARQ_REQUEST;

enum { ARAM_DIR_MRAM_TO_ARAM = 0, ARAM_DIR_ARAM_TO_MRAM = 1 };
enum { ARQ_PRIORITY_HIGH = 1 };

extern "C" {

void fn_800321D0(u8 *stack); // starts the output
void (*AIRegisterDMACallback(void (*callback)(void)))(void); // called when a part has been played; returns the one before
void AIStopDMA(void);
void AISetStreamVolLeft(u8 volume);
void fn_800321A4(u8 volume); // the right side

u32 ARInit(u32 *block_lengths, u32 block_count);
u32 ARGetBaseAddress(void); // where the part begins that the game may use
u32 ARGetDMAStatus(void); // not 0: a copy runs
void ARStartDMA(u32 type, u32 main_address, u32 aram_address, u32 length);
void ARQInit(void);
void ARQPostRequest(ARQ_REQUEST *request, u32 owner, u32 type, u32 priority, u32 source, u32 dest, u32 length, void (*callback)(ARQ_REQUEST *request));

}

#endif
