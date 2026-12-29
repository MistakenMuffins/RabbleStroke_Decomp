#ifndef MOVIE_LIBRARY_H
#define MOVIE_LIBRARY_H

// What the game calls in the DivX library, which decodes the pictures and the sound of its movies, and its speech.

#include "common.h"

struct MovieCodec;

// The picture that has been decoded last: brightness and two halves of the color, those with half the width and height.
struct MoviePicture {
    u16 width; // the part that is shown
    u16 height;
    u16 texture_width;
    u16 texture_height;
    void *planes[3];
};

// What the decoder of the pictures wants to know about the sound.
struct MovieSoundInfo {
    int max_heap;
    int pre_alloc;
    const void *data; // the first part
    unsigned int size;
};

// MovieDecoder::flags.
enum {
    MOVIE_DECODER_B_PICTURES = 1, // the movie may have pictures that are made from the one before and the one after them
    MOVIE_DECODER_KEEPS_SHOWN = 2, // the picture that is shown stays as it is while the next ones are decoded
    MOVIE_DECODER_HAS_SOUND = 4,
    MOVIE_DECODER_WITHOUT_PICTURE_POOL = 8 // each picture takes memory of its own
};

// Decodes the pictures of a movie in the game's own format.
struct MovieDecoder {
    u32 size; // of the part that the codec looks at: up to codec
    u16 width;
    u16 height;
    u32 flags; // MOVIE_DECODER_...
    void *(*allocate)(unsigned int size);
    void (*release)(void *memory);
    void *(*allocate_cache)(unsigned int size);
    MovieSoundInfo sound;
    MovieCodec *codec; // 0: none
    MoviePicture *picture; // the last one
    u8 *saved_cache; // what the codec keeps in the locked cache

    // sound may be 0. makes_codec: whether the codec is made at once; the game never does that. without_picture_pool: see MOVIE_DECODER_WITHOUT_PICTURE_POOL.
    MovieDecoder(u16 width, u16 height, void *(*allocate)(unsigned int size), void (*release)(void *memory), void *(*allocate_cache)(unsigned int size),
                 const MovieSoundInfo *sound, int makes_codec, int without_picture_pool) NAMED(MovieDecoder__ctor);
    ~MovieDecoder();
    int RS_createCodec() NAMED(MovieDecoder__RS_createCodec); // makes the codec; returns 0 if that fails
    void RS_freeCodec() NAMED(MovieDecoder__RS_freeCodec); // removes it
    MoviePicture *RS_lastDecodedFrame() const NAMED(MovieDecoder__RS_lastDecodedFrame);
    int RS_decode(const void *data, unsigned int size) NAMED(MovieDecoder__RS_decode); // decodes the next picture
};

extern "C" {

MovieCodec *VIDCreateDecoder(const MovieDecoder *decoder); // makes it; returns 0 if that fails
void VIDDeleteDecoder(MovieCodec *codec); // removes it
int VIDVideoDecode(MovieCodec *codec, const void *data, unsigned int size, MoviePicture **picture); // the next one; always returns 1
// Decodes a part of the sound and gives the samples to add. channels: a bit for each one that is wanted.
int VIDAudioDecode(MovieCodec *codec, const void *data, unsigned int size, unsigned int channels,
                int (*add)(unsigned int channel_count, s16 *const *samples, unsigned int count, void *user), void *user);

// The same for sound without pictures.
struct DivxSoundDecoder;
DivxSoundDecoder *VAUDCreateDecoder(void *(*allocate)(unsigned int size), void (*release)(void *memory), int memory_size);
int VAUDInitDecoder(void *decoder, const void *data, unsigned int size, int block_size); // returns 0 if that fails
void VAUDDeleteDecoder(void *decoder); // removes it
int VAUDDecode(void *decoder, const void *data, unsigned int size, unsigned int channels,
                int (*add)(unsigned int channel_count, s16 *const *samples, unsigned int count, void *user), void *user);

}

#endif
