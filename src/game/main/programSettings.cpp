#include "audio/audio.h"
#include "main/program_settings.h"
#include "models/model.h"

extern "C" {

// Gives where the sounds' part of the audio memory ends: there the virtual memory's part starts.
u32 RS_programGetVirtualStart()
{
    return memory_settings.virtual_start;
}

// Gives one of the settings of the disc's program, each in a type of its own. Returns how many bytes that takes, or 0 if there is no such setting. size:
// of the caller's result; only the first setting looks at it.
int RS_programGetSetting(int setting, void *result, int size)
{
    switch (setting) {
    case SETTING_MEMORY:
        RS_memCopy(result, &memory_settings, size);
        return sizeof(MemorySettings);
    case SETTING_GAME: {
        GameThreadSettings *game = (GameThreadSettings *)result;
        game->start = RS_gameMain;
        game->priority = 24;
        game->stack_size = 8192;
        return sizeof(GameThreadSettings);
    }
    case SETTING_FOLDER:
        *(const char **)result = "/Rogue3";
        return sizeof(const char *);
    case SETTING_DISC_THREAD: {
        DiscThreadSettings *thread = (DiscThreadSettings *)result;
        thread->slot_count = 10;
        thread->memory_size = 2 * 1024 * 1024;
        return sizeof(DiscThreadSettings);
    }
    default:
        return 0;
    }
}

}
