// The class VIDAsyncDvdStream: reads the chunks of a movie ahead, and says which one is decoded next.

class type_info;
#pragma implementation "VIDAsyncDvdStream"

#include "cutscene/cutscene.h"
#include "graphics/image.h"
#include "movie/video.h"
#include "player/player_config.h"
#include "shading/texts.h"

// Which of the three sound tracks fits the language that is set: English, German (Japanese in the Japanese version) and French; in the American
// version English and French.
inline int RS_findSoundTrack()
{
    if (RS_gamehubGetRegion() == REGION_USA) {
        switch (RS_gamehubGetLanguage(SETTING_SPEECH)) {
        case LANGUAGE_US_ENGLISH:
            return 0;
        case LANGUAGE_FRENCH:
            return 1;
        default:
            return 0;
        }
    } else {
        switch (RS_gamehubGetLanguage(SETTING_SPEECH)) {
        case LANGUAGE_US_ENGLISH:
        case LANGUAGE_ENGLISH:
            return 0;
        case LANGUAGE_SPANISH:
            return 0;
        case LANGUAGE_ITALIAN:
            return 0;
        case LANGUAGE_GERMAN:
            return 1;
        case LANGUAGE_FRENCH:
            return 2;
        case LANGUAGE_JAPANESE:
            return 1;
        }
    }
    return 0;
}

// Opens the file of a movie and takes the memory for reading it ahead. BUG: if there is no memory for that, the file stays open.
int VIDAsyncDvdStream::RS_open(const char *name, int unused)
{
    if (state.is_open)
        VIDAsyncDvdStream__RS_closeFile(this);
    DiscFile *file = RS_gsysFOpen(name, "rb");
    if (file) {
        int sound_track = RS_findSoundTrack();
        if (RS_readHeader(file, name, unused, sound_track)) {
            if (buffer->RS_allocChunkMemory(RS_getChunkSize())) {
                RS_gsysStrncpy(this->name, name, sizeof(this->name));
                this->file = file;
                this->name[sizeof(this->name) - 1] = 0;
                return true;
            }
        } else {
            state.is_open = false;
            RS_gsysFClose(file);
        }
    }
    return false;
}

// Starts to play a movie: reads the first chunks and waits for them, then the next one in the background. A movie that isn't looped may have fewer chunks
// than the ring buffer has room for.
int VIDAsyncDvdStream::RS_startLoad(int mode, unsigned int chunk_count)
{
    if (state.is_open && !state.is_playing) {
        unsigned int count = chunk_count;
        if (count > buffer->chunk_count)
            count = buffer->chunk_count;
        int frame_count = RS_getFrameCount();
        state.is_looped = mode == VIDEO_LOOP;
        if (!state.is_looped && frame_count < buffer->chunk_count)
            count = frame_count;
        volatile unsigned int &index = buffer->write_index;
        for (unsigned int i = 0; i < count; i++) {
            if (!RS_readAndWait(buffer->chunks[index].data, buffer->next_size, buffer->next_offset, file)) {
                RS_setError(MOVIE_READ_ERROR);
                return false;
            }
            RS_finishChunk(buffer, &buffer->chunks[index], false);
            index = (index + 1) % buffer->chunk_count;
            buffer->next_frame++;
            if (buffer->next_frame > frame_count - 1 && state.is_looped)
                RS_rewind();
        }
        state.is_playing = true;
        state.is_all_read = false;
        state.is_over = false;
        RS_gsysLockMutex(mutex);
        RS_readMore();
        RS_gsysUnlockMutex(mutex);
        return true;
    }
    return false;
}

// Stops a movie and closes its file, unless something is still being read.
int VIDAsyncDvdStream::RS_stopLoad()
{
    if (this->state.is_open) {
        RS_gsysLockMutex(mutex);
        this->state.is_playing = false;
        this->state.is_reading = false;
        RS_stopSound();
        RS_gsysUnlockMutex(mutex);
        if (request_handle && RS_gsysstreamCancel(request_handle, false, true)) {
            this->state.is_reading = false;
            RS_setError(MOVIE_REQUEST_ERROR);
        }
        ReadState state;
        if (request_handle && RS_gsysstreamGetState(request_handle, &state) && (!state.is_done || state.is_busy))
            return false;
        for (unsigned int i = 0; i < buffer->chunk_count; i++)
            buffer->chunks[i].is_full = false;
        buffer->next_offset = buffer->first_offset;
        buffer->next_size = buffer->first_size;
        buffer->next_frame = 0;
        buffer->write_index = 0;
        buffer->read_index = 0;
        request_handle = 0;
        delete request;
        request = 0;
        RS_closeFile();
    }
    return true;
}

// Decodes the next picture of a movie, if its chunk has been read.
int VIDAsyncDvdStream::RS_decodeNextFrame()
{
    int has_new = false;
    RS_gsysLockMutex(mutex);
    unsigned int index = buffer->read_index;
    MovieChunk *chunk = &buffer->chunks[index];
    if (!*is_closing && chunk->is_full && !state.is_over && RS_decode(chunk)) {
        buffer->frame = chunk->frame;
        if (!state.is_looped && buffer->frame + 1 >= RS_getFrameCount())
            state.is_over = true;
        buffer->read_index = (index + 1) % buffer->chunk_count;
        chunk->is_full = false;
        state.has_picture = true;
        has_new = true;
    } else if (!state.is_over && !chunk->is_full && buffer->frame < 0) {
        state.has_picture = false;
    }
    RS_readMore();
    RS_gsysUnlockMutex(mutex);
    return has_new;
}

// A chunk of the movie has been read: finds out where the next one is and reads it, if there is room.
int VIDAsyncDvdStream::RS_onChunkRead()
{
    if (!*is_closing) {
        RS_gsysLockMutex(mutex);
        MovieChunk *chunk = &buffer->chunks[buffer->write_index];
        int was_reading = state.is_reading;
        state.is_reading = false;
        if (was_reading) { // BUG: else the mutex stays locked
            int is_last = buffer->next_frame >= RS_getFrameCount() - 1;
            RS_finishChunk(buffer, chunk, is_last);
            if (is_last)
                buffer->next_size = 0;
            buffer->next_frame++;
            buffer->write_index = (buffer->write_index + 1) % buffer->chunk_count;
            RS_readMore();
            RS_gsysUnlockMutex(mutex);
        }
    }
    return false;
}

// Starts to read the next chunk of a movie in the background. After the last one it begins again, if the movie is looped.
void VIDAsyncDvdStream::RS_readNextChunk()
{
    if (error || !state.is_playing)
        return;
    int has_failed = false;
    if (buffer->next_frame > RS_getFrameCount() - 1) {
        if (!state.is_looped) {
            state.is_all_read = true;
            return;
        }
        RS_rewind();
    }
    if (!request)
        request = new ReadRequest;
    if (!has_failed) {
        buffer->chunks[buffer->write_index].read_offset = buffer->next_offset;
        buffer->chunks[buffer->write_index].read_size = buffer->next_size;
        buffer->chunks[buffer->write_index].index = buffer->write_index;
        RS_readRequestFromFile(request, file, buffer->next_offset, buffer->next_size,
                    buffer->chunks[buffer->write_index].data);
        RS_readRequestSetUser(request, this);
        state.is_reading = true;
        if (RS_gsysstreamStart(&request_handle, request, RS_vidMultiAsyncStreamCallback, READ_DIRECT)) {
            state.is_reading = false;
            RS_setError(MOVIE_REQUEST_ERROR);
        }
    }
    RS_movieThreadSendMessage(VIDEO_WAKE);
}

// The name without folders and with the other ending; returns 0 if it is longer than size, or if it has no folder. BUG: if it is exactly as long as size, there
// is no room for the 0 at its end.
inline int RS_makeInfoName(const char *movie_name, char *name, unsigned int size)
{
    const char *start = RS_gsysStrrchr(movie_name, '/');
    if (!start || !*start || !++start || !*start || size < RS_gsysStrlen(start))
        return false;
    RS_gsysStrcpy(name, start);
    char *end = RS_gsysStrchr(name, '.');
    if (end)
        *end = 0;
    if (size < RS_gsysStrlen(name) + sizeof(".minfo") - 1)
        return false;
    RS_gsysStrcat(name, ".minfo");
    return true;
}

// Finds the loaded file with the beginning of a movie, which is called like the movie, but ends in ".minfo".
int RS_movieFindInfoFile(const u8 **file, const char *movie_name)
{
    char name[64];
    unsigned int size = 0;
    *file = 0;
    if (RS_makeInfoName(movie_name, name, sizeof(name)))
        *file = (const u8 *)RS_textureFind(name, &size);
    if (!*file)
        return 0;
    return size;
}

// What all kinds of movies have in common.
VIDAsyncDvdStream::VIDAsyncDvdStream(void *(*allocate)(unsigned int size), void (*release)(void *memory), void *(*allocate_cache)(unsigned int size),
                                     MovieBuffer *buffer, const volatile int *is_closing)
{
    request_handle = 0;
    request = 0;
    this->buffer = buffer;
    this->is_closing = is_closing;
    mutex = RS_gsysCreateMutex(false);
    this->allocate = allocate;
    this->release = release;
    this->allocate_cache = allocate_cache;
    file = 0;
    state.RS_clear();
    error = MOVIE_NO_ERROR;
    name[0] = 0;
    switch (RS_gamehubGetLanguage(SETTING_CAPTIONS)) {
    case LANGUAGE_US_ENGLISH:
    case LANGUAGE_ENGLISH:
        language = MOVIE_TEXTS_ENGLISH;
        break;
    case LANGUAGE_SPANISH:
        language = MOVIE_TEXTS_SPANISH;
        break;
    case LANGUAGE_ITALIAN:
        language = MOVIE_TEXTS_ITALIAN;
        break;
    case LANGUAGE_GERMAN:
        language = MOVIE_TEXTS_GERMAN;
        break;
    case LANGUAGE_FRENCH:
        language = MOVIE_TEXTS_FRENCH;
        break;
    case LANGUAGE_JAPANESE:
        language = MOVIE_TEXTS_JAPANESE;
        break;
    }
}

// Removes what all kinds of movies have in common.
VIDAsyncDvdStream::~VIDAsyncDvdStream()
{
    RS_gsysDeleteMutex(mutex);
    delete request;
}

// Remembers that reading the movie failed.
void VIDAsyncDvdStream__RS_setError(VIDAsyncDvdStream *stream, int error) { stream->RS_setError(error); }

// Closes the file of a movie, if it is neither played nor read any more.
int VIDAsyncDvdStream__RS_closeFile(VIDAsyncDvdStream *stream) { return stream->RS_closeFile(); }

// Whether all pictures of the movie have been decoded.
int VIDAsyncDvdStream::RS_isOver() const { return state.is_over; }

// Starts the sound of the movie: calls the method of the class that comes from this one.
void VIDAsyncDvdStream::RS_startSound() { RS_startSound(); }

// Reads a part of the movie's file and waits until it is there. BUG: if the request is not taken, nobody unlocks the mutex, and it waits for ever.
int VIDAsyncDvdStream::RS_readAndWait(void *memory, unsigned int size, unsigned int offset, void *file)
{
    Mutex *mutex = RS_gsysCreateMutex(true); // RS_vidSyncStreamCallback unlocks it
    ReadRequest request;
    RS_readRequestFromFile(&request, file, offset, size, memory);
    RS_readRequestSetUser(&request, mutex);
    if (RS_gsysstreamStart(&request_handle, &request, RS_vidSyncStreamCallback, READ_DIRECT))
        RS_setError(MOVIE_HEADER_ERROR);
    RS_gsysLockMutex(mutex);
    RS_gsysDeleteMutex(mutex);
    return error == MOVIE_NO_ERROR;
}

// Makes the textures of the movie's picture while no other thread is at it.
int VIDAsyncDvdStream::RS_getTexturesLocked(TextureObject *y, TextureObject *u, TextureObject *v)
{
    RS_gsysLockMutex(mutex);
    int has_picture = RS_getTextures(y, u, v);
    RS_gsysUnlockMutex(mutex);
    return has_picture;
}

// Puts the movie's new picture into its textures while no other thread is at it.
int VIDAsyncDvdStream::RS_updateTexturesLocked(TextureObject *y, TextureObject *u, TextureObject *v)
{
    RS_gsysLockMutex(mutex);
    int has_picture = RS_updateTextures(y, u, v);
    RS_gsysUnlockMutex(mutex);
    return has_picture;
}
