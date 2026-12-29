#ifndef RESOURCE_READ_H
#define RESOURCE_READ_H

#include "system/resource.h"

// Reads a part of a file and waits for it. Returns size, or 0 if the file is packed or shorter than that.
inline int _gsysGetData(Resource *resource, unsigned long long offset, int size, void *memory)
{
    if (resource->item->packed_size == -1) {
        if (size + offset <= resource->item->size) {
            unsigned long long start = resource->item->start + offset;
            ReadRequest request;
            OSSemaphore semaphore;

            OSInitSemaphore(&semaphore, 0);
            RS_readNow(&request, &semaphore, resource->package->file, start, size, memory);
            return size;
        }
        RS_debugPrint("_gsysGetData(): Specified offset+length exceed length of resource!\n");
    } else {
        RS_debugPrint("_gsysGetData(): Handling of compressed resources not yet implemented!\n");
    }
    return 0;
}

#endif
