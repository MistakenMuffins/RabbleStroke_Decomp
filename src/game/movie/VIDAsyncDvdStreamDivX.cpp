// The class VIDAsyncDvdStreamDivX: movies in the game's own format.

class type_info;
#pragma implementation "VIDAsyncDvdStreamDivX"

#include "hud/captions.h"
#include "models/model.h"
#include "movie/video.h"
#include "system/memory_heap.h"

// Whether this is such a file: 0, else what is wrong.
inline int RS_checkFileHeader(const MovieFileHeader *header)
{
    int error = 0;

    if (header->kind != MOVIE_FILE)
        error = 1;
    if (!error && (header->version & 0xffff0000) != MOVIE_FILE_VERSION)
        error = 2;
    return error;
}

// Copies with the compiler's own function.
inline void RS_copyBytes(void *to, const void *from, int size)
{
    __builtin_memcpy(to, from, size);
}

// Takes over what a part of the header says. data: all of that part, if it is bigger than
// MOVIE_PART_START_SIZE; a sound that is used keeps it. If the file has
// fewer sounds than sound_track says, it becomes the last one.
inline void RS_readHeaderPart(MovieHeaderPart *part, int is_last, MovieHeader &header, MovieSoundFormat &sound_format, u8 *&sound_chunk, u8 *&data,
                              unsigned int &sound_count, int &sound_track)
{
    if (part->kind == MOVIE_PART_PICTURE_HEADER) {
        if (part->version == 0) {
            part->picture.rate_scale = part->picture.old_rate_scale;
            part->picture.unk_12 = 0;
        }
        RS_memCopy(&header, &part->picture, sizeof(MovieHeader));
    } else if (part->kind == MOVIE_PART_SOUND_HEADER) {
        if (is_last && sound_count < sound_track)
            sound_track = sound_count;
        if (sound_count == sound_track) {
            sound_chunk = data;
            data = 0;
            RS_copyBytes(&sound_format, sound_chunk + MOVIE_PART_HEADER_SIZE, sizeof(MovieSoundFormat));
        }
        sound_count++;
    }
}

// Opens a movie in the game's own format: reads the header, unless a loaded file has it already, chooses the sound track, and makes the decoder and
// what plays the sound.
int VIDAsyncDvdStreamDivX::RS_readHeader(void *file, const char *name, int, int sound_track)
{
    u8 error = 0;
    unsigned int chunk_size;
    const u8 *info = 0; // the header, if the game has loaded it; its parts stand one behind the other and differ in size

    this->sound_track = sound_track;
    RS_movieFindInfoFile(&info, name);
    if (info) {
        MovieHeaderPart *part = (MovieHeaderPart *)info;

        if (RS_checkFileHeader((const MovieFileHeader *)part))
            return false;
        part = (MovieHeaderPart *)&info[sizeof(MovieFileHeader)];
        if (part->kind != MOVIE_PART_HEAD)
            return false;
        buffer->next_offset = part->size + sizeof(MovieFileHeader);
        sound_format.kind = MOVIE_SOUND_NONE;

        int offset = sizeof(MovieFileHeader) + MOVIE_PART_HEADER_SIZE;
        unsigned int size_left = part->size - MOVIE_PART_HEADER_SIZE;
        unsigned int sound_count = 0;

        while (size_left >= MOVIE_PART_START_SIZE) {
            u8 *data = 0;

            part = (MovieHeaderPart *)&info[offset];
            offset += MOVIE_PART_START_SIZE;
            size_left -= MOVIE_PART_START_SIZE;
            if (part->size > MOVIE_PART_START_SIZE) {
                data = (u8 *)allocate(part->size);
                RS_memCopy(data, part, MOVIE_PART_START_SIZE);
                RS_memCopy(data + MOVIE_PART_START_SIZE, &info[offset], part->size - MOVIE_PART_START_SIZE);
                offset += (int)part->size - MOVIE_PART_START_SIZE;
                size_left -= (int)part->size - MOVIE_PART_START_SIZE;
            }
            RS_readHeaderPart(part, size_left < MOVIE_PART_START_SIZE, header, sound_format, sound_chunk, data, sound_count, this->sound_track);
            if (data)
                release(data);
        }
        part = (MovieHeaderPart *)&info[buffer->next_offset];
        if (part->kind != MOVIE_PART_FRAME)
            return false;
        chunk_size = part->size;
    } else {
        MovieHeaderPart part;

        RS_memSet(&part, 0, sizeof(part));
        int offset = 0;
        if (!VIDAsyncDvdStream::RS_readAndWait(&part, sizeof(MovieFileHeader), offset, file))
            error = 1;
        if (!error)
            error = RS_checkFileHeader((const MovieFileHeader *)&part);
        offset += sizeof(MovieFileHeader);
        if (!error && !VIDAsyncDvdStream::RS_readAndWait(&part, MOVIE_PART_START_SIZE, offset, file))
            error = 3;
        if (!error && part.kind != MOVIE_PART_HEAD)
            error = 4;
        buffer->next_offset = part.size + sizeof(MovieFileHeader);
        sound_format.kind = MOVIE_SOUND_NONE;

        offset += MOVIE_PART_HEADER_SIZE;
        unsigned int sound_count = 0;
        unsigned int size_left = part.size - MOVIE_PART_HEADER_SIZE;

        while (!error && size_left >= MOVIE_PART_START_SIZE) {
            if (!VIDAsyncDvdStream::RS_readAndWait(&part, MOVIE_PART_START_SIZE, offset, file)) {
                error = 5;
                break;
            }

            offset += MOVIE_PART_START_SIZE;
            size_left -= MOVIE_PART_START_SIZE;

            u8 *data = 0;

            if (part.size > MOVIE_PART_START_SIZE) {
                data = (u8 *)allocate(part.size);
                RS_memCopy(data, &part, MOVIE_PART_START_SIZE);
                if (!VIDAsyncDvdStream::RS_readAndWait(data + MOVIE_PART_START_SIZE, part.size - MOVIE_PART_START_SIZE, offset, file)) {
                    error = 6; // BUG: data is not released
                    break;
                }
                offset += (int)part.size - MOVIE_PART_START_SIZE;
                size_left -= (int)part.size - MOVIE_PART_START_SIZE;
            }
            RS_readHeaderPart(&part, size_left < MOVIE_PART_START_SIZE, header, sound_format, sound_chunk, data, sound_count, this->sound_track);
            if (data)
                release(data);
        }
        if (!error && !VIDAsyncDvdStream::RS_readAndWait(&part, sizeof(MoviePart), buffer->next_offset, file))
            error = 7;
        if (!error && part.kind != MOVIE_PART_FRAME)
            error = 8;
        chunk_size = part.size;
    }
    if (error)
        return false;

    // What is read as a chunk begins behind the chunk's own beginning, and has the beginning of the next one at its end.
    buffer->next_size = chunk_size;
    buffer->next_offset += sizeof(MoviePart);
    buffer->first_offset = buffer->next_offset;
    buffer->first_size = buffer->next_size;
    state.is_open = true;
    state.is_playing = false;
    state.is_looped = false;
    state.is_reading = false;
    buffer->write_index = 0;
    buffer->read_index = 0;
    buffer->next_frame = 0;
    buffer->memory = 0;

    MovieSoundInfo sound_info;
    MovieSoundInfo *used_info;

    if (sound_chunk) {
        used_info = &sound_info;

        // header_size counts from behind MovieSoundFormat::kind; without it, it is 20.
        int header_size = sound_format.has_header_size ? sound_format.header_size + 16 : 36;

        used_info->data = sound_chunk + header_size;
        used_info->size = ((MovieHeaderPart *)sound_chunk)->size - header_size;
        used_info->max_heap = sound_format.max_heap;
        used_info->pre_alloc = sound_format.pre_alloc;
    } else {
        used_info = 0;
    }
    decoder = new (MEMORY_FLAG_QUIET) MovieDecoder(header.width, header.height, allocate, release, allocate_cache,
                                                       used_info, 0, without_picture_pool);
    if (!decoder || !decoder->RS_createCodec()) {
        error = 9;
    } else if (sound_chunk) {
        sound = MovieSound::RS_create(decoder->codec, sound_format.frequency, sound_format.channel_count, RS_getFrameRate(), 0);
        if (!sound) {
            delete decoder;
            decoder = 0;
            error = 10;
        }
    }
    return !error;
}

// A movie in the game's own format, not opened yet.
VIDAsyncDvdStreamDivX::VIDAsyncDvdStreamDivX(void *(*allocate)(unsigned int size), void (*release)(void *memory),
                                             void *(*allocate_cache)(unsigned int size), MovieBuffer *buffer, const volatile int *is_closing,
                                             int without_picture_pool)
    : VIDAsyncDvdStream(allocate, release, allocate_cache, buffer, is_closing)
{
    decoder = 0;
    sound = 0;
    sound_chunk = 0;
    this->without_picture_pool = without_picture_pool;
}

// Removes a movie in the game's own format, and the texts on the screen that came from one.
VIDAsyncDvdStreamDivX::~VIDAsyncDvdStreamDivX()
{
    delete sound;
    delete decoder;
    if (sound_chunk)
        release(sound_chunk);
    RS_captionsRemoveByHandle(&caption_queue, -1);
}

// Decodes a chunk of a movie in the game's own format: its picture, the sound of the chosen track and its texts.
int VIDAsyncDvdStreamDivX::RS_decode(const MovieChunk *chunk)
{
    unsigned int size_left = chunk->size - sizeof(MoviePart);
    int text_count = 0; // the texts of the languages stand one behind the other: MOVIE_TEXTS_...
    u8 *data = chunk->data;
    int sound_count = 0;
    while (size_left > sizeof(MoviePart)) {
        MoviePart *part = (MoviePart *)data;
        unsigned int size = part->size;
        if (part->kind == MOVIE_PART_PICTURE) {
            decoder->RS_decode(&data[MOVIE_PART_HEADER_SIZE], size - MOVIE_PART_HEADER_SIZE);
        } else if (part->kind == MOVIE_PART_SOUND) {
            if (sound_count == sound_track) {
                // BUG: this is not where the sound begins, but the upper half of the part's size, so nearly always 0.
                unsigned int skipped = ((MovieSoundHeader *)data)->size;
                if (this->sound) {
                    u8 *sound = &data[skipped + MOVIE_PART_HEADER_SIZE];
                    unsigned int sound_size = size - MOVIE_PART_HEADER_SIZE;
                    this->sound->RS_decode(sound, sound_size - skipped);
                }
            }
            sound_count++;
        } else if (part->kind == MOVIE_PART_TEXT) {
            RS_showText(text_count++, part->seconds, part->length, (u16 *)part->text);
        }
        size_left -= size;
        data += size;
    }
    return true;
}

// Shows a text of the movie, if it is in the language that is set.
void VIDAsyncDvdStreamDivX::RS_showText(int language, float seconds, int length, const u16 *text)
{
    if (language == this->language)
        RS_captionsAdd(&caption_queue, length, text, seconds, -1);
}

// Starts the sound of the movie.
void VIDAsyncDvdStreamDivX::RS_startSound()
{
    if (sound)
        sound->RS_start();
}

// A chunk has been read. The beginning of the next one was read with it and says how long that is.
void VIDAsyncDvdStreamDivX::RS_finishChunk(MovieBuffer *buffer, MovieChunk *chunk, int is_last)
{
    buffer->next_offset += buffer->next_size;
    chunk->size = buffer->next_size;
    if (!is_last) {
        u8 *data = chunk->data;
        const MoviePart *next = (const MoviePart *)&data[buffer->next_size]; // behind the beginning of the next chunk
        next--;
        buffer->next_size = next->size;
    }
    chunk->is_full = true;
    chunk->frame = buffer->next_frame;
}

// Makes the three textures of the movie's picture.
int VIDAsyncDvdStreamDivX::RS_getTextures(TextureObject *y, TextureObject *u, TextureObject *v)
{
    MoviePicture *volatile picture = decoder->RS_lastDecodedFrame();
    if (!picture)
        return false;
    u16 color_width = picture->texture_width / 2;
    u16 color_height = picture->texture_height / 2;
    fn_7F63999C(y, picture->planes[0], picture->texture_width, picture->texture_height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F63999C(u, picture->planes[1], color_width, color_height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
    fn_7F63999C(v, picture->planes[2], color_width, color_height, GX_TF_I8, WRAP_CLAMP, WRAP_CLAMP, 0);
    return true;
}

// Puts the movie's new picture into its three textures.
int VIDAsyncDvdStreamDivX::RS_updateTextures(TextureObject *y, TextureObject *u, TextureObject *v)
{
    MoviePicture *volatile picture = decoder->RS_lastDecodedFrame();
    if (!picture)
        return false;
    fn_7F639D94(y, picture->planes[0]);
    fn_7F639D94(u, picture->planes[1]);
    fn_7F639D94(v, picture->planes[2]);
    return true;
}

// The width of the textures of a movie in the game's own format. Before there is one, the file says it.
unsigned int VIDAsyncDvdStreamDivX::RS_getWidth()
{
    if (!state.has_picture)
        return header.width;
    return decoder->RS_lastDecodedFrame()->texture_width;
}

// The height of the textures of a movie in the game's own format. Before there is one, the file says it.
unsigned int VIDAsyncDvdStreamDivX::RS_getHeight()
{
    if (!state.has_picture)
        return header.height;
    return decoder->RS_lastDecodedFrame()->texture_height;
}

// The width of the picture of a movie in the game's own format. Before there is one, the file says it.
unsigned int VIDAsyncDvdStreamDivX::RS_getShownWidth()
{
    if (!state.has_picture)
        return header.width;
    return decoder->RS_lastDecodedFrame()->width;
}

// The height of the picture of a movie in the game's own format. Before there is one, the file says it.
unsigned int VIDAsyncDvdStreamDivX::RS_getShownHeight()
{
    if (!state.has_picture)
        return header.height;
    return decoder->RS_lastDecodedFrame()->height;
}

// How many pictures the movie has.
int VIDAsyncDvdStreamDivX::RS_getFrameCount() { return header.frame_count; }

// How big the biggest chunk of the movie is, with what else is read with it.
unsigned int VIDAsyncDvdStreamDivX::RS_getChunkSize() { return header.chunk_size + 24; }

// How many pictures the movie has in a second.
float VIDAsyncDvdStreamDivX::RS_getFrameRate() { return (float)header.rate / (float)header.rate_scale; }

// Ends the sound of the movie.
void VIDAsyncDvdStreamDivX::RS_stopSound()
{
    delete sound;
    sound = 0;
}
