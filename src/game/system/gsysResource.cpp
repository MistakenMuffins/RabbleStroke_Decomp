#include "levels/level.h"
#include "main/program_settings.h"
#include "system/disc_thread.h"
#include "system/resource.h"
#include "system/resource_load.h"
#include "system/resource_read.h"
#include "system/resource_requests.h"

enum { READ_SIZE_LIMIT = 0x1700000 }; // 23 MB: 1 MB less than the console's main memory

extern "C" {

// Opens a package and reads its list. Returns its id, or 0 if there is no such package, or too many are open.
//
// The file begins with two PackageNumbers: where the list is, and how large.
int RS_gsysRegisterResourceNow(const char *name)
{
    for (int i = 0; i < resource_system.entry_count; i++) {
        if (!RS_stringCompareNoCase(resource_system.entries[i].name, name)) {
            for (int j = 0; j < PACKAGE_COUNT; j++) {
                ResourcePackage *package = &resource_system.packages[j];

                if (!package->is_used) {
                    char path[64];
                    PackageNumber start;
                    PackageNumber size;

                    sprintf(path, "%s/%s", resource_system.folder, resource_system.entries[i].file_name);
                    package->folder[0] = 0;
                    package->file = RS_gsysFOpen(path, "rb");
                    if (!package->file)
                        break;
                    package->file_size = RS_gsysFGetSize(package->file);
                    if (package->file_size == -1)
                        break;

                    ReadRequest request;
                    OSSemaphore semaphore;
                    int handle;

                    OSInitSemaphore(&semaphore, 0);
                    RS_readRequestFromFile(&request, package->file, 0, sizeof(start), &start);
                    RS_readRequestSetUser(&request, &semaphore);
                    RS_gsysstreamStart(&handle, &request, RS_gsysReadDone, READ_DIRECT);
                    OSWaitSemaphore(&semaphore);
                    RS_readRequestFromFile(&request, package->file, sizeof(start), sizeof(size), &size);
                    RS_readRequestSetUser(&request, &semaphore);
                    RS_gsysstreamStart(&handle, &request, RS_gsysReadDone, READ_DIRECT);
                    OSWaitSemaphore(&semaphore);
                    package->start = start.value;
                    package->items_size = size.value;
                    package->use_count = 0;
                    package->item_count = size.value / sizeof(ResourceItem);
                    package->items = (ResourceItem *)RS_memAlloc(size.value, 1);
                    RS_readRequestFromFile(&request, package->file, start.value, package->items_size, package->items);
                    RS_readRequestSetUser(&request, &semaphore);
                    RS_gsysstreamStart(&handle, &request, RS_gsysReadDone, READ_DIRECT);
                    OSWaitSemaphore(&semaphore);
                    package->is_used = true;
                    return (int)package;
                }
            }
            return 0;
        }
    }
    return 0;
}

// The thread that opens, reads and closes files in the background.
void RS_gsysResourceThreadMain(void *argument)
{
    resource_system.thread = (Thread *)RS_getCurrentThread();
    RS_gsysUnlockMutex((Mutex *)RS_gsysGetThreadArgument());
    while (true) {
        ResourceJob **message = (ResourceJob **)RS_gsysReceiveMsgCurrentThread();

        if (!message)
            continue;

        ResourceJob *job = *message;

        switch (job->kind) {
        case JOB_REGISTER:
            RS_finishJob(message, RS_gsysRegisterResourceNow(job->u.package_name));
            break;
        case JOB_LOAD:
            RS_finishJob(message, (int)_gsysLoadResource(job->u.load.package, job->u.load.name));
            break;
        case JOB_READ:
            RS_finishJob(message, _gsysGetData(job->u.read.resource, job->u.read.offset, job->u.read.size, job->u.read.memory));
            break;
        case JOB_UNLOAD:
            RS_finishJob(message, _gsysUnloadResource(job->u.resource));
            break;
        case JOB_UNREGISTER:
            RS_finishJob(message, _gsysUnregisterResource(job->u.package));
            break;
        }
    }
}

// Gets the packages ready: reads resource.inf, or takes what has been read of it already, and starts the thread. Returns whether that worked.
int RS_gsysInitResources(const void *list, unsigned int size)
{
    const char *folder;
    unsigned int list_size;
    char path[64];

    RS_memSet(&resource_system, 0, sizeof(resource_system));
    for (int i = 0; i < PACKAGE_COUNT; i++)
        resource_system.packages[i].file = 0;
    RS_gsysInitFileSystem();
    RS_programGetSetting(SETTING_FOLDER, &folder, sizeof(folder));
    RS_gsysStrcpy(resource_system.folder, folder);
    resource_system.mutex = RS_gsysCreateMutex(true);
    sprintf(path, "%s/%s", resource_system.folder, "resource.inf");
    if (!list) {
        DiscFile *file = RS_gsysFOpen(path, "rb");

        if (!file)
            return false;
        list_size = RS_gsysFGetSize(file);
        resource_system.entries = (ResourcePackageEntry *)RS_memAlloc(list_size, 6);

        ReadRequest request;
        OSSemaphore semaphore;

        OSInitSemaphore(&semaphore, 0);
        int handle;

        RS_readRequestFromFile(&request, file, 0, list_size, resource_system.entries);
        RS_readRequestSetUser(&request, &semaphore);
        RS_gsysstreamStart(&handle, &request, RS_gsysReadDone, READ_DIRECT);
        OSWaitSemaphore(&semaphore);
        RS_gsysFClose(file);
    } else {
        list_size = size;
        resource_system.entries = (ResourcePackageEntry *)RS_memAlloc(list_size, 6);
        RS_memCopy(resource_system.entries, list, list_size);
    }
    resource_system.entry_count = list_size / sizeof(ResourcePackageEntry);
    resource_system.resources = new BlockPool(RESOURCE_COUNT, sizeof(Resource), 4);
    if (!resource_system.resources)
        return false;

    int is_started = false;
    Mutex *start = RS_gsysCreateMutex(true); // the thread unlocks it
    Thread *thread = RS_gsysCreateThread(8, 0x4000, 10, RS_gsysResourceThreadMain);

    if (thread && RS_gsysStartThread(thread, start)) {
        RS_gsysLockMutex(start);
        is_started = true;
    }
    RS_gsysDeleteMutex(start);
    if (!is_started)
        return false;
    RS_gsysUnlockMutex(resource_system.mutex);
    return true;
}

// Opens the package with this name and returns its id, or 0 if that fails. done: 0: at once, else in the background; then it returns -1, and done gets the id.
int RS_gsysRegisterResource(const char *name, void (*done)(int result))
{
    if (RS_gsysStrlen(name) > (int)sizeof(((ResourceJob *)0)->u.package_name)) {
        RS_debugPrint("gsysRegisterResource(): Resource alias name \"%s\" exceeds permissable length!\n", name);
        return 0;
    }
    RS_gsysLockMutex(resource_system.mutex);
    if (done) {
        int place = RS_getJobPlace();

        if (place != -1) {
            ResourceJob *job = &resource_system.jobs[place];

            job->kind = JOB_REGISTER;
            RS_gsysStrncpy(job->u.package_name, name, sizeof(job->u.package_name));
            job->done = done;
            RS_sendJob(job);
            RS_gsysUnlockMutex(resource_system.mutex);
            return -1;
        }
        RS_gsysUnlockMutex(resource_system.mutex);
        return 0;
    }

    int id = RS_gsysRegisterResourceNow(name);

    RS_gsysUnlockMutex(resource_system.mutex);
    return id;
}

// Finds a file or a folder in a package by its name, folder by folder. Returns 0 if it is not there.
//
// The list of a package has what is in a folder right behind it. A folder whose name doesn't fit is skipped with all of that; if it fits, the search goes on in it
// with the next part of the name.
ResourceItem *RS_gsysFindResource(int id, const char *name, int is_quiet)
{
    char path[512];
    char part[RESOURCE_NAME_LENGTH + 1];
    ResourcePackage *package = (ResourcePackage *)id;

    if (!RS_isPackage(id)) {
        RS_debugPrint("__gsysFindResource(): Illegal resource id!\n");
        return 0;
    }
    if (!package->is_used) {
        RS_debugPrint("__gsysFindResource(): Specified resource is not in use!\n");
        return 0;
    }
    RS_gsysStrcpy(path, package->folder);
    RS_gsysStrcat(path, name);
    RS_gsysStrcat(path, "/");
    if (path[0] == '/') {
        RS_debugPrint("__gsysFindResource(): Resource name may not begin with a slash ('/')!\n");
        return 0;
    }

    const char *rest = path;
    ResourceItem *item = package->items;
    int count = package->item_count;
    char *slash = RS_gsysStrchr(rest, '/');
    int length = slash - rest;

    if (length >= RESOURCE_NAME_LENGTH) {
        RS_debugPrint("__gsysFindResource(): Resource name exceeds permissable length (\"%s\")!\n", rest);
        return 0;
    }
    RS_gsysStrncpy(part, rest, length);
    part[length] = 0;
    rest = slash + 1;
    do {
        if (RS_gsysStrncmpNoCase(part, item->name, RESOURCE_NAME_LENGTH)) {
            if (item->flags & ITEM_IS_FOLDER) {
                int skipped = item->content_size / sizeof(ResourceItem);

                count -= skipped;
                item += skipped;
            } else {
                item++;
                count--;
            }
        } else if (item->flags & ITEM_IS_FOLDER && *rest) {
            count = item->content_size / sizeof(ResourceItem);
            slash = RS_gsysStrchr(rest, '/');
            if (!slash) {
                if (!is_quiet)
                    RS_debugPrint("__gsysFindResource(): Resource \"%s\" not found!\n", path);
                return 0;
            }

            int length = slash - rest;

            if (length >= RESOURCE_NAME_LENGTH) {
                RS_debugPrint("__gsysFindResource(): Resource name exceeds permissable length (\"%s\")!\n", path);
                return 0;
            }
            RS_gsysStrncpy(part, rest, length);
            part[length] = 0;
            rest = slash + 1;
            item++;
            count--;
        } else {
            return item;
        }
    } while (count > 0);
    if (!is_quiet)
        RS_debugPrint("__gsysFindResource(): Resource \"%s\" not found!\n", path);
    return 0;
}

// Starts to go through a folder. An empty name means everything in the package with this id, or in all packages (0). Returns whether there is anything.
int RS_gsysSearchFirst(ResourceSearch *search, const char *name, int id)
{
    int package = id;

    if (name && search) {
        ResourceItem *item;

        if (!RS_gsysStrlen(name)) {
            if (!id) {
                int i;

                for (i = 0; i < PACKAGE_COUNT; i++) {
                    if (resource_system.packages[i].is_used)
                        break;
                }
                if (i >= PACKAGE_COUNT)
                    return false;
                item = resource_system.packages[i].items;
                package = (int)&resource_system.packages[i];
            } else {
                item = ((ResourcePackage *)id)->items;
                package = id;
            }
        } else {
            item = RS_findInPackages(&package, name, true);
        }
        if (item) {
            search->is_all = !*name;
            search->package = package;
            search->item = item;
            search->unk_18 = search->index = 0;
            search->only_package = id;
            if (item->flags & ITEM_IS_FOLDER) {
                if (!item->content_size)
                    return false;
                search->name = item[1].name;
                search->is_folder = item[1].flags >> 7;
                search->index = 1;
            } else {
                search->name = item->name;
                search->is_folder = false;
            }
            return true;
        }
    }
    return false;
}

// Goes on with the next file or folder. Returns whether there is one.
int RS_gsysSearchNext(ResourceSearch *search)
{
    if (!search)
        return false;

    ResourceItem *item = search->item;

    if (!(item->flags & ITEM_IS_FOLDER) && !search->is_all)
        return false;

    int index = search->index;
    int package = search->package;
    int count;

    if (item[index].flags & ITEM_IS_FOLDER)
        index += item[index].content_size / sizeof(ResourceItem);
    else
        index++;
    if (search->is_all)
        count = ((ResourcePackage *)package)->item_count;
    else
        count = item->content_size / sizeof(ResourceItem);
    if (index >= count) {
        if (search->is_all && !search->only_package) {
            int i;

            for (i = 0; i < PACKAGE_COUNT; i++) {
                if ((int)&resource_system.packages[i] == package)
                    break;
            }
            for (i++; i < PACKAGE_COUNT; i++) {
                if (resource_system.packages[i].is_used)
                    break;
            }
            if (i < PACKAGE_COUNT) {
                item = resource_system.packages[i].items;
                package = (int)&resource_system.packages[i];
                count = resource_system.packages[i].item_count;
                index = 0;
                search->item = item;
                search->package = package;
                search->index = 0;
                search->unk_18 = 0;
            }
        }
        if (index >= count)
            return false;
    }
    search->name = item[index].name;
    search->is_folder = item[index].flags >> 7;
    search->index = index;
    return true;
}

// Opens a file by its name, in the package with this id or in any (0). done: 0: at once, else in the background; then it returns RESOURCE_PENDING, and done gets
// the file. The same comes back if it fails. user is only stored: nothing reads it.
Resource *RS_gsysLoadResource(const char *name, void (*done)(int result), void *user, int id)
{
    Resource *result = RESOURCE_PENDING;

    if (RS_gsysStrlen(name) > RESOURCE_NAME_LENGTH) {
        RS_debugPrint("gsysLoadResource(): Resource name \"%s\" exceeds permissable length!\n", name);
        return RESOURCE_PENDING;
    }
    RS_gsysLockMutex(resource_system.mutex);
    if (done) {
        int place = RS_getJobPlace();

        if (place != -1) {
            ResourceJob *job = &resource_system.jobs[place];

            job->kind = JOB_LOAD;
            RS_gsysStrncpy(job->u.load.name, name, RESOURCE_NAME_LENGTH);
            job->u.load.user = user;
            job->u.load.package = id;
            job->done = done;
            RS_sendJob(job);
            result = RESOURCE_PENDING;
        } else {
            RS_debugPrint("gsysLoadResource(): Could not allocate a job!\n");
        }
    } else {
        result = _gsysLoadResource(id, name);
    }
    RS_gsysUnlockMutex(resource_system.mutex);
    return result;
}

// Reads a part of a file. done: 0: waits for it and returns size, or 0 if that failed; else returns -1 at once, and calls done later.
int RS_gsysGetData(Resource *resource, unsigned long long offset, int size, void *memory, void (*done)(int result))
{
    int result = 0;

    if (size <= 0 || size > READ_SIZE_LIMIT) {
        RS_debugPrint("gsysGetData(): The length is somewhat illegal, don't you think?\n");
        return 0;
    }
    RS_gsysLockMutex(resource_system.mutex);
    if (done) {
        int place = RS_getJobPlace();

        if (place != -1) {
            ResourceJob *job = &resource_system.jobs[place];

            job->kind = JOB_READ;
            job->u.read.resource = resource;
            job->u.read.offset = offset;
            job->u.read.size = size;
            job->u.read.memory = memory;
            job->done = done;
            RS_sendJob(job);
            result = -1;
        } else {
            RS_debugPrint("gsysGetData(): Could not allocate a job!\n");
        }
    } else {
        result = _gsysGetData(resource, offset, size, memory);
    }
    RS_gsysUnlockMutex(resource_system.mutex);
    return result;
}

// Gives a file back that is not needed any more. done: 0: at once, else in the background. Returns whether that worked.
int RS_gsysUnloadResource(Resource *resource, void (*done)(int result))
{
    int result = false;

    RS_gsysLockMutex(resource_system.mutex);
    if (done) {
        signed char place = RS_getJobPlace();

        if (place != -1) {
            ResourceJob *job = &resource_system.jobs[place];

            job->kind = JOB_UNLOAD;
            job->u.resource = resource;
            job->done = done;
            RS_sendJob(job);
            result = true;
        } else {
            RS_debugPrint("gsysUnloadResource(): Could not allocate a job!\n");
        }
    } else {
        result = _gsysUnloadResource(resource);
    }
    RS_gsysUnlockMutex(resource_system.mutex);
    return result;
}

// Called when something has been read: lets the thread that waits for it go on. The user of the request is the semaphore that it waits for.
void RS_gsysReadDone(int result, int handle)
{
    if (result == READ_EVENT_DONE) {
        ReadState state;

        OSSignalSemaphore((OSSemaphore *)RS_gsysstreamGetState(handle, &state)->user);
    }
}

// Finds a file by its name: in one package, or in all of them if *id is 0. Then *id is the one that has it.
ResourceItem *RS_gsysFindInPackages(int *id, const char *name, int is_quiet)
{
    return RS_findInPackages(id, name, is_quiet);
}

// Finds a file by its name and returns its size: the packed one if is_packed is set, and the file is packed. callback, if not 0, gets it too.
int RS_gsysGetResourceSize(const char *name, void (*callback)(long long size, int is_packed), int is_packed, int id)
{
    int package = id;
    ResourceItem *item = RS_findInPackages(&package, name, true);
    long long size;

    if (item) {
        if (!is_packed) {
            size = item->size;
        } else if (item->packed_size == -1) {
            size = item->size;
            is_packed = false;
        } else {
            size = item->packed_size;
        }
    } else {
        size = 0;
    }
    if (callback)
        callback(size, is_packed);
    return size;
}

// Returns whether there is a file or a folder with this name: 0, 1: a file, 2: a folder.
int RS_gsysProbeResource(const char *file, int id)
{
    int package = id;
    ResourceItem *item = RS_findInPackages(&package, file, true);

    if (item)
        return !(item->flags & ITEM_IS_FOLDER) ? 1 : 2;
    return 0;
}

// Tells where a file is: in which file of the disc, where it starts there, and its size. Returns 1.
int RS_gsysGetResourcePlace(Resource *resource, DiscFile **file, unsigned int *start, unsigned int *size)
{
    *file = resource->package->file;
    *start = resource->item->start;
    *size = resource->item->size;
    return true;
}

}
