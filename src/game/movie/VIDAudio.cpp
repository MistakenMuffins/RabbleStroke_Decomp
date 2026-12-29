// The class MovieSound: the sound of a movie in the game's own format.

#include "number_formats.h"
#include "models/model.h"
#include "movie/video.h"
#include "system/memory_heap.h"

// Gives the sound library the next samples of a movie for one channel; the buffer can have two parts. If there are not enough the last sample is
// repeated. After the second channel the frequency goes down when few samples wait, by at most 1%
// and in steps of 0.125%, and the volume is set.
unsigned int MovieSound::RS_fillStream(u8 channel, s16 *buffer_1, unsigned int count_1, s16 *buffer_2, unsigned int count_2)
{
    RS_setUpNumberFormats(); // this is an interrupt

    unsigned int done;
    if (is_playing) {
        unsigned int position = read_position;
        done = 0;
        for (unsigned int i = 0; i < 2; i++) {
            s16 *buffer = i == 0 ? buffer_1 : buffer_2;
            unsigned int count = i == 0 ? count_1 : count_2;
            if (count) {
                unsigned int filled = position <= write_position ? write_position - position
                                                                         : buffer_size - position + write_position;
                unsigned int part = count > filled ? filled : count;
                if (part) {
                    if (position < write_position || buffer_size - position >= part) {
                        RS_memCopy(buffer, &buffers[channel][position], part * sizeof(s16));
                    } else {
                        unsigned int to_end = buffer_size - position;
                        RS_memCopy(buffer, &buffers[channel][position], to_end * sizeof(s16));
                        RS_memCopy(&buffer[to_end], buffers[channel], (part - to_end) * sizeof(s16));
                    }
                    done += part;
                    position = (position + part) % buffer_size;
                }
            }
        }
        if (done < count_1 + count_2) {
            s16 last = position == 0 ? buffers[channel][buffer_size - 1] : buffers[channel][position - 1];
            unsigned int i;
            if (done < count_1) {
                for (i = done; i < count_1; i++)
                    buffer_1[i] = last;
                for (i = 0; i < count_2; i++)
                    buffer_2[i] = last;
            } else {
                for (i = done - count_1; i < count_2; i++)
                    buffer_2[i] = last;
            }
            done = count_1 + count_2;
        }
        if (current_channel == 1) {
            read_position = position;
            unsigned int filled = RS_getFilled();
            float wanted;
            if (filled < wanted_count)
                wanted = (float)frequency * (1.0f - (float)(wanted_count - filled) / (float)buffer_size * 0.01f);
            else
                wanted = frequency;
            if (played_frequency < wanted) {
                played_frequency += (float)frequency * 0.00125f;
                if (played_frequency > wanted)
                    played_frequency = wanted;
            } else {
                played_frequency -= (float)frequency * 0.00125f;
                if (played_frequency < wanted)
                    played_frequency = wanted;
            }
            fn_7F646E3C(stream_handle, (u32)played_frequency);
            fn_7F646788(stream_handle, (u8)(RS_soundVolumesGetMovies(&sound_volumes) * 127.0f), 0, 0);
        }
    } else {
        done = count_1 + count_2;
        if (current_channel == 1)
            is_playing = may_play;
    }
    current_channel ^= 1;
    return done;
}

// Prepares the sound of a movie: takes memory and starts it, silent as long as there are no samples.
int MovieSound::RS_init(MovieCodec *codec, unsigned int frequency, unsigned int channel_count, float frame_rate, int track)
{
    this->codec = codec;
    this->frequency = frequency;
    stream_sample_count = frequency / 25;
    stream_buffer_size = fn_7F6461DC(stream_sample_count, 0);
    stream_buffers[0] = (s16 *)RS_memAlloc(stream_buffer_size, MEMORY_FLAG_CLEAR | MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
    if (!stream_buffers[0])
        return false;
    stream_buffers[1] = (s16 *)RS_memAlloc(stream_buffer_size, MEMORY_FLAG_CLEAR | MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4);
    if (!stream_buffers[1])
        return false;
    channels[0].sound = this;
    channels[0].channel = 0;
    channels[1].sound = this;
    channels[1].channel = 1;
    current_channel = 0;
    may_play = false;
    is_playing = false;
    this->track = track;
    played_frequency = this->frequency;
    // As many as belong to two pictures.
    unsigned int extra_count = (unsigned int)(played_frequency * (4.0f / frame_rate) * 0.5f);
    buffer_size = stream_sample_count * 8 + extra_count;
    for (unsigned int i = 0; i < channel_count; i++) {
        buffers[i] = (s16 *)RS_memAlloc(buffer_size * sizeof(s16), 0);
        if (!buffers[i])
            return false;
    }
    write_position = 0;
    read_position = 0;
    wanted_count = (unsigned int)(extra_count * 0.7f);
    u8 volume = (u8)(RS_soundVolumesGetMovies(&sound_volumes) * 127.0f);
    stream_handle = fn_7F645F1C(255, stream_buffers[0], stream_buffers[1], stream_sample_count, this->frequency, volume,
                                       SND_PAN_CENTER, 0, 0, 0, 0, 0, MovieSound__RS_streamCallback, &channels[0], &channels[1], 0, 0);
    return true;
}

// Called by the sound library when a channel of the movie needs new samples.
unsigned int MovieSound::RS_streamCallback(void *buffer_1, unsigned int count_1, void *buffer_2, unsigned int count_2, void *user)
{
    MovieSoundChannel *channel = (MovieSoundChannel *)user;
    return channel->sound->RS_fillStream(channel->channel, (s16 *)buffer_1, count_1, (s16 *)buffer_2, count_2);
}

// Makes the sound of a movie.
MovieSound *MovieSound::RS_create(MovieCodec *codec, unsigned int frequency, unsigned int channel_count, float frame_rate, int track)
{
    MovieSound *sound = new (MEMORY_FLAG_QUIET) MovieSound;
    if (!sound)
        return 0;
    if (!sound->RS_init(codec, frequency, channel_count, frame_rate, track)) {
        delete sound;
        return 0;
    }
    return sound;
}

// Ends the sound of a movie and frees its memory.
MovieSound::~MovieSound()
{
    fn_7F6479D8(stream_handle);
    if (stream_buffers[0])
        RS_memFree(stream_buffers[0]);
    if (stream_buffers[1])
        RS_memFree(stream_buffers[1]);
    if (buffers[0])
        RS_memFree(buffers[0]);
    if (buffers[1])
        RS_memFree(buffers[1]);
}

// Called by the codec with samples of a movie that it has decoded.
int MovieSound::RS_decodedCallback(unsigned int channel_count, s16 *const *samples, unsigned int count, void *user)
{
    return ((MovieSound *)user)->RS_addSamples(channel_count, samples, count);
}

// Adds samples to the ring buffers of a movie's sound, if there is room for all of them.
int MovieSound::RS_addSamples(unsigned int channel_count, s16 *const *samples, unsigned int count)
{
    int are_enabled = OSDisableInterrupts();
    unsigned int done = 0;
    if (RS_getFree() < count) {
        OSRestoreInterrupts(are_enabled);
        return false;
    }
    while (count) {
        unsigned int part = buffer_size - write_position < count ? buffer_size - write_position : count;
        for (unsigned int i = 0; i < channel_count; i++)
            RS_memCopy(&buffers[i][write_position], &samples[i][done], part * sizeof(s16));
        write_position = (write_position + part) % buffer_size;
        done += part;
        count -= part;
    }
    OSRestoreInterrupts(are_enabled);
    return true;
}

// Decodes the next part of a movie's sound, and lets it begin if there is enough of it by now.
void MovieSound::RS_decode(const void *data, unsigned int size)
{
    const u8 *bytes = (const u8 *)data;
    unsigned int skipped = ((const MovieSoundHeader *)data)->size;
    // two channels for each track
    VIDAudioDecode(codec, &bytes[skipped], size - skipped, 3 << (track << 1), MovieSound__RS_decodedCallback, this);
    int are_enabled = OSDisableInterrupts();
    if (wanted_count < RS_getFilled() && is_started)
        may_play = true;
    OSRestoreInterrupts(are_enabled);
}

// The sound of a movie may be heard from now on.
void MovieSound::RS_start() { is_started = true; }
