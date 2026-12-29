#ifndef PACKAGE_START_H
#define PACKAGE_START_H

// What the start of the game and data_manager.h need of the packages (resource.h) and of the thread that reads from the disc (disc_thread.h).

// What that thread is started with.
struct DiscThreadSettings {
    int slot_count; // how many requests it can have at once
    int memory_size; // for all buffers together
};

struct Resource;

extern "C" {

void RS_gsysstreamInit(const DiscThreadSettings *settings); // gets the thread ready, and starts it
int RS_programGetSetting(int setting, void *result, int size); // gets a setting of the program, see program_settings.h; returns its size
int RS_gsysInitResources(const void *list, unsigned int size); // gets the packages ready; list: what is in resource.inf, or 0: reads it
// done in the next four: 0: it is done at once, else in the background, and done gets the result. id: of the package, 0: any.
Resource *RS_gsysLoadResource(const char *name, void (*done)(int result), void *user, int id); // opens a file; -1: in the background, or it isn't there
int RS_gsysGetData(Resource *resource, unsigned long long offset, int size, void *memory, void (*done)(int result)); // reads a part of it; returns size, or 0; -1: in the background
int RS_gsysUnloadResource(Resource *resource, void (*done)(int result)); // the file is not needed any more
int RS_gsysRegisterResource(const char *name, void (*done)(int result)); // opens a package; returns its id, or 0; -1: in the background
int RS_gsysGetResourceSize(const char *name, void (*callback)(long long size, int is_packed), int is_packed, int id); // the size of a file; is_packed: the packed one, if it has one

}

#endif
