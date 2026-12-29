#ifndef RESOURCE_REQUESTS_H
#define RESOURCE_REQUESTS_H

#include "system/resource_load.h"
#include "system/resource_read.h"

// What the thread of the packages does with a job, besides resource_load.h and resource_read.h.

// Closes a package at once. Returns false if some of its files are still in use.
inline int _gsysUnregisterResource(ResourcePackage *package)
{
    if (!package->use_count) {
        RS_memFree(package->items);
        RS_gsysFClose(package->file);
        package->is_used = false;
        RS_memSet(package, 0, sizeof(ResourcePackage));
        package->file = 0;
        return true;
    }
    RS_debugPrint("_gsysUnregisterResource(): Can't unregister, still open resources in this file!\n");
    return false;
}

// Tells whoever asked for a job that it is done, and frees its place.
inline void RS_finishJob(ResourceJob *const *job, int result)
{
    if ((*job)->done)
        (*job)->done(result);
    RS_gsysLockMutex(resource_system.mutex);
    resource_system.job_count--;
    RS_gsysUnlockMutex(resource_system.mutex);
}

#endif
