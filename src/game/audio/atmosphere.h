#ifndef ATMOSPHERE_H
#define ATMOSPHERE_H

// The background sounds of a level. UNUSED: the game never makes one of these classes. A level starts its background sounds as events
// (GAMElevel::RS_startAmbience).

#include "audio/sound_emitter.h"

struct Vec3;

namespace AUD {

struct ATMOBASE {
    virtual ~ATMOBASE() {}
    virtual void RS_update(float seconds) = 0;
    virtual void RS_stop() = 0; // it is silent until RS_resume
    virtual void RS_resume() = 0;
    virtual void RS_start(int unk_r4); // does nothing, except in ATMO7
};

// One sound without a place.
struct ATMOGENERIC : ATMOBASE {
    SoundEffect *effect;
    unsigned char is_stopped;
    SND_VOICEID voice;

    virtual ~ATMOGENERIC();
    virtual void RS_update(float seconds);
    virtual void RS_stop();
    virtual void RS_resume();
};

// The same, but nothing starts the sound here.
struct ATMO3 : ATMOBASE {
    unsigned char is_stopped;
    SND_VOICEID voice;

    virtual ~ATMO3();
    virtual void RS_update(float seconds);
    virtual void RS_stop();
    virtual void RS_resume();
};

// Two sounds, a low one near the ground and a high one above it. Nothing starts them here, and nothing gives them their volumes.
struct ATMO6 : ATMOBASE {
    unsigned char is_stopped;
    SND_VOICEID voices[2];
    float high_volume; // these from 0 to 1
    float low_volume; // follows the next one slowly
    float low_volume_target;

    virtual ~ATMO6();
    virtual void RS_update(float seconds);
    virtual void RS_stop();
    virtual void RS_resume();
    void RS_updateVolumes(float seconds) NAMED(AUD__ATMO6__RS_updateVolumes);
};

// A sound with a place. Nothing calls RS_soundEmitterStart for it here.
struct ATMO7 : ATMOBASE {
    SoundEmitter sound;
    Transform place;
    unsigned char is_stopped;
    unsigned char is_started;

    virtual ~ATMO7();
    virtual void RS_update(float seconds);
    virtual void RS_stop();
    virtual void RS_resume();
    virtual void RS_start(int unk_r4); // 0: it is updated from now on
};

}

extern "C" {

int RS_landscapeSampleHeight(float x, float z, float *height, Vec3 *normal); // normal: may be 0; returns 0 where there is no landscape
float RS_landscapeGetSink(unsigned char view, float x, float z); // how much lower a view draws the ground, as it sinks down to the horizon; not above 0

}

#endif
