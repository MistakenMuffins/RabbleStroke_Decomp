#ifndef PACKAGE_LIST_H
#define PACKAGE_LIST_H

// The list of all packages on the disc, and reading a part of a file.

#include "data/data_manager.h"
#include "system/resource.h"

// Reads the list, the first time that something is to be read.
inline void RS_loadPackageList()
{
    if (disc_package_count <= 0) {
        unsigned int size = RS_gsysGetResourceSize("resDir", 0, 0, 0);

        disc_package_count = size / sizeof(PackageInfo);
        disc_packages = (PackageInfo *)RS_dataManRead("resDir", 0, size, 1, 0, 0, 0);
        RS_loadingWait(0, 0, 1);
        RS_texPoolInitGlobal();
        RS_bundlesInit(&bundle_manager);
    }
}

// Lets the thread read a part of a file, like RS_dataManReadInto. size 0: the rest of the file. is_new: takes memory for it. Returns that memory.
inline void *RS_readPart(void *memory, const char *file_name, unsigned int offset, unsigned int size, int is_new, int memory_flags, ReadDone done, void *user)
{
    RS_loadPackageList();
    if (!size)
        size = RS_gsysGetResourceSize(file_name, 0, 0, 0) - offset;
    if (is_new)
        memory = RS_memAlloc(size, memory_flags);
    RS_addProgress(size);

    DataRequest *request = RS_newRequest();
    request->kind = REQUEST_READ;
    request->is_silent = 0;
    request->is_kept = 0;
    RS_gsysStrcpy(request->u.read.file_name, file_name);
    request->u.read.offset = offset;
    request->u.read.size = size;
    request->u.read.memory = memory;
    request->u.read.memory_flags = memory_flags;
    request->u.read.done = done;
    request->u.read.user = user;
    RS_sendRequest(request);
    return memory;
}

#endif
