#include "cutscene/cutscene.h"
#include "data/data_manager.h"
#include "data/package_list.h"
#include "data/zip_stream.h"
#include "number_formats.h"
#include "levels/level.h"
#include "main/license_screen.h"
#include "main/message_box.h"
#include "player/player_config.h"
#include "player/player_models.h"
#include "shading/texture_bank.h"
#include "stdlib.h"
#include "system/resource.h"
#include "weapons/laser.h"

enum { SMALL_FILE_SIZE = 0x2000, SHARED_BLOCK_SIZE = 0x8000 }; // smaller files share blocks of at most this size

// Gets the data manager ready and starts its thread.
void RS_dataManInit()
{
    for (int i = 0; i < MAX_PACKED_PACKAGES; i++) {
        packed_packages[i].memory = 0;
        packed_packages[i].info = 0;
    }
    package_alloc = RS_dataManDefaultAlloc;
    package_free = RS_dataManDefaultFree;
    loaded_packages = 0;
    sleeping_packages = 0;
    data_progress_mutex = RS_gsysCreateMutex(0);
    data_progress.size = 0;
    data_progress.request_count = 0;
    data_progress.is_done = 0;
    data_progress.seconds = 0.0f;
    data_progress.preload_size = 0;
    preload_purpose = -1;
    waiting_wake_count = 0;
    data_thread_mutex = RS_gsysCreateMutex(0);
    data_man_pause_count = 0;
    data_requests = RS_gsysCreateMsgQueue(256);
    finished_data_requests = RS_gsysCreateMsgQueue(256);
    RS_gsysStartThread(RS_gsysCreateThread(2, 16384, 13, RS_dataThread), 0);
    disc_package_count = 0;
    data_man_is_ready = 1;
    disc_packages = 0;
    fn_80038934();
}

// Takes note of what the thread has finished, once per frame, and returns how much is still to be read.
DataProgress *RS_dataManGetProgress()
{
    DataRequest *request;

    while ((request = (DataRequest *)RS_gsysPollMsgQueue(finished_data_requests)) != 0) {
        switch (request->kind) {
        case REQUEST_PACKAGE:
            request->u.package.package->is_loading = 0;
            if (request->u.package.flags & PACKAGE_REGISTER) {
                RS_packageRegisterTextures(request->u.package.package, request->u.package.package->entries, 0);
                RS_packageRegisterModels(request->u.package.package, request->u.package.package->entries, 0);
            }
            if (request->u.package.done)
                request->u.package.done(request->u.package.user);
            break;
        case REQUEST_READ:
            if (request->u.read.done)
                request->u.read.done(request->u.read.memory, request->u.read.size, request->u.read.user);
            break;
        case REQUEST_READ_FILE:
            if (request->u.read_file.done)
                request->u.read_file.done(request->u.read_file.user);
            break;
        }
        if (!request->is_kept)
            RS_memFree(request);
        RS_gsysLockMutex(data_progress_mutex);
        data_progress.request_count--;
        RS_gsysUnlockMutex(data_progress_mutex);
    }

    RS_gsysLockMutex(data_progress_mutex);
    data_progress.is_done = data_progress.request_count == 0 && RS_bundlesGetWaitingCount(&bundle_manager) == 0;
    data_progress.seconds = data_progress.size / (2.0f * 1024.0f * 1024.0f);
    RS_gsysUnlockMutex(data_progress_mutex);
    return &data_progress;
}

// Loads a package from the disc, unless it is loaded already.
void RS_streamOpen(void *memory, const char *file_name, const char *name, int flags, PackageCallback done, void *user)
{
    PackageInfo *info;

    RS_loadPackageList();
    Package *package;
    for (package = loaded_packages; package; package = package->next) {
        if (!RS_stringCompareNoCase(name, package->name))
            return;
    }

    PackedPackage *packed = RS_packedPackageFind(name);
    if (!packed) {
        // BUG: if there is no such package, this ends behind the end of the list.
        info = disc_packages;
        for (int i = 0; i < disc_package_count; info++, i++) {
            if (!RS_stringCompareNoCase(info->name, name))
                break;
        }
    } else {
        info = packed->info;
    }

    package = (Package *)RS_memAlloc(sizeof(Package), 0);
    package->next = loaded_packages;
    RS_gsysStrcpy(package->name, name);
    package->memory = (u8 *)memory;
    package->info = info;
    package->item_count = 0;
    package->has_memory = memory != 0;
    package->is_loading = 1;
    loaded_packages = package;
    // adds what will be read to the progress
    RS_gsysLockMutex(data_progress_mutex);
    data_progress.is_done = 0;
    data_progress.size += info->packed_size;
    data_progress.request_count++;
    RS_gsysUnlockMutex(data_progress_mutex);

    DataRequest *request = RS_newRequest();
    request->u.package.package = package;
    request->u.package.done = done;
    request->u.package.user = user;
    request->kind = REQUEST_PACKAGE;
    request->is_silent = 0;
    request->is_kept = 0;
    request->u.package.flags = flags;
    request->u.package.file = 0;
    request->u.package.memory = 0;
    request->u.package.size = 0;
    RS_gsysStrcpy(request->u.package.file_name, file_name);
    RS_sendRequest(request);
    if (!(flags & PACKAGE_DONT_WAIT))
        RS_loadingWait(0, 0, 1);
}

// Frees a package, with the models, bundles and textures that came from it.
void RS_packageFree(const char *name)
{
    char model_name[256];

    Package *last = 0;
    Package *package = loaded_packages;
    while (package && RS_stringCompareNoCase(name, package->name)) {
        last = package;
        package = package->next;
    }
    if (!last)
        loaded_packages = package->next;
    else
        last->next = package->next;

    while (package->item_count > 0) {
        package->item_count--;
        switch (package->items[package->item_count].kind) {
        case PACKAGE_MODEL:
            RS_gsysStrcpy(model_name, (char *)package->items[package->item_count].item);
            model_name[RS_gsysStrlen(model_name) - 3] = 0; // without "_su"
            RS_modelRemoveByName(model_name, 0);
            RS_streamWeightsRemoveModel(model_name);
            break;
        case PACKAGE_TEXTURES:
            RS_textureBankRemove(package->items[package->item_count].texture_bank);
            break;
        case PACKAGE_BUNDLE:
            RS_bundlesRelease(&bundle_manager, package->items[package->item_count].item);
            break;
        }
    }
    RS_packageFreeEntries(package->entries);
    RS_memFree(package);
}

// Takes the models of a package out and puts the package into the list of those that are moved away. RS_packageMoveSleepingData then moves its data.
void RS_packagePutToSleep(const char *name)
{
    char model_name[256];

    Package *last = 0;
    Package *package = loaded_packages;
    while (package && RS_stringCompareNoCase(name, package->name)) {
        last = package;
        package = package->next;
    }
    if (!last)
        loaded_packages = package->next;
    else
        last->next = package->next;

    while (package->item_count > 0) {
        package->item_count--;
        switch (package->items[package->item_count].kind) {
        case PACKAGE_MODEL:
            RS_gsysStrcpy(model_name, (char *)package->items[package->item_count].item);
            model_name[RS_gsysStrlen(model_name) - 3] = 0; // without "_su"
            RS_modelRemoveByName(model_name, 1);
            RS_streamWeightsRemoveModel(model_name);
            break;
        }
    }
    package->next = sleeping_packages;
    sleeping_packages = package;
}

// Moves the data of a package away to make room: each of its blocks that is not for the processor goes into other memory. Returns 0 if there is not enough.
int RS_packageMoveSleepingData(const char *name)
{
    PackageEntry *entry;
    Package *package = sleeping_packages;
    while (package && RS_stringCompareNoCase(name, package->name))
        package = package->next;

    for (unsigned int block = 0; block < 255; block++) {
        unsigned int size = 0;
        int is_for_cpu = 0;
        u8 *old_data = 0;
        for (entry = package->entries; entry->name; entry++) {
            if (!(entry->flags & PACKAGE_DIRECTORY) && RS_getBlock(entry->flags) == block) {
                if (entry->flags & PACKAGE_FOR_CPU)
                    is_for_cpu = 1;
                if (entry->flags & PACKAGE_BLOCK_START)
                    old_data = entry->data;
                size += entry->size + RS_getPadding(entry->flags);
            }
        }
        if (!size)
            break;
        if (!is_for_cpu) {
            u8 *data = (u8 *)RS_memAlloc(size, 0x801);
            if (!data)
                return 0;
            RS_memCopy(data, old_data, size);
            for (entry = package->entries; entry->name; entry++) {
                if (!(entry->flags & PACKAGE_DIRECTORY) && RS_getBlock(entry->flags) == block) {
                    entry->flags |= PACKAGE_MOVED_AWAY;
                    entry->data -= (unsigned int)old_data;
                    entry->data += (unsigned int)data;
                }
            }
            RS_memFree(old_data);
        }
    }
    return 1;
}

// Moves the data of a package back that RS_packageMoveSleepingData has moved away, and makes its models again.
void RS_packageWakeUp(const char *name)
{
    PackageEntry *entry;
    Package *last = 0;
    Package *package = sleeping_packages;
    while (package && RS_stringCompareNoCase(name, package->name)) {
        last = package;
        package = package->next;
    }
    if (!last)
        sleeping_packages = package->next;
    else
        last->next = package->next;

    for (unsigned int block = 0; block < 255; block++) {
        unsigned int size = 0;
        int is_for_cpu = 0;
        u8 *old_data = 0;
        for (entry = package->entries; entry->name; entry++) {
            if (!(entry->flags & PACKAGE_DIRECTORY) && RS_getBlock(entry->flags) == block) {
                if (entry->flags & PACKAGE_FOR_CPU)
                    is_for_cpu = 1;
                if (entry->flags & PACKAGE_BLOCK_START)
                    old_data = entry->data;
                size += entry->size + RS_getPadding(entry->flags);
            }
        }
        if (!size)
            break;
        if (!is_for_cpu) {
            u8 *data = (u8 *)RS_memAlloc(size, 6);
            RS_memCopy(data, old_data, size);
            for (entry = package->entries; entry->name; entry++) {
                if (!(entry->flags & PACKAGE_DIRECTORY) && RS_getBlock(entry->flags) == block) {
                    entry->flags &= ~PACKAGE_MOVED_AWAY;
                    entry->data -= (unsigned int)old_data;
                    entry->data += (unsigned int)data;
                }
            }
            DCStoreRange(data, size);
            RS_memFree(old_data);
        }
    }
    package->next = loaded_packages;
    loaded_packages = package;
    RS_packageRegisterModels(package, package->entries, 0);
}

// Reads a package into memory as it is, still packed. Returns 0 if there is no place for it in the table.
int RS_packedPackageRead(const char *file_name, const char *name, unsigned int unk_r5)
{
    if (!RS_packedPackageFind(name)) {
        // BUG: if there is no such package, this ends behind the end of the list.
        PackageInfo *info = disc_packages;
        int i;
        for (i = 0; i < disc_package_count; info++, i++) {
            if (!RS_stringCompareNoCase(info->name, name))
                break;
        }
        for (i = 0; i < MAX_PACKED_PACKAGES; i++) {
            if (!packed_packages[i].info)
                break;
        }
        if (i >= MAX_PACKED_PACKAGES)
            return 0;
        packed_packages[i].memory = 0;
        packed_packages[i].size = 0;
        packed_packages[i].unk_c = unk_r5;
        packed_packages[i].info = info;
        packed_packages[i].is_loading = 1;
        RS_readPart(0, file_name, 0, info->packed_size, 0, 1, RS_packedPackageOnRead, &packed_packages[i]);
    }
    return 1;
}

extern "C" {

// Preloads the package of the next part of the level (4) or that of the menus (0). What was preloaded for another purpose is thrown away first.
// 1 to 3 have no package of their own.
void RS_dataManPreload(int purpose)
{
    char name[80];
    char file_name[80];
    DataRequest request;

    if (preload_purpose != -1 && preload_purpose != purpose)
        RS_dataManClearPreloads();
    switch (purpose) {
    case 1:
    case 2:
    case 3:
        return;
    case 4:
        if (RS_levelGetPart(current_level) + 1 >= RS_levelGetPartCount(current_level))
            return;
        sprintf(file_name, "%s_lvl/%02ld", current_level->folder, RS_levelGetPart(current_level) + 2);
        sprintf(name, "%s.%02ld", current_level->folder, RS_levelGetPart(current_level) + 2);
        break;
    case 0:
        RS_gsysStrcpy(file_name, "frontend_lvl/01");
        RS_gsysStrcpy(name, "frontend.01");
        break;
    default:
        return;
    }

    preload_purpose = purpose;
    request.kind = REQUEST_PRELOAD;
    request.is_silent = 0;
    request.is_kept = 0;
    // BUG: if there is no such package, this ends behind the end of the list.
    PackageInfo *info = disc_packages;
    for (int i = 0; i < disc_package_count; info++, i++) {
        if (!RS_stringCompareNoCase(info->name, name))
            break;
    }
    RS_gsysStrcpy(request.u.preload.file_name, file_name);
    request.u.preload.size = info->packed_size;
    request.u.preload.offset = 0;
    request.u.preload.file = 0;

    DataRequest *sent = RS_newRequest();
    RS_memCopy(sent, &request, sizeof(DataRequest));
    RS_gsysLockMutex(data_progress_mutex);
    data_progress.is_done = 0;
    data_progress.request_count++;
    RS_gsysUnlockMutex(data_progress_mutex);
    RS_sendRequest(sent);
}

// Finds a file in the entries of a package. name can have a path in front, with slashes. is_everywhere: looks into all directories.
PackageEntry *RS_packageFindEntry(PackageEntry *entries, const char *name, int is_everywhere)
{
    char first[128]; // the first part of the path
    int has_path = 0;
    PackageEntry *found;

    RS_gsysStrcpy(first, name);
    found = 0;
    char *slash = RS_gsysStrchr(first, '/');
    if (slash) {
        *slash = 0;
        has_path = 1;
    }

    PackageEntry *entry = entries;
    while (entry->name && !found) {
        if (!RS_stringCompareNoCase(entry->name, first)) {
            if (entry->flags & PACKAGE_DIRECTORY) {
                if (has_path && entry->count > 1)
                    found = RS_packageFindEntry(entry + 1, RS_gsysStrchr(name, '/') + 1, is_everywhere);
                entry += entry->count;
            } else {
                if (!RS_gsysStrchr(name, '/')) {
                    found = entry;
                } else {
                    if (entry->count <= 1)
                        break;
                    entry++;
                }
            }
        } else {
            if (entry->flags & PACKAGE_DIRECTORY) {
                if (is_everywhere)
                    found = RS_packageFindEntry(entry + 1, name, is_everywhere);
                entry += entry->count;
            } else {
                if (entry->count <= 1)
                    break;
                entry++;
            }
        }
    }
    return found;
}

// Makes the textures of a package: from each pair of files "..._tpi" (what they are) and "..._tpd" (their data). path is the directory of the entries, or 0.
void RS_packageRegisterTextures(Package *package, PackageEntry *entries, const char *path)
{
    char directory[128];
    char base_name[256];
    char data_name[256];

    PackageEntry *entry = entries;
    while (entry->name) {
        if (entry->name[0] == '_') {
            entry = RS_getNext(entry);
        } else if (entry->flags & PACKAGE_DIRECTORY) {
            if (!path)
                RS_gsysStrcpy(directory, entry->name);
            else
                sprintf(directory, "%s/%s", path, entry->name);
            RS_packageRegisterTextures(package, entry + 1, directory);
            entry += entry->count;
        } else {
            int length = RS_gsysStrlen(entry->name);
            if (length > 4) {
                length -= 4;
                if (!RS_stringCompareNoCase(entry->name + length, "_tpi")) {
                    RS_gsysStrcpy(base_name, entry->name);
                    base_name[length] = 0;
                    if (!path)
                        sprintf(data_name, "%s_tpd", base_name);
                    else
                        sprintf(data_name, "%s/%s_tpd", path, base_name);
                    u8 *data = RS_findFile(data_name, 0);
                    if (data) {
                        package->items[package->item_count].kind = PACKAGE_TEXTURES;
                        package->items[package->item_count].texture_bank = RS_textureBankAdd(data_name, (TextureBankFile *)entry->data, data);
                        package->item_count++;
                    }
                }
            }
            if (entry->count <= 1)
                break;
            entry++;
        }
    }
}

// Makes the models of a package from their files ("..._su" and four others), and the bundles ("..._dref"). path is the directory of the entries, or 0.
void RS_packageRegisterModels(Package *package, PackageEntry *entries, const char *path)
{
    char full_name[256];
    char model_name[256];
    ModelParts parts;

    PackageEntry *entry = entries;
    while (entry->name) {
        if (entry->name[0] == '_') {
            entry = RS_getNext(entry);
        } else if (entry->flags & PACKAGE_DIRECTORY) {
            if (!path)
                RS_gsysStrcpy(full_name, entry->name);
            else
                sprintf(full_name, "%s/%s", path, entry->name);
            RS_packageRegisterModels(package, entry + 1, full_name);
            entry += entry->count;
        } else {
            int length = RS_gsysStrlen(entry->name);
            if (length > 3) {
                length -= 3;
                if (!RS_stringCompareNoCase(entry->name + length, "_su")) {
                    RS_gsysStrcpy(model_name, entry->name);
                    model_name[length] = 0;
                    if (!RS_modelIsLoaded(model_name)) {
                        sprintf(full_name, "%s%s%s_su", path ? path : "", path ? "/" : "", model_name);
                        parts.node_data = (ModelNodeData *)RS_findFile(full_name, 0);
                        sprintf(full_name, "%s%s%s_ge", path ? path : "", path ? "/" : "", model_name);
                        parts.mesh_data = (ModelMeshData *)RS_findFile(full_name, 0);
                        sprintf(full_name, "%s%s%s_si", path ? path : "", path ? "/" : "", model_name);
                        parts.materials = (MaterialList *)RS_findFile(full_name, 0);
                        sprintf(full_name, "%s%s%s_cl", path ? path : "", path ? "/" : "", model_name);
                        parts.shapes = (ModelShapes *)RS_findFile(full_name, 0);
                        sprintf(full_name, "%s%s%s_nm", path ? path : "", path ? "/" : "", model_name);
                        parts.named_nodes = (NamedNodes *)RS_findFile(full_name, 0);
                        RS_opkgRegisterStaticPackage(model_name, &parts);
                        RS_streamWeightsAddModel(model_name);
                        package->items[package->item_count].kind = PACKAGE_MODEL;
                        package->items[package->item_count].item = entry->name;
                        package->item_count++;
                    }
                } else {
                    RS_stringCompareNoCase(entry->name + length, "_an"); // UNUSED: nothing is done with the animations
                }
            }
            length = RS_gsysStrlen(entry->name);
            if (length > 5) {
                if (!RS_stringCompareNoCase(entry->name + (length - 5), "_dref")) {
                    RS_bundlesUse(&bundle_manager, entry->data);
                    package->items[package->item_count].kind = PACKAGE_BUNDLE;
                    package->items[package->item_count].item = entry->data;
                    package->item_count++;
                }
            }
            if (entry->count <= 1)
                break;
            entry++;
        }
    }
}

// Reads the next part of a preload, if there is enough memory for it.
void RS_preloadCacheReadNextBlock(PreloadCache *cache, Preload *preload)
{
    int handle;
    PreloadBlock *block;

    unsigned int size = preload->size - preload->done;
    if (size > PRELOAD_BLOCK_SIZE - 8)
        size = PRELOAD_BLOCK_SIZE - 8;
    if (RS_vmGetFreeSize() < 0x80000 || cache->size >= 0x200000 || !(block = (PreloadBlock *)RS_memAlloc(PRELOAD_BLOCK_SIZE, 0x801))) {
        preload->state = preload->blocks ? PRELOAD_DONE : PRELOAD_UNUSED;
        return;
    }

    RS_gsysLockMutex(data_progress_mutex);
    data_progress.preload_size += PRELOAD_BLOCK_SIZE;
    RS_gsysUnlockMutex(data_progress_mutex);
    block->next = 0;
    block->size = size;
    if (!preload->blocks) {
        preload->blocks = block;
    } else {
        PreloadBlock *last = preload->blocks;
        while (last->next)
            last = last->next;
        last->next = block;
    }

    Resource *resource = RESOURCE_PENDING;
    ReadRequest request;
    if (preload->file_name[0]) {
        resource = RS_gsysLoadResource(preload->file_name, 0, (void *)1, 0);
        RS_readRequestFromResource(&request, resource, preload->offset + preload->done, size, block->data);
    } else {
        RS_readRequestFromFile(&request, preload->file, preload->offset + preload->done, size, block->data);
    }
    RS_readRequestSetUser(&request, cache);
    RS_readRequestSetPriority(&request, 12);
    RS_gsysstreamStart(&handle, &request, RS_preloadCacheStreamCallback, READ_DIRECT);
    RS_gsysLockMutex(cache->mutex);
    RS_vmEvict(block->data, block->size);
    preload->done += size;
    if (preload->done >= preload->size)
        preload->state = PRELOAD_DONE;
    else
        preload->state = PRELOAD_READING;
    cache->size += size;
    if (resource != RESOURCE_PENDING)
        RS_gsysUnloadResource(resource, 0);
}

// Whether what was read is damaged.
static inline int RS_hasFailed(ZipStream *stream) { return stream->has_failed ? 1 : 0; }

static inline unsigned int RS_align16(unsigned int size) { return (size + 15) & ~15; }

// This is RS_packageFreeEntries.
static inline void RS_freeEntries(PackageEntry *entries)
{
    for (PackageEntry *entry = entries; entry->name; entry++) {
        if (!(entry->flags & PACKAGE_DIRECTORY)) {
            if (entry->flags & PACKAGE_BLOCK_START)
                package_free(entry->data);
        }
    }
    RS_memFree(entries);
}

// Whether a package is being preloaded, or has been: then its data is taken from there.
static inline int RS_usePreload(PreloadCache *cache, const char *file_name)
{
    for (unsigned int i = 0; i < MAX_PRELOADS; i++) {
        switch (cache->preloads[i].state) {
        case PRELOAD_UNUSED:
            break;
        case PRELOAD_READING:
        case PRELOAD_DONE:
            if (!RS_stringCompareNoCase(file_name, cache->preloads[i].file_name)) {
                cache->number = i;
                cache->block_count = 0;
                return 1;
            }
            break;
        case PRELOAD_NEW:
            if (!RS_stringCompareNoCase(file_name, cache->preloads[i].file_name)) {
                cache->preloads[i].state = PRELOAD_UNUSED;
                return 0;
            }
            break;
        }
    }
    return 0;
}

// Allocates a block for the small files that wait for one, if there are enough of them or if no more come. flags and the entries before the given one say
// which they are. Returns how large the block is that is still to be allocated.
static inline unsigned int RS_placeSmallFiles(PackageEntry *entry, unsigned int size, int is_last, unsigned int flags, int memory_flags, int &block)
{
    if (!is_last && size < SHARED_BLOCK_SIZE)
        return size;

    u8 *memory = (u8 *)package_alloc(size, memory_flags);
    unsigned int block_bits = block++ << 16;

    for (unsigned int offset = 0; offset < size; entry--) {
        if ((entry->flags & (PACKAGE_WAITS | PACKAGE_FOR_CPU)) == flags) {
            entry->data = memory + offset;
            entry->flags &= ~PACKAGE_WAITS;
            if (offset == 0 && entry->size)
                entry->flags |= PACKAGE_BLOCK_START;
            entry->flags |= block_bits;
            offset = RS_align16(offset + entry->size + RS_getPadding(entry->flags));
        }
    }
    return 0;
}

// Reads a package and unpacks it: first the list of its files, then all their data. It starts again until the checksum is right.
void RS_dataThreadLoadPackage(DataRequest *request)
{
    char path[512];
    unsigned int list_size;
    Package *package = request->u.package.package;
    PackageInfo *info = package->info;
    u8 *memory = package->memory;
    int is_wrong;
    Resource *file;

    if (request->u.package.memory || request->u.package.file)
        file = RESOURCE_PENDING;
    else
        file = RS_gsysLoadResource(request->u.package.file_name, 0, (void *)1, 0);

    is_wrong = 1;
    ZipStream *stream = new ZipStream;
    RS_zipStreamInit(stream, CHECKSUM_BLOCK_SIZE, 2);

    PackageEntry *entries = 0;

    do {
        if (entries)
            RS_freeEntries(entries);

        if (request->u.package.memory) {
            RS_zipStreamOpenMemory(stream, request->u.package.memory, request->u.package.size, 1);
        } else if (request->u.package.file) {
            RS_zipStreamOpenFile(stream, request->u.package.file, request->u.package.offset, request->u.package.size, 0x7fffffff, 0);
        } else {
            if (RS_usePreload(&preload_cache, request->u.package.file_name))
                RS_zipStreamSetInput(stream, RS_preloadCacheTakeBlock, &preload_cache);
            RS_zipStreamOpenResource(stream, file, 0, info->packed_size, info->size, info->has_checksums);
        }

        RS_streamReadInflate(stream, (u8 *)&list_size, sizeof(list_size));
        if (RS_hasFailed(stream))
            continue;
        entries = (PackageEntry *)RS_memAlloc(list_size - sizeof(list_size), 1);
        RS_streamReadInflate(stream, (u8 *)entries, list_size - sizeof(list_size));
        if (RS_hasFailed(stream)) {
            RS_memFree(entries);
            entries = 0;
            RS_zipStreamClose(stream);
            continue;
        }

        // What has been collected of the small files: those for the graphics chip, and those for the processor
        unsigned int shared_size = 0;
        unsigned int cpu_shared_size = 0;
        int block = 0;
        PackageEntry *entry;
        unsigned int offset; // of entry

        RS_gsysStrcpy(path, "/");
        for (entry = entries, offset = 0; entry->name; entry++, offset += sizeof(PackageEntry)) {
            // In the file these are offsets.
            entry->count = (entry->count - offset) / sizeof(PackageEntry);
            entry->name = entry->name + (unsigned int)entries - sizeof(list_size);
            RS_gsysStrcat(path, entry->name);
            if (entry->flags & PACKAGE_DIRECTORY)
                RS_gsysStrcat(path, "/");

            unsigned int size; // first that of its name, then the bytes up to the next file's data
            if (!(entry->flags & PACKAGE_DIRECTORY)) {
                size = RS_gsysStrlen(entry->name);

                if (size > 3 && entry->name[size - 3] == '_') {
                    int ending = entry->name[size - 2] << 8 | entry->name[size - 1];

                    if (ending == ('a' << 8 | 'n') || ending == ('c' << 8 | 'l') && RS_gsysStrstrNoCase(entry->name, "wire") == entry->name)
                        entry->flags |= PACKAGE_FOR_CPU;
                }
                if (size > 6 && !RS_stringCompareNoCase(entry->name + (size - 6), ".minfo"))
                    entry->flags |= PACKAGE_FOR_CPU;
                if (!RS_stringCompareNoCase(entry->name, "txtData") || !RS_stringCompareNoCase(entry->name, "dbg")
                    || !RS_stringCompareNoCase(entry->name, "memcard") || !RS_stringCompareNoCase(entry->name, "spl"))
                    entry->flags |= PACKAGE_FOR_CPU;
            }

            if (!(entry->flags & PACKAGE_DIRECTORY)) {
                if (info)
                    size = (!entry[1].name ? info->size - list_size : (unsigned int)entry[1].data) - (unsigned int)entry->data;
                else if (!entry[1].name)
                    size = (entry->size + 31) & ~31;
                else
                    size = -(unsigned int)entry->data + (unsigned int)entry[1].data;
                entry->flags |= (size - entry->size) << 24;

                if (memory) {
                    entry->data = memory;
                    memory += size;
                } else if (size < SMALL_FILE_SIZE) {
                    entry->flags |= PACKAGE_WAITS;
                    if (entry->flags & PACKAGE_FOR_CPU)
                        cpu_shared_size = RS_placeSmallFiles(entry, RS_align16(cpu_shared_size + size), 0, PACKAGE_WAITS | PACKAGE_FOR_CPU, 1, block);
                    else
                        shared_size = RS_placeSmallFiles(entry, RS_align16(shared_size + size), 0, PACKAGE_WAITS, 6, block);
                } else {
                    entry->data = (u8 *)package_alloc(RS_align16(size), entry->flags & PACKAGE_FOR_CPU ? 1 : 6);
                    entry->flags |= PACKAGE_BLOCK_START;
                    entry->flags |= block++ << 16;
                }
            }
            if (!(entry->flags & PACKAGE_DIRECTORY) && RS_gsysStrrchr(path, '/'))
                RS_gsysStrrchr(path, '/')[1] = 0;
            if (entry->count <= 1 && RS_gsysStrrchr(path, '/')) {
                *RS_gsysStrrchr(path, '/') = 0;
                if (RS_gsysStrrchr(path, '/'))
                    RS_gsysStrrchr(path, '/')[1] = 0;
            }
        }
        // UNUSED: setting the two sizes back to 0.
        if (cpu_shared_size) {
            unsigned int size = cpu_shared_size;
            cpu_shared_size = 0;
            RS_placeSmallFiles(entry, size, 1, PACKAGE_WAITS | PACKAGE_FOR_CPU, 1, block);
        }
        if (shared_size) {
            unsigned int size = shared_size;
            shared_size = 0;
            RS_placeSmallFiles(entry, size, 1, PACKAGE_WAITS, 6, block);
        }

        RS_gsysStrcpy(path, "/");
        for (entry = entries; entry->name; entry++) {
            RS_gsysStrcat(path, entry->name);
            if (entry->flags & PACKAGE_DIRECTORY)
                RS_gsysStrcat(path, "/");
            if (!(entry->flags & PACKAGE_DIRECTORY) && RS_gsysStrrchr(path, '/'))
                RS_gsysStrrchr(path, '/')[1] = 0;
            if (!(entry->flags & PACKAGE_DIRECTORY)) {
                RS_streamReadInflate(stream, entry->data, entry->size + RS_getPadding(entry->flags));
                if (RS_hasFailed(stream))
                    break;
                if (!(entry->flags & PACKAGE_FOR_CPU))
                    DCFlushRange(entry->data, entry->size + RS_getPadding(entry->flags));
            }
            if (entry->count <= 1 && RS_gsysStrrchr(path, '/')) {
                *RS_gsysStrrchr(path, '/') = 0;
                if (RS_gsysStrrchr(path, '/'))
                    RS_gsysStrrchr(path, '/')[1] = 0;
            }
        }
        if (!info)
            is_wrong = 0;
        else if (stream->checksum == info->checksum && !RS_hasFailed(stream))
            is_wrong = 0;
        RS_zipStreamClose(stream);
    } while (is_wrong);

    RS_zipStreamFree(stream);
    delete stream;
    if (file != RESOURCE_PENDING)
        RS_gsysUnloadResource(file, 0);
    package->entries = entries;
}

// The thread: reads a part of a file.
void RS_dataThreadRead(DataRequest *request)
{
    // Its user value is 1, which nobody reads: there is no function to call when it is done.
    Resource *file = RS_gsysLoadResource(request->u.read.file_name, 0, (void *)1, 0);

    if (!request->u.read.memory)
        request->u.read.memory = RS_memAlloc(request->u.read.size, request->u.read.memory_flags);
    if (!reads_in_one_go) {
        unsigned int left = request->u.read.size;
        unsigned int done = 0;
        u8 *memory = (u8 *)request->u.read.memory;
        while (left) {
            unsigned int size = left;
            if (size > READ_PART_SIZE)
                size = READ_PART_SIZE;
            left -= size;
            RS_gsysGetData(file, request->u.read.offset + done, size, memory + done, 0);
            done += size;
            RS_gsysLockMutex(data_progress_mutex);
            data_progress.size -= size;
            RS_gsysUnlockMutex(data_progress_mutex);
        }
    } else {
        RS_gsysGetData(file, request->u.read.offset, request->u.read.size, request->u.read.memory, 0);
        RS_gsysLockMutex(data_progress_mutex);
        data_progress.size -= request->u.read.size;
        RS_gsysUnlockMutex(data_progress_mutex);
    }
    RS_gsysUnloadResource(file, 0);
    DCFlushRange(request->u.read.memory, request->u.read.size);
    if (request->u.read.done) {
        RS_gsysLockMutex(data_thread_mutex);
        request->u.read.done(request->u.read.memory, request->u.read.size, request->u.read.user);
        RS_gsysUnlockMutex(data_thread_mutex);
        request->u.read.done = 0;
    }
}

static inline void RS_initPreloads(PreloadCache *cache)
{
    for (unsigned int i = 0; i < MAX_PRELOADS; i++)
        cache->preloads[i].state = PRELOAD_UNUSED;
    cache->mutex = RS_gsysCreateMutex(1);
    cache->number = -1;
    cache->size = 0;
}

// Reads a part of a preload: of one that has been started already, else of a new one. Only while the disc has had nothing to read for a while.
// Returns whether there was something to do.
static inline int RS_updatePreloads(PreloadCache *cache)
{
    int is_busy = 0;

    if (RS_textureStreamingGetIdleTime() < 0.5f)
        return 0;
    for (unsigned int pass = 0; pass < 2 && !is_busy; pass++) {
        for (unsigned int i = 0; i < MAX_PRELOADS && !is_busy; i++) {
            switch (cache->preloads[i].state) {
            case PRELOAD_UNUSED:
                break;
            case PRELOAD_READING:
                RS_preloadCacheReadNextBlock(cache, &cache->preloads[i]);
                is_busy = 1;
                break;
            case PRELOAD_NEW:
                if (pass != 0) {
                    cache->preloads[i].state = PRELOAD_READING;
                    RS_preloadCacheReadNextBlock(cache, &cache->preloads[i]);
                    is_busy = 1;
                }
                break;
            }
        }
    }
    return is_busy;
}

// Adds what the request says to what is preloaded, or throws everything away.
static inline void RS_preload(PreloadCache *cache, DataRequest *request)
{
    if (!request->u.preload.file_name[0] && !request->u.preload.file)
        RS_preloadCacheClear(cache);
    else if (request->u.preload.file_name[0])
        RS_preloadCacheAddFile(cache, request->u.preload.file_name, request->u.preload.offset, request->u.preload.size);
    else
        RS_preloadCacheAddOpenFile(cache, request->u.preload.file, request->u.preload.offset, request->u.preload.size);
}

// Reads a part of an open file, and waits for it.
static inline void RS_readFile(DataRequest *request)
{
    int handle;
    ReadRequest read;
    Mutex *mutex = RS_gsysCreateMutex(1);

    RS_readRequestFromFile(&read, request->u.read_file.file, request->u.read_file.offset, request->u.read_file.size, request->u.read_file.memory);
    RS_readRequestSetUser(&read, mutex);
    RS_gsysstreamStart(&handle, &read, RS_dataThreadOnRead, READ_DIRECT);
    RS_gsysLockMutex(mutex); // RS_dataThreadOnRead unlocks it
    RS_gsysDeleteMutex(mutex);
}

// The data manager's thread: does what the game asks for, forever. While there is nothing to do it loads bundles and reads ahead.
void RS_dataThread(void *)
{
    RS_setUpNumberFormats();
    RS_initPreloads(&preload_cache);
    for (;;) {
        DataRequest *request = (DataRequest *)RS_gsysPollMsgQueue(data_requests);

        if (!request) {
            if (RS_bundlesLoadNext(&bundle_manager) || RS_updatePreloads(&preload_cache))
                continue;
            request = (DataRequest *)RS_gsysReceiveMsgQueue(data_requests);
        }
        // Waits as long as the game holds the thread up.
        RS_gsysLockMutex(data_thread_mutex);
        RS_gsysUnlockMutex(data_thread_mutex);

        switch (request->kind) {
        case REQUEST_PACKAGE:
            RS_dataThreadLoadPackage(request);
            break;
        case REQUEST_READ:
            RS_dataThreadRead(request);
            break;
        case REQUEST_READ_FILE:
            RS_readFile(request);
            break;
        case REQUEST_PRELOAD:
            RS_preload(&preload_cache, request);
            break;
        case REQUEST_WAKE:
            RS_gsysLockMutex(data_progress_mutex);
            waiting_wake_count--;
            RS_gsysUnlockMutex(data_progress_mutex);
            break;
        }

        if (!request->is_silent)
            RS_gsysSendMsgQueue(finished_data_requests, request, MESSAGE_WAIT);
        else if (!request->is_kept)
            RS_memFree(request);
    }
}

// Keeps the thread that reads the disc from working, or lets it go on. The calls are counted. Returns whether it is kept from working now.
int RS_dataManSetPaused(int is_locked)
{
    if (data_man_is_ready) {
        if (is_locked) {
            data_man_pause_count++;
            if (data_man_pause_count == 1)
                RS_gsysLockMutex(data_thread_mutex);
        } else {
            if (data_man_pause_count > 0) {
                data_man_pause_count--;
                if (!data_man_pause_count)
                    RS_gsysUnlockMutex(data_thread_mutex);
            }
        }
        is_locked = data_man_pause_count > 0;
    }
    return is_locked;
}

// Sets the functions that get and free the memory for the files of packages; 0: the usual ones.
void RS_dataManSetCustomAlloc(PackageAllocate allocate, PackageFree release)
{
    if (!allocate || !release) {
        package_alloc = RS_dataManDefaultAlloc;
        package_free = RS_dataManDefaultFree;
    } else {
        package_alloc = allocate;
        package_free = release;
    }
}

// Wakes the data manager's thread, unless two such requests are waiting for it already. Called twice per second.
void RS_dataManWakeThread()
{
    RS_gsysLockMutex(data_progress_mutex);
    if (waiting_wake_count <= 1) {
        waiting_wake_count++;
        DataRequest *request = RS_newRequest();
        request->kind = REQUEST_WAKE;
        request->is_silent = 1;
        request->is_kept = 0;
        RS_sendRequest(request);
    }
    RS_gsysUnlockMutex(data_progress_mutex);
}

// Lets the thread read a part of a file. size 0: the rest of the file. is_new: takes memory for it, else memory is where it goes (0: the thread takes some).
// Returns that memory. The same as RS_dataManRead but for that.
void *RS_dataManReadInto(void *memory, const char *name, unsigned int offset, unsigned int size, int is_new,
                         int memory_flags, ReadDone done, void *user)
{
    RS_loadPackageList();
    if (!size)
        size = RS_gsysGetResourceSize(name, 0, 0, 0) - offset;
    if (is_new)
        memory = RS_memAlloc(size, memory_flags);
    RS_addProgress(size);

    DataRequest *request = RS_newRequest();
    request->kind = REQUEST_READ;
    request->is_silent = 0;
    request->is_kept = 0;
    RS_gsysStrcpy(request->u.read.file_name, name);
    request->u.read.offset = offset;
    request->u.read.size = size;
    request->u.read.memory_flags = memory_flags;
    request->u.read.done = done;
    request->u.read.user = user;
    request->u.read.memory = memory;
    RS_sendRequest(request);
    return memory;
}

// Reads a part of a file in the background. size 0: the rest of the file. is_new: takes memory for it and returns that.
void *RS_dataManRead(const char *name, u32 offset, u32 size, int is_new, int memory_flags, ReadDone done, void *user)
{
    return RS_readPart(0, name, offset, size, is_new, memory_flags, done, user);
}

// Reads a part of an open file, and waits for it unless the flags say otherwise.
void RS_dataManReadOpenFile(void *memory, void *file, unsigned int offset, unsigned int size, int flags, PackageCallback done, void *user)
{
    RS_loadPackageList();
    RS_addProgress(size);

    DataRequest *request = RS_newRequest();
    request->is_silent = 0;
    request->is_kept = 0;
    request->u.read_file.file = file;
    request->u.read_file.memory = memory;
    request->u.read_file.offset = offset;
    request->u.read_file.size = size;
    request->u.read_file.done = done;
    request->u.read_file.user = user;
    request->kind = REQUEST_READ_FILE;
    RS_sendRequest(request);
    if (!(flags & PACKAGE_DONT_WAIT))
        RS_loadingWait(0, 0, 1);
}

}

// Loads a package into memory of its own.
void RS_packageLoad(const char *file_name, const char *name, int flags, PackageCallback done, void *user)
{
    RS_streamOpen(0, file_name, name, flags, done, user);
}

// Unpacks a package that is in memory already.
void RS_packageLoadFromMemory(const u8 *memory, unsigned int size, const char *name, int flags, PackageCallback done, void *user)
{
    Package *package = (Package *)RS_memAlloc(sizeof(Package), 0);
    package->next = loaded_packages;
    RS_gsysStrcpy(package->name, name);
    package->info = 0;
    package->is_loading = 1;
    package->memory = 0;
    package->item_count = 0;
    package->has_memory = 0;
    loaded_packages = package;
    RS_addProgress(size);

    DataRequest *request = RS_newRequest();
    request->u.package.package = package;
    request->u.package.done = done;
    request->u.package.user = user;
    request->kind = REQUEST_PACKAGE;
    request->is_silent = 0;
    request->is_kept = 0;
    request->u.package.file = 0;
    request->u.package.memory = memory;
    request->u.package.size = size;
    request->u.package.flags = flags;
    RS_gsysStrcpy(request->u.package.file_name, name);
    RS_sendRequest(request);
    if (!(flags & PACKAGE_DONT_WAIT))
        RS_loadingWait(0, 0, 1);
}

// Loads a package that is a part of an open file.
void RS_packageLoadFromOpenFile(void *file, unsigned int offset, unsigned int size, const char *name, int flags, PackageCallback done, void *user)
{
    Package *package = (Package *)RS_memAlloc(sizeof(Package), 0);
    package->next = loaded_packages;
    RS_gsysStrcpy(package->name, name);
    package->info = 0;
    package->is_loading = 1;
    package->memory = 0;
    package->item_count = 0;
    package->has_memory = 0;
    loaded_packages = package;
    RS_addProgress(size);

    DataRequest *request = RS_newRequest();
    request->u.package.package = package;
    request->u.package.done = done;
    request->u.package.user = user;
    request->u.package.file = file;
    request->u.package.offset = offset;
    request->kind = REQUEST_PACKAGE;
    request->is_silent = 0;
    request->is_kept = 0;
    request->u.package.memory = 0;
    request->u.package.size = size;
    request->u.package.flags = flags;
    RS_gsysStrcpy(request->u.package.file_name, name);
    RS_sendRequest(request);
    if (!(flags & PACKAGE_DONT_WAIT))
        RS_loadingWait(0, 0, 1);
}

// Registers the textures and models of a package that was loaded without that.
void RS_packageRegister(const char *name)
{
    Package *package = loaded_packages;
    while (package && RS_stringCompareNoCase(name, package->name))
        package = package->next;
    RS_packageRegisterTextures(package, package->entries, 0);
    RS_packageRegisterModels(package, package->entries, 0);
}

// Whether a package is loaded, or is being loaded.
int RS_packageIsLoaded(const char *name)
{
    for (Package *package = loaded_packages; package; package = package->next) {
        if (!RS_stringCompareNoCase(name, package->name))
            return 1;
    }
    return 0;
}

// Called when RS_packedPackageRead has read a packed package.
void RS_packedPackageOnRead(void *memory, unsigned int size, void *user)
{
    PackedPackage *packed = (PackedPackage *)user;

    packed->memory = memory;
    packed->is_loading = 0;
    RS_vmEvict(memory, size);
}

// Frees a package that is in memory packed.
void RS_packedPackageFree(const char *name)
{
    PackedPackage *packed = RS_packedPackageFind(name);
    if (packed) {
        RS_memFree(packed->memory);
        packed->memory = 0;
        packed->info = 0;
    }
}

// Throws away everything that was preloaded.
void RS_dataManClearPreloads()
{
    DataRequest *request = RS_newRequest();
    request->is_kept = 0;
    request->u.preload.file_name[0] = 0;
    request->kind = REQUEST_PRELOAD;
    request->is_silent = 1;
    request->u.preload.file = 0;
    RS_sendRequest(request);
    preload_purpose = -1;
}

// Finds a package that is in memory packed.
PackedPackage *RS_packedPackageFind(const char *name)
{
    for (int i = 0; i < MAX_PACKED_PACKAGES; i++) {
        if (packed_packages[i].info && !RS_stringCompareNoCase(packed_packages[i].info->name, name))
            return &packed_packages[i];
    }
    return 0;
}

// Gives the sizes of a package on the disc; both pointers can be 0. Returns whether there is such a package.
int RS_packageGetSizes(const char *name, unsigned int *packed_size, unsigned int *size)
{
    PackageInfo *info = disc_packages;
    for (int i = 0; i < disc_package_count; i++, info++) {
        if (!RS_stringCompareNoCase(info->name, name)) {
            if (packed_size)
                *packed_size = info->packed_size;
            if (size)
                *size = info->size;
            return 1;
        }
    }
    return 0;
}

// Finds a file by its full path in the packages that are loaded; size can be 0.
TextureFile *RS_packagesFindFile(const char *name, unsigned int *size)
{
    return (TextureFile *)RS_findFile(name, size);
}

// Finds a file by its name in the packages that are loaded, in any directory; size can be 0. Most of them are textures.
TextureFile *RS_textureFind(const char *name, unsigned int *size)
{
    for (Package *package = loaded_packages; package; package = package->next) {
        if (!package->is_loading) {
            PackageEntry *entry = RS_packageFindEntry(package->entries, name, 1);
            if (entry) {
                if (size)
                    *size = entry->size;
                return (TextureFile *)entry->data;
            }
        }
    }
    return 0;
}

// Adds a part of an open file to what is preloaded, unless it is there already.
void RS_preloadCacheAddOpenFile(PreloadCache *cache, void *file, unsigned int offset, unsigned int size)
{
    for (unsigned int i = 0; i < MAX_PRELOADS; i++) {
        Preload *preload = &cache->preloads[i];
        if (preload->state == PRELOAD_UNUSED) {
            preload->done = 0;
            preload->state = PRELOAD_NEW;
            preload->size = size;
            preload->file = file;
            preload->offset = offset;
            preload->file_name[0] = 0;
            return;
        }
        if (preload->file == file && preload->offset == offset)
            return;
    }
}

// Adds a part of a file to what is preloaded, unless it is there already.
void RS_preloadCacheAddFile(PreloadCache *cache, const char *file_name, unsigned int offset, unsigned int size)
{
    for (unsigned int i = 0; i < MAX_PRELOADS; i++) {
        if (cache->preloads[i].state == PRELOAD_UNUSED) {
            cache->preloads[i].offset = offset;
            cache->preloads[i].state = PRELOAD_NEW;
            cache->preloads[i].size = size;
            cache->preloads[i].done = 0;
            cache->preloads[i].file = 0;
            RS_gsysStrcpy(cache->preloads[i].file_name, file_name);
            return;
        }
        if (!RS_stringCompareNoCase(cache->preloads[i].file_name, file_name) && cache->preloads[i].offset == offset)
            return;
    }
}

// Throws away everything that was preloaded.
void RS_preloadCacheClear(PreloadCache *cache)
{
    for (unsigned int i = 0; i < MAX_PRELOADS; i++) {
        switch (cache->preloads[i].state) {
        case PRELOAD_UNUSED:
            break;
        case PRELOAD_READING:
        case PRELOAD_DONE:
            while (cache->preloads[i].blocks) {
                PreloadBlock *block = cache->preloads[i].blocks;
                cache->preloads[i].blocks = block->next;
                RS_memFree(block);
            }
            cache->preloads[i].state = PRELOAD_UNUSED;
            break;
        case PRELOAD_NEW:
            cache->preloads[i].state = PRELOAD_UNUSED;
            break;
        }
    }
    cache->size = 0;
    RS_gsysLockMutex(data_progress_mutex);
    data_progress.preload_size = 0;
    RS_gsysUnlockMutex(data_progress_mutex);
}

// Gives a stream the next block that was preloaded and frees the one before. Returns 0 if there are no more.
int RS_preloadCacheTakeBlock(u8 **data, unsigned int *size, void *user)
{
    PreloadCache *cache = (PreloadCache *)user;
    int number = cache->number;

    if (cache->block_count > 0) {
        PreloadBlock *block = cache->preloads[number].blocks;
        RS_gsysLockMutex(data_progress_mutex);
        data_progress.preload_size -= PRELOAD_BLOCK_SIZE;
        RS_gsysUnlockMutex(data_progress_mutex);
        cache->size -= block->size;
        cache->preloads[number].blocks = block->next;
        RS_memFree(block);
        if (!cache->preloads[number].blocks) {
            cache->preloads[number].state = PRELOAD_UNUSED;
            return 0;
        }
    }
    cache->block_count++;
    *data = cache->preloads[number].blocks->data;
    *size = cache->preloads[number].blocks->size;
    return 1;
}

// Called when the disc has read a part of a preload.
void RS_preloadCacheStreamCallback(int result, int handle)
{
    ReadState state;

    RS_gsysstreamGetState(handle, &state);
    PreloadCache *cache = (PreloadCache *)state.user;
    if (result == READ_EVENT_DONE)
        RS_gsysUnlockMutex(cache->mutex);
}

// Frees the entries of a package and the blocks with its files.
void RS_packageFreeEntries(PackageEntry *entries)
{
    for (PackageEntry *entry = entries; entry->name; entry++) {
        if (!(entry->flags & PACKAGE_DIRECTORY)) {
            if (entry->flags & PACKAGE_BLOCK_START)
                package_free(entry->data);
        }
    }
    RS_memFree(entries);
}

// Called when the disc has read a part of an open file for the thread, which waits for the mutex.
void RS_dataThreadOnRead(int result, int handle)
{
    ReadState state;

    if (result == READ_EVENT_DONE) {
        RS_gsysstreamGetState(handle, &state);
        RS_gsysUnlockMutex((Mutex *)state.user);
    }
}

// Gets the memory for the files of packages, unless RS_dataManSetCustomAlloc has set another function for that.
void *RS_dataManDefaultAlloc(unsigned int size, int flags)
{
    return RS_memAlloc(size, flags);
}

// Frees the memory for the files of packages, unless RS_dataManSetCustomAlloc has set another function for that.
void RS_dataManDefaultFree(void *memory)
{
    RS_memFree(memory);
}
