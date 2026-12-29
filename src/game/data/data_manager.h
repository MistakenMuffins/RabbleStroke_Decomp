#ifndef DATA_MANAGER_H
#define DATA_MANAGER_H

// The data manager: loads packages of files from the disc. A thread of its own (RS_dataThread) reads and unpacks them; the game's thread takes note
// of what is finished once per frame (RS_dataManGetProgress).

#include "system/package_start.h"
#include "audio/audio.h"
#include "graphics/image.h"
#include "models/model.h"
#include "data/texture_streamer.h"
#include "system/thread.h"
#include "movie/video.h"

// A file or a directory in a package. The entries of a directory follow it; the last entry of all has no name.
struct PackageEntry {
    char *name;
    u8 *data;
    unsigned int size;
    unsigned int flags; // PACKAGE_..., with the number of its block in bits 16 to 23 and the bytes up to the next file's data in bits 24 to 31
    unsigned int count; // directory: up to the entry after it, in entries; file: 1 if it is the last one of its directory
};

enum {
    PACKAGE_DIRECTORY = 0x80,
    PACKAGE_FOR_CPU = 0x100, // the processor uses the data: it needn't be written back to memory, and it stays where it is
    PACKAGE_WAITS = 0x200, // shares a block with other small files that has not been allocated yet
    PACKAGE_BLOCK_START = 0x400, // the data starts where an allocated block starts
    PACKAGE_MOVED_AWAY = 0x800 // see RS_packageMoveSleepingData
};

inline unsigned int RS_getBlock(unsigned int flags) { return flags >> 16 & 0xFF; }
inline unsigned int RS_getPadding(unsigned int flags) { return flags >> 24; }

// A package in the list of them all, which is a file on the disc ("resDir").
struct PackageInfo {
    char name[32];
    unsigned int size; // unpacked
    unsigned int has_checksums : 1;
    unsigned int unk_24 : 3;
    unsigned int packed_size : 28;
    unsigned int checksum;
};

// What has to be removed again when a package is freed.
enum { PACKAGE_MODEL = 0, PACKAGE_BUNDLE = 1, PACKAGE_TEXTURES = 2 };

struct PackageItem {
    int kind;
    union {
        void *item; // model: its name
        unsigned int texture_bank; // PACKAGE_TEXTURES: what RS_textureBankAdd gave
    };
};

enum { MAX_PACKAGE_ITEMS = 144 };

// A package that is loaded.
struct Package {
    Package *next;
    PackageEntry *entries;
    PackageInfo *info;
    u8 *memory; // that the data goes to; 0: it gets some for itself
    int has_memory;
    int is_loading;
    int item_count;
    char name[32];
    PackageItem items[MAX_PACKAGE_ITEMS];
};

// A package that is in memory as it is on the disc, still packed.
struct PackedPackage {
    PackageInfo *info; // 0: not used
    void *memory;
    unsigned int size;
    unsigned int unk_c;
    int is_loading;
};

enum { MAX_PACKED_PACKAGES = 32 };

// What the thread is to do.
enum { REQUEST_PACKAGE = 0, REQUEST_READ = 1, REQUEST_READ_FILE = 2, REQUEST_PRELOAD = 3, REQUEST_WAKE = 4 }; // the last one: nothing, so that it looks after the textures and the preloading again

typedef void (*PackageCallback)(void *user);
typedef void (*ReadDone)(void *memory, unsigned int size, void *user);

enum { PACKAGE_REGISTER = 1, PACKAGE_DONT_WAIT = 2 }; // flags: registers its models and textures; doesn't wait until it is loaded

struct DataRequest {
    int kind;
    int is_silent; // the game's thread doesn't hear when it is done
    int is_kept; // it is not freed then
    union {
        struct {
            char file_name[128];
            Package *package;
            unsigned int flags;
            PackageCallback done;
            void *user;
            void *file; // an open one with the packed data, or 0
            unsigned int offset;
            const u8 *memory; // the packed data, or 0
            unsigned int size; // of the packed data
        } package;
        struct {
            char file_name[128];
            unsigned int offset;
            unsigned int size;
            void *memory;
            int memory_flags; // for RS_memAlloc if there is no memory
            ReadDone done;
            void *user;
        } read;
        struct {
            void *file;
            unsigned int offset;
            unsigned int size;
            void *memory;
            PackageCallback done;
            void *user;
        } read_file;
        struct {
            char file_name[128]; // empty: file, and if that is 0 as well, everything is thrown away
            void *file;
            unsigned int offset;
            unsigned int size;
        } preload;
    } u;
};

// How much is still to be read, for the loading screen and the music hall. Two threads change it.
struct DataProgress {
    volatile int is_done;
    unsigned int size; // bytes
    volatile int request_count;
    unsigned int preload_size; // the memory that the preloaded packages take
    float seconds; // how long that takes at 2 MB per second
};

// Packed data of the next part of the level, read while nothing else is to be read.
struct PreloadBlock {
    PreloadBlock *next;
    unsigned int size;
    u8 data[1];
};

enum { PRELOAD_BLOCK_SIZE = 0x20000, MAX_PRELOADS = 32, READ_PART_SIZE = 0x40000 };
enum { PRELOAD_UNUSED = 0, PRELOAD_NEW = 1, PRELOAD_READING = 2, PRELOAD_DONE = 3 };

struct Preload {
    int state;
    unsigned int done;
    unsigned int size;
    PreloadBlock *blocks;
    char file_name[128];
    void *file;
    unsigned int offset;
};

struct PreloadCache {
    Preload preloads[MAX_PRELOADS];
    Mutex *mutex; // locked while a part is being read
    unsigned int size; // of all blocks
    int number; // the one that is used now, or -1
    int block_count; // how many blocks of it have been handed out
};

// The packages in the program itself, all of them packed: those that are needed before anything is read from the disc. The table of the entries
// stands behind the data.
struct BuiltInPackages {
    unsigned long long table_offset; // from here
    unsigned long long table_size; // in bytes
};

struct BuiltInPackage {
    unsigned long long offset; // from the start of BuiltInPackages
    unsigned long long size; // packed
    long long unk_10; // -1 for all
    long long unk_18; // 0 for all
    char name[128]; // a language ("us"), "font", "font_jp" or "legal"
};

struct BundleManager; // keeps the bundles of the packages

typedef void *(*PackageAllocate)(unsigned int size, int flags);
typedef void (*PackageFree)(void *memory);

extern "C" {

extern Package *loaded_packages; // all that are loaded
extern Package *sleeping_packages; // those that have been moved away
extern int disc_package_count; // how many packages there are on the disc
extern PackageInfo *disc_packages;
extern Mutex *data_progress_mutex; // for data_progress and waiting_wake_count
extern Mutex *data_thread_mutex; // locked: the thread doesn't work
extern int data_man_pause_count; // how many times it is locked
extern MessageQueue *data_requests; // for the thread
extern MessageQueue *finished_data_requests; // for the game: what is done
extern volatile unsigned int waiting_wake_count; // REQUEST_WAKE that the thread has not seen yet
extern int preload_purpose; // what is preloaded: the number that RS_dataManPreload got, or -1
extern PackageAllocate package_alloc;
extern PackageFree package_free;
extern int reads_in_one_go; // reads in one go, not in parts of READ_PART_SIZE bytes
extern int data_man_is_ready; // the data manager is ready
extern PackedPackage packed_packages[MAX_PACKED_PACKAGES];
extern DataProgress data_progress;
extern PreloadCache preload_cache;
extern const u8 program_linked_data[]; // BuiltInPackages, where the program has them
extern BundleManager bundle_manager; // also for the functions in level.h

void RS_vmEvict(void *memory, unsigned int size); // writes a piece of the virtual memory back to the audio memory and frees the main memory that it took
void fn_80038934(); // loads the packages that are in the program itself
void *RS_memGetLinkedData(); // MemorySystem::linked_data
unsigned int RS_vmGetFreeSize(); // how much virtual memory is free, in bytes

bool RS_modelRemoveByName(const char *name, int restore_file); // a package's model is gone
int RS_opkgRegisterStaticPackage(const char *path, const ModelParts *parts); // makes a model from its parts; returns whether there was room
void RS_bundlesInit(BundleManager *bundles); // gets it ready
void RS_bundlesUse(BundleManager *bundles, const void *checksum);
void RS_bundlesRelease(BundleManager *bundles, const void *checksum);
int RS_bundlesGetWaitingCount(BundleManager *bundles);
int RS_bundlesLoadNext(BundleManager *bundles); // the thread: returns whether there was something to do

void RS_dataManInit();
DataProgress *RS_dataManGetProgress(); // brings it up to date first
void RS_packagePutToSleep(const char *name);
int RS_packageMoveSleepingData(const char *name);
void RS_packageWakeUp(const char *name);
int RS_packedPackageRead(const char *file_name, const char *name, unsigned int unk_r5);
PackageEntry *RS_packageFindEntry(PackageEntry *entries, const char *name, int is_everywhere);
void RS_packageRegisterTextures(Package *package, PackageEntry *entries, const char *path);
void RS_packageRegisterModels(Package *package, PackageEntry *entries, const char *path);
void RS_preloadCacheReadNextBlock(PreloadCache *cache, Preload *preload);
void RS_dataThreadLoadPackage(DataRequest *request);
void RS_dataThreadRead(DataRequest *request);
void RS_dataThread(void *argument);
void RS_dataManSetCustomAlloc(PackageAllocate allocate, PackageFree release); // what is loaded gets its memory from these; 0: the usual ones
void *RS_dataManReadInto(void *memory, const char *name, unsigned int offset, unsigned int size, int is_new, int memory_flags, ReadDone done, void *user);
void RS_packageLoad(const char *file_name, const char *name, int flags, PackageCallback done, void *user); // loads a package into memory of its own
void RS_packageLoadFromMemory(const u8 *memory, unsigned int size, const char *name, int flags, PackageCallback done, void *user);
void RS_packageLoadFromOpenFile(void *file, unsigned int offset, unsigned int size, const char *name, int flags, PackageCallback done, void *user);
int RS_packageIsLoaded(const char *name); // whether a package with this name is loaded
void RS_packedPackageOnRead(void *memory, unsigned int size, void *user);
void RS_packedPackageFree(const char *name);
void RS_dataManClearPreloads();
PackedPackage *RS_packedPackageFind(const char *name);
int RS_packageGetSizes(const char *name, unsigned int *packed_size, unsigned int *size); // the sizes of a package on the disc; both can be 0. Returns whether there is one
// Loads a package into memory (0: it gets some for itself) from the file with this name, unless it is loaded already.
void RS_streamOpen(void *memory, const char *file_name, const char *name, int flags, PackageCallback done, void *user);
void RS_preloadCacheAddOpenFile(PreloadCache *cache, void *file, unsigned int offset, unsigned int size);
void RS_preloadCacheAddFile(PreloadCache *cache, const char *file_name, unsigned int offset, unsigned int size);
void RS_preloadCacheClear(PreloadCache *cache);
int RS_preloadCacheTakeBlock(u8 **data, unsigned int *size, void *user);
void RS_preloadCacheStreamCallback(int result, int handle);
void RS_packageFreeEntries(PackageEntry *entries);
void RS_dataThreadOnRead(int result, int handle);
void *RS_dataManDefaultAlloc(unsigned int size, int flags);
void RS_dataManDefaultFree(void *memory);

}

// There is more to be read.
inline void RS_addProgress(unsigned int size)
{
    RS_gsysLockMutex(data_progress_mutex);
    data_progress.is_done = 0;
    data_progress.size += size;
    data_progress.request_count++;
    RS_gsysUnlockMutex(data_progress_mutex);
}

inline DataRequest *RS_newRequest() { return (DataRequest *)RS_memAlloc(sizeof(DataRequest), 1); }
inline void RS_sendRequest(DataRequest *request) { RS_gsysSendMsgQueue(data_requests, request, MESSAGE_WAIT); }

// Finds a file by its name in the packages that are loaded.
inline u8 *RS_findFile(const char *name, unsigned int *size)
{
    for (Package *package = loaded_packages; package; package = package->next) {
        if (!package->is_loading) {
            PackageEntry *entry = RS_packageFindEntry(package->entries, name, 0);
            if (entry) {
                if (size)
                    *size = entry->size;
                return entry->data;
            }
        }
    }
    if (size)
        *size = 0;
    return 0;
}

// The next file or directory after this one, on the same level.
inline PackageEntry *RS_getNext(PackageEntry *entry) { return entry->flags & PACKAGE_DIRECTORY ? entry + entry->count : entry + 1; }

#endif
