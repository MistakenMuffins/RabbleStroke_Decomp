#ifndef BUNDLE_MANAGER_H
#define BUNDLE_MANAGER_H

// Bundles: files that several packages share. They are all in Rogue3/bData.pool, and each one is loaded as a package "@bundle0012" of its own.

#include "data/data_manager.h"
#include "levels/level.h"
#include "main/license_screen.h"
#include "stdlib.h"

enum { MAX_BUNDLES = 192 };

enum BundleState {
    BUNDLE_FREE,
    BUNDLE_WAITS, // for the thread
    BUNDLE_IS_LOADING,
    BUNDLE_IS_LOADED,
    BUNDLE_MOVED_AWAY // nobody uses it, but the next part of the level will
};

// Where a bundle is in the file.
struct BundleInfo {
    FileChecksum checksum; // of what is in it: its name
    unsigned int offset;
    unsigned int size;
    int unk_1c;
};

struct Bundle {
    Bundle *next; // in one of BundleManager's three lists
    Bundle *previous;
    volatile int state; // BUNDLE_...
    unsigned short use_count;
    unsigned short index; // its place in BundleManager::bundles, and the number in the name of its package: "@bundle%04d"
    unsigned short load_number; // BundleManager::load_number when it was loaded
    unsigned char is_kept; // the next part of the level needs it, too
    const BundleInfo *info;
};

struct BundleManager {
    void *file;
    BundleInfo *infos; // 0 until RS_bundlesInit has read them
    unsigned int info_count;
    unsigned short load_number; // counts up with every bundle that is loaded
    Bundle bundles[MAX_BUNDLES];
    Bundle *free;
    Bundle *loaded; // the last one is the first
    Bundle *waiting; // or being loaded; by where they are in the file
    Mutex *mutex;

    BundleManager() : infos(0) {}

    // Takes a bundle out of the list that it is in.
    void RS_unlink(Bundle *bundle, Bundle **list)
    {
        if (bundle->previous)
            bundle->previous->next = bundle->next;
        else
            *list = bundle->next;
        if (bundle->next)
            bundle->next->previous = bundle->previous;
    }

    void RS_addFree(Bundle *bundle)
    {
        Bundle *first = free;

        bundle->next = first;
        if (first)
            first->previous = bundle;
        bundle->previous = 0;
        free = bundle;
        bundle->state = BUNDLE_FREE;
    }
};

extern "C" {

void RS_bundlesFreeKept(BundleManager *bundles); // frees all that are moved away
void RS_bundlesOnLoaded(void *user); // a bundle is loaded; user: its place in BundleManager::bundles
Bundle *RS_bundlesFind(BundleManager *bundles, const void *checksum); // the loaded or waiting one with this checksum, or 0
const BundleInfo *RS_bundlesFindInfo(BundleManager *bundles, const void *checksum); // or 0

}

#endif
