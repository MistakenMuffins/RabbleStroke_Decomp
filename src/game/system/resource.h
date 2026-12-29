#ifndef RESOURCE_H
#define RESOURCE_H

#include "system/package_start.h"
#include "system/disc_file.h"
#include "models/model.h"
#include "stdlib.h"
#include "system/strings.h"
#include "movie/video.h"

// The packages that everything is loaded from. resource.inf says which there are: a name and a file for each. A package has a tree of folders
// and files, all in one list: a folder is followed by what is in it. What the game asks for by name is searched in one package, or in all that
// are registered.

// Blocks of a BlockPool that stand together. A free run is in the pool's list, which is sorted by place. What a run has is in the entry of its first block.
struct BlockRun {
    unsigned short next; // these two: the number of the first block of another run, or BLOCK_NONE
    unsigned short prev;
    unsigned short count; // of its blocks
    unsigned short unk_6; // 0 for the first one; nothing reads it
};

enum { BLOCK_NONE = 0xffff };

// A pool of blocks of one size, in main.dol.
struct BlockPool {
    BlockRun *runs; // one for each block, and behind them the blocks
    int block_size;
    int blocks_offset; // from runs
    unsigned short count;
    unsigned short first_free; // the run at the start of the list, or BLOCK_NONE
    unsigned short free_count; // of blocks

    BlockPool(int count, int size, int alignment) NAMED(fn_80005028); // alignment: a power of two, for the blocks
};

// What resource.inf has for a package. The game asks for it by name.
struct ResourcePackageEntry {
    char name[24];
    char file_name[40];
};

// A folder or a file in a package.
struct ResourceItem {
    unsigned long long start; // in the package
    unsigned long long size;
    long long packed_size; // -1: it isn't packed. Only such files can be read (_gsysGetData)
    unsigned char flags; // ITEM_IS_FOLDER
    int content_size; // of a folder: the size of its item and of all that follow and belong to it
    char name[128];
};

enum { ITEM_IS_FOLDER = 0x80 };

// A number at the start of a package. The first one is where the items are, the second one how large they are.
struct PackageNumber {
    int unk_0; // probably the upper half of a number with 64 bits, like ResourceItem::start; nothing reads it
    int value;
};

// A package that is registered. What the functions call its id is its address.
struct ResourcePackage {
    DiscFile *file;
    int file_size;
    int start; // of the first item in the file
    int items_size;
    int item_count;
    ResourceItem *items;
    int use_count; // how many of its files are in use
    unsigned char is_used; // whether this place has a package
    char folder[256]; // comes before each name that is searched in it
};

// A file of a package that is in use.
struct Resource {
    ResourcePackage *package;
    ResourceItem *item;
    int unk_8; // 0; nothing reads it
    void *memory; // is freed with it, but nothing sets it to anything but 0
};

// What another thread is asked to do.
struct ResourceJob {
    union {
        char package_name[24]; // JOB_REGISTER
        ResourcePackage *package; // JOB_UNREGISTER
        struct { // JOB_LOAD
            int package; // its id
            void *user;
            char name[128];
        } load;
        Resource *resource; // JOB_UNLOAD
        struct { // JOB_READ
            Resource *resource;
            void *memory;
            unsigned long long offset;
            int size;
        } read;
    } u;
    int kind; // JOB_...
    void (*done)(int result); // called by the other thread with what the function would have returned
    ResourceJob *message; // itself: the thread gets the address of this
};

enum { JOB_REGISTER = 0, JOB_UNREGISTER = 1, JOB_LOAD = 2, JOB_UNLOAD = 3, JOB_READ = 4 };
enum { PACKAGE_COUNT = 20, RESOURCE_JOB_COUNT = 16, RESOURCE_COUNT = 32, RESOURCE_NAME_LENGTH = 128 };

struct ResourceSystem {
    ResourcePackageEntry *entries;
    char folder[64]; // of the packages on the disc
    Thread *thread; // does what doesn't have to be done at once
    short entry_count;
    ResourcePackage packages[PACKAGE_COUNT];
    ResourceJob jobs[RESOURCE_JOB_COUNT];
    signed char next_job;
    signed char job_count; // how many wait, with the one that is being done
    BlockPool *resources; // where each Resource comes from
    Mutex *mutex; // of the jobs, and of what is done at once
};

#define RESOURCE_PENDING ((Resource *)-1) // it is still being opened in the background, or that failed

// Goes through the files of a folder.
struct ResourceSearch {
    const char *name; // of the item that it is at
    int is_folder;
    int is_all; // whether it goes through whole packages
    ResourceItem *item; // the folder, or the only file; for whole packages the first item
    int package; // its id
    int index; // of the item in the folder
    int unk_18; // 0; nothing reads it
    int only_package; // its id; 0: all packages
};

extern "C" {

extern ResourceSystem resource_system;

void OSInitSemaphore(OSSemaphore *semaphore, int count);
int OSWaitSemaphore(OSSemaphore *semaphore);
int OSSignalSemaphore(OSSemaphore *semaphore);

void *RS_blockPoolTake(BlockPool *pool, unsigned short count); // so many blocks that stand together, or 0
void RS_blockPoolGiveBack(BlockPool *pool, void *block); // gives it back

int RS_gsysRegisterResourceNow(const char *name); // opens a package and reads its list; returns 0 if that fails
void RS_gsysResourceThreadMain(void *argument); // the thread
ResourceItem *RS_gsysFindResource(int id, const char *name, int is_quiet); // is_quiet: no message if it is not there
int RS_gsysSearchFirst(ResourceSearch *search, const char *name, int id); // starts to go through a folder; returns whether there is anything
int RS_gsysSearchNext(ResourceSearch *search); // goes on with the next one; returns whether there is one
void RS_gsysReadDone(int result, int handle); // called when a request is done: signals the semaphore that is its user
ResourceItem *RS_gsysFindInPackages(int *id, const char *name, int is_quiet); // finds a file in a package, or in all of them if *id is 0; then sets it
int RS_gsysGetResourcePlace(Resource *resource, DiscFile **file, unsigned int *start, unsigned int *size); // where a file is

}

// Reads a part of a file, and waits for it.
inline void RS_readNow(ReadRequest *request, OSSemaphore *semaphore, DiscFile *file, unsigned int offset, unsigned int size, void *memory)
{
    int handle;

    RS_readRequestFromFile(request, file, offset, size, memory);
    RS_readRequestSetUser(request, semaphore);
    RS_gsysstreamStart(&handle, request, RS_gsysReadDone, READ_DIRECT);
    OSWaitSemaphore(semaphore);
}

// Finds a file by its name: in one package, or in all of them if *id is 0. Then *id is the one that has it.
inline ResourceItem *RS_findInPackages(int *id, const char *name, int is_quiet)
{
    if (!*id) {
        for (unsigned int i = 0; i < PACKAGE_COUNT; i++) {
            ResourcePackage *package = &resource_system.packages[i];

            if (package->is_used) {
                ResourceItem *item = RS_gsysFindResource((int)package, name, is_quiet);

                if (item) {
                    *id = (int)&resource_system.packages[i];
                    return item;
                }
            }
        }
        return 0;
    }
    return RS_gsysFindResource(*id, name, is_quiet);
}

// Takes the next place in the ring of jobs; -1 if all are in use.
inline signed char RS_getJobPlace()
{
    if (resource_system.job_count < RESOURCE_JOB_COUNT) {
        signed char place = resource_system.next_job;

        resource_system.next_job = (place + 1) % RESOURCE_JOB_COUNT;
        resource_system.job_count++;
        return place;
    }
    return -1;
}

// Wakes the thread up for a job that has been filled in.
inline void RS_sendJob(ResourceJob *job)
{
    job->message = job;
    RS_gsysSendMsgThread(resource_system.thread, &job->message, 0);
}

// Whether there can be a package with this id.
inline int RS_isPackage(int id)
{
    for (int i = 0; i < PACKAGE_COUNT; i++) {
        if ((int)&resource_system.packages[i] == id)
            return true;
    }
    return false;
}

// Closes a file at once.
inline int _gsysUnloadResource(Resource *resource)
{
    if (resource->memory)
        RS_memFree(resource->memory);
    resource->package->use_count--;
    RS_memSet(resource, 0, sizeof(Resource));
    RS_blockPoolGiveBack(resource_system.resources, resource);
    return true;
}

#endif
