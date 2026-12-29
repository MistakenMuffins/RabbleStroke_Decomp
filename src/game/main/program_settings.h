#ifndef PROGRAM_SETTINGS_H
#define PROGRAM_SETTINGS_H

#include "system/package_start.h"

// The settings of the disc's program, which RS_programGetSetting gives by their number.

enum {
    SETTING_MEMORY = 0, // a MemorySettings
    SETTING_GAME = 1, // a GameThreadSettings
    SETTING_FOLDER = 2, // a const char *: the folder of the game's files on the disc
    SETTING_DISC_THREAD = 3 // a DiscThreadSettings
};

// How the memory is shared out at the start.
struct MemorySettings {
    unsigned int virtual_start; // where the virtual memory's part of the audio memory starts: what is before it is for the sounds
    unsigned int virtual_size; // up to the end of the 16 MB
    const char *unk_8; // UNUSED: an empty text; RS_vmInit gets it, but doesn't read it
    unsigned int main_memory_size; // how much main memory holds the pages of virtual memory that are in use
};

// How the game is started, which is in the virtual memory.
struct GameThreadSettings {
    void (*start)();
    int stack_size; // of its thread, like the priority; nothing reads these two
    unsigned char priority;
};

extern "C" {

extern MemorySettings memory_settings;

void RS_gameMain(); // the start of the game

}

#endif
