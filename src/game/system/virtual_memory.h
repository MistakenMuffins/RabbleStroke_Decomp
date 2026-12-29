#ifndef VIRTUAL_MEMORY_H
#define VIRTUAL_MEMORY_H

// The game's virtual memory: 32 MB of addresses, most of which are kept in the sound chip's memory (ARAM). A page is brought into a piece of main memory when
// the processor touches it. If no piece is free, the page that was not used for the longest time has to go.

#include "console.h"
#include "math_asm.h"
#include "system/disc_file.h"

typedef unsigned char VirtualPage[VIRTUAL_PAGE_SIZE];

enum { VM_POOL_COUNT = 6, VM_AGE_COUNT = 256 };

struct PhysicalPool;

// A piece of main memory for one page
struct PhysicalPage {
    PhysicalPage *next; // of the same age, or the next free one of its pool
    PhysicalPool *pool;
    unsigned int address; // the virtual page that is in it; 0: none
    unsigned int memory; // where it is, as a physical address, and PAGE_IS_LOCKED
    PhysicalPage *prev;
    unsigned char age; // which of vm_page_lists it is in: 0 when it has just been used, then it grows
};

enum { PAGE_IS_LOCKED = 0x10000000 }; // in PhysicalPage::memory: it has to stay, for example while the disc is read into it
#define PAGE_MEMORY(page) ((page)->memory & 0x0fffffff)

// Main memory that was given to the virtual memory in one go
struct PhysicalPool {
    PhysicalPage *pages; // one for each piece of memory, in the order of their addresses
    PhysicalPage *free; // the first one without a virtual page
    unsigned short count;
    unsigned short used_count; // how many have a virtual page
    unsigned int memory; // a physical address; 0: there is no such pool
    volatile int is_being_removed; // RS_vmRemovePool wants it empty: no page gets locked in it any more
};

struct PageList {
    PhysicalPage *first;
    PhysicalPage *last;
};

// What the processor reads to translate an address: its page table has 1024 groups of eight. That is one entry for each page of the virtual memory
// (RS_getPageEntry), so no page ever takes the entry of another.
struct PageTableEntry {
    unsigned int tag; // PAGE_ENTRY_VALID and which virtual page it is
    unsigned int memory; // the physical page, and flags
};

enum { PAGE_TABLE_GROUP_COUNT = 1024, PAGE_TABLE_GROUP_SIZE = 8 };
enum { PAGE_ENTRY_VALID = 0x80000000 };
enum { PAGE_ENTRY_READ_ONLY = 3 }; // in PageTableEntry::memory

enum { VM_SEGMENT = 7 }; // the upper four bits of all addresses of the virtual memory

enum { PROGRAM_TEXT_COUNT = 7, PROGRAM_DATA_COUNT = 11 };

// The start of a program file (.dol): where its sections are in the file, where they go in memory, and how big they are. The part of the game that runs in
// the virtual memory is such a file.
struct ProgramHeader {
    unsigned int text_offset[PROGRAM_TEXT_COUNT];
    unsigned int data_offset[PROGRAM_DATA_COUNT];
    unsigned int text_address[PROGRAM_TEXT_COUNT]; // 0: there is no such section
    unsigned int data_address[PROGRAM_DATA_COUNT];
    unsigned int text_size[PROGRAM_TEXT_COUNT];
    unsigned int data_size[PROGRAM_DATA_COUNT];
    unsigned int bss_address;
    unsigned int bss_size;
};

typedef volatile PageTableEntry PageTableGroup[PAGE_TABLE_GROUP_SIZE];

extern "C" {

extern PageTableGroup *page_table_groups;
extern unsigned int vm_aram_size; // how many bytes of ARAM there are for pages
extern unsigned int vm_heap_start; // a heap can have the virtual memory from here
extern unsigned int vm_heap_end; // to here
extern unsigned short only_copy_slot_count; // how many pages of ARAM hold something that is not in main memory (SLOT_ONLY_COPY in aram_slots.h)
extern int is_pool_waiting; // RS_vmRemovePool waits for a locked page; RS_vmUnlockPage clears it
extern int program_zlib_heap; // the heap that zlib gets its memory from while the program is unpacked
extern PhysicalPool vm_pools[VM_POOL_COUNT];
extern PageList vm_page_lists[VM_AGE_COUNT]; // the pages in use

void RS_vmUnlinkSlot(int slot); // takes a slot out of the list it is in
int RS_vmWritePageBack(PhysicalPage *page); // writes a page back to ARAM; 0 if that has no room
// Brings a page into main memory, and returns its physical address. is_written: the processor may write to it; is_new: what was in it doesn't matter;
// is_locked: it has to stay; except_address: the page with this address must not go for it, -1: any may.
unsigned int RS_vmLoadPage(unsigned int address, int is_written, int is_new, int is_locked, int except_address);
void RS_vmEvictPage(unsigned int address); // writes a page back to ARAM and frees its main memory; address: where the page starts, here and for the next one
void RS_vmDiscardPage(unsigned int address); // throws away what is in a page
int RS_vmMovePage(PhysicalPage **page, int needs_lock); // moves a page to the main memory of another pool; *page stays the old one
void RS_vmSetPageWritten(unsigned int address); // lets the processor write to a page from now on
void RS_vmOnDataException(int error, OSContext *context, ...); // these two handle the exceptions
void RS_vmOnInstructionException(int error, OSContext *context, ...);
unsigned int RS_programGetRange(const ProgramHeader *program, unsigned int *end); // the addresses that a program takes
void RS_programCopy(const ProgramHeader *program); // copies it there
void *RS_programZalloc(void *user, unsigned int count, unsigned int size); // these two are for zlib
void RS_programZfree(void *user, void *memory);

}

// The entry for a virtual address: the lower ten bits of the page's number say which group, the next three which entry of it.
inline volatile PageTableEntry *RS_getPageEntry(unsigned int address)
{
    volatile PageTableEntry *group = page_table_groups[address >> 12 & (PAGE_TABLE_GROUP_COUNT - 1)];

    return &group[address >> 22 & (PAGE_TABLE_GROUP_SIZE - 1)];
}

// The piece of main memory that a virtual page is in, or 0. address: where the page starts
inline PhysicalPage *RS_findPhysicalPage(unsigned int address)
{
    for (int i = 0; i < VM_POOL_COUNT; i++) {
        for (unsigned int page = 0; page < vm_pools[i].count; page++) {
            if (vm_pools[i].pages[page].address == address)
                return &vm_pools[i].pages[page];
        }
    }
    return 0;
}

// Takes a page out of the list of its age.
inline void RS_unlinkPage(PhysicalPage *page)
{
    if (!page->prev)
        vm_page_lists[page->age].first = page->next;
    else
        page->prev->next = page->next;
    if (page->next)
        page->next->prev = page->prev;
    else
        vm_page_lists[page->age].last = page->prev;
}

// Puts it at the start of the list of another age.
inline void RS_linkPage(PhysicalPage *page, unsigned char age)
{
    page->age = age;
    page->next = vm_page_lists[page->age].first;
    if (page->next)
        vm_page_lists[page->age].first->prev = page;
    else
        vm_page_lists[page->age].last = page;
    page->prev = 0;
    vm_page_lists[page->age].first = page;
}

// Takes a page out of the list of its age and gives it back to its pool.
inline void RS_freePage(PhysicalPage *page)
{
    RS_unlinkPage(page);
    page->address = 0;
    page->next = page->pool->free;
    page->pool->free = page;
    page->pool->used_count--;
}

// Gives a pool its memory and makes the list of its free pages, which starts at pages.
inline void RS_setUpPool(PhysicalPool *pool, PhysicalPage *pages, unsigned int memory, unsigned int count)
{
    pool->pages = pages;
    pool->memory = memory;
    pool->count = count;
    pool->used_count = 0;
    pool->free = pages;
    pool->is_being_removed = false;

    unsigned int i;
    unsigned int page_memory = memory;

    for (i = 1; i < count; i++) {
        pool->pages[i - 1].pool = pool;
        pool->pages[i - 1].next = &pages[i];
        pool->pages[i - 1].memory = page_memory;
        page_memory += VIRTUAL_PAGE_SIZE;
        pool->pages[i - 1].address = 0;
    }
    pool->pages[i - 1].pool = pool;
    pool->pages[i - 1].next = 0;
    pool->pages[i - 1].memory = page_memory;
    pool->pages[i - 1].address = 0;
}

#endif
