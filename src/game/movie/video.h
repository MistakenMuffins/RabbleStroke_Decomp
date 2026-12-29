#ifndef VIDEO_H
#define VIDEO_H

#include "audio/audio.h"
#include "common.h"
#include "movie_library.h"
#include "objects/object_table.h"
#include "sound_library.h"
#include "system/thread.h"

// Movies. Two kinds of files: the game's own format (.vid), and pictures for the SDK's THP decoder (.movie), which have no sound here. Both consist of
// chunks, one for each picture with its sound and texts. The next few chunks are read ahead into a ring buffer while a thread of its own decodes the pictures.

struct TextureObject;
struct ReadRequest;
struct DiscFile;
struct Resource; // resource.h

// The game's own form of new with the flags of RS_memAlloc: new (MEMORY_FLAG_QUIET) Type.
inline void *operator new(unsigned int size, int flags) { return RS_memAlloc(size, flags); }

enum { VIDEO_ONCE = 0, VIDEO_LOOP = 1 }; // for VIDAsyncDvdStream::RS_startLoad

struct VIDAsyncDvdStream;

extern "C" {

void RS_readRequestClear(ReadRequest *request);
DiscFile *RS_gsysFOpen(const char *name, const char *mode); // opens a file
void RS_gsysFClose(DiscFile *file);

}

// What is to be read from a file in the background.
struct ReadRequest {
    void *file; // what file_kind says
    int file_kind; // READ_...
    unsigned int offset;
    unsigned int size;
    int loops; // whether the next two are used: the file is read again and again
    int loop_offset; // where it begins then
    int loop_count; // how often it begins again; 0: for ever
    void *memory; // where it goes
    int memory_size; // READ_MEMORY_SIZE (read_request.h) if it isn't known
    int is_ring; // the memory is a ring: when it is full, it goes on at its start
    int ring_position; // up to where the memory is free, for a ring
    int rate; // bytes a second; 0: as fast as it goes
    int priority; // READ_PRIORITY (read_request.h), or what RS_readRequestSetPriority sets
    int wanted_buffer_size; // of the disc thread's buffer for it; 0: by its rate
    void *user; // for the function that is called when it is done
    int has_steps; // done is called whenever step more bytes have come
    int step;

    ReadRequest() { RS_readRequestClear(this); }
};

// ReadRequest::file_kind: file is its name, a Resource, a DiscFile, or a DVDFileInfo of the SDK's.
enum { READ_BY_NAME = 0, READ_FROM_PACKAGE = 1, READ_OPEN_FILE = 2, READ_BY_DISC_FILE = 3 };

// How far such a request is.
struct ReadState {
    void *user;
    int is_done; // or cancelled
    int is_busy; // a piece of it is being read
    int is_paused;
    int buffered; // how many bytes are in its buffer, if it has one
    int buffer_size;
    unsigned int position; // up to where it has been read, in the file
    int delivered; // how many bytes are in its memory; only with has_steps
    int loop_number;
    char *memory; // where it goes
    char *next_memory; // where the next bytes go
};

// How a request is read: the last parameter of RS_gsysstreamStart.
#define READ_TELLS_ERROR 1  // done is called when the disc can't be read
#define READ_DIRECT 2       // without a buffer, straight to its memory
#define READ_FLUSHES 4      // writes the data cache back, for memory that other chips read
#define READ_TELLS_FIRST 8  // done is called when its first bytes are there
#define READ_TELLS_FULL 16  // done is called when its buffer has been filled for the first time

// Why done is called: its first parameter.
enum {
    READ_EVENT_DONE = 0,
    READ_EVENT_FIRST = 1,
    READ_EVENT_CANCELLED = 2,
    READ_EVENT_DISC_ERROR = 3,
    READ_EVENT_LOOP = 4, // the file is over and begins again
    READ_EVENT_MEMORY_FULL = 5, // there is no more room in the ring
    READ_EVENT_STEP = 6, // so many bytes more are there
    READ_EVENT_PAUSED = 7,
    READ_EVENT_BUFFER_FULL = 8
};

// The data of one picture with its sound.
struct MovieChunk {
    u8 *data;
    unsigned int size;
    int frame; // the number of the picture
    u8 is_full; // it has been read and not been shown yet
    unsigned int read_offset; // these three: what was asked for when it was read. Nothing reads them
    unsigned int read_size;
    int index; // of the chunk itself
};

// The ring buffer. The thread that reads and the one that decodes both use it.
struct MovieBuffer {
    volatile unsigned int next_offset; // what is read next from the file
    volatile unsigned int next_size;
    volatile int next_frame; // the number of its picture
    volatile int frame; // the picture that has been decoded last; -1: none
    unsigned int first_offset; // the same for the first picture
    unsigned int first_size;
    volatile unsigned int write_index; // the chunk that is read into next
    volatile unsigned int read_index; // the one that is decoded next
    u8 chunk_count;
    MovieChunk *chunks;
    u8 *memory; // for the data of all chunks
    unsigned int memory_size;
    void *(*allocate)(unsigned int size);
    void (*release)(void *memory);

    MovieBuffer() NAMED(MovieBuffer__ctor);
    ~MovieBuffer();
    // takes memory for the data of all chunks; returns 0 if there is none
    int RS_allocChunkMemory(unsigned int chunk_size) NAMED(MovieBuffer__RS_allocChunkMemory);
    void RS_freeChunkMemory() NAMED(MovieBuffer__RS_freeChunkMemory); // gives it back
    // makes the chunks, still without memory for their data; returns 0 if there is no memory
    int RS_init(void *(*allocate)(unsigned int size), void (*release)(void *memory), int chunk_count) NAMED(MovieBuffer__RS_init);
};

// VIDAsyncDvdStream::error. After any of them nothing more is read in the background.
enum {
    MOVIE_NO_ERROR = 0,
    MOVIE_DISC_ERROR = 1, // the disc can't be read
    MOVIE_READ_ERROR = 3, // the chunks that the movie waits for at its start can't be read
    MOVIE_REQUEST_ERROR = 4, // the disc's thread doesn't take the request for a chunk, or can't cancel it
    MOVIE_HEADER_ERROR = 10 // it doesn't take a request of VIDAsyncDvdStream::RS_readAndWait
};

// What a movie does at the moment.
struct MovieState {
    int is_open;
    int is_playing;
    int is_looped;
    int is_reading; // a chunk is on its way
    int is_all_read; // there is no chunk left to read
    int is_over; // the last picture has been decoded
    int has_picture; // there is one to show

    void RS_clear()
    {
        is_open = false;
        is_playing = false;
        is_looped = false;
        is_reading = false;
        is_all_read = false;
        is_over = false;
        has_picture = false;
    }
};

// Reads and decodes a movie. VIDAsyncDvdStreamDivX and VIDAsyncDvdStreamTHP come from it.
struct VIDAsyncDvdStream {
    MovieBuffer *buffer;
    int request_handle; // of the last request; 0: none
    ReadRequest *request; // for the chunks
    const volatile int *is_closing; // of the player
    Mutex *mutex;
    void *(*allocate)(unsigned int size);
    void (*release)(void *memory);
    void *(*allocate_cache)(unsigned int size); // from the locked cache
    char name[0x40];
    DiscFile *file;
    MovieState state;
    int error; // MOVIE_..._ERROR
    int language; // MOVIE_TEXTS_...: which of the texts in the file are shown
    int sound_track; // which of the file's sounds is played

    // It failed.
    void RS_setError(int error)
    {
        state.has_picture = false;
        this->error = error;
    }

    // Starts to play.
    void RS_play(int is_looped)
    {
        int mode = VIDEO_ONCE;
        if (is_looped)
            mode = VIDEO_LOOP;
        VIDAsyncDvdStream::RS_startLoad(mode, 0);
    }

    // Reads the first chunk next.
    void RS_rewind()
    {
        buffer->next_frame = 0;
        buffer->next_offset = buffer->first_offset;
        buffer->next_size = buffer->first_size;
    }

    // Closes the file, if it is neither played nor read any more.
    int RS_closeFile()
    {
        if (state.is_open && !state.is_playing && !state.is_reading) {
            state.is_open = false;
            RS_gsysFClose(file);
            return true;
        }
        return false;
    }

    // Reads the next chunk, if there is room for it.
    void RS_readMore()
    {
        if (!buffer->chunks[buffer->write_index].is_full && !state.is_reading)
            VIDAsyncDvdStream::RS_readNextChunk();
    }

    VIDAsyncDvdStream(void *(*allocate)(unsigned int size), void (*release)(void *memory), void *(*allocate_cache)(unsigned int size),
                      MovieBuffer *buffer, const volatile int *is_closing) NAMED(VIDAsyncDvdStream__ctor);
    virtual ~VIDAsyncDvdStream();
    // The kinds of movies have these. RS_readHeader reads the header of the file and prepares the decoder; returns 0 if that fails.
    virtual int RS_readHeader(void *file, const char *name, int unused, int sound_track);
    virtual int RS_decode(const MovieChunk *chunk); // returns whether there is a new picture
    virtual void RS_finishChunk(MovieBuffer *buffer, MovieChunk *chunk, int is_last); // it has been read: finds the next one
    virtual void RS_startSound() NAMED(VIDAsyncDvdStream__RS_startSound); // starts its sound
    virtual void RS_showText(int language, float seconds, int length, const u16 *text); // if it is in the language that is set
    virtual int RS_getTextures(TextureObject *y, TextureObject *u, TextureObject *v); // makes them; returns 0 if there is no picture
    virtual int RS_updateTextures(TextureObject *y, TextureObject *u, TextureObject *v); // only takes over the new picture
    virtual unsigned int RS_getWidth(); // of the textures
    virtual unsigned int RS_getHeight();
    virtual unsigned int RS_getShownWidth(); // of the part of them that is to be shown
    virtual unsigned int RS_getShownHeight();
    virtual int RS_getFrameCount();
    virtual unsigned int RS_getChunkSize(); // of the biggest one
    virtual float RS_getFrameRate(); // in frames per second
    virtual void RS_stopSound();
    int RS_open(const char *name, int unused) NAMED(VIDAsyncDvdStream__RS_open); // opens the file; returns 0 if that fails. unused: always 0
    // starts to play, and waits until so many chunks have been read; mode: VIDEO_ONCE or VIDEO_LOOP
    int RS_startLoad(int mode, unsigned int chunk_count) NAMED(VIDAsyncDvdStream__RS_startLoad);
    int RS_stopLoad() NAMED(VIDAsyncDvdStream__RS_stopLoad); // stops; returns 0 as long as something is still being read
    int RS_decodeNextFrame() NAMED(VIDAsyncDvdStream__RS_decodeNextFrame); // decodes the next picture; returns 0 if there is none
    int RS_onChunkRead() NAMED(VIDAsyncDvdStream__RS_onChunkRead); // a chunk has been read: goes on with the next one; always returns 0
    void RS_readNextChunk() NAMED(VIDAsyncDvdStream__RS_readNextChunk); // starts to read the next chunk
    int RS_isOver() const NAMED(VIDAsyncDvdStream__RS_isOver); // whether the movie is over
    // reads and waits for it; returns 0 if it fails
    int RS_readAndWait(void *memory, unsigned int size, unsigned int offset, void *file) NAMED(VIDAsyncDvdStream__RS_readAndWait);
    // RS_getTextures while no other thread is at it
    int RS_getTexturesLocked(TextureObject *y, TextureObject *u, TextureObject *v) NAMED(VIDAsyncDvdStream__RS_getTexturesLocked);
    // the same for RS_updateTextures
    int RS_updateTexturesLocked(TextureObject *y, TextureObject *u, TextureObject *v) NAMED(VIDAsyncDvdStream__RS_updateTexturesLocked);
};

// The order of the languages in the files, for their texts.
enum { MOVIE_TEXTS_ENGLISH = 0, MOVIE_TEXTS_JAPANESE = 1, MOVIE_TEXTS_SPANISH = 2, MOVIE_TEXTS_ITALIAN = 3, MOVIE_TEXTS_GERMAN = 4, MOVIE_TEXTS_FRENCH = 5 };

enum { VIDEO_VID = 1, VIDEO_THP = 2 }; // VIDPlayer::kind: the two kinds of files

// Plays one movie. Its frames are counted by the game and decoded by the movies' thread.
struct VIDPlayer {
    MovieBuffer *buffer;
    VIDAsyncDvdStream *stream;
    float time_left; // of the frame that is shown, in seconds
    volatile int is_closing; // it has been closed, but something may still need the movie
    volatile int is_closed; // the movie is gone
    int is_playing;
    int needs_frame; // the next frame is to be decoded
    Mutex *mutex;
    int kind; // VIDEO_...
    void *(*allocate)(unsigned int size);
    void (*release)(void *memory);
    void *(*allocate_cache)(unsigned int size);
    int close_delay; // how often RS_close has to be called yet before the movie is removed

    VIDPlayer() NAMED(VIDPlayer__ctor);
    ~VIDPlayer();

    // Opens a movie; returns 0 if that fails.
    int RS_init(const char *name, void *(*allocate)(unsigned int size), void (*release)(void *memory),
                void *(*allocate_cache)(unsigned int size), int is_looped, int without_picture_pool, int chunk_count) NAMED(VIDPlayer__RS_init);
    void RS_close() NAMED(VIDPlayer__RS_close); // closes the movie, as soon as nothing needs it any more: then is_closed is set
    // the movie's picture; returns 0 if there is none
    int RS_getTextures(TextureObject *y, TextureObject *u, TextureObject *v) NAMED(VIDPlayer__RS_getTextures);
    // the same with textures that were made for it before
    int RS_updateTextures(TextureObject *y, TextureObject *u, TextureObject *v) NAMED(VIDPlayer__RS_updateTextures);
    int RS_hasPicture() const NAMED(VIDPlayer__RS_hasPicture); // whether there is a picture to show
    void RS_getTextureSize(float *width, float *height) NAMED(VIDPlayer__RS_getTextureSize); // the size of its textures
    void RS_getShownSize(float *width, float *height) NAMED(VIDPlayer__RS_getShownSize); // the size of the part that is shown
    int RS_isOver() const NAMED(VIDPlayer__RS_isOver); // whether the movie is over
    void RS_update(float seconds) NAMED(VIDPlayer__RS_update); // counts down the time of its frame
    void RS_decodeNextFrame() NAMED(VIDPlayer__RS_decodeNextFrame); // decodes the next frame if it needs one
};

enum { VIDEO_PLAYER_COUNT = 5 };

enum { MOVIE_CACHE_SIZE = 0x2000 }; // how much of the locked cache a MovieDecoder uses: the first half

// The first values of a movie file in the game's own format.
struct MovieHeader {
    u16 width;
    u16 height;
    int frame_count;
    unsigned int chunk_size; // of the biggest one, without its own header
    unsigned int rate; // pictures per second: rate / rate_scale
    u16 rate_scale;
    union {
        u8 unk_12;
        u16 old_rate_scale; // where files of version 0 have it
    };
};

// What a movie file in that format says about one of its sounds.
struct MovieSoundFormat {
    u32 kind; // how it is compressed; MOVIE_SOUND_NONE: the movie has no sound
    unsigned int frequency;
    u8 channel_count;
    u8 has_header_size;
    u16 header_size; // of the data that the decoder needs first
    int max_heap; // these two are for the decoder
    int pre_alloc;
    unsigned char unk_14[0x4c - 0x14];
};

enum { MOVIE_SOUND_NONE = 0x4e4f4e45 }; // NONE

// The beginning of a movie file in that format.
struct MovieFileHeader {
    u32 kind; // MOVIE_FILE
    int unk_4;
    int unk_8;
    u32 version; // the upper half has to be MOVIE_FILE_VERSION
    unsigned char unk_10[0x20 - 0x10];
};

enum { MOVIE_FILE = 0x56494431, MOVIE_FILE_VERSION = 0x01000000 }; // VID1

// Then the parts of the file's header follow: MOVIE_PART_HEAD, which is as big as all of them, and in it one for the pictures and one for each sound. The
// first chunk comes behind it.
struct MovieHeaderPart {
    u32 kind; // MOVIE_PART_...
    unsigned int size; // of all of it
    int version;
    union {
        MovieHeader picture;
        MovieSoundFormat sound;
    };
};

// A chunk in a file of that format consists of parts, each with this in front. Behind the last one comes the beginning of the next chunk.
struct MoviePart {
    u32 kind; // MOVIE_PART_...
    unsigned int size; // of all of it
    int unk_8;
    float seconds; // these three are for texts only: how long it is shown
    unsigned char unk_10[2];
    u16 length; // in letters
    unsigned char text[0x20 - 0x14]; // the text begins here already
};

enum {
    MOVIE_PART_START_SIZE = 32, // so much of a part of the file's header is read first, to know what it is and how big
    MOVIE_PART_HEADER_SIZE = 12, // what each part has in front: kind, size and one more value
    MOVIE_PART_PICTURE = 0x56494444, // VIDD
    MOVIE_PART_SOUND = 0x41554444, // AUDD
    MOVIE_PART_TEXT = 0x53554254, // SUBT
    MOVIE_PART_HEAD = 0x48454144, // HEAD: the header
    MOVIE_PART_PICTURE_HEADER = 0x56494448, // VIDH
    MOVIE_PART_SOUND_HEADER = 0x41554448, // AUDH
    MOVIE_PART_FRAME = 0x4652414d // FRAM: a chunk
};

// At the start of a sound, behind the MOVIE_PART_HEADER_SIZE bytes.
struct MovieSoundHeader {
    unsigned char unk_0[4];
    u16 size; // of this header; the data for the decoder is behind it
};

// Decodes and plays the sound of a movie.
struct MovieSound;

// What the sound library gives back to MovieSound::RS_streamCallback for each channel.
struct MovieSoundChannel {
    MovieSound *sound;
    u8 channel;
};

struct MovieSound {
    unsigned int stream_buffer_size; // of each of the two, in bytes
    unsigned int stream_sample_count; // of a twenty-fifth of a second
    unsigned int frequency; // that the movie's sound is made for
    float played_frequency; // a little less while there are too few samples
    s16 *stream_buffers[2]; // what the sound library plays, one for each channel
    MovieSoundChannel channels[2];
    int stream_handle; // the sound library's number for the stream; -1: none
    s16 *buffers[2]; // ring buffers with the decoded samples of the two channels
    unsigned int buffer_size; // these four in samples
    volatile unsigned int read_position; // both are used by interrupts, too
    volatile unsigned int write_position;
    unsigned int wanted_count; // the sound begins when there are more than this
    u8 current_channel; // the one that the sound library asks for next
    volatile int may_play; // there are enough samples, and the movie has started
    volatile int is_playing; // the sound is on: takes over may_play when both channels have been asked for, so that they begin together
    int is_started; // whether the movie has started
    MovieCodec *codec;
    u8 track; // which pair of channels is decoded: always the first one, 0

    MovieSound()
    {
        stream_buffers[0] = stream_buffers[1] = 0;
        buffers[0] = buffers[1] = 0;
        stream_handle = -1;
    }
    ~MovieSound();

    // How many samples wait to be played.
    unsigned int RS_getFilled()
    {
        if (read_position <= write_position)
            return write_position - read_position;
        return buffer_size - read_position + write_position;
    }

    // For how many there is room.
    unsigned int RS_getFree()
    {
        if (write_position < read_position)
            return read_position - write_position;
        return buffer_size - write_position + read_position;
    }

    // gives the sound library samples for a channel; returns how many
    unsigned int RS_fillStream(u8 channel, s16 *buffer_1, unsigned int count_1, s16 *buffer_2, unsigned int count_2) NAMED(MovieSound__RS_fillStream);
    // takes the memory and starts the stream; returns 0 if there is no memory
    int RS_init(MovieCodec *codec, unsigned int frequency, unsigned int channel_count, float frame_rate, int track) NAMED(MovieSound__RS_init);
    // the codec calls it with new samples; returns 0 if there is no room
    static int RS_decodedCallback(unsigned int channel_count, s16 *const *samples, unsigned int count, void *user) NAMED(MovieSound__RS_decodedCallback);
    int RS_addSamples(unsigned int channel_count, s16 *const *samples, unsigned int count) NAMED(MovieSound__RS_addSamples); // returns 0 if there is no room
    void RS_decode(const void *data, unsigned int size) NAMED(MovieSound__RS_decode); // decodes the next part
    void RS_start() NAMED(MovieSound__RS_start); // it may be heard from now on
    // the sound library calls it when a channel needs samples; user: a MovieSoundChannel
    static unsigned int RS_streamCallback(void *buffer_1, unsigned int count_1, void *buffer_2, unsigned int count_2, void *user)
        NAMED(MovieSound__RS_streamCallback);
    // makes one that is ready to play; returns 0 if that fails
    static MovieSound *RS_create(MovieCodec *codec, unsigned int frequency, unsigned int channel_count, float frame_rate, int track)
        NAMED(MovieSound__RS_create);
};

// A movie in the game's own format.
struct VIDAsyncDvdStreamDivX : VIDAsyncDvdStream {
    MovieHeader header;
    MovieSoundFormat sound_format;
    MovieDecoder *decoder;
    MovieSound *sound; // 0: none
    u8 *sound_chunk; // the part of the file's header about its sound; 0: none
    int without_picture_pool; // see VIDEO_WITHOUT_PICTURE_POOL

    VIDAsyncDvdStreamDivX(void *(*allocate)(unsigned int size), void (*release)(void *memory), void *(*allocate_cache)(unsigned int size),
                          MovieBuffer *buffer, const volatile int *is_closing, int without_picture_pool) NAMED(VIDAsyncDvdStreamDivX__ctor);
    virtual ~VIDAsyncDvdStreamDivX();
    virtual int RS_readHeader(void *file, const char *name, int unused, int sound_track);
    virtual int RS_decode(const MovieChunk *chunk) NAMED(VIDAsyncDvdStreamDivX__RS_decode);
    virtual void RS_showText(int language, float seconds, int length, const u16 *text) NAMED(VIDAsyncDvdStreamDivX__RS_showText);
    virtual void RS_startSound() NAMED(VIDAsyncDvdStreamDivX__RS_startSound);
    virtual void RS_finishChunk(MovieBuffer *buffer, MovieChunk *chunk, int is_last) NAMED(VIDAsyncDvdStreamDivX__RS_finishChunk);
    virtual int RS_getTextures(TextureObject *y, TextureObject *u, TextureObject *v) NAMED(VIDAsyncDvdStreamDivX__RS_getTextures);
    virtual int RS_updateTextures(TextureObject *y, TextureObject *u, TextureObject *v) NAMED(VIDAsyncDvdStreamDivX__RS_updateTextures);
    virtual unsigned int RS_getWidth() NAMED(VIDAsyncDvdStreamDivX__RS_getWidth);
    virtual unsigned int RS_getHeight() NAMED(VIDAsyncDvdStreamDivX__RS_getHeight);
    virtual unsigned int RS_getShownWidth() NAMED(VIDAsyncDvdStreamDivX__RS_getShownWidth);
    virtual unsigned int RS_getShownHeight() NAMED(VIDAsyncDvdStreamDivX__RS_getShownHeight);
    virtual int RS_getFrameCount() NAMED(VIDAsyncDvdStreamDivX__RS_getFrameCount);
    virtual unsigned int RS_getChunkSize() NAMED(VIDAsyncDvdStreamDivX__RS_getChunkSize);
    virtual float RS_getFrameRate() NAMED(VIDAsyncDvdStreamDivX__RS_getFrameRate);
    virtual void RS_stopSound() NAMED(VIDAsyncDvdStreamDivX__RS_stopSound);
};

// The game's own header in front of a THP movie. It also says where the first chunk is.
struct ThpHeader {
    u16 width;
    u16 height;
    float frame_rate;
    unsigned int chunk_size; // of the biggest one
    int frame_count;
    unsigned char unk_10[0x14 - 0x10];
    unsigned int first_size;
    unsigned int first_offset;
    unsigned char unk_1c[0x20 - 0x1c];
};

// The beginning of a chunk of a THP movie. The picture is behind it.
struct ThpChunkHeader {
    unsigned int next_size; // of the next chunk
    unsigned char unk_4[0x20 - 0x4];
};

enum { THP_PICTURE_COUNT = 4, THP_WORK_MEMORY_SIZE = 0x1000 };

struct ThpPicture {
    void *planes[3]; // as in MoviePicture
};

// A THP movie: only pictures.
struct VIDAsyncDvdStreamTHP : VIDAsyncDvdStream {
    ThpHeader *header;
    void *work_memory; // for the SDK's decoder
    u8 decoding_picture; // the one that was begun last; 255: none
    u8 picture; // the last one that is done
    ThpPicture pictures[THP_PICTURE_COUNT];
    Mutex *picture_mutex; // for the two numbers

    VIDAsyncDvdStreamTHP(void *(*allocate)(unsigned int size), void (*release)(void *memory), void *(*allocate_cache)(unsigned int size),
                         MovieBuffer *buffer, const volatile int *is_closing) NAMED(VIDAsyncDvdStreamTHP__ctor);
    virtual ~VIDAsyncDvdStreamTHP();
    virtual int RS_readHeader(void *file, const char *name, int unused, int sound_track) NAMED(VIDAsyncDvdStreamTHP__RS_readHeader);
    virtual void RS_startSound() NAMED(VIDAsyncDvdStreamTHP__RS_startSound);
    virtual void RS_showText(int language, float seconds, int length, const u16 *text) NAMED(VIDAsyncDvdStreamTHP__RS_showText);
    virtual int RS_decode(const MovieChunk *chunk) NAMED(VIDAsyncDvdStreamTHP__RS_decode);
    virtual void RS_finishChunk(MovieBuffer *buffer, MovieChunk *chunk, int is_last) NAMED(VIDAsyncDvdStreamTHP__RS_finishChunk);
    virtual int RS_getTextures(TextureObject *y, TextureObject *u, TextureObject *v) NAMED(VIDAsyncDvdStreamTHP__RS_getTextures);
    virtual int RS_updateTextures(TextureObject *y, TextureObject *u, TextureObject *v) NAMED(VIDAsyncDvdStreamTHP__RS_updateTextures);
    virtual unsigned int RS_getWidth() NAMED(VIDAsyncDvdStreamTHP__RS_getWidth);
    virtual unsigned int RS_getHeight() NAMED(VIDAsyncDvdStreamTHP__RS_getHeight);
    virtual unsigned int RS_getShownWidth() NAMED(VIDAsyncDvdStreamTHP__RS_getShownWidth);
    virtual unsigned int RS_getShownHeight() NAMED(VIDAsyncDvdStreamTHP__RS_getShownHeight);
    virtual int RS_getFrameCount() NAMED(VIDAsyncDvdStreamTHP__RS_getFrameCount);
    virtual unsigned int RS_getChunkSize() NAMED(VIDAsyncDvdStreamTHP__RS_getChunkSize);
    virtual float RS_getFrameRate() NAMED(VIDAsyncDvdStreamTHP__RS_getFrameRate);
    virtual void RS_stopSound() NAMED(VIDAsyncDvdStreamTHP__RS_stopSound);
};

// The flags of RS_vidManagerOpen.
enum {
    VIDEO_LOOPED = 1, // it starts again at its end
    VIDEO_WITHOUT_PICTURE_POOL = 2 // each picture of its decoder takes memory of its own, and not from a pool
};
enum { VIDEO_WAKE = 0, VIDEO_END = 1 }; // messages for the thread that decodes movies

extern "C" {

extern int movie_player_count; // how many players there are
extern int is_vid_manager_ready; // whether movies are ready to be used
extern int is_movie_thread_running; // whether the thread that decodes them runs
extern u8 *movie_free_cache; // where the free part of the locked cache starts
extern Mutex *movie_players_mutex; // of the next one
extern VIDPlayer *movie_players[VIDEO_PLAYER_COUNT]; // the number of a movie is its place here; 0: the place is free
extern OSMessageQueue movie_thread_queue; // of the thread
enum { VIDEO_MESSAGE_COUNT = 10 };
extern void *movie_thread_messages[VIDEO_MESSAGE_COUNT]; // room for its messages
extern u8 *movie_thread_stack; // its stack
extern unsigned int movie_thread_stack_size; // the size of that
extern OSThread *movie_thread; // the thread
// The thread and the rest of the game use the locked cache in turn. Here is what the one that doesn't run has there, and in the processor's register for its
// copies: first of the rest of the game, then of the thread.
extern u8 *game_saved_cache;
extern u8 *movie_thread_saved_cache;
extern volatile u32 game_cache_copy_address;
extern volatile u32 movie_thread_cache_copy_address;

MoviePicture *MovieDecoder__RS_lastDecodedFrame(const MovieDecoder *decoder); // the last picture

void VIDAsyncDvdStream__RS_setError(VIDAsyncDvdStream *stream, int error); // it failed
int VIDAsyncDvdStream__RS_closeFile(VIDAsyncDvdStream *stream); // closes the file, if nothing needs it any more
void RS_vidMultiAsyncStreamCallback(int result, int handle); // called when a chunk has been read
void RS_vidSyncStreamCallback(int result, int handle); // the same for VIDAsyncDvdStream::RS_readAndWait

int fn_7F62CDE4(const void *data, void *y, void *u, void *v, void *work_memory); // unpacks one picture of a movie; returns 0 if all is well
int fn_7F6342AC(); // gets the decoder ready

unsigned int MovieSound__RS_streamCallback(void *buffer_1, unsigned int count_1, void *buffer_2, unsigned int count_2, void *user);
int MovieSound__RS_decodedCallback(unsigned int channel_count, s16 *const *samples, unsigned int count, void *user);

void *RS_movieDefaultAlloc(unsigned int size); // these three are used if VIDPlayer::RS_init gets none
void RS_movieDefaultFree(void *memory);
void *RS_movieDefaultAllocCache(unsigned int size);

// These work with the number that RS_vidManagerOpen gives, -1 is none. Those without a comment are VIDPlayer's methods of the same name.
int RS_vidManagerClose(int video); // closes it; returns 0 if there is no such movie
void RS_vidManagerDecodeNextFrames(); // decodes the next frame of all movies that need one
void RS_vidManagerInit(); // prepares everything for movies
int RS_vidManagerOpen(const char *name, void *(*allocate)(unsigned int size), void (*release)(void *memory), void *(*allocate_cache)(unsigned int size),
                int flags, int chunk_count); // opens a movie
int RS_vidManagerGetKind(int video); // VIDEO_..., 0 if there is no such movie
int RS_vidManagerUpdateTextures(int video, TextureObject *y, TextureObject *u, TextureObject *v);
int RS_vidManagerGetTextures(int video, TextureObject *y, TextureObject *u, TextureObject *v);
void RS_vidManagerUpdate(int video, float seconds);
void RS_vidManagerGetTextureSize(int video, float *width, float *height);
void RS_vidManagerGetShownSize(int video, float *width, float *height);
void RS_vidManagerRemoveClosed(); // removes the movies that are being closed
int RS_vidManagerIsEmpty(); // whether there are no movies
int RS_vidManagerIsOver(int video); // whether it is over

void RS_movieThreadExchangeCache(OSThread *from, OSThread *to); // called when another thread goes on: exchanges what is in the locked cache
void RS_movieThreadStart(); // starts the thread that decodes movies
void *RS_movieThreadMain(void *argument); // the thread
void RS_movieThreadSendMessage(int message); // sends it a message: VIDEO_...
void RS_movieThreadWake(); // wakes it

int RS_movieFindInfoFile(const u8 **file, const char *movie_name); // finds a loaded file with the movie's name and ".minfo"; returns its size
char *RS_gsysStrstr(const char *text, const char *part); // strstr
char *RS_gsysStrchr(const char *text, int letter); // strchr
char *RS_gsysStrcat(char *text, const char *end); // strcat
void fn_7F639D94(TextureObject *texture, void *pixels); // the pixels of a picture

int RS_gsysstreamStart(int *handle, const ReadRequest *request, void (*done)(int event, int handle), int flags); // starts it; returns 0, else what is wrong
ReadState *RS_gsysstreamGetState(int handle, ReadState *state); // returns 0 if there is no such request
int RS_gsysstreamCancel(int handle, int waits, int tells); // takes it back; waits: until that has been done
void RS_readRequestFromFile(ReadRequest *request, void *file, unsigned int offset, unsigned int size, void *memory); // for a part of an open file
void RS_readRequestFromResource(ReadRequest *request, Resource *resource, unsigned int offset, unsigned int size, void *memory); // for a part of a file in a package
void RS_readRequestFromDvdFile(ReadRequest *request, void *file, unsigned int offset, unsigned int size, void *memory); // for a part of a DVDFileInfo
void RS_readRequestSetUser(ReadRequest *request, void *user);
void RS_readRequestSetPriority(ReadRequest *request, int priority); // a higher one is read sooner

}

// Whether there is such a movie and it isn't being closed.
inline int RS_isVideoOpen(int video)
{
    int is_open = false;
    if (is_vid_manager_ready && video != -1 && movie_players[video])
        is_open = !movie_players[video]->is_closing;
    return is_open;
}

// Closes the player's movie, and removes the player as soon as nothing needs it any more.
inline void RS_closeVideo(VIDPlayer *&player)
{
    player->RS_close();
    if (player->is_closed) {
        delete player;
        player = 0;
        movie_player_count--;
    }
}

#endif
