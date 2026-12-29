// The class VIDPlayer: one movie that is open.

#include "console.h"
#include "math_asm.h"
#include "movie/video.h"
#include "objects/object_table.h"
#include "system/memory_heap.h"

// Opens a movie: the ending of its name says of which kind it is.
int VIDPlayer::RS_init(const char *name, void *(*allocate)(unsigned int size), void (*release)(void *memory),
                       void *(*allocate_cache)(unsigned int size), int is_looped, int without_picture_pool, int chunk_count)
{
    if (!(this->allocate = allocate))
        this->allocate = RS_movieDefaultAlloc;
    if (!(this->release = release))
        this->release = RS_movieDefaultFree;
    if (!(this->allocate_cache = allocate_cache))
        this->allocate_cache = RS_movieDefaultAllocCache;
    RS_close();
    is_closed = false;
    is_closing = false;
    movie_free_cache = LOCKED_CACHE->bytes;

    buffer = new (MEMORY_FLAG_QUIET) MovieBuffer;
    if (!buffer)
        return false;
    if (!buffer->RS_init(this->allocate, this->release, chunk_count)) {
        delete buffer;
        buffer = 0;
        return false;
    }
    if (RS_gsysStrstr(name, ".vid")) {
        stream = new (MEMORY_FLAG_QUIET) VIDAsyncDvdStreamDivX(this->allocate, this->release, this->allocate_cache, buffer, &is_closing,
                                                               without_picture_pool);
        kind = VIDEO_VID;
    } else if (RS_gsysStrstr(name, ".movie")) {
        stream = new (MEMORY_FLAG_QUIET) VIDAsyncDvdStreamTHP(this->allocate, this->release, this->allocate_cache, buffer, &is_closing);
        kind = VIDEO_THP;
    }
    if (!stream) {
        delete buffer;
        buffer = 0;
        return false;
    }
    if (!stream->RS_open(name, 0)) {
        delete stream;
        stream = 0;
        delete buffer;
        buffer = 0;
        return false;
    }
    stream->RS_play(is_looped);
    close_delay = 3;
    time_left = 0.0f;
    return true;
}

// How movies take memory if they are not given a function for it.
void *RS_movieDefaultAlloc(unsigned int size) { return RS_memAlloc(size, MEMORY_FLAG_QUIET | MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4); }

// How movies give memory back if they are not given a function for it.
void RS_movieDefaultFree(void *memory) { RS_memFree(memory); }

// How movies take a part of the locked cache if they are not given a function for it.
void *RS_movieDefaultAllocCache(unsigned int size)
{
    u8 *memory = movie_free_cache;
    movie_free_cache = (u8 *)(((unsigned int)memory + size + 31) & ~31);
    return memory;
}

// A movie player that has no movie yet.
VIDPlayer::VIDPlayer()
{
    is_closing = false;
    buffer = 0;
    stream = 0;
    is_closed = false;
    is_playing = false;
    needs_frame = false;
    time_left = 0.0f;
    mutex = RS_gsysCreateMutex(false);
    kind = 0;
    close_delay = 0;
}

// Removes a movie player.
VIDPlayer::~VIDPlayer()
{
    RS_close();
    RS_gsysDeleteMutex(mutex);
}

// Closes a movie. That is only finished when the player has been asked three times and its last chunk has been read.
void VIDPlayer::RS_close()
{
    if (is_closed)
        return;
    close_delay--;
    is_closing = true;
    if (stream && !stream->RS_stopLoad())
        return;
    if (close_delay > 0)
        return;
    delete stream;
    stream = 0;
    if (buffer) {
        buffer->RS_freeChunkMemory();
        delete buffer;
    }
    buffer = 0;
    is_closed = true;
}

// Makes the textures of a movie's picture.
int VIDPlayer::RS_getTextures(TextureObject *y, TextureObject *u, TextureObject *v)
{
    if (is_closing || !stream || !stream->state.has_picture)
        return false;
    return stream->RS_getTexturesLocked(y, u, v);
}

// Puts a movie's new picture into its textures.
int VIDPlayer::RS_updateTextures(TextureObject *y, TextureObject *u, TextureObject *v)
{
    if (is_closing || !stream || !stream->state.has_picture)
        return false;
    return stream->RS_updateTexturesLocked(y, u, v);
}

// Whether a movie has a picture to show.
int VIDPlayer::RS_hasPicture() const
{
    if (is_closing || !stream)
        return false;
    return stream->state.has_picture;
}

// The size of the textures with a movie's picture.
void VIDPlayer::RS_getTextureSize(float *width, float *height)
{
    *width = stream->RS_getWidth();
    *height = stream->RS_getHeight();
}

// The size of a movie's picture: the part of its textures that is shown.
void VIDPlayer::RS_getShownSize(float *width, float *height)
{
    *width = stream->RS_getShownWidth();
    *height = stream->RS_getShownHeight();
}

// Whether a movie is over.
int VIDPlayer::RS_isOver() const { return stream->RS_isOver(); }

// Counts down the time of the frame that is shown. When it is over, the next frame gets as much less as it was late.
inline int RS_isFrameOver(VIDPlayer *player, float seconds)
{
    float frame_rate = player->stream->RS_getFrameRate();

    player->time_left -= seconds;
    float frame_time = 1.0f / frame_rate;
    if (player->time_left <= 0.0f) {
        player->time_left += frame_time;
        player->time_left = RS_min(player->time_left, frame_time);
        return true;
    }
    return false;
}

// Counts down the time of a movie's frame, and has the next one decoded when it is over.
void VIDPlayer::RS_update(float seconds)
{
    if (is_playing) {
        RS_gsysLockMutex(mutex);
        if (!needs_frame && RS_isFrameOver(this, seconds)) {
            needs_frame = true;
            RS_movieThreadWake();
        }
        RS_gsysUnlockMutex(mutex);
    }
}

// Decodes the next frame of a movie if it needs one. The thread for movies does that.
void VIDPlayer::RS_decodeNextFrame()
{
    if (is_playing) {
        RS_gsysLockMutex(mutex);
        if (needs_frame) {
            if (!is_closing && stream->RS_decodeNextFrame())
                stream->VIDAsyncDvdStream::RS_startSound();
            needs_frame = false;
        }
        RS_gsysUnlockMutex(mutex);
    }
}
