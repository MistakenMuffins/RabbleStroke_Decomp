#ifndef MEMORY_SETUP_H
#define MEMORY_SETUP_H

// What RS_vmInit needs, which sets the virtual memory up when the game starts.

#include "system/aram_slots.h"
#include "data/data_manager.h"
#include "system/exception_code.h"
#include "system/memory_heap.h"
#include "system/program_start.h"
#include "system/virtual_memory.h"

enum { VIRTUAL_MEMORY_SIZE = 0x2000000 };
enum { PAGE_TABLE_SIZE = 0x10000 }; // of all groups together. The table begins at a multiple of its size
enum { UNPACK_HEAP_SIZE = 0x10000 }; // the heap for zlib, while the program is unpacked
enum { MIN_VIRTUAL_HEAP_SIZE = 0x4000 }; // if the program leaves less of the virtual memory than this, there is no heap in it
enum { RESTART_SIZE = 256 }; // what is kept when the console is reset
enum { TICK_TIME = 15 }; // milliseconds from one RS_vmAgePages to the next

// The part of the program that is in the virtual memory, packed
struct PackedProgram {
    unsigned int packed_size; // of data alone
    unsigned int size; // when it is unpacked: a whole program file (ProgramHeader)
    unsigned char data[1];
};

extern "C" {

extern unsigned char program_memory_end[]; // where main.dol's own memory ends, behind the stack. The free memory starts higher up, at 0x81000000
extern PackedProgram packed_program;
extern OSAlarm vm_aging_alarm; // calls RS_vmAgePages

void RS_vmAgePages(OSAlarm *alarm, OSContext *context);
void fn_80024314(void **start, void **end); // the memory that a restart has left as it was
void fn_80020ED0(OSAlarm *alarm, unsigned long long start, unsigned long long period, void (*handler)(OSAlarm *, OSContext *)); // calls a function again and again
void *OSInitAlloc(void *start, void *end, int max_heap_count);
int OSCreateHeap(void *start, void *end);
void fn_800215E8(int heap);

}

#endif
