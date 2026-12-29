#ifndef SOUND_EVENTS_H
#define SOUND_EVENTS_H

// What the events (events.h) have to do with sounds.

#include "audio/events.h"
#include "audio/music.h"
#include "audio/sound_emitter.h"

struct SoundEvent {
    int is_sound; // or else it is music
    void *first; // the first of its sounds or songs

    SoundEvent() {}
    SoundEvent(EventReference<SoundEffect> *sounds)
    {
        is_sound = 1;
        first = sounds;
    }
    SoundEvent(EventReference<SongEffect> *songs)
    {
        is_sound = 0;
        first = songs;
    }
    EventReference<SoundEffect> *RS_getSounds() const { return (EventReference<SoundEffect> *)first; }
    EventReference<SongEffect> *RS_getSongs() const { return (EventReference<SongEffect> *)first; }
};

enum { SOUND_EVENT_MAX = 2048, SOUND_HANDLE_MAX = 512 };

struct SoundEventTable {
    NameTable names; // of the events
    PlaceList *places; // of items
    SoundEvent *items;
    PlaceList *handle_places;
    AUD::EVENTmanager::HANDLE_BASE *handles;
};

extern "C" {

extern SoundEventTable *sound_event_table;

int RS_soundEventTableOnEvent(SoundEventTable *table, const char *event_name, int action, const EffectPlace *place); // starts what belongs to an event
SoundEventTable *RS_soundEventTableInit(SoundEventTable *table);
void RS_soundEventTableAdd(SoundEventTable *table, const char *event_name, const SoundEvent *event); // adds an event with its sounds or songs
void RS_soundEventTableClear(SoundEventTable *table); // forgets all
AUD::EVENTmanager::HANDLE_BASE *RS_soundEventTableTakeHandle(SoundEventTable *table); // memory for a sound that goes on; 0: there is none left
void RS_soundHandleDelete(void *handle); // gives it back
void RS_soundEventTableFreeHandle(SoundEventTable *table, AUD::EVENTmanager::HANDLE_BASE *handle); // the same for a table
void RS_soundEventTableUpdate(SoundEventTable *table, float seconds); // updates all sounds that go on
int RS_soundsOnEvent(const char *event_name, int action, const EffectPlace *place); // RS_soundEventTableOnEvent for sound_event_table
SND_FXID RS_soundEventFindFirstSound(const char *event_name); // the first sound of an event, or SOUND_NO_ID
SND_FXID RS_soundEventTableFindFirstSound(SoundEventTable *table, const char *event_name);

// The callbacks of these events, one for each class.
int RS_handleEmitterOnEvent(void *user, int reason, int is_on);
int RS_handleFlybyOnEvent(void *user, int reason, int is_on);
int RS_handle2dcontOnEvent(void *user, int reason, int is_on);
int RS_handleAreaBoxOnEvent(void *user, int reason, int is_on);
int RS_handleAreaDonutOnEvent(void *user, int reason, int is_on);

int RS_pausableSoundsRemoveHandle(AUD::EVENTmanager::HANDLE_BASE *handle); // its sound isn't one of those any more that stop while the game is paused; returns whether it was

}

// ---- Sounds that go on ----

namespace AUD {

// Each event has its own ones of these. SoundEventTable has the memory for all kinds, and all kinds have these fields.
struct EVENTmanager::HANDLE_BASE {
    RunningEvent *event; // 0: there was no room for it
    int object; // its handle, or -1
    Transform place; // of a sound without an object
    SoundEmitter emitter;
    SoundEffect *effect;
    SND_VOICEID voice;
    int is_quiet; // it has to be silent for now
    union {
        u16 pitch; // of an engine
        unsigned char is_away; // the object has been so far away that it can come by again
        struct {
            float fade_time; // the pitch rises for so long; 0: it doesn't
            float time; // how long it has risen
            unsigned char is_dagobah_rain; // see dagobah_rain_voice
            unsigned char is_atmosphere; // the event's name starts with "atmo"
        } everywhere;
    };

    static void *operator new(unsigned int) { return RS_soundEventTableTakeHandle(sound_event_table); }
    static void operator delete(void *handle) { RS_soundHandleDelete(handle); }

    virtual ~HANDLE_BASE() {}
    virtual void RS_update(float seconds) = 0;
};

// A sound with a place.
struct EVENTmanager::HANDLE_EMITTER : EVENTmanager::HANDLE_BASE {
    HANDLE_EMITTER(const char *event_name, SoundEffect *effect, int object) NAMED(AUD__EVENTmanager__HANDLE_EMITTER__ctor);
    HANDLE_EMITTER(const char *event_name, SoundEffect *effect, const Transform *place);
    virtual ~HANDLE_EMITTER();
    virtual void RS_update(float seconds);
};

// The sound of an object's engine: its pitch follows the speed of the object.
struct EVENTmanager::HANDLE_ENGINE : EVENTmanager::HANDLE_EMITTER {
    HANDLE_ENGINE(const char *event_name, SoundEffect *new_effect, int new_object) : HANDLE_EMITTER(event_name, new_effect, new_object) {}
    virtual void RS_update(float seconds) NAMED(AUD__EVENTmanager__HANDLE_ENGINE__RS_update);
};

// The sound that an object makes each time that it passes the listener.
struct EVENTmanager::HANDLE_FLYBY : EVENTmanager::HANDLE_BASE {
    HANDLE_FLYBY(const char *event_name, SoundEffect *new_effect, int new_object);
    virtual ~HANDLE_FLYBY();
    virtual void RS_update(float seconds);
};

// A sound without a place.
struct EVENTmanager::HANDLE_2DCONT : EVENTmanager::HANDLE_BASE {
    HANDLE_2DCONT(const char *event_name, SoundEffect *new_effect, int new_object);
    virtual ~HANDLE_2DCONT();
    virtual void RS_update(float seconds);
    // time: how long this ship charges its ion cannon; returns 0 if it has none
    int RS_getIonChargeTime(int object, float *time) NAMED(AUD__EVENTmanager__HANDLE_2DCONT__RS_getIonChargeTime);
};

// The two sounds of areas. They have no place in fact. Nothing starts the second one.
struct EVENTmanager::HANDLE_AREABOX : EVENTmanager::HANDLE_BASE {
    HANDLE_AREABOX(const char *event_name, SoundEffect *new_effect, int new_object);
    virtual ~HANDLE_AREABOX();
    virtual void RS_update(float seconds);
};

struct EVENTmanager::HANDLE_AREADONUT : EVENTmanager::HANDLE_BASE {
    HANDLE_AREADONUT(const char *event_name, SoundEffect *new_effect, int new_object);
    virtual ~HANDLE_AREADONUT();
    virtual void RS_update(float seconds);
};

}

// What the first constructor of HANDLE_EMITTER does: starts the sound of an object and adds its event. If there is no room for that, event is 0 and the sound
// ends again.
inline void RS_startEmitter(AUD::EVENTmanager::HANDLE_EMITTER *sound, const char *event_name, SoundEffect *effect, int object)
{
    sound->object = object;
    sound->is_quiet = 0;
    RS_soundEmitterStart(&sound->emitter, effect, SND_VOLUME_MAX, 1, 1, object, 0);
    sound->event = RS_eventManagerAdd(event_manager, event_name, RS_handleEmitterOnEvent, 1, sound, object);
    if (!sound->event)
        RS_soundEmitterStop(&sound->emitter);
}

#endif
