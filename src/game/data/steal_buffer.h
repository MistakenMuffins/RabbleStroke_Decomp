#ifndef STEAL_BUFFER_H
#define STEAL_BUFFER_H

#include "data/texture_streamer.h"

// Gives the buffer to something else, unless a texture is read now. All textures go back to the sizes that are always in memory.
inline int RS_stealBuffer(DMANtexStreamer *streamer, unsigned char **buffer, unsigned int *size)
{
    if (!streamer->is_paused || streamer->state != STREAM_IDLE) {
        RS_debugPrint("\x1b[31mDMANtexStreamer::stealBuffer():\x1b[30m failed b/c !idle\n");
        return 0;
    }

    unsigned int i;
    StreamTexture *texture;
    RS_gsysLockMutex(streamer->mutex);
    for (i = 0, texture = streamer->textures; i < STREAM_TEXTURE_COUNT; i++, texture++) {
        if (texture->levels) {
            RS_texMgrDropLoadedLevels(texture_manager, i + 1);
            RS_texPoolFreeSlot(streamer, texture->slot);
            texture->levels = 0;
            texture->priority = 0;
            texture->slot = STREAM_SLOT_COUNT;
        }
    }
    RS_gsysUnlockMutex(streamer->mutex);

    for (i = 0; i < 4; i++)
        RS_texPoolAgeSlots(streamer);
    *buffer = streamer->buffer;
    *size = streamer->buffer_size;
    streamer->is_stolen = 1;
    return 1;
}

#endif
