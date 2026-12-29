#include "data/bundle_manager.h"
#include "data/data_manager.h"

// The bundles of files, none known yet.
BundleManager bundle_manager;

// Gets the bundles ready: opens their file and reads the list of what is in it.
void RS_bundlesInit(BundleManager *manager)
{
    for (int i = 0; i < MAX_BUNDLES; i++) {
        manager->bundles[i].previous = i != 0 ? &manager->bundles[i - 1] : 0;
        manager->bundles[i].next = i != MAX_BUNDLES - 1 ? &manager->bundles[i + 1] : 0;
        manager->bundles[i].state = BUNDLE_FREE;
        manager->bundles[i].index = i;
        manager->bundles[i].is_kept = 0;
    }
    manager->load_number = 0;
    manager->free = manager->bundles;
    manager->loaded = 0;
    manager->mutex = RS_gsysCreateMutex(0);

    void *file = RS_gsysFOpen("Rogue3/bData.pool", "rb");
    manager->file = file;
    RS_dataManReadOpenFile(&manager->info_count, file, 0, sizeof(manager->info_count), 0, 0, 0);
    manager->infos = (BundleInfo *)RS_memAlloc(manager->info_count * sizeof(BundleInfo), 0);
    RS_dataManReadOpenFile(manager->infos, manager->file, 12, manager->info_count * sizeof(BundleInfo), 0, 0, 0);
}

// A package uses a bundle: the thread loads it if it is not there yet.
void RS_bundlesUse(BundleManager *manager, const void *checksum)
{
    RS_gsysLockMutex(manager->mutex);

    Bundle *bundle = RS_bundlesFind(manager, checksum);
    if (bundle) {
        if (bundle->state == BUNDLE_MOVED_AWAY) {
            char name[80];

            sprintf(name, "@bundle%04d", bundle->index);
            RS_packageWakeUp(name);
            bundle->state = BUNDLE_IS_LOADED;
            bundle->is_kept = 0;
        }
        bundle->use_count++;
        RS_gsysUnlockMutex(manager->mutex);
        return;
    }

    int none_waits = 1;
    Bundle *added = manager->free;
    for (bundle = manager->waiting; bundle && none_waits; bundle = bundle->next) {
        if (bundle->state == BUNDLE_WAITS)
            none_waits = 0;
    }

    manager->free = added->next;
    if (manager->free)
        manager->free->previous = 0;

    const BundleInfo *info = RS_bundlesFindInfo(manager, checksum);
    if (!info) {
        RS_gsysUnlockMutex(manager->mutex); // BUG: added is in no list any more
        return;
    }
    added->info = info;
    added->state = BUNDLE_WAITS;
    added->use_count = 1;
    added->is_kept = 0;
    added->next = 0;
    added->previous = 0;

    if (!manager->waiting) {
        manager->waiting = added;
    } else {
        Bundle *other = manager->waiting;

        for (; other->next; other = other->next) {
            if (other->info->offset > info->offset)
                break;
        }
        if (other->info->offset > info->offset) {
            added->previous = other->previous;
            if (added->previous)
                added->previous->next = added;
            else
                manager->waiting = added;
            added->next = other;
            other->previous = added;
        } else {
            other->next = added;
            added->previous = other;
        }
    }
    RS_gsysUnlockMutex(manager->mutex);
    if (none_waits)
        RS_dataManWakeThread();
}

// A package does not use a bundle any more. When nobody does, it is freed, or moved away if the next part of the level needs it.
void RS_bundlesRelease(BundleManager *manager, const void *checksum)
{
    RS_gsysLockMutex(manager->mutex);

    Bundle *bundle = RS_bundlesFind(manager, checksum);
    if (bundle && --bundle->use_count == 0) {
        switch (bundle->state) {
        case BUNDLE_FREE:
            break;
        case BUNDLE_WAITS:
            manager->RS_unlink(bundle, &manager->waiting);
            manager->RS_addFree(bundle);
            break;
        case BUNDLE_IS_LOADING:
            break; // RS_bundlesOnLoaded does it
        case BUNDLE_IS_LOADED: {
            char name[80];

            sprintf(name, "@bundle%04d", bundle->index);
            if (bundle->is_kept) {
                RS_packagePutToSleep(name);
                bundle->state = BUNDLE_MOVED_AWAY;
            } else {
                RS_packageFree(name);
                manager->RS_unlink(bundle, &manager->loaded);
                manager->RS_addFree(bundle);
                manager->load_number = 0;
                for (bundle = manager->loaded; bundle; bundle = bundle->next) {
                    if (manager->load_number < bundle->load_number)
                        manager->load_number = bundle->load_number;
                }
            }
            break;
        }
        case BUNDLE_MOVED_AWAY:
            break;
        }
    }
    RS_gsysUnlockMutex(manager->mutex);
}

// Moves the packages of the bundles that are moved away once more, in the order in which they were loaded (see RS_packageMoveSleepingData).
void RS_bundlesMoveKept(BundleManager *manager)
{
    char name[80];
    unsigned short indices[MAX_BUNDLES];
    Bundle *bundle;
    unsigned int count = 0;

    RS_gsysLockMutex(manager->mutex);
    for (bundle = manager->loaded; bundle; bundle = bundle->next) {
        if (bundle->state == BUNDLE_MOVED_AWAY)
            indices[count++] = bundle->index;
    }
    unsigned int i;
    for (i = 0; i < count; i++) {
        for (unsigned int j = i + 1; j < count; j++) {
            if (manager->bundles[indices[i]].load_number > manager->bundles[indices[j]].load_number) {
                unsigned short index = indices[i];

                indices[i] = indices[j];
                indices[j] = index;
            }
        }
    }
    for (i = 0; i < count; i++) {
        bundle = &manager->bundles[indices[i]];
        sprintf(name, "@bundle%04d", bundle->index);
        RS_packageMoveSleepingData(name);
    }
    RS_gsysUnlockMutex(manager->mutex);
}

// Returns how many bundles are not loaded yet.
int RS_bundlesGetWaitingCount(BundleManager *manager)
{
    if (!manager->infos)
        return 0;

    int count = 0;

    RS_gsysLockMutex(manager->mutex);
    for (Bundle *bundle = manager->waiting; bundle; bundle = bundle->next) {
        if (bundle->state == BUNDLE_WAITS || bundle->state == BUNDLE_IS_LOADING)
            count++;
    }
    RS_gsysUnlockMutex(manager->mutex);
    return count;
}

// Begins to load the next bundle. Returns whether there was one.
int RS_bundlesLoadNext(BundleManager *manager)
{
    if (!manager->infos)
        return 0;

    RS_gsysLockMutex(manager->mutex);
    for (Bundle *bundle = manager->waiting; bundle; bundle = bundle->next) {
        if (bundle->state == BUNDLE_WAITS) {
            char name[80];

            bundle->state = BUNDLE_IS_LOADING;
            sprintf(name, "@bundle%04d", bundle->index);
            RS_packageLoadFromOpenFile(manager->file, bundle->info->offset, bundle->info->size, name, 3, RS_bundlesOnLoaded, (void *)bundle->index);
            RS_gsysUnlockMutex(manager->mutex);
            return 1;
        }
    }
    RS_gsysUnlockMutex(manager->mutex);
    return 0;
}

// Keeps the loaded bundles that both the old and the new part of a level need. Returns how many they are.
int RS_bundlesKeepShared(BundleManager *manager, unsigned int old_count, const FileChecksum *old_files, unsigned int new_count,
                         const FileChecksum *new_files)
{
    int kept_count = 0;

    RS_gsysLockMutex(manager->mutex);
    const FileChecksum *old_file = old_files;
    for (unsigned int i = 0; i < old_count; i++, old_file++) {
        unsigned int j = 0;
        for (const FileChecksum *new_file = new_files; j < new_count; j++, new_file++) {
            if (RS_memCompare(old_file, new_file, sizeof(FileChecksum)) == 0) {
                Bundle *bundle = RS_bundlesFind(manager, old_file);

                if (bundle->state == BUNDLE_IS_LOADED) {
                    bundle->is_kept = 1;
                    kept_count++;
                }
                break;
            }
        }
    }
    RS_gsysUnlockMutex(manager->mutex);
    return kept_count;
}

// Gives up all bundles that are moved away, and keeps no others.
void RS_bundlesFreeKept(BundleManager *manager)
{
    unsigned short indices[MAX_BUNDLES];
    Bundle *bundle;
    unsigned int count = 0;

    RS_gsysLockMutex(manager->mutex);
    for (bundle = manager->loaded; bundle; bundle = bundle->next) {
        if (bundle->state == BUNDLE_MOVED_AWAY)
            indices[count++] = bundle->index;
        else
            bundle->is_kept = 0;
    }
    RS_gsysUnlockMutex(manager->mutex);
    for (unsigned int i = 0; i < count; i++) {
        bundle = &manager->bundles[indices[i]];
        RS_bundlesRelease(manager, &bundle->info->checksum);
    }
}

// A bundle is loaded.
void RS_bundlesOnLoaded(void *user)
{
    BundleManager *manager = &bundle_manager;

    RS_gsysLockMutex(manager->mutex);

    Bundle *bundle = &manager->bundles[(int)user];
    if (bundle->next)
        bundle->next->previous = bundle->previous;
    if (bundle->previous)
        bundle->previous->next = bundle->next;
    else
        manager->waiting = bundle->next;
    bundle->previous = 0;
    Bundle *first = manager->loaded;
    bundle->next = first;
    if (first)
        first->previous = bundle;
    manager->loaded = bundle;
    bundle->state = BUNDLE_IS_LOADED;
    bundle->load_number = ++manager->load_number;
    RS_gsysUnlockMutex(manager->mutex);
    if (bundle->use_count == 0)
        RS_bundlesRelease(manager, &bundle->info->checksum);
}

// Finds a bundle that is loaded, or that the thread is going to load.
Bundle *RS_bundlesFind(BundleManager *manager, const void *checksum)
{
    for (unsigned int i = 0; i <= 1; i++) {
        for (Bundle *bundle = i == 0 ? manager->loaded : manager->waiting; bundle; bundle = bundle->next) {
            if (RS_memCompare(&bundle->info->checksum, checksum, sizeof(FileChecksum)) == 0)
                return bundle;
        }
    }
    return 0;
}

// Finds out where a bundle is in the file.
const BundleInfo *RS_bundlesFindInfo(BundleManager *manager, const void *checksum)
{
    for (unsigned int i = 0; i < manager->info_count; i++) {
        if (RS_memCompare(&manager->infos[i].checksum, checksum, sizeof(FileChecksum)) == 0)
            return &manager->infos[i];
    }
    return 0;
}
