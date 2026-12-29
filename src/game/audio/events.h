#ifndef EVENTS_H
#define EVENTS_H

// Sounds and visual effects that are started by name.

#include "common.h"
#include "models/model.h"
#include "math/vector.h"

struct R3Object;

// What something is made of, for the sound of a hit.
enum {
    SOUND_MATERIAL_METAL = 0,
    SOUND_MATERIAL_WOOD = 1,
    SOUND_MATERIAL_EARTH = 2,
    SOUND_MATERIAL_WATER = 3,
    SOUND_MATERIAL_GLASS = 4,
    SOUND_MATERIAL_FLESH = 5
};

// What somebody walks on, for the sounds of the footsteps.
enum {
    SURFACE_GRASS = 1,
    SURFACE_DIRT = 2,
    SURFACE_SNOW = 3,
    SURFACE_GROUND = 4,
    SURFACE_GRITTY = 5,
    SURFACE_METAL = 6,
    SURFACE_WATER = 7,
    SURFACE_MUD = 8,
    SURFACE_GRAVEL = 9,
    SURFACE_SAND = 10, // no footstep has a sound for it
    SURFACE_BODY = 11,
    SURFACE_WOOD = 12
};

struct DebrisHit;
struct Message;

// CharacterSpeech::kind.
enum {
    SPEECH_KIND_TROOPER = 0, // a trooper has seen the player (RS_botTargetsChoose)
    SPEECH_KIND_REBEL = 1, // somebody on the player's side is near him
    SPEECH_KIND_TYCHO = 2, // the player hits Tycho, both on speeder bikes
    SPEECH_KIND_PLAYER = 3, // the player's own character dies
    SPEECH_KIND_R2D2 = 4 // the droid of a player's craft is destroyed
};

// What a character says or cries at a place.
struct CharacterSpeech {
    unsigned char chance; // of 100, that he says it
    int kind; // a SPEECH_KIND_
    Vec3 place;
    float max_distance; // from where on it can't be heard
    float curve; // 1; how it fades with the distance
    unsigned char min_volume; // how loud it still is at max_distance: 60 or 80
    unsigned char max_volume; // how loud it is where he stands: 127
    int unk_20; // UNUSED, like the next one: they are set, but never read
    int unk_24;
};

// ---- Tables of names ----

#define NAME_TABLE_NONE 0xffff // no place, or no number

// A name with its number. Names that share a place in NameTable::first are linked; that only happens when no free one was found there.
struct NameTableItem {
    const char *name; // not copied
    u16 next; // these two: indices into NameTable::items, or NAME_TABLE_NONE
    u16 prev;
    u16 value;
};

// Finds the number that belongs to a name. A name goes to the place in first that its hash value says, or to one behind it if that is taken
// (RS_nameTableProbe). RS_nameTableFind takes large and small letters as the same; RS_nameTableAdd and RS_nameTableRemove do not.
struct NameTable {
    u16 *first; // for each hash value an index into items, or NAME_TABLE_NONE
    u16 size; // of first
    NameTableItem *items;
    PlaceList *places; // of items

    // Forgets all names.
    void RS_clearFirst()
    {
        for (u32 i = 0; i < size; i++)
            first[i] = NAME_TABLE_NONE;
    }

    static char RS_toLower(char letter)
    {
        return letter >= 'A' && letter <= 'Z' ? letter + ('a' - 'A') : letter;
    }

    // Where a name belongs. Capital letters are made small.
    int RS_hash(const char *name) const
    {
        int hash = 0;

        for (u32 i = 0; name[i]; i++) {
            char letter = name[i] >= 'A' && name[i] <= 'Z' ? name[i] + ('a' - 'A') : name[i];

            hash = (hash << 8) + letter;
            hash %= size;
        }
        return hash;
    }

    void RS_init(u16 new_size, int max_names);

    ~NameTable();
};

// How many hash values the game's tables have.
#define NAME_TABLE_SIZE 223

// ---- Events that go on ----

struct EffectPlace;

// It is told when the event is turned on or off, or has to end (EVENT_CALLBACK_CHANGED). Returns 0 if the event has to be removed.
typedef int (*EventCallback)(void *user, int reason, int is_on);

// Something that an event has started and that goes on until it is stopped. All with the same name are linked.
struct RunningEvent {
    u16 next; // these two: indices into EVENTmanager::events, or NAME_TABLE_NONE
    u16 prev;
    const char *name;
    int object; // the handle of the object that it belongs to, or -1
    void *user; // what the callback gets
    int is_on;
    EventCallback callback;
};

enum {
    EVENT_CALLBACK_CHANGED = 0, // it has been turned on or off
    EVENT_CALLBACK_REMOVE = 1 // all events end
};

enum {
    EVENT_MAX_RUNNING = 512,
    EVENT_MAX_HANDLERS = 2
};

// Starts or stops what belongs to an event; action: see EVENT_START. Returns whether it knows its name.
typedef int (*EventHandler)(const char *event_name, int action, const EffectPlace *place);

namespace AUD {
// The events that run, the table that finds them by their names, and the handlers that start their sounds and
// effects.
struct EVENTmanager {
    struct HANDLE_BASE; // an event that plays: the others come from it (sound_events.h)
    struct HANDLE_EMITTER;
    struct HANDLE_ENGINE;
    struct HANDLE_FLYBY;
    struct HANDLE_2DCONT;
    struct HANDLE_AREABOX;
    struct HANDLE_AREADONUT;

    RunningEvent *events; // EVENT_MAX_RUNNING
    PlaceList *places;
    NameTable names; // for each name the index of the first event that has it
    EventHandler handlers[EVENT_MAX_HANDLERS]; // for sounds and for visual effects

    const EventHandler &RS_getHandler(unsigned int index) const { return handlers[index]; }

    u16 RS_getPlace(const RunningEvent *event) const
    {
        return event - events;
    }

    // Turns the events of this name on or off that belong to an object, and those without one. object -1: all of them.
    void RS_setOn(const char *event_name, int object, int is_on);
};
}

// For RS_eventManagerTrigger.
enum {
    EVENT_START = 0, // for one that ends by itself, like the sound of a shot
    EVENT_TURN_ON = 1, // for one that goes on until it is turned off, like the sound of an engine
    EVENT_TURN_OFF = 2
};

extern "C" {

extern AUD::EVENTmanager *event_manager;
extern int dagobah_rain_voice; // the handle of a sound that plays, -1: none. AUD::EVENTmanager::HANDLE_2DCONT::RS_update stores it, RS_scriptRunUserEvent changes its volume

int RS_speechPlayForCharacter(CharacterSpeech *speech, int is_certain); // chooses one of the texts for this kind and plays it; is_certain: chance does not matter
int RS_nameTableAdd(NameTable *table, const char *name, int value); // adds a name; returns value, or NAME_TABLE_NONE if it is there already or the table is full
u16 RS_nameTableRemove(NameTable *table, const char *name); // takes one out; returns its number, or NAME_TABLE_NONE
u16 RS_nameTableFind(const NameTable *table, const char *name); // returns its number, or NAME_TABLE_NONE
NameTable *RS_nameTableInit(NameTable *table, u16 size, int max_names); // see NameTable::RS_init
void RS_nameTableClear(NameTable *table); // forgets all names
// Adds an event that goes on; returns 0 if there is no room, or if callback refuses it.
RunningEvent *RS_eventManagerAdd(AUD::EVENTmanager *manager, const char *event_name, EventCallback callback, int is_on, void *user, int object);
void RS_eventManagerRemove(AUD::EVENTmanager *manager, RunningEvent *event);
AUD::EVENTmanager *RS_eventManagerInit(AUD::EVENTmanager *manager);
void RS_eventManagerEndAll(AUD::EVENTmanager *manager); // ends all that go on
void RS_eventManagerAddHandler(AUD::EVENTmanager *manager, EventHandler handler); // adds one; there can be two
void RS_eventManagerRemoveHandler(AUD::EVENTmanager *manager, EventHandler handler);
// These start an event (EVENT_START), or turn one on or off that goes on (EVENT_TURN_ON, EVENT_TURN_OFF): without a place, at a place or at an object.
void RS_eventPlayAtPlace(const void *transform, const char *event_name); // starts one at a place; transform: a Transform
void RS_eventTurnOn(const char *event_name);
void RS_eventTurnOff(const char *event_name);
void RS_rainSetStrength(float strength, float seconds); // the rain gets this strong (0 to 1) within so many seconds, see rain.h
void RS_eventTurnOnAtPlace(const Transform *transform, const char *event_name);
void RS_eventTurnOffAtPlace(const Transform *transform, const char *event_name);
void RS_eventPlayFromHitAtPlace(const Transform *transform, const Message *message, const DebrisHit *debris_hit, const char *event_name); // starts one at a place, because of a hit
void RS_eventPlay(const char *event_name); // starts one without a place
void RS_eventTurnOnAtObject(R3Object &object, const char *event_name); // turns one on at an object
void RS_eventTurnOffAtObject(R3Object &object, const char *event_name); // turns it off
void RS_eventPlayAtObject(R3Object &object, const char *event_name); // starts one at an object
// Starts what belongs to an event, its sounds, songs and effects, or turns it on or off. action: see EVENT_START.
void RS_eventManagerTrigger(AUD::EVENTmanager *manager, const char *event_name, int action, const EffectPlace *place);
void RS_eventPlayFromHitAtObject(R3Object *object, const Message *message, const char *event_name); // starts one at the object, because of a hit
int RS_footstepGetSurface(Vec3 place, int is_player); // what is below a place, a SURFACE_...; is_player: UNUSED
void RS_craftStartHitEffects(OBJcraft *craft, const Message *message); // the effect of a hit on the ship of a player
int RS_hitPlaySound(void *data); // plays the sound of something that is hit. data: a Message; returns 0 if it can't find out where that is
void RS_worldHitShowEffects(const Message *message); // makes the effects of a hit on the world (impact.h)
void RS_musicKeepZone(); // the next time that all music is stopped, slot 1 is left alone

}

// Where to look for a name the next time: for an even i at its hash value again, for the others 0, 1, 4, 9 and so on places behind it.
inline u32 RS_nameTableProbe(u32 hash, u32 i)
{
    u32 half = i >> 1;

    return (i & 1) * (half * half) + hash;
}

inline void AUD::EVENTmanager::RS_setOn(const char *event_name, int object, int is_on)
{
    u16 i = RS_nameTableFind(&names, event_name);
    int is_for_all = object == -1;

    while (i != NAME_TABLE_NONE) {
        u16 next = events[i].next;

        if (events[i].is_on != is_on && (is_for_all || object == events[i].object || events[i].object == -1)) {
            events[i].is_on = is_on;
            if (!events[i].callback(events[i].user, EVENT_CALLBACK_CHANGED, events[i].is_on))
                RS_eventManagerRemove(this, &events[i]);
        }
        i = next;
    }
}

// size: how many hash values it has; max_names: how many names there is room for.
inline void NameTable::RS_init(u16 new_size, int max_names)
{
    size = new_size;
    first = new u16[new_size];
    RS_clearFirst();
    items = new NameTableItem[max_names];
    places = RS_placeListCreate(max_names);
}

#endif
