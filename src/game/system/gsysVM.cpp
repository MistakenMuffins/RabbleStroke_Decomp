#include "audio/audio.h"
#include "data/data_manager.h"
#include "data/zip_stream.h"
#include "levels/level.h"
#include "models/model.h"
#include "console.h"
#include "shading/command_buffer.h"
#include "system/aram_slots.h"
#include "system/exception_code.h"
#include "system/memory_heap.h"
#include "system/memory_setup.h"
#include "system/virtual_memory.h"

enum { PAGE_COUNT_EACH_TIME = 128, OLDEST_AGE = 255 }; // for RS_vmAgePages

// The bits of DSISR, in which the processor says why an address could not be used
enum { CAUSE_NO_TRANSLATION = 0x40000000, CAUSE_PROTECTED = 0x08000000, CAUSE_IS_WRITE = 0x02000000 };

// The virtual memory starts at 0x7E000000: VIRTUAL_MEMORY_START in aram_slots.h says why that is a fixed number. VIRTUAL_PAGE counts the pages from there.
#define VIRTUAL_PAGES ((volatile VirtualPage *)VIRTUAL_MEMORY_START) // all pages of the virtual memory

extern "C" {

// Takes a slot for a page of the virtual memory that has none in the sound chip's memory: a free one, else one whose page is in main memory anyway. Of those
// the ones that are out of date go first. Returns SLOT_NONE if there is none.
int RS_vmTakeSlot()
{
    int slot;

    if (first_free_slot != SLOT_NONE) {
        slot = first_free_slot;
        first_free_slot = aram_slot_list[slot].next;
        if (first_free_slot != SLOT_NONE)
            aram_slot_list[first_free_slot].prev = SLOT_NONE;
        free_slot_count--;
    } else if (first_old_copy_slot != SLOT_NONE) {
        page_slots[VIRTUAL_PAGE(aram_slot_list[first_old_copy_slot].address)] = SLOT_NONE;
        slot = first_old_copy_slot;
        first_old_copy_slot = aram_slot_list[slot].next;
        if (first_old_copy_slot != SLOT_NONE)
            aram_slot_list[first_old_copy_slot].prev = SLOT_NONE;
        old_copy_slot_count--;
    } else if (first_copy_slot != SLOT_NONE) {
        page_slots[VIRTUAL_PAGE(aram_slot_list[first_copy_slot].address)] = SLOT_NONE;
        slot = first_copy_slot;
        first_copy_slot = aram_slot_list[slot].next;
        if (first_copy_slot != SLOT_NONE)
            aram_slot_list[first_copy_slot].prev = SLOT_NONE;
    } else {
        return SLOT_NONE;
    }

    aram_slot_list[slot].state |= SLOT_TAKEN;
    return slot;
}

// Takes a slot of the sound chip's memory out of the list it is in.
void RS_vmUnlinkSlot(int slot)
{
    unsigned short *first = 0;
    AramSlot *entry = &aram_slot_list[slot];

    if ((entry->state & SLOT_STATE) == SLOT_TAKEN)
        return;

    switch (entry->state & SLOT_STATE) {
    case SLOT_FREE:
        free_slot_count--;
        break;
    case SLOT_OLD_COPY:
        old_copy_slot_count--;
        break;
    }

    if (entry->prev != SLOT_NONE) {
        aram_slot_list[entry->prev].next = entry->next;
    } else {
        switch (entry->state & SLOT_STATE) {
        case SLOT_FREE:
            first = &first_free_slot;
            break;
        case SLOT_ONLY_COPY:
            first = &first_only_copy_slot;
            break;
        case SLOT_COPY:
            first = &first_copy_slot;
            break;
        case SLOT_OLD_COPY:
            first = &first_old_copy_slot;
            break;
        }
        *first = entry->next;
    }
    if (entry->next != SLOT_NONE)
        aram_slot_list[entry->next].prev = entry->prev;

    if ((entry->state & SLOT_STATE) != SLOT_FREE)
        page_slots[VIRTUAL_PAGE(entry->address)] = SLOT_NONE;
    if ((entry->state & SLOT_STATE) == SLOT_ONLY_COPY)
        only_copy_slot_count--;
}

// Makes the pages of the virtual memory in main memory older, 128 of them each time (an alarm calls this): those that were used since the last time begin anew at 0, all
// others get older by 2, up to the limit that each page has (page_age_limits). An odd age means that the sound chip's memory has the same, so that the page can go without
// being written.
void RS_vmAgePages(OSAlarm *, OSContext *)
{
    PhysicalPool *pool = &vm_pools[aging_pool];
    PhysicalPage *page;
    unsigned int i = 0;

    if (!pool->count || pool->count <= aging_page)
        goto next_pool;
    page = &pool->pages[aging_page];

    do {
        if (page->address) {
            volatile PageTableEntry *entry = RS_getPageEntry(page->address);
            unsigned int age = page->age;

            if (entry->memory & PAGE_ENTRY_USED) {
                entry->memory &= ~PAGE_ENTRY_USED;
                RS_FORGET_TRANSLATION(page->address);
                page->age = 0;
            } else if (age <= OLDEST_AGE - 2) {
                page->age += 2;
            }
            if (!(entry->memory & PAGE_ENTRY_CHANGED) && page_slots[VIRTUAL_PAGE(page->address)] != SLOT_NONE)
                page->age |= 1;
            if (page->age > page_age_limits[VIRTUAL_PAGE(page->address)])
                page->age = page_age_limits[VIRTUAL_PAGE(page->address)];

            if (age != page->age) {
                if (page->prev)
                    page->prev->next = page->next;
                else
                    vm_page_lists[age].first = page->next;
                if (page->next)
                    page->next->prev = page->prev;
                else
                    vm_page_lists[age].last = page->prev;

                page->next = vm_page_lists[page->age].first;
                if (page->next)
                    vm_page_lists[page->age].first->prev = page;
                else
                    vm_page_lists[page->age].last = page;
                page->prev = 0;
                vm_page_lists[page->age].first = page;
            }
        }
        page++;
        aging_page++;
        if (aging_page >= pool->count) {
        next_pool:
            do {
                pool++;
                aging_pool++;
                if (aging_pool >= VM_POOL_COUNT) {
                    aging_pool = 0;
                    pool = vm_pools;
                }
            } while (!pool->count);
            aging_page = 0;
            page = pool->pages;
        }
        i++;
    } while (i < PAGE_COUNT_EACH_TIME);
}

// Writes a page back to the sound chip's memory, if that does not have the same yet, so that its main memory can be used for another. Returns 0 if there is no slot
// left for it.
int RS_vmWritePageBack(PhysicalPage *page)
{
    unsigned int memory = PAGE_MEMORY(page);
    int slot = page_slots[VIRTUAL_PAGE(page->address)];
    int old_slot = slot;
    int is_new = slot == SLOT_NONE;

    if (is_new) {
        slot = RS_vmTakeSlot();
        if (slot == old_slot)
            return 0;
    }

    volatile PageTableEntry *entry = RS_getPageEntry(page->address);

    entry->tag = 0;
    fn_8001FFE8();
    RS_FORGET_TRANSLATION(page->address);
    RS_SYNC();

    if ((entry->memory & PAGE_ENTRY_CHANGED) || is_new) {
        DCFlushRange(OSPhysicalToCached(memory), VIRTUAL_PAGE_SIZE);
        RS_copyPage(ARAM_DIR_MRAM_TO_ARAM, memory, SLOT_ADDRESS(slot));
    }

    unsigned int address = page->address;
    RS_vmUnlinkSlot(slot);
    LINK_SLOT(slot, first_only_copy_slot, SLOT_ONLY_COPY);
    page_slots[VIRTUAL_PAGE(address)] = slot;
    aram_slot_list[slot].address = address;
    only_copy_slot_count++;
    return 1;
}

// Moves a page to the list of another age, if it is not the first one there already.
static inline void RS_setAge(PhysicalPage *page, unsigned char age)
{
    if (page->age != age || page->prev) {
        if (page->prev)
            page->prev->next = page->next;
        else
            vm_page_lists[page->age].first = page->next;
        if (page->next)
            page->next->prev = page->prev;
        else
            vm_page_lists[page->age].last = page->prev;
        RS_linkPage(page, age);
    }
}

// Brings a page of the virtual memory into main memory: finds a place for it, writes the page back that was there, copies the new one from the sound chip's memory
// (unless is_new), and makes the entry with which the processor translates its address. Returns the physical address. For a page without
// a slot (it is new, or was thrown away) nothing is copied: it starts with what its main memory had before.
unsigned int RS_vmLoadPage(unsigned int address, int is_written, int is_new, int is_locked, int except_address)
{
    volatile PageTableEntry *entry = RS_getPageEntry(address);
    PhysicalPage *page;
    PhysicalPage **free = 0;
    PhysicalPool *skipped[VM_POOL_COUNT]; // UNUSED: filled below, but never read
    int skipped_count = 0;

    // a free place; for a page that has to stay, only in a pool that stays
    for (int i = 0; i < VM_POOL_COUNT; i++) {
        if (vm_pools[i].count) {
            if (vm_pools[i].free && (!is_locked || !vm_pools[i].is_being_removed)) {
                vm_pools[i].used_count++;
                free = &vm_pools[i].free;
                break;
            }
            skipped[skipped_count++] = &vm_pools[i];
        }
    }

    if (free) {
        page = *free;
        *free = page->next;
    } else {
        // else the one that was not used for the longest time, but not the page of except_address: that is the instruction which needs the new page
        except_address &= ~(VIRTUAL_PAGE_SIZE - 1);
        for (int age = VM_AGE_COUNT - 1; age >= 0; age--) {
            for (page = vm_page_lists[age].last; page; page = page->prev) {
                if (!(page->memory & PAGE_IS_LOCKED) && page->address != except_address && (!page->pool->is_being_removed || !is_locked))
                    goto found;
            }
        }
        OSReport("*** FATAL VM ERROR: Out of physical memory (used or locked).\n");
        PPCHalt();
    }
found:
    unsigned int memory = PAGE_MEMORY(page);

    address &= ~(VIRTUAL_PAGE_SIZE - 1);

    if (page->address) {
        if (!RS_vmWritePageBack(page)) {
            OSReport("*** FATAL VM ERROR: Out of ARAM memory.\n");
            PPCHalt();
        }
        RS_setAge(page, 0);
    } else {
        RS_linkPage(page, 0);
    }
    page->address = address;

    DCInvalidateRange(OSPhysicalToCached(memory), VIRTUAL_PAGE_SIZE);
    ICInvalidateRange(OSPhysicalToCached(memory), VIRTUAL_PAGE_SIZE);

    int slot = page_slots[VIRTUAL_PAGE(address)];
    if (slot != SLOT_NONE) {
        if (!is_new)
            RS_copyPage(ARAM_DIR_ARAM_TO_MRAM, memory, SLOT_ADDRESS(slot));
        if (!is_written) {
            RS_vmUnlinkSlot(slot);
            LINK_SLOT(slot, first_copy_slot, SLOT_COPY);
            page_slots[VIRTUAL_PAGE(address)] = slot;
            aram_slot_list[slot].address = address;
        } else {
            RS_vmUnlinkSlot(slot);
            // LINK_SLOT with the count in between
            aram_slot_list[slot].state = (aram_slot_list[slot].state & ~SLOT_STATE) | SLOT_OLD_COPY;
            aram_slot_list[slot].next = first_old_copy_slot;
            aram_slot_list[slot].prev = SLOT_NONE;
            old_copy_slot_count++;
            if (first_old_copy_slot != SLOT_NONE)
                aram_slot_list[first_old_copy_slot].prev = slot;
            first_old_copy_slot = slot;
            page_slots[VIRTUAL_PAGE(address)] = slot;
            aram_slot_list[slot].address = address;
        }
    }

    entry->memory = memory;
    if (!is_written)
        entry->memory |= PAGE_ENTRY_READ_ONLY;
    entry->tag = PAGE_ENTRY_VALID | (address & 0x0fffffff) >> 22;
    fn_8001FFE8();
    RS_FORGET_TRANSLATION(address);
    RS_SYNC();

    if (is_locked)
        page->memory |= PAGE_IS_LOCKED;
    return memory;
}

// The first write to a page of the virtual memory: lets the processor write to it from now on. What the sound chip's memory has of it is out of date.
void RS_vmSetPageWritten(unsigned int address)
{
    volatile PageTableEntry *entry = RS_getPageEntry(address);

    entry->tag &= ~PAGE_ENTRY_VALID;
    fn_8001FFE8();
    entry->memory &= ~PAGE_ENTRY_READ_ONLY;
    fn_8001FFE8();
    entry->tag |= PAGE_ENTRY_VALID;
    fn_8001FFE8();
    RS_FORGET_TRANSLATION(address);
    RS_SYNC();

    int slot = page_slots[VIRTUAL_PAGE(address)];

    if (slot != SLOT_NONE) {
        unsigned int page = address & ~(VIRTUAL_PAGE_SIZE - 1);

        RS_vmUnlinkSlot(slot);
        aram_slot_list[slot].state = aram_slot_list[slot].state & ~SLOT_STATE | SLOT_OLD_COPY;
        aram_slot_list[slot].next = first_old_copy_slot;
        aram_slot_list[slot].prev = SLOT_NONE;
        old_copy_slot_count++;
        if (first_old_copy_slot != SLOT_NONE)
            aram_slot_list[first_old_copy_slot].prev = slot;
        first_old_copy_slot = slot;
        page_slots[VIRTUAL_PAGE(page)] = slot;
        aram_slot_list[slot].address = page;
    }
}

// Called for a data exception of the processor, by fn_8003D190 (RS_vmSetDataExceptionFunction). The game has touched a page of the virtual memory that is not in
// main memory, or has written to one for the first time. Anything else stops the game.
//
// The processor keeps the cause and the address of a data exception in two registers of its own, DSISR and DAR: RS_GET_EXCEPTION_CAUSE and
// RS_GET_EXCEPTION_ADDRESS read them.
void RS_vmOnDataException(int error, OSContext *context, ...)
{
    if (error == OS_ERROR_DSI) {
        unsigned int address;
        unsigned int cause;

        RS_GET_EXCEPTION_CAUSE(cause);
        RS_GET_EXCEPTION_ADDRESS(address);

        if (cause & CAUSE_NO_TRANSLATION) {
            if (address >> 28 == VM_SEGMENT) {
                RS_vmLoadPage(address, (cause & CAUSE_IS_WRITE) != 0, false, false, context->srr0);
                return;
            }
        } else if ((cause & (CAUSE_PROTECTED | CAUSE_IS_WRITE)) == (CAUSE_PROTECTED | CAUSE_IS_WRITE)) {
            if (address >> 28 == VM_SEGMENT) {
                RS_vmSetPageWritten(address);
                return;
            }
        }
        OSDumpContext(context);
        if (cause & CAUSE_IS_WRITE)
            OSReport("*** DSI Exception: Instruction at 0x%08x wrote to memory at 0x%08x\n", context->srr0, address);
        else
            OSReport("*** DSI Exception: Instruction at 0x%08x read from memory at 0x%08x\n", context->srr0, address);
    }
    PPCHalt();
}

// Called for an instruction exception of the processor, by fn_8003D2D0 (RS_vmSetInstructionExceptionFunction). The next instruction is in a page of the virtual
// memory that is not in main memory: brings that in. Anything else stops the game.
void RS_vmOnInstructionException(int error, OSContext *context, ...)
{
    if (error == OS_ERROR_ISI) {
        if (context->srr0 >> 28 == VM_SEGMENT) {
            RS_vmLoadPage(context->srr0, false, false, false, -1);
            return;
        }
        OSDumpContext(context);
        OSReport("*** ISI Exception: Illegal instruction fetch at 0x%08x\n", context->srr0);
    }
    PPCHalt();
}

// Moves a page into other main memory: a free piece of any other pool, with needs_lock only of one in which pages may be locked.
// *page stays the old one, which is not freed here. Returns false if no pool has room.
//
// BUG: used_count of the other pool isn't raised, though it goes down when the page is freed there. So RS_vmGetFreeSize says too much after such a move.
int RS_vmMovePage(PhysicalPage **page, int needs_lock)
{
    for (unsigned int i = 0; i < VM_POOL_COUNT; i++) {
        PhysicalPool *pool = &vm_pools[i];
        PhysicalPage *target;

        if ((*page)->pool != pool && pool->count && (target = vm_pools[i].free) && (!needs_lock || !vm_pools[i].is_being_removed)) {
            vm_pools[i].free = target->next;
            target->address = (*page)->address;
            RS_linkPage(target, (*page)->age);
            RS_memCopy(OSPhysicalToCached(target->memory), OSPhysicalToCached((*page)->memory), VIRTUAL_PAGE_SIZE);

            volatile PageTableEntry *entry = RS_getPageEntry(target->address);
            unsigned int tag = entry->tag;

            entry->tag = 0;
            fn_8001FFE8();
            RS_FORGET_TRANSLATION(target->address);
            RS_SYNC();
            entry->tag = tag & ~PAGE_ENTRY_VALID;
            entry->memory = entry->memory & (VIRTUAL_PAGE_SIZE - 1) | target->memory; // the flags are where the place in the page would be
            fn_8001FFE8();
            entry->tag = tag;
            return true;
        }
    }
    return false;
}

// Locks a page of the virtual memory in main memory, brings it in if needed, and returns its physical address. is_new: what was in it doesn't matter.
void *RS_vmLockPage(void *page, int is_new)
{
    int were_enabled = OSDisableInterrupts();
    PhysicalPage *found = RS_findPhysicalPage((unsigned int)page);
    unsigned int memory;

    if (found) {
        // BUG: RS_vmMovePage doesn't say where the page is now, so found is still the old piece of main memory. That one gets locked and returned,
        // while the processor already uses the new one.
        if (found->pool->is_being_removed && !RS_vmMovePage(&found, true))
            OSPanic("d:/Projects/gc/Rogue3/prog/src/gsys/gsysVM.cpp", 1570,
                    "*** Locking a page required a physical remapping of memory. The remapping was NOT successful\n");
        found->memory |= PAGE_IS_LOCKED;
        memory = PAGE_MEMORY(found);
    } else {
        memory = RS_vmLoadPage((unsigned int)page, false, is_new, true, -1);
    }
    OSRestoreInterrupts(were_enabled);
    return (void *)memory;
}

// Writes a page of the virtual memory back to ARAM, unless it is locked, and frees the main memory that it took.
void RS_vmEvictPage(unsigned int address)
{
    int were_enabled = OSDisableInterrupts();
    PhysicalPage *page = RS_findPhysicalPage(address);

    if (page && !(page->memory & PAGE_IS_LOCKED) && RS_vmWritePageBack(page)) {
        RS_freePage(page);
    }
    OSRestoreInterrupts(were_enabled);
}

// Throws away what is in a page of the virtual memory, unless it is locked: its main memory and its slot in the sound chip's memory are free again.
void RS_vmDiscardPage(unsigned int address)
{
    int were_enabled = OSDisableInterrupts();
    PhysicalPage *page = RS_findPhysicalPage(address);

    if (page) {
        if (page->memory & PAGE_IS_LOCKED) {
            OSRestoreInterrupts(were_enabled);
            return;
        }
        RS_getPageEntry(address)->tag = 0;
        fn_8001FFE8();
        RS_FORGET_TRANSLATION(address);
        RS_SYNC();
        RS_freePage(page);
    }

    int slot = page_slots[VIRTUAL_PAGE(address)];

    if (slot != SLOT_NONE) {
        RS_vmUnlinkSlot(slot);
        // SLOT_FREE is 0.
        unsigned int state = aram_slot_list[slot].state;
        state &= ~SLOT_STATE;
        aram_slot_list[slot].state = state;
        aram_slot_list[slot].next = first_free_slot;
        aram_slot_list[slot].prev = SLOT_NONE;
        free_slot_count++;
        if (first_free_slot != SLOT_NONE)
            aram_slot_list[first_free_slot].prev = slot;
        first_free_slot = slot;
    }
    OSRestoreInterrupts(were_enabled);
}

// Gives main memory to the virtual memory: its pages come first, and the list of them behind. Returns how many pages it is good for, 0 if it is too small or
// there are too many pools already.
int RS_vmAddPool(void *memory, int size)
{
    int were_enabled = OSDisableInterrupts();

    for (unsigned int i = 0; i < VM_POOL_COUNT; i++) {
        if (!vm_pools[i].memory) {
            unsigned int start = ((unsigned int)memory + VIRTUAL_PAGE_SIZE - 1) & ~(VIRTUAL_PAGE_SIZE - 1);
            unsigned int usable = (size - (start - (unsigned int)memory)) & ~(VIRTUAL_PAGE_SIZE - 1);
            unsigned int count = usable / (VIRTUAL_PAGE_SIZE + sizeof(PhysicalPage));
            VirtualPage *whole_pages = (VirtualPage *)start;
            PhysicalPage *pages = (PhysicalPage *)whole_pages[count];

            if (count) {
                DCInvalidateRange((void *)start, usable);
                ICInvalidateRange((void *)start, usable);
                RS_setUpPool(&vm_pools[i], pages, OSCachedToPhysical(start), count);
            }
            OSRestoreInterrupts(were_enabled);
            return count;
        }
    }
    OSRestoreInterrupts(were_enabled);
    return 0;
}

// Takes main memory back that RS_vmAddPool was given, and waits until no page in it is locked. Pages go back to ARAM or, if that has no room, into other main
// memory. Returns false if there is no room there either: the pool stays, with the pages that are left.
int RS_vmRemovePool(void *pages)
{
    int were_enabled = OSDisableInterrupts();
    unsigned int memory = (OSCachedToPhysical(pages) + VIRTUAL_PAGE_SIZE - 1) & ~(VIRTUAL_PAGE_SIZE - 1);

    for (unsigned int i = 0; i < VM_POOL_COUNT; i++) {
        if (vm_pools[i].memory == memory) {
            PhysicalPool *pool = &vm_pools[i];
            unsigned int page;

            pool->is_being_removed = true;
            for (page = 0; page < pool->count; page++) {
                if (pool->pages[page].address && pool->pages[page].memory & PAGE_IS_LOCKED) {
                    is_pool_waiting = true;
                    OSRestoreInterrupts(were_enabled);
                    RS_loadingWait(0, &is_pool_waiting, false);
                    were_enabled = OSDisableInterrupts();
                }
            }
            for (page = 0; page < pool->count; page++) {
                if (pool->pages[page].address) {
                    if (pool->pages[page].memory & PAGE_IS_LOCKED)
                        OSPanic("d:/Projects/gc/Rogue3/prog/src/gsys/gsysVM.cpp", 1926,
                                "*** Fatal: Locked pages detected while removing physical memory from VM system.\n");
                    if (!RS_vmWritePageBack(&pool->pages[page])) {
                        PhysicalPage *moved = &pool->pages[page];

                        if (!RS_vmMovePage(&moved, false)) {
                            OSRestoreInterrupts(were_enabled);
                            return false;
                        }
                    }
                    RS_freePage(&pool->pages[page]);
                }
            }
            pool->pages = 0;
            pool->free = 0;
            pool->count = 0;
            pool->used_count = 0;
            pool->memory = 0;
            break;
        }
    }
    OSRestoreInterrupts(were_enabled);
    return true;
}

// The addresses that a program takes, from the returned one up to *end. Each section is rounded up to whole blocks of the cache.
unsigned int RS_programGetRange(const ProgramHeader *program, unsigned int *end)
{
    unsigned int first = 0xffffffff;
    unsigned int last = 0;
    int i;

    for (i = 0; i < PROGRAM_TEXT_COUNT; i++) {
        if (program->text_address[i]) {
            unsigned int start = program->text_address[i];
            if (start < first)
                first = start;
            unsigned int e = start + (program->text_size[i] + 31 & ~31);
            if (e > last)
                last = e;
        }
    }
    for (i = 0; i < PROGRAM_DATA_COUNT; i++) {
        if (program->data_address[i]) {
            unsigned int start = program->data_address[i];
            if (start < first)
                first = start;
            unsigned int e = start + (program->data_size[i] + 31 & ~31);
            if (e > last)
                last = e;
        }
    }
    unsigned int start = program->bss_address;
    if (start < first)
        first = start;
    unsigned int e = start + (program->bss_size + 31 & ~31);
    if (e > last)
        last = e;
    *end = last;
    return first;
}

// Copies the program that has been unpacked to where it runs, in the virtual memory, and clears its .bss. The caches are written back, since the processor has to
// find the new instructions.
void RS_programCopy(const ProgramHeader *program)
{
    const char *file = (const char *)program;
    unsigned int i;
    unsigned int size;

    for (i = 0; i < PROGRAM_TEXT_COUNT; i++) {
        if (program->text_address[i]) {
            size = program->text_size[i] + 31 & ~31;
            OSReport("Copying %d bytes of text section data to 0x%08x...\n", size, program->text_address[i]);
            RS_memCopy((void *)program->text_address[i], &file[program->text_offset[i]], size);
            DCFlushRange((void *)program->text_address[i], size);
            ICInvalidateRange((void *)program->text_address[i], size);
        }
    }
    for (i = 0; i < PROGRAM_DATA_COUNT; i++) {
        if (program->data_address[i]) {
            size = program->data_size[i] + 31 & ~31;
            OSReport("Copying %d bytes of data section data to 0x%08x...\n", size, program->data_address[i]);
            RS_memCopy((void *)program->data_address[i], &file[program->data_offset[i]], size);
            DCFlushRange((void *)program->data_address[i], size);
        }
    }
    if (program->bss_size) {
        OSReport("Clearing VM BSS area at 0x%08x (%d)...\n", program->bss_address, program->bss_size);
        DCZeroRange((void *)program->bss_address, program->bss_size);
        DCFlushRange((void *)program->bss_address, program->bss_size);
    }
    OSReport("VM Data copy finished.\n");
}

}

// Shares the sound chip's memory out in slots, with a list of those that are free. Behind them it makes the table that has the slot of each virtual page. Returns how
// much main memory both take.
inline unsigned int RS_setUpSlots(AramSlot *slots, unsigned int aram_start, unsigned int aram_size, unsigned int virtual_size)
{
    unsigned int count, i;

    aram_slot_start = aram_start;
    vm_aram_size = aram_size;
    aram_slot_list = slots;
    count = aram_size / VIRTUAL_PAGE_SIZE;
    slots[0].prev = SLOT_NONE;
    slots[0].state = SLOT_FREE;
    for (i = 1; i < count; i++) {
        slots[i - 1].next = i;
        slots[i].prev = i - 1;
        slots[i].state = SLOT_FREE;
    }
    first_free_slot = 0;
    aram_slot_list[i - 1].next = SLOT_NONE;
    first_old_copy_slot = first_copy_slot = first_only_copy_slot = SLOT_NONE;
    only_copy_slot_count = 0;
    free_slot_count = count;
    old_copy_slot_count = 0;
    page_slots = (unsigned short *)&slots[count];
    virtual_size /= VIRTUAL_PAGE_SIZE;
    for (i = 0; i < virtual_size; i++)
        page_slots[i] = SLOT_NONE;
    OSReport("ARAM management at 0x%08x, effective address ARAM mapping at 0x%08x\n", aram_slot_list, page_slots);
    return (count * sizeof(AramSlot) + virtual_size * sizeof(unsigned short) + 31) & ~31;
}

// Empties a group of the page table.
inline void RS_clearPageGroup(volatile PageTableEntry *entry)
{
    for (int i = 0; i < PAGE_TABLE_GROUP_SIZE; i++, entry++)
        entry->tag = 0;
}

// Empties the page table and has the processor use it. From here on RS_vmOnDataException and RS_vmOnInstructionException are called when a page of the virtual
// memory is not in main memory.
inline void RS_setUpPageTable(PageTableGroup *table)
{
    int were_enabled = OSDisableInterrupts();
    unsigned int i;

    RS_vmSetDataExceptionFunction(RS_vmOnDataException);
    RS_vmSetInstructionExceptionFunction(RS_vmOnInstructionException);
    page_table_groups = table;
    for (i = 0; i < PAGE_TABLE_GROUP_COUNT; i++)
        RS_clearPageGroup(page_table_groups[i]);
    fn_8001FFE8();
    unsigned int address = OSCachedToPhysical(page_table_groups);
    RS_SET_SEGMENT(VM_SEGMENT, 0);
    RS_SET_PAGE_TABLE(address);
    for (i = 0; i < VIRTUAL_PAGE_COUNT; i++)
        RS_FORGET_TRANSLATION(VIRTUAL_MEMORY_START + i * VIRTUAL_PAGE_SIZE);
    fn_8001FFE8();
    OSRestoreInterrupts(were_enabled);
}

extern "C" {

// Sets the virtual memory up and puts the game's program into it.
//
// Main memory from the start of the arena on: the list of the pages (PhysicalPage), the slots, the slot of each virtual page, the highest age of each virtual page, the
// page table, and main_memory_size bytes for the pages. The arena starts behind all that in the end. If there is room before the page table, it becomes a second pool.
//
// From the end of the arena down: 256 bytes that are kept when the console is reset, a heap for zlib, a copy of the packed program, and the place that it is unpacked to.
// The program is copied from there into the virtual memory, and its pages are written to the sound chip's memory. Only the 256 bytes stay, the rest is cleared for the
// heap.
//
// UNUSED: unk_r3, never read. RS_memInit gives MemorySettings::unk_8, an empty text.
void RS_vmInit(const char *unk_r3, unsigned int aram_start, unsigned int aram_size, unsigned int main_memory_size)
{
    int i;

    fn_80021614(program_memory_end);

    unsigned int low = (unsigned int)fn_80021604();
    unsigned int high = (unsigned int)fn_800215FC();

    OSReport("--- GSYS VM init ---\nOriginal arena: 0x%08x - 0x%08x\n", low, high);
    high -= RESTART_SIZE;
    RS_restartMemorySet((void *)high, RESTART_SIZE);
    fn_8002160C((void *)high);

    // What was kept by the last reset, or a filler
    void *saved_start;
    void *saved_end;

    fn_80024314(&saved_start, &saved_end);
    if (saved_start && saved_end)
        RS_memCopy((void *)high, saved_start, RESTART_SIZE);
    else
        RS_memSet((void *)high, 0xf5, RESTART_SIZE);

    PackedProgram *packed = &packed_program;
    unsigned int packed_size = packed->packed_size;
    unsigned int size = packed->size;

    OSReport("Found compressed VM data at %08x (%d bytes)\n", packed, packed_size);
    if (program_linked_data != program_linked_data_end)
        OSReport("Found boot user data at %08x (%d bytes)\n", program_linked_data, program_linked_data_end - program_linked_data);

    unsigned int heap = high - UNPACK_HEAP_SIZE;
    unsigned int source = (heap - packed_size) & ~31;
    unsigned int target = (source - size) & ~31;

    // BUG: packed_size does not count the two sizes at the start, so the last eight bytes of the packed data are not copied, and zlib gets what happens to be
    // in memory there. In this program those are zlib's checksum and what the last 28 bytes of the program are made from: its last number (1.0f) and 24 zeros
    // that nothing uses. Nobody looks at what inflate returns.
    RS_memCopy((void *)source, packed, packed_size);
    source = (unsigned int)((PackedProgram *)source)->data;

    unsigned int count = main_memory_size / VIRTUAL_PAGE_SIZE;

    low = (low + VIRTUAL_PAGE_SIZE - 1) & ~(VIRTUAL_PAGE_SIZE - 1);
    OSReport("VM memory management table is at 0x%08x\n", low);

    unsigned int pages = low;

    low += count * sizeof(PhysicalPage);
    low += RS_setUpSlots((AramSlot *)low, aram_start, aram_size, VIRTUAL_MEMORY_SIZE);
    fn_80020C08(&vm_aging_alarm);
    for (i = 0; i < VM_AGE_COUNT; i++) {
        vm_page_lists[i].first = 0;
        vm_page_lists[i].last = 0;
    }
    aging_pool = 0;
    aging_page = 0;
    page_age_limits = (unsigned char *)low;
    for (i = 0; i < VIRTUAL_PAGE_COUNT; i++)
        page_age_limits[i] = 255;
    low += VIRTUAL_PAGE_COUNT;

    unsigned int page_table = (low + PAGE_TABLE_SIZE - 1) & ~(PAGE_TABLE_SIZE - 1);
    unsigned int memory;

    page_table_groups = (PageTableGroup *)page_table;
    memory = OSCachedToPhysical(page_table) + PAGE_TABLE_SIZE;
    page_table += PAGE_TABLE_SIZE;
    RS_memSet(fn_80021604(), 0, pages - (unsigned int)fn_80021604());
    DCFlushRange(fn_80021604(), pages - (unsigned int)fn_80021604());
    RS_memSet((void *)page_table, 0, main_memory_size);
    DCFlushRange((void *)page_table, main_memory_size);
    for (i = 1; i < VM_POOL_COUNT; i++) {
        vm_pools[i].pages = 0;
        vm_pools[i].free = 0;
        vm_pools[i].count = 0;
        vm_pools[i].used_count = 0;
        vm_pools[i].memory = 0;
    }
    RS_setUpPool(&vm_pools[0], (PhysicalPage *)pages, memory, count);
    RS_setUpPageTable(page_table_groups);
    OSReport("%d bytes of virtual memory setup at 0x%08x using %d bytes of physical memory at 0x%08x\n", VIRTUAL_MEMORY_SIZE, VIRTUAL_MEMORY_START, main_memory_size, memory);
    fn_80020ED0(&vm_aging_alarm, OSGetTick(), OSMillisecondsToTicks(TICK_TIME), RS_vmAgePages);
    OSReport("VM physical page priority evaluation active.\n");

    unsigned int gap = (unsigned int)page_table_groups - ((low + VIRTUAL_PAGE_SIZE - 1) & ~(VIRTUAL_PAGE_SIZE - 1));

    if (gap) {
        OSReport("Adding %d bytes of physcial memory to VM system (PageTable gap)...\n", gap);
        // BUG: gap begins at the next whole page, but this gets low itself and takes the way to that page off once more: one page is lost, unless
        // low is the start of a page itself.
        RS_vmAddPool((void *)low, gap);
    }
    OSReport("Decompressing VM data... (%d bytes -> %d bytes)\n", packed_size, size);

    unsigned int heap_end = heap + UNPACK_HEAP_SIZE;

    program_zlib_heap = OSCreateHeap(OSInitAlloc((void *)heap, (void *)heap_end, 1), (void *)heap_end);

    z_stream stream;

    stream.avail_in = packed_size;
    stream.avail_out = size;
    stream.next_in = (Bytef *)source;
    stream.zalloc = RS_programZalloc;
    stream.zfree = RS_programZfree;
    stream.opaque = 0;
    stream.next_out = (Bytef *)target;
    inflateInit(&stream);
    inflate(&stream, Z_SYNC_FLUSH);
    inflateEnd(&stream);
    fn_800215E8(program_zlib_heap);

    unsigned int end;
    unsigned int first = RS_programGetRange((ProgramHeader *)target, &end);
    unsigned int page = first & ~(VIRTUAL_PAGE_SIZE - 1);

    RS_programCopy((ProgramHeader *)target);

    unsigned int last = end;

    // All of the program goes to the sound chip's memory: the main memory is free for the pages that are needed first.
    for (; page < last; page += VIRTUAL_PAGE_SIZE)
        RS_vmEvictPage(page);
    // What lies before the program is for a heap, if that is large enough.
    if (first - VIRTUAL_MEMORY_START + 1 > MIN_VIRTUAL_HEAP_SIZE) {
        vm_heap_start = VIRTUAL_MEMORY_START;
        vm_heap_end = first & ~31;
        OSReport("User VM heap reserved from 0x%08x to 0x%08x\n", vm_heap_start, vm_heap_end);
    } else {
        vm_heap_start = vm_heap_end = 0;
    }

    low = (unsigned int)OSPhysicalToCached(memory + main_memory_size);

    fn_80021614((void *)low);
    OSReport("Truncated arena: 0x%08x - 0x%08x\n", low, high);
    // Clears what is left of the arena, before and behind what the linker has put into it (program_linked_data).
    if (low != (unsigned int)program_linked_data) {
        unsigned int length = (unsigned int)program_linked_data - low;

        RS_memSet((void *)low, 0, length);
        DCFlushRange((void *)low, length);
    }
    if (high != (unsigned int)program_linked_data_end) {
        unsigned int length = high - (unsigned int)program_linked_data_end;

        RS_memSet((void *)program_linked_data_end, 0, length);
        DCFlushRange((void *)program_linked_data_end, length);
    }
    OSReport("--- GSYS VM init done ---\n");

    // Clears the part of the stack that is not in use, but for the lowest word of the stack. No interrupt may come meanwhile: it would use that part.
    // BUG: the length counts from the lowest word, not from behind it, so the word at the stack pointer is cleared, too. That is this function's link to the
    // stack of its caller, which nothing reads any more.
    int were_enabled = OSDisableInterrupts();
    unsigned int stack;

    RS_GET_STACK(stack);
    RS_memSet(_stack_end + 1, 0, stack - (unsigned int)_stack_end);
    OSRestoreInterrupts(were_enabled);
}

// How long the pages of a piece of the virtual memory should stay in main memory: priority 0 like any other page, 255 for as long as possible. What is stored
// is the highest age that they can get, and the oldest pages go first.
void RS_vmSetPriority(void *memory, unsigned int size, int priority)
{
    unsigned int page = VIRTUAL_PAGE((unsigned int)memory);
    unsigned int end = VIRTUAL_PAGE((unsigned int)memory + size + VIRTUAL_PAGE_SIZE - 1);
    int were_enabled = OSDisableInterrupts();

    for (; page < end; page++)
        page_age_limits[page] = 255u - priority;
    OSRestoreInterrupts(were_enabled);
}

// Touches all pages that should stay in main memory for longer than others, which brings them in.
//
// Reading one byte of a page is enough: if the page is not in main memory, the processor raises an exception, and RS_vmOnDataException brings it in.
void RS_vmTouchPriorityPages()
{
    for (int i = 0; i < VIRTUAL_PAGE_COUNT; i++) {
        if (page_age_limits[i] != 255)
            VIRTUAL_PAGES[i][0];
    }
}

// Unlocks a page that RS_vmLockPage has locked. If RS_vmRemovePool waits, it can go on.
void RS_vmUnlockPage(void *page)
{
    int were_enabled = OSDisableInterrupts();
    PhysicalPage *found = RS_findPhysicalPage((unsigned int)page);

    // BUG: found is 0 if the page is not in main memory, and that is not tested.
    found->memory &= ~PAGE_IS_LOCKED;
    is_pool_waiting = false;
    OSRestoreInterrupts(were_enabled);
}

// Writes a piece of the virtual memory back to ARAM and frees the main memory that it took.
void RS_vmEvict(void *memory, unsigned int size)
{
    unsigned int end = (unsigned int)memory + size;

    for (unsigned int page = (unsigned int)memory & ~(VIRTUAL_PAGE_SIZE - 1); page < end; page += VIRTUAL_PAGE_SIZE)
        RS_vmEvictPage(page);
}

// Throws away what is in a piece of the virtual memory: all pages that are whole in it.
void RS_vmDiscard(void *memory, unsigned int size)
{
    unsigned int end = ((unsigned int)memory + size) & ~(VIRTUAL_PAGE_SIZE - 1);

    for (unsigned int page = ((unsigned int)memory + VIRTUAL_PAGE_SIZE - 1) & ~(VIRTUAL_PAGE_SIZE - 1); page < end; page += VIRTUAL_PAGE_SIZE)
        RS_vmDiscardPage(page);
}

// zlib's zalloc while the program is unpacked
void *RS_programZalloc(void *user, unsigned int count, unsigned int size)
{
    return OSAllocFromHeap(program_zlib_heap, count * size);
}

// zlib's zfree while the program is unpacked
void RS_programZfree(void *user, void *memory)
{
    OSFreeToHeap(program_zlib_heap, memory);
}

// The part of the virtual memory that the program leaves for a heap
void RS_vmGetHeapRange(unsigned int *start, unsigned int *end)
{
    *start = vm_heap_start;
    *end = vm_heap_end;
}

// How many more bytes the virtual memory has room for: pieces of main memory without a page, and ARAM but for what is only there; 64 KB are kept back.
unsigned int RS_vmGetFreeSize()
{
    int count = 0;
    int used_count = 0;
    int were_enabled = OSDisableInterrupts();

    for (int i = 0; i < VM_POOL_COUNT; i++) {
        count += vm_pools[i].count;
        used_count += vm_pools[i].used_count;
    }
    int size = (count - used_count) * VIRTUAL_PAGE_SIZE + (vm_aram_size - only_copy_slot_count * VIRTUAL_PAGE_SIZE) - 0x10000;
    OSRestoreInterrupts(were_enabled);
    if (size < 0)
        return 0;
    return size;
}

// Has a function of the game called for data (DSI) exceptions in the virtual memory.
//
// When something goes wrong, the processor itself jumps to a fixed place at the start of main memory, a different one for each kind of exception. For this kind
// it is 0x300, which a program sees at 0x80000300 (EXCEPTION_CODE in exception_code.h).
void RS_vmSetDataExceptionFunction(ExceptionFunction function)
{
    int were_enabled = OSDisableInterrupts();
    unsigned int first;

    data_exception_function = function;
    first = EXCEPTION_CODE(EXCEPTION_DSI)[CODE_FIRST];
    EXCEPTION_CODE(EXCEPTION_DSI)[CODE_FIRST] = BRANCH(CODE_FIRST * sizeof(Instruction), CODE_HANDLER * sizeof(Instruction));
    RS_memCopy(&EXCEPTION_CODE(EXCEPTION_DSI)[CODE_HANDLER], fn_8003D28C, HANDLER_LENGTH * sizeof(Instruction));
    EXCEPTION_CODE(EXCEPTION_DSI)[CODE_OLD_FIRST] = first;
    EXCEPTION_CODE(EXCEPTION_DSI)[CODE_GO_ON] = BRANCH(CODE_GO_ON * sizeof(Instruction), CODE_SECOND * sizeof(Instruction));
    EXCEPTION_CODE(EXCEPTION_DSI)[CODE_CALL] = BRANCH(&EXCEPTION_CODE(EXCEPTION_DSI)[CODE_CALL], fn_8003D264);
    DCFlushRange(EXCEPTION_CODE(EXCEPTION_DSI), EXCEPTION_CODE_SIZE);
    ICInvalidateRange(EXCEPTION_CODE(EXCEPTION_DSI), EXCEPTION_CODE_SIZE);
    OSRestoreInterrupts(were_enabled);
}

// The same for instruction (ISI) exceptions. Their place is 0x400, which a program sees at 0x80000400.
void RS_vmSetInstructionExceptionFunction(ExceptionFunction function)
{
    int were_enabled = OSDisableInterrupts();
    unsigned int first;

    instruction_exception_function = function;
    first = EXCEPTION_CODE(EXCEPTION_ISI)[CODE_FIRST];
    EXCEPTION_CODE(EXCEPTION_ISI)[CODE_FIRST] = BRANCH(CODE_FIRST * sizeof(Instruction), CODE_HANDLER * sizeof(Instruction));
    RS_memCopy(&EXCEPTION_CODE(EXCEPTION_ISI)[CODE_HANDLER], fn_8003D3CC, HANDLER_LENGTH * sizeof(Instruction));
    EXCEPTION_CODE(EXCEPTION_ISI)[CODE_OLD_FIRST] = first;
    EXCEPTION_CODE(EXCEPTION_ISI)[CODE_GO_ON] = BRANCH(CODE_GO_ON * sizeof(Instruction), CODE_SECOND * sizeof(Instruction));
    EXCEPTION_CODE(EXCEPTION_ISI)[CODE_CALL] = BRANCH(&EXCEPTION_CODE(EXCEPTION_ISI)[CODE_CALL], fn_8003D3A4);
    DCFlushRange(EXCEPTION_CODE(EXCEPTION_ISI), EXCEPTION_CODE_SIZE);
    ICInvalidateRange(EXCEPTION_CODE(EXCEPTION_ISI), EXCEPTION_CODE_SIZE);
    OSRestoreInterrupts(were_enabled);
}

}
