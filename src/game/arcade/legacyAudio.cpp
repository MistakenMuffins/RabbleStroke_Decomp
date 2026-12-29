#include "arcade/arcade.h"
#include "audio/audio.h"
#include "audio/events.h"
#include "console.h"
#include "number_formats.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "sound_library.h"
#include "system/memory_heap.h"

// The sound library has played samples of the arcade games, count_1 and count_2 of them, for one side. After the second side the ring goes on. While the games are
// paused it is filled with the last sample, without volume. The frequency is changed a little if too few or too many samples wait. Returns how many samples
// are free again.
unsigned int RS_arcadeSoundStreamCallback(void *, unsigned int count_1, void *, unsigned int count_2, void *user)
{
    RS_setUpNumberFormats(); // this is an interrupt

    const ArcadeSoundChannel *channel = (const ArcadeSoundChannel *)user;
    unsigned int count = count_1 + count_2;
    if (channel->channel == 1) {
        ArcadeSound *sound = channel->sound;
        sound->read_position = (sound->read_position + count) % sound->sample_count;
        if (sound->is_silent) {
            // The part that is filled can go over the end of the ring, then there are two.
            unsigned int starts[2];
            unsigned int lengths[2];
            unsigned int to_end = sound->sample_count - sound->write_position;
            if (count <= to_end) {
                starts[0] = sound->write_position;
                lengths[0] = count;
                starts[1] = 0;
                lengths[1] = 0;
            } else {
                starts[0] = sound->write_position;
                lengths[0] = to_end;
                starts[1] = 0;
                lengths[1] = count - to_end;
            }
            for (unsigned int i = 0; i < lengths[0]; i++) {
                sound->buffers[0][starts[0] + i] = sound->last_samples[0];
                sound->buffers[1][starts[0] + i] = sound->last_samples[1];
            }
            for (unsigned int i = 0; i < lengths[1]; i++) {
                sound->buffers[0][starts[1] + i] = sound->last_samples[0];
                sound->buffers[1][starts[1] + i] = sound->last_samples[1];
            }
            fn_7F645430(sound->stream_handle, starts[0], lengths[0], starts[1], lengths[1]);
            sound->write_position = (sound->write_position + count) % sound->sample_count;
            fn_7F646788(sound->stream_handle, 0, 0, 0);
        } else {
            fn_7F646788(sound->stream_handle, (u8)(RS_soundVolumesGetEffects(&sound_volumes) * SND_VOLUME_MAX), 0, 0);
        }
        unsigned int filled = sound->RS_getFilled();
        float wanted;
        unsigned int distance = ARCADE_SOUND_DISTANCE;
        if (filled < distance)
            wanted = (1.0f - (float)(distance - filled) / (float)sound->sample_count * 0.03f) * ARCADE_SAMPLE_COUNT;
        else if (filled > distance * 2)
            wanted = ((float)(filled - distance * 2) / (float)sound->sample_count * 0.03f + 1.0f) * ARCADE_SAMPLE_COUNT;
        else
            wanted = ARCADE_SAMPLE_COUNT;
        if (sound->frequency < wanted) {
            sound->frequency += 40.0f;
            if (sound->frequency > wanted)
                sound->frequency = wanted;
        } else {
            sound->frequency -= 40.0f;
            if (sound->frequency < wanted)
                sound->frequency = wanted;
        }
        fn_7F646E3C(sound->stream_handle, (u32)sound->frequency);
    }
    return count;
}

// Adds the samples that an arcade game has made in one of its frames to the ring of its sound, for both sides, and copies them to the memory of the
// sound chip. The first time it starts the sound.
// BUG: if the ring were empty or full, with both positions the same, no sample would go in and the loop would never end. The frequency keeps the positions apart.
void RS_arcadeSoundAddSamples(int game, int count, const s16 *left, const s16 *right)
{
    switch (game) {
    case ARCADE_STAR_WARS:
    case ARCADE_EMPIRE:
    case ARCADE_JEDI: {
        int are_enabled = OSDisableInterrupts();
        arcade_sound.RS_getFree(); // UNUSED: nobody looks whether there is room
        // The part of the ring that is filled can go over its end, then there are two.
        unsigned int counts[2];
        unsigned int starts[2];
        unsigned int done = 0;
        counts[1] = 0;
        starts[1] = 0;
        arcade_sound.last_samples[0] = left[count - 1];
        arcade_sound.last_samples[1] = right[count - 1];
        for (int i = 0; count; i++) {
            int part;
            if (arcade_sound.write_position <= arcade_sound.read_position)
                part = arcade_sound.read_position - arcade_sound.write_position;
            else
                part = arcade_sound.sample_count - arcade_sound.write_position;
            if (part > count)
                part = count;
            RS_memCopy(&arcade_sound.buffers[0][arcade_sound.write_position], &left[done], part * sizeof(s16));
            RS_memCopy(&arcade_sound.buffers[1][arcade_sound.write_position], &right[done], part * sizeof(s16));
            done += part;
            starts[i] = arcade_sound.write_position;
            counts[i] = part;
            arcade_sound.write_position = (arcade_sound.write_position + part) % arcade_sound.sample_count;
            count -= part;
        }
        OSRestoreInterrupts(are_enabled);
        if (arcade_sound.stream_handle == -1) {
            u8 volume = (u8)(RS_soundVolumesGetEffects(&sound_volumes) * SND_VOLUME_MAX);
            arcade_sound.stream_handle = fn_7F645F1C(255, arcade_sound.buffers[0], arcade_sound.buffers[1], arcade_sound.sample_count,
                                                     ARCADE_SAMPLE_COUNT, volume, SND_PAN_CENTER, 0, 0, 0, 0, SND_STREAM_COPIES_ITSELF, RS_arcadeSoundStreamCallback, &arcade_sound.channels[0], &arcade_sound.channels[1], 0, 0);
            // The silence before the first samples has to be copied, too.
            counts[0] += starts[0];
            starts[0] = 0;
        }
        fn_7F645430(arcade_sound.stream_handle, starts[0], counts[0], starts[1], counts[1]);
        break;
    }
    }
}

// Gives the sound of the arcade games its first values and its memory: a second for each side, the first tenth of it silent.
void RS_arcadeSoundInit(int)
{
    ArcadeSound *sound = &arcade_sound;

    sound->sample_count = ARCADE_SAMPLE_COUNT;
    sound->buffer_size = fn_7F6461DC(ARCADE_SAMPLE_COUNT, 0);
    sound->buffers[0] = (s16 *)RS_memAlloc(sound->buffer_size, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4 | MEMORY_FLAG_CLEAR);
    sound->buffers[1] = (s16 *)RS_memAlloc(sound->buffer_size, MEMORY_FLAG_PHYSICAL | MEMORY_FLAG_UNUSED_4 | MEMORY_FLAG_CLEAR);
    sound->is_silent = 0;
    sound->read_position = 0;
    sound->write_position = ARCADE_SOUND_DISTANCE;
    sound->last_samples[0] = sound->last_samples[1] = 0;
    sound->frequency = ARCADE_SAMPLE_COUNT;
    sound->channels[0].channel = 0;
    sound->channels[1].channel = 1;
    sound->channels[0].sound = sound->channels[1].sound = sound;
    sound->stream_handle = -1;
}

// Plays a sound of one of the three arcade games by its number, if the game has one for it.
void RS_arcadePlaySound(int game, int number)
{
    switch (game) {
    case ARCADE_STAR_WARS:
        if (arcade_star_wars_sounds[number])
            RS_eventPlay(arcade_star_wars_sounds[number]);
        break;
    case ARCADE_EMPIRE:
        if (arcade_empire_sounds[number])
            RS_eventPlay(arcade_empire_sounds[number]);
        break;
    case ARCADE_JEDI:
        if (arcade_jedi_sounds[number])
            RS_eventPlay(arcade_jedi_sounds[number]);
        break;
    }
}

// Ends the sound of the arcade games and frees its memory.
void RS_arcadeSoundFree()
{
    if (arcade_sound.stream_handle != -1)
        fn_7F6479D8(arcade_sound.stream_handle);
    RS_memFree(arcade_sound.buffers[0]);
    RS_memFree(arcade_sound.buffers[1]);
}

// The arcade games stop: nothing is heard of them.
void RS_arcadeSoundMute()
{
    arcade_sound.RS_setSilent(1);
}

// The arcade games go on: they are heard again.
void RS_arcadeSoundUnmute()
{
    arcade_sound.RS_setSilent(0);
}
