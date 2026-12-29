#ifndef ARAM_SLOTS_H
#define ARAM_SLOTS_H

// Where the pages of the virtual memory (virtual_memory.h) are in the sound chip's memory: it is divided into slots of the size of a page.

#include "sound_hardware.h"
#include "common.h"
#include "console.h"
#include "system/virtual_memory.h"

enum { SLOT_NONE = 0xffff };
enum { VIRTUAL_PAGE_SHIFT = 12 }; // VIRTUAL_PAGE_SIZE is 2 to the power of this

// What a slot holds: the upper four bits of AramSlot::state. Each state but SLOT_TAKEN has a list.
enum {
    SLOT_FREE = 0x0000,
    SLOT_ONLY_COPY = 0x4000, // a page that is not in main memory
    SLOT_COPY = 0x8000, // the same as main memory has
    SLOT_OLD_COPY = 0xc000, // of a page that has been written to in main memory since
    SLOT_TAKEN = 0xf000, // in no list, while it is being filled
    SLOT_STATE = 0xf000
};

struct AramSlot {
    unsigned short next; // these two: other slots with the same state, or SLOT_NONE
    unsigned short prev;
    unsigned short state;
    unsigned int address; // the virtual page that is in it
};

enum { PAGE_ENTRY_USED = 0x100, PAGE_ENTRY_CHANGED = 0x80 }; // in PageTableEntry::memory: the processor sets them when it uses the page, or writes to it

// Where the virtual memory starts. No memory chip is at this address. It is the last 32 MB below 0x80000000, where the real main memory begins, so a virtual
// address never looks like a real one. The game program is linked to run there (0x7F200000 and on), so the number is fixed when the program is built. An
// address minus this gives the number of its page.
enum { VIRTUAL_MEMORY_START = 0x7e000000 }; // VM_SEGMENT, and the last 32 MB of that
enum { VIRTUAL_PAGE_COUNT = 0x2000 };

extern "C" {

extern unsigned int aram_slot_start; // where the slots start in the sound chip's memory
extern AramSlot *aram_slot_list;
extern unsigned short first_free_slot; // the first slot of each list: SLOT_FREE
extern unsigned short first_old_copy_slot; // SLOT_OLD_COPY
extern unsigned short first_copy_slot; // SLOT_COPY
extern unsigned short first_only_copy_slot; // SLOT_ONLY_COPY
extern unsigned short old_copy_slot_count; // how many are SLOT_OLD_COPY (only_copy_slot_count: how many are SLOT_ONLY_COPY)
extern unsigned short free_slot_count; // and SLOT_FREE
extern unsigned short *page_slots; // the slot of each virtual page, or SLOT_NONE
extern volatile unsigned int aging_pool; // where RS_vmAgePages goes on: the pool
extern volatile unsigned int aging_page; // and the page in it
extern unsigned char *page_age_limits; // the highest age that each virtual page can get. A low one keeps it in main memory for longer

int RS_vmTakeSlot(); // takes a slot for a page that has none; SLOT_NONE if there is none left

}

#define SLOT_ADDRESS(slot) (aram_slot_start + ((slot) << VIRTUAL_PAGE_SHIFT)) // in the sound chip's memory
#define VIRTUAL_PAGE(address) (((address) - VIRTUAL_MEMORY_START) / VIRTUAL_PAGE_SIZE)

// Puts a slot at the start of the list of a state. first: the variable that holds the start of that list. Whoever uses it counts the slots and sets page_slots.
#define LINK_SLOT(slot, first, new_state)                                                                                                                       \
    aram_slot_list[slot].state = (aram_slot_list[slot].state & ~SLOT_STATE) | (new_state);                                                                          \
    aram_slot_list[slot].next = first;                                                                                                                            \
    aram_slot_list[slot].prev = SLOT_NONE;                                                                                                                        \
    if (first != SLOT_NONE)                                                                                                                                     \
        aram_slot_list[first].prev = slot;                                                                                                                        \
    first = slot

// Two registers of the console, which its wiring puts at fixed addresses. Past the processor's cache, since a register has to be read and written directly.
//   VM_INTERRUPT_MASK (0xCC003004)   which parts of the console may interrupt the processor, one bit for each
//   VM_DSP_CONTROL (0xCC00500A)      the sound chip's control register: which of its interrupts are waiting, among other things
#define VM_INTERRUPT_MASK (*(volatile unsigned int *)OSPhysicalToUncached(0x0C003004))
#define VM_DSP_CONTROL (*(volatile unsigned short *)OSPhysicalToUncached(0x0C00500A))
enum { VM_INTERRUPT_DSP = 0x40 }; // in the mask
enum { VM_DSP_AI_INTERRUPT = 0x08, VM_DSP_AR_INTERRUPT = 0x20, VM_DSP_INTERRUPT = 0x80 }; // in the control register: writing a 1 takes the interrupt back

// Copies a page between main memory and the sound chip's memory and waits for the end of it. No interrupt may come from that: the handler of the library would
// take the copy for one of its own. type: ARAM_DIR_MRAM_TO_ARAM or ARAM_DIR_ARAM_TO_MRAM.
static inline void RS_copyPage(unsigned int type, unsigned int main_address, unsigned int aram_address)
{
    unsigned int mask = VM_INTERRUPT_MASK;
    VM_INTERRUPT_MASK = mask & ~VM_INTERRUPT_DSP;
    fn_8001FFE8();
    while (ARGetDMAStatus())
        ;
    int was_requested = (VM_DSP_CONTROL & VM_DSP_AR_INTERRUPT) != 0;
    fn_8001FFE8();
    ARStartDMA(type, main_address, aram_address, VIRTUAL_PAGE_SIZE);
    while (ARGetDMAStatus())
        ;
    if (!was_requested)
        VM_DSP_CONTROL = (VM_DSP_CONTROL & ~(VM_DSP_AI_INTERRUPT | VM_DSP_AR_INTERRUPT | VM_DSP_INTERRUPT)) | VM_DSP_AR_INTERRUPT;
    fn_8001FFE8();
    VM_INTERRUPT_MASK = mask;
}

#endif
