#ifndef RESOURCE_LOAD_H
#define RESOURCE_LOAD_H

#include "system/resource.h"

// Opens a file by its name: with the package's id, or 0: the first one that has it. Returns RESOURCE_PENDING if it isn't there or too many are open.
inline Resource *_gsysLoadResource(int id, const char *name)
{
    ResourceItem *item = RS_gsysFindInPackages(&id, name, true);

    if (item) {
        Resource *resource = (Resource *)RS_blockPoolTake(resource_system.resources, 1);

        if (resource) {
            resource->package = (ResourcePackage *)id;
            resource->package->use_count++;
            resource->item = item;
            resource->unk_8 = 0;
            resource->memory = 0;
            return resource;
        }
        RS_debugPrint("_gsysLoadResource: Could not obtain a resource handle. Maximum open?\n");
    } else {
        RS_debugPrint("_gsysLoadResource(): Specified resource \"%s\" not found in registered resource(s)!\n", name);
    }
    return RESOURCE_PENDING;
}

#endif
