#ifndef SOUND_EMITTER_H
#define SOUND_EMITTER_H

// Sounds that have a place in the world.

#include "system/list.h"
#include "audio/audio.h"
#include "audio/events.h"
#include "globals.h"
#include "math/vector.h"

// SoundEffect::kind: how the event plays it.
enum {
    SOUND_ONCE = 0, // where the event is
    SOUND_ONCE_UPDATED = 1, // the same, but how loud it is and from which side is worked out again while it plays
    SOUND_LOOP = 2, // these go on until the event ends: at the object or at the place
    SOUND_ENGINE = 3, // its pitch follows the speed of the object
    SOUND_FLYBY = 4, // each time that the object comes by
    SOUND_AREA_DONUT = 5, // UNUSED: it never plays
    SOUND_AREA_BOX = 6, // goes on without a place
    SOUND_ONCE_EVERYWHERE = 7, // it has no place
    SOUND_LOOP_EVERYWHERE = 8 // the same, but it goes on
};

// SoundEmitter::flags
enum {
    SOUND_EMITTER_OFF = 1, // by RS_soundEmitterTurnOff
    SOUND_EMITTER_PLAYING = 2, // MusyX has it
    SOUND_EMITTER_STARTED = 4, // from RS_soundEmitterStart until RS_soundEmitterStop
    SOUND_EMITTER_RESTARTABLE = 8, // it starts again when it has ended
    SOUND_EMITTER_NO_ITD = 0x10, // both ears hear it at the same time
    SOUND_EMITTER_WAITING = 0x20 // MusyX gets it at the next update
};

// A sound that goes on until it is stopped.
struct SoundEmitter {
    SND_EMITTER emitter;
    SoundEffect *effect;
    unsigned char flags;
    SND_PARAMETER parameters[4]; // the first one is the volume, the second one the pitch
    SND_PARAMETER_INFO parameter_info;

    SoundEmitter()
    {
        parameter_info.numPara = 2;
        parameter_info.paraArray = parameters;
        parameters[0].ctrl = SND_MIDICTRL_EXPRESSION;
        parameters[1].ctrl = SND_MIDICTRL_PITCHBEND;
        parameters[1].paraData.value14 = SND_PITCH_CENTER;
        flags = 0;
    }

    bool RS_isPlaying() const { return flags & SOUND_EMITTER_PLAYING; }
    void RS_setPitch(u16 pitch) { parameters[1].paraData.value14 = pitch; }
};

namespace AUD {

// A sound that is turned off while the game is paused, and on again afterwards.
struct PauseNode {
    int is_voice; // or else it is an emitter
    EVENTmanager::HANDLE_BASE *handle; // the event that it belongs to; 0: none
    union {
        SoundEmitter *emitter;
        SoundEffect *effect;
    };
    union {
        int object; // the handle of the object that it belongs to; -1: none
        SND_VOICEID voice;
    };
};

}

typedef AUD::PauseNode *PausedSound; // an item of pausable_sounds

// ---- Sounds that end by themselves ----

struct SoundEmitterNode {
    SoundEmitterNode *next;
    SoundEmitterNode *prev;
    SND_EMITTER emitter;
    unsigned char moves; // bit 0: it goes on straight ahead. The next four are only set then
    unsigned char volume;
    Vec3 position;
    Vec3 direction;
    float speed;
    SND_PARAMETER parameters[2]; // UNUSED: parameter_info says that there are none
    SND_PARAMETER_INFO parameter_info;

    SoundEmitterNode()
    {
        parameter_info.numPara = 0;
        parameter_info.paraArray = parameters;
    }
};

enum { SOUND_EMITTER_COUNT = 48, SOUND_PRIORITY_COUNT = 3 };

struct SoundEmitterPool {
    SoundEmitterNode nodes[SOUND_EMITTER_COUNT];
    SoundEmitterNode *first[SOUND_PRIORITY_COUNT]; // the newest one of each priority
    SoundEmitterNode *last[SOUND_PRIORITY_COUNT];
    SoundEmitterNode *free;

    // All are free.
    void RS_reset()
    {
        u32 i;

        nodes[0].prev = 0;
        for (i = 1; i < SOUND_EMITTER_COUNT; i++) {
            nodes[i].prev = &nodes[i - 1];
            nodes[i - 1].next = &nodes[i];
        }
        nodes[i - 1].next = 0;
        free = nodes;
        for (i = 0; i < SOUND_PRIORITY_COUNT; i++)
            first[i] = 0;
    }

    // Stops one and makes it free.
    void RS_remove(SoundEmitterNode *node, int priority)
    {
        sndRemoveEmitter(&node->emitter);
        if (node->next)
            node->next->prev = node->prev;
        if (node->prev)
            node->prev->next = node->next;
        else
            first[priority] = node->next;
        if (node == last[priority])
            last[priority] = node->prev;
        node->prev = 0;
        node->next = free;
        if (node->next)
            node->next->prev = node;
        free = node;
    }
};

extern "C" {

extern SoundEmitterPool sound_emitter_pool;

void RS_soundEmitterUpdate(SoundEmitter *sound, const Transform *place, int volume); // once in a frame; volume: up to SND_VOLUME_MAX
void RS_soundEmitterStart(SoundEmitter *sound, SoundEffect *effect, int volume, int is_without_itd, int is_restartable, int object,
                 AUD::EVENTmanager::HANDLE_BASE *handle); // starts it
void RS_soundEmitterStop(SoundEmitter *sound); // stops it
void RS_soundEmitterTurnOff(SoundEmitter *sound); // turns it off, for example while the game is paused
void RS_soundEmitterTurnOn(SoundEmitter *sound); // and on again

SoundEmitterNode *RS_soundEmitterPoolTake(SoundEmitterPool *pool, int priority); // finds a free one, or removes one with a lower priority; 0: there is none
void RS_soundEmitterPoolUpdate(); // once in a frame: removes those that have ended
void RS_soundEmitterPoolReset(SoundEmitterPool *pool); // all are free
void RS_soundEmitterPoolStopAll(SoundEmitterPool *pool); // stops all
void RS_soundEmitterPoolRemove(SoundEmitterPool *pool, SoundEmitterNode *node, int priority); // stops one
void RS_soundEmitterPoolPlay(SoundEffect *effect, const Transform *place, int is_without_itd, int moves, int priority); // plays a sound that ends by itself
void RS_soundEmitterPoolInit(); // sets the pool up

int RS_audioIsStartDelayed(); // whether the sounds of the level have to wait, see RS_audioSetStartDelay
extern List<PausedSound> pausable_sounds; // all of them
PausedSound RS_pausableSoundsFindEmitter(SoundEmitter *sound); // the one of this sound, or 0
PausedSound RS_pausableSoundsFindVoice(SND_VOICEID voice); // the same for a sound without an emitter
int RS_pausableSoundsAdd(AUD::PauseNode *node); // adds one to the list; returns 0 if its sound is there already
int RS_pausableSoundsRemoveEmitter(SoundEmitter *sound); // removes the one of this sound; returns whether there was one
SND_VOICEID RS_soundPlayAtPlace(SoundEffect *effect, const Transform *place, int is_without_itd, int has_reverb); // plays a sound that needs no SoundEmitter
// Plays one without a place that is stopped while the game is paused. handle: the event that it belongs to, or 0.
SND_VOICEID RS_soundPlayPausable(SoundEffect *effect, AUD::EVENTmanager::HANDLE_BASE *handle, int has_reverb);
SND_VOICEID RS_soundPlayPanned(SoundEffect *effect, u8 pan, int surround_pan, int volume, int has_reverb); // plays one that has no place

}

// A sound without a SoundEmitter gets its reverb once, if the level has one.
inline void RS_addReverb(SND_VOICEID voice)
{
    if (current_game->has_reverb)
        sndFXCtrl(voice, SND_MIDICTRL_REVERB, 127);
}

#endif
