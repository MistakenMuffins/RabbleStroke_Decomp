#ifndef SOUND_LIBRARY_H
#define SOUND_LIBRARY_H

// What the game calls in the sound library MusyX.
// A volume or a pan goes from 0 to 127. The times of a change of the volume are in milliseconds.

#include "common.h"

typedef u16 SND_FXID; // a sound
typedef u32 SND_VOICEID; // a sound that plays
typedef u16 SND_SONGID; // a song
typedef u32 SND_SEQID; // a song that plays
typedef u16 SND_GROUPID; // sounds that are loaded together

enum { SND_VOLUME_MAX = 127, SND_PAN_CENTER = 64 };
#define SND_ID_ERROR 0xFFFFFFFF // in place of a SND_VOICEID or a SND_SEQID: nothing plays

struct SND_FVECTOR {
    float x, y, z;
};

// ---- Start, memory, volumes ----

// Where the library gets its memory from.
struct SND_HOOKS {
    void *(*malloc)(u32 size);
    void *(*mallocPhysical)(u32 size); // see RS_audioAllocPhysical
    void (*free)(void *memory);
};

enum SND_OUTPUTMODE { SND_OUTPUTMODE_MONO, SND_OUTPUTMODE_STEREO, SND_OUTPUTMODE_SURROUND };
enum { SND_MUSIC_VOLGROUPS = 253, SND_FX_VOLGROUPS = 254 }; // for sndVolume: all songs, all sounds

// ---- Songs ----

enum { SND_PLAYPARA_VOLUME = 4, SND_PLAYPARA_PAUSE = 0x10 }; // SND_PLAYPARA::flags: volume is used; the song waits at its beginning
enum { SND_SEQVOL_STOP = 1 }; // for sndSeqVolume: the song ends when it has the new volume

// How a song starts.
struct SND_PLAYPARA {
    u32 flags;
    u32 unk_04[2];
    u16 unk_0c;
    struct {
        u16 time; // how long it takes until the song is so loud
        u8 target;
    } volume;
    u8 unk_12;
    void *unk_14;
    u8 numFaded; // the game has always 0
    void *unk_1c;
};

// From one song to another. A name with 1 belongs to the old song, one with 2 to the new song.
struct SND_CROSSFADE {
    SND_SEQID seqId1;
    u16 time1; // until the old one is silent
    u32 unk_08;
    u16 time2; // until the new one has its volume
    void *arr2; // the notes
    SND_GROUPID gid2;
    SND_SONGID sid2;
    u8 vol2, studio2;
    u32 unk_1c[2];
    u16 unk_24;
    u8 flags;
};

// ---- Sounds with a place, and who hears them ----

enum { SND_LISTENER_DOPPLERFX = 1 }; // his speed changes the pitch of what he hears

struct SND_LISTENER {
    u32 unk_00[3];
    SND_FVECTOR pos;
    float volPosOff; // how far from pos he stands for the volume of the sounds, in the direction that he looks
    SND_FVECTOR dir; // his speed
    u32 unk_28[21];
    float surroundDisFront; // these two: from this distance on a sound is only heard from the front, or from behind
    float surroundDisBack;
    u32 unk_84[3];
};

// The library keeps it as long as the sound plays; the game never looks into it.
struct SND_EMITTER {
    u32 unk_00[20];
};

// Flags of a SND_EMITTER
enum {
    SND_EMITTER_CONTINOUS = 1, // its volume and side are worked out again while it plays
    SND_EMITTER_RESTARTABLE = 2, // it starts again when it has ended
    SND_EMITTER_PAUSABLE = 4, // it stops when it is too far away to be heard
    SND_EMITTER_DOPPLERFX = 8, // its speed changes the pitch
    SND_EMITTER_ITD = 0x10, // one ear hears it a little later than the other
    SND_EMITTER_HARDSTART = 0x20, // it isn't faded in
    SND_EMITTER_NOSILENTSTART = 0x40, // it doesn't start at all if it is too far away to be heard
    SND_EMITTER_UNK_100 = 0x100
};

// Controllers: what can be changed while a sound plays. The pitch is SND_PITCH_CENTER if nothing changes it.
enum {
    SND_MIDICTRL_VOLUME = 7,
    SND_MIDICTRL_EXPRESSION = 11,
    SND_MIDICTRL_REVERB = 91,
    SND_MIDICTRL_PITCHBEND = 128,
    SND_MIDICTRL_SURROUND_PAN = 131
};
enum { SND_PITCH_CENTER = 0x2000, SND_PITCH_MAX = 0x3FFF };

// A controller and its value.
struct SND_PARAMETER {
    u16 ctrl;
    union Value {
        u8 value7;
        u16 value14; // for controllers with finer steps, up to SND_PITCH_MAX
    } paraData;
};

struct SND_PARAMETER_INFO {
    u8 numPara;
    SND_PARAMETER *paraArray;
};

// How a listener would hear a sound at a place.
struct SND_3DINFO {
    u8 vol;
    u8 pan;
    u8 span; // from the front to the back
    u16 unk_04;
    u16 unk_06; // the pitch, 16383 is the normal one
};

// ---- Reverb ----

enum { SND_AUX_NOMIDI = 0xFF }; // for sndSetAuxProcessingCallbacks: no song controls the effect

struct SND_AUX_REVERBHI {
    u32 unk_000[113]; // only the library uses it
    u8 tempDisableFX;
    float coloration, mix, time, damping, preDelay, crosstalk;
};

typedef void (*SND_AUX_CALLBACK)(u8 reason, void *samples, void *data); // changes the sound on its way

// ---- Streams: sounds that the game makes while they play ----

enum {
    SND_STREAM_INACTIVE = 0x10000, // it waits for fn_7F6480AC
    SND_STREAM_COPIES_ITSELF = 0x20000 // the game brings the samples into the sound memory by itself
};

// The library has played samples of the ring, which makes up to two parts of it free. Returns how many new samples there are.
typedef u32 (*SND_STREAM_CALLBACK)(void *part_1, u32 count_1, void *part_2, u32 count_2, void *owner);

enum { SND_VIRTUALSAMPLE_PCM = 1 }; // for sndVirtualSampleAllocateBuffers: samples of 16 bits

// Why the library calls the function of sndVirtualSampleSetCallback.
enum { SND_VIRTUALSAMPLE_REASON_INIT, SND_VIRTUALSAMPLE_REASON_UPDATE, SND_VIRTUALSAMPLE_REASON_SAMPLEFREE }; // it starts, has been played on, ends

// A sample of a song that the game fills while the song plays.
struct SND_VIRTUALSAMPLE_INFO {
    u16 smpID;
    u16 instID; // its number while it plays
    u32 unk_04;
    SND_SEQID seqId;
    union {
        u32 extraData; // with SND_VIRTUALSAMPLE_REASON_INIT
        struct {
            u32 unk_00;
            u32 len1; // these two: how many samples have been played, up to the end of the ring and from its start on
            u32 unk_08;
            u32 len2;
        } update;
    } data;
};
typedef u32 (*SND_VIRTUALSAMPLE_CALLBACK)(u8 reason, const SND_VIRTUALSAMPLE_INFO *sample);

extern "C" {

void fn_7F659934(SND_HOOKS *functions); // where memory comes from; before everything else
s32 fn_7F655E30(u8 voice_count, u8 song_voices, u8 sound_voices, u8 studio_count, u32 flags, u32 memory_size); // starts the library
void fn_7F644640(u8 studio, u8 for_songs, u8 for_sounds); // whether one ear hears songs and sounds later than the other
void sndOutputMode(SND_OUTPUTMODE output);
void sndSetMaxVoices(u8 for_songs, u8 for_sounds);
void sndVolume(u8 new_volume, u16 fade_time, u8 which); // which: SND_..._VOLGROUPS
void fn_7F64439C(u8 new_volume, u16 fade_time, u8 which); // for one group of volumes, or for all of them (255)
int sndAssignVolGroup2FXId(SND_FXID sound, u8 which); // puts a sound into a group of volumes; SND_FX_VOLGROUPS: into the one of all others
int sndPushGroup(void *project, SND_GROUPID group, void *samples, void *sample_directory, void *pool); // adds loaded sounds
int sndPopGroup(); // takes the last ones away

SND_SEQID sndSeqPlayEx(SND_GROUPID group, SND_SONGID song, void *notes, SND_PLAYPARA *start, u8 studio);
void sndSeqCrossFade(SND_CROSSFADE *fade, SND_SEQID *new_song);
void sndSeqVolume(u8 new_volume, u16 fade_time, SND_SEQID song, u8 then); // then: SND_SEQVOL_STOP
void sndSeqStop(SND_SEQID song);
int sndSeqGetValid(SND_SEQID song); // whether it still plays

SND_VOICEID sndFXStartEx(SND_FXID sound, u8 volume, u8 side, u8 studio);
SND_VOICEID sndFXStartPara(SND_FXID sound, u8 volume, u8 side, u8 studio, u8 count, ...); // so many controllers follow, each with its value
SND_VOICEID sndFXCheck(SND_VOICEID voice); // returns SND_ID_ERROR if it doesn't play any more
int sndFXKeyOff(SND_VOICEID voice); // lets it end
int sndFXCtrl(SND_VOICEID voice, u8 controller, u8 new_value);
int sndFXCtrl14(SND_VOICEID voice, u8 controller, u16 new_value); // for controllers with finer steps

int sndAddListenerEx(SND_LISTENER *listener, const SND_FVECTOR *place, const SND_FVECTOR *speed, const SND_FVECTOR *forwards, const SND_FVECTOR *upwards,
                     float front_distance, float back_distance, float sound_speed, float volume_offset, u32 flags, u8 volume, const void *more);
int sndUpdateListener(SND_LISTENER *listener, const SND_FVECTOR *place, const SND_FVECTOR *speed, const SND_FVECTOR *forwards, const SND_FVECTOR *upwards,
                      u8 volume, void *room); // room: none
int sndRemoveListener(SND_LISTENER *listener);

// These two start a sound at a place. Without a SND_EMITTER the library makes one, and the sound can't move. curve: how the volume falls with the distance; 0: evenly
SND_VOICEID sndAddEmitter(SND_EMITTER *emitter, const SND_FVECTOR *place, const SND_FVECTOR *speed, float max_distance, float curve, u32 flags,
                          SND_FXID sound, u8 max_volume, u8 min_volume, u8 studio);
SND_VOICEID sndAddEmitterPara(SND_EMITTER *emitter, const SND_FVECTOR *place, const SND_FVECTOR *speed, float max_distance, float curve, u32 flags,
                              SND_FXID sound, u8 max_volume, u8 min_volume, u8 studio, SND_PARAMETER_INFO *controllers);
int sndUpdateEmitter(SND_EMITTER *emitter, const SND_FVECTOR *place, const SND_FVECTOR *speed, u8 max_volume, void *room); // room: none
int sndCheckEmitter(SND_EMITTER *emitter); // whether it still plays
int sndRemoveEmitter(SND_EMITTER *emitter);
void fn_7F655BE4(SND_3DINFO *heard, const SND_FVECTOR *place, const SND_FVECTOR *speed, float max_distance, float curve, u8 max_volume, u8 min_volume,
                 void *room); // room: none
void fn_7F6441E4(SND_PARAMETER_INFO *controllers, int kind, u32 frequency); // adds a filter to the controllers that takes away what is higher: up to two more

int fn_7F65AC90(SND_AUX_REVERBHI *reverb); // these two: gets and frees the memory for a reverb
int fn_7F65ACD0(SND_AUX_REVERBHI *reverb);
void fn_7F65AC34(u8 reason, void *samples, void *reverb); // the reverb itself, for sndSetAuxProcessingCallbacks
// The effects of a studio, up to two. A song can control each: a channel, or SND_AUX_NOMIDI, and the song.
void sndSetAuxProcessingCallbacks(u8 studio, SND_AUX_CALLBACK effect_a, void *data_a, u8 channel_a, SND_SEQID song_a, SND_AUX_CALLBACK effect_b, void *data_b,
                                  u8 channel_b, SND_SEQID song_b);

int fn_7F6461DC(unsigned int sample_count, unsigned int flags); // how many bytes so many samples need
u32 fn_7F645A7C(u8 priority, s16 *samples, u32 sample_count, u32 frequency, u8 volume, u8 side, u8 surround_side, u8 aux_a, u8 aux_b, u8 studio, u32 flags,
                SND_STREAM_CALLBACK callback, void *owner, s16 (*coefficients)[2]); // makes a stream; returns its number
// The same for two sides.
u32 fn_7F645F1C(u8 priority, s16 *left, s16 *right, u32 sample_count, u32 frequency, u8 volume, u8 side, u8 surround_side, u8 aux_a, u8 aux_b, u8 studio, u32 flags,
                SND_STREAM_CALLBACK callback, void *left_owner, void *right_owner, s16 (*left_coefficients)[2], s16 (*right_coefficients)[2]);
u32 fn_7F6480AC(u32 stream); // starts one that waits
void fn_7F648704(u32 stream); // lets it wait again
void fn_7F6479D8(u32 stream); // ends it
u32 fn_7F64527C(u32 stream, void **address); // where its samples are in the sound memory
void fn_7F645430(u32 stream, u32 start_1, u32 count_1, u32 start_2, u32 count_2); // copies two parts of the ring into the sound memory
void fn_7F646E3C(u32 stream, u32 frequency); // its frequency in Hz
void fn_7F646220(u32 stream, u8 volume, u8 side, u8 surround_side, u8 aux_a, u8 aux_b); // its volume, where it is heard, and how much of it goes to each effect
void fn_7F646788(u32 stream, u8 volume, u8 aux_a, u8 aux_b); // its side stays as it is
void fn_7F6474A4(u32 stream, u8 is_on, u32 frequency); // a filter that takes away what is higher

u32 sndVirtualSampleAllocateBuffers(u8 count, u32 sample_count, u32 flags); // returns whether there was room
void sndVirtualSampleSetCallback(SND_VIRTUALSAMPLE_CALLBACK callback);
int fn_7F652B48(u16 instance, void **buffer); // where the samples have to go; returns whether there is such an instance
void fn_7F652A74(u16 instance, u32 has_more, u32 sample_count); // ends it: at once, or after so many more samples
}

#endif
