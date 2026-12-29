// The class VIDAsyncDvdStreamTHP: THP movies. Then what the reader of files calls, MovieDecoder, and the ring buffer that both kinds of movies have.

class type_info;
#pragma implementation "VIDAsyncDvdStreamTHP"

#include "console.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/object_table.h"
#include "system/memory_heap.h"

// Opens a THP movie: reads its header, unless a loaded file has it already, and takes memory for four pictures.
int VIDAsyncDvdStreamTHP::RS_readHeader(void *file, const char *name, int unused, int sound_track)
{
    int has_failed = false;
    header = (ThpHeader *)allocate(sizeof(ThpHeader));
    RS_memClear(header, sizeof(ThpHeader));
    const u8 *info = 0;
    RS_movieFindInfoFile(&info, name);
    if (info) {
        RS_memCopy(header, info, sizeof(ThpHeader));
    } else if (!VIDAsyncDvdStream::RS_readAndWait(header, sizeof(ThpHeader), 0, file)) {
        RS_debugPrint(" ** Failed to read mov header at\n", 0);
        has_failed = true;
    }
    if (!has_failed) {
        buffer->first_size = buffer->next_size = header->first_size;
        buffer->first_offset = buffer->next_offset = header->first_offset;
        state.is_open = true;
        state.is_playing = false;
        state.is_looped = false;
        state.is_reading = false;
        buffer->write_index = 0;
        buffer->read_index = 0;
        buffer->next_frame = 0;
        buffer->memory = 0;
    }
    int size = header->width * header->height;
    int color_size = size / 4;
    work_memory = allocate(THP_WORK_MEMORY_SIZE);
    DCInvalidateRange(work_memory, THP_WORK_MEMORY_SIZE);
    for (u8 i = 0; i < THP_PICTURE_COUNT; i++) {
        u8 *memory = (u8 *)allocate(size + color_size + color_size);
        pictures[i].planes[0] = memory;
        pictures[i].planes[1] = memory + size;
        pictures[i].planes[2] = memory + size + color_size;
    }
    fn_7F6342AC();
    return !has_failed;
}

// A THP movie has no sound that could be started.
void VIDAsyncDvdStreamTHP::RS_startSound() {}

// A THP movie has no texts.
void VIDAsyncDvdStreamTHP::RS_showText(int language, float seconds, int length, const u16 *text) {}

// A THP movie, not opened yet.
VIDAsyncDvdStreamTHP::VIDAsyncDvdStreamTHP(void *(*allocate)(unsigned int size), void (*release)(void *memory),
                                           void *(*allocate_cache)(unsigned int size), MovieBuffer *buffer, const volatile int *is_closing)
    : VIDAsyncDvdStream(allocate, release, allocate_cache, buffer, is_closing)
{
    header = 0;
    work_memory = 0;
    decoding_picture = 255;
    picture = 255;
    picture_mutex = RS_gsysCreateMutex(false);
    for (u8 i = 0; i < THP_PICTURE_COUNT; i++)
        pictures[i].planes[0] = 0;
}

// Removes a THP movie.
VIDAsyncDvdStreamTHP::~VIDAsyncDvdStreamTHP()
{
    release(header);
    release(work_memory);
    for (u8 i = 0; i < THP_PICTURE_COUNT; i++)
        release(pictures[i].planes[0]); // one piece of memory for all three
    RS_gsysDeleteMutex(picture_mutex);
}

// Decodes a chunk of a THP movie: one picture. Four of them take turns; the one that was finished last may still be in use.
int VIDAsyncDvdStreamTHP::RS_decode(const MovieChunk *chunk)
{
    int is_done;
    u8 *data = &chunk->data[sizeof(ThpChunkHeader)];
    RS_gsysLockMutex(picture_mutex);
    int next = (decoding_picture + 1) % THP_PICTURE_COUNT;
    if (next != picture)
        decoding_picture = next;
    if (decoding_picture == next) {
        fn_7F62CDE4(data, pictures[decoding_picture].planes[0], pictures[decoding_picture].planes[1],
                    pictures[decoding_picture].planes[2], work_memory);
        picture = decoding_picture;
        is_done = true;
    } else {
        is_done = false;
    }
    RS_gsysUnlockMutex(picture_mutex);
    return is_done;
}

// A chunk of a THP movie has been read. It says how long the next one is.
void VIDAsyncDvdStreamTHP::RS_finishChunk(MovieBuffer *buffer, MovieChunk *chunk, int is_last)
{
    buffer->next_offset += buffer->next_size;
    chunk->size = buffer->next_size;
    if (!is_last)
        buffer->next_size = ((ThpChunkHeader *)chunk->data)->next_size;
    chunk->is_full = true;
    chunk->frame = buffer->next_frame;
}

// Makes the three textures of a THP movie's picture.
int VIDAsyncDvdStreamTHP::RS_getTextures(TextureObject *y, TextureObject *u, TextureObject *v)
{
    RS_gsysLockMutex(picture_mutex);
    u8 picture = this->picture;
    RS_gsysUnlockMutex(picture_mutex);
    u16 width = header->width;
    u16 height = header->height;
    u16 color_width = width / 2;
    u16 color_height = height / 2;
    fn_7F63999C(y, pictures[picture].planes[0], width, height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F63999C(u, pictures[picture].planes[1], color_width, color_height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F63999C(v, pictures[picture].planes[2], color_width, color_height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
    return true;
}

// Puts the new picture of a THP movie into its three textures.
int VIDAsyncDvdStreamTHP::RS_updateTextures(TextureObject *y, TextureObject *u, TextureObject *v)
{
    RS_gsysLockMutex(picture_mutex);
    u8 picture = this->picture;
    RS_gsysUnlockMutex(picture_mutex);
    fn_7F639D94(y, pictures[picture].planes[0]);
    fn_7F639D94(u, pictures[picture].planes[1]);
    fn_7F639D94(v, pictures[picture].planes[2]);
    return true;
}

// The width of a THP movie's textures.
unsigned int VIDAsyncDvdStreamTHP::RS_getWidth() { return header->width; }

// The height of a THP movie's textures.
unsigned int VIDAsyncDvdStreamTHP::RS_getHeight() { return header->height; }

// The width of a THP movie's picture: all of its textures.
unsigned int VIDAsyncDvdStreamTHP::RS_getShownWidth() { return header->width; }

// The height of a THP movie's picture: all of its textures.
unsigned int VIDAsyncDvdStreamTHP::RS_getShownHeight() { return header->height; }

// How many pictures the THP movie has.
int VIDAsyncDvdStreamTHP::RS_getFrameCount() { return header->frame_count; }

// How big the biggest chunk of the THP movie is.
unsigned int VIDAsyncDvdStreamTHP::RS_getChunkSize() { return header->chunk_size; }

// How many pictures the THP movie has in a second.
float VIDAsyncDvdStreamTHP::RS_getFrameRate() { return header->frame_rate; }

// A THP movie has no sound that would have to be ended.
void VIDAsyncDvdStreamTHP::RS_stopSound() {}

// Called by the reader of files when the next part of a movie is there, or when that failed.
void RS_vidMultiAsyncStreamCallback(int result, int handle)
{
    ReadState state;
    RS_gsysstreamGetState(handle, &state);
    VIDAsyncDvdStream *stream = (VIDAsyncDvdStream *)state.user;
    switch (result) {
    case READ_EVENT_FIRST:
    case READ_EVENT_CANCELLED:
        break;
    case READ_EVENT_DISC_ERROR:
        VIDAsyncDvdStream__RS_setError(stream, MOVIE_DISC_ERROR);
        break;
    case READ_EVENT_DONE:
        stream->RS_onChunkRead();
        break;
    }
}

// Called by the reader of files when what VIDAsyncDvdStream::RS_readAndWait waits for is there, or when that failed.
void RS_vidSyncStreamCallback(int result, int handle)
{
    ReadState state;
    RS_gsysstreamGetState(handle, &state);
    Mutex *mutex = (Mutex *)state.user;
    switch (result) {
    case READ_EVENT_FIRST:
    case READ_EVENT_CANCELLED:
        break;
    case READ_EVENT_DISC_ERROR:
    case READ_EVENT_DONE:
        RS_gsysUnlockMutex(mutex);
        break;
    }
}

// The decoder of a movie in the game's own format. Without makes_codec its codec is made later, by MovieDecoder::RS_createCodec.
MovieDecoder::MovieDecoder(u16 width, u16 height, void *(*allocate)(unsigned int size), void (*release)(void *memory),
                           void *(*allocate_cache)(unsigned int size), const MovieSoundInfo *sound, int makes_codec, int without_picture_pool)
{
    codec = 0;
    picture = 0;
    saved_cache = 0;
    size = sizeof(MovieDecoder) - sizeof(codec) - sizeof(picture) - sizeof(saved_cache);
    this->width = width;
    this->height = height;
    flags = without_picture_pool ? MOVIE_DECODER_B_PICTURES | MOVIE_DECODER_KEEPS_SHOWN | MOVIE_DECODER_WITHOUT_PICTURE_POOL
                                 : MOVIE_DECODER_B_PICTURES | MOVIE_DECODER_KEEPS_SHOWN;
    if (sound) {
        flags |= MOVIE_DECODER_HAS_SOUND;
        this->sound = *sound;
    }
    this->allocate = allocate;
    this->release = release;
    this->allocate_cache = allocate_cache;
    if (makes_codec)
        RS_createCodec();
}

// Removes the decoder of a movie.
MovieDecoder::~MovieDecoder() { RS_freeCodec(); }

// Prepares the decoder of a movie. It works in the first half of the locked cache, whose contents are kept in memory between two pictures.
int MovieDecoder::RS_createCodec()
{
    if (codec)
        RS_freeCodec();
    LCQueueWait(0);
    codec = VIDCreateDecoder(this);
    if (!codec) {
        RS_debugPrint("*** WARNING: Not able to create new decoder");
        return 0;
    }
    saved_cache = (u8 *)allocate(MOVIE_CACHE_SIZE);
    DCInvalidateRange(saved_cache, MOVIE_CACHE_SIZE);
    int were_enabled = OSDisableInterrupts();
    LCQueueWait(0);
    for (unsigned int i = 0; i < MOVIE_CACHE_SIZE; i += CACHE_COPY_BLOCKS * CACHE_BLOCK_SIZE)
        LCStoreBlocks(&saved_cache[i], &LOCKED_CACHE->bytes[i], 0);
    LCQueueWait(0);
    OSRestoreInterrupts(were_enabled);
    return codec ? 1 : 0;
}

// Removes the codec of a movie's decoder, and what it kept in the locked cache.
void MovieDecoder::RS_freeCodec()
{
    if (codec) {
        VIDDeleteDecoder(codec);
        codec = 0;
    }
    if (saved_cache) {
        release(saved_cache);
        saved_cache = 0;
    }
}

// The last picture that a movie's decoder has made.
MoviePicture *MovieDecoder::RS_lastDecodedFrame() const { return picture; }

// Decodes a picture of a movie. The decoder's part of the locked cache is loaded before that and saved again after it.
int MovieDecoder::RS_decode(const void *data, unsigned int size)
{
    if (!codec || !saved_cache)
        return 0;
    unsigned int i;
    LCQueueWait(11);
    for (i = 0; i < MOVIE_CACHE_SIZE; i += CACHE_COPY_BLOCKS * CACHE_BLOCK_SIZE)
        LCLoadBlocks(&LOCKED_CACHE->bytes[i], &saved_cache[i], 0);
    LCQueueWait(0);

    MoviePicture *picture;
    int is_done = 1;
    if (!VIDVideoDecode(codec, data, size, &picture))
        is_done = 0;
    this->picture = picture;

    LCQueueWait(11);
    for (i = 0; i < MOVIE_CACHE_SIZE; i += CACHE_COPY_BLOCKS * CACHE_BLOCK_SIZE)
        LCStoreBlocks(&saved_cache[i], &LOCKED_CACHE->bytes[i], 0);
    LCQueueWait(0);
    return is_done;
}

// Takes memory for the chunks of a movie that are read ahead.
int MovieBuffer::RS_allocChunkMemory(unsigned int chunk_size)
{
    chunk_size = (chunk_size + 31) & ~31;
    memory_size = chunk_size * chunk_count;
    memory = (u8 *)allocate(memory_size);
    if (!memory)
        return false;
    u8 *data = memory;
    for (unsigned int i = 0; i < chunk_count; i++) {
        chunks[i].data = data;
        data += chunk_size;
        chunks[i].is_full = false;
    }
    return true;
}

// Gives back the memory for the chunks of a movie.
void MovieBuffer::RS_freeChunkMemory()
{
    release(memory);
    memory = 0;
}

// An empty ring buffer for the chunks of a movie.
MovieBuffer::MovieBuffer()
{
    next_offset = 0;
    next_size = 0;
    next_frame = 0;
    frame = -1;
    write_index = 0;
    first_offset = 0;
    first_size = 0;
    read_index = 0;
    chunk_count = 0;
    memory = 0;
    allocate = 0;
    release = 0;
}

// Prepares a movie's ring buffer for that many chunks. Their memory is taken later, by MovieBuffer::RS_allocChunkMemory.
int MovieBuffer::RS_init(void *(*allocate)(unsigned int size), void (*release)(void *memory), int chunk_count)
{
    this->allocate = allocate;
    this->release = release;
    this->chunk_count = chunk_count;
    chunks = (MovieChunk *)RS_memAlloc(chunk_count * sizeof(MovieChunk), MEMORY_FLAG_QUIET);
    return chunks ? true : false;
}

// Removes the ring buffer of a movie with its chunks.
MovieBuffer::~MovieBuffer()
{
    release(memory);
    memory = 0;
    if (chunks) {
        delete[] chunks;
        chunks = 0;
    }
}
