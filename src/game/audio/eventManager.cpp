#include "audio/events.h"
#include "characters/character.h"
#include "effects/effect.h"
#include "hud/target_computer.h"
#include "main/main_loop.h"
#include "models/model.h"

// Sets up a table of names: size is how many hash values it has, max_names how many names there is room for.
NameTable *RS_nameTableInit(NameTable *table, u16 size, int max_names)
{
    table->RS_init(size, max_names);
    return table;
}

// Destructor of a table of names: frees its memory.
NameTable::~NameTable()
{
    delete[] first;
    delete[] items;
    RS_placeListDestroy(places);
}

// Forgets all names of a table.
void RS_nameTableClear(NameTable *table)
{
    table->RS_clearFirst();
    RS_placeListClear(table->places);
}

// Sets up the manager of events. No event runs, and nothing handles them yet.
AUD::EVENTmanager *RS_eventManagerInit(AUD::EVENTmanager *manager)
{
    manager->names.RS_init(NAME_TABLE_SIZE, EVENT_MAX_RUNNING);
    manager->places = RS_placeListCreate(EVENT_MAX_RUNNING);
    manager->events = new RunningEvent[EVENT_MAX_RUNNING];
    for (u32 i = 0; i < EVENT_MAX_HANDLERS; i++)
        manager->handlers[i] = 0;
    return manager;
}

// Ends all events that go on: tells the callback of each to end it. If that returns 0, the event is removed here, else the callback has done it itself.
void RS_eventManagerEndAll(AUD::EVENTmanager *manager)
{
    int i;

    while ((i = RS_placeListFirst(manager->places)) != NAME_TABLE_NONE) {
        if (!manager->events[i].callback(manager->events[i].user, EVENT_CALLBACK_REMOVE, manager->events[i].is_on))
            RS_eventManagerRemove(manager, &manager->events[i]);
    }
}

// Adds a handler, if there is a free place.
void RS_eventManagerAddHandler(AUD::EVENTmanager *manager, EventHandler handler)
{
    for (u32 i = 0; i < EVENT_MAX_HANDLERS; i++) {
        if (!manager->handlers[i]) {
            manager->handlers[i] = handler;
            return;
        }
    }
}

// Removes a handler.
void RS_eventManagerRemoveHandler(AUD::EVENTmanager *manager, EventHandler handler)
{
    for (u32 i = 0; i < EVENT_MAX_HANDLERS; i++) {
        if (manager->handlers[i] == handler) {
            manager->handlers[i] = 0;
            return;
        }
    }
}

// The update of the events in each frame: there is nothing to do.
void RS_eventManagerUpdate(AUD::EVENTmanager *, float)
{
}

// Turns on an event without a place, for example music.
void RS_eventTurnOn(const char *event_name)
{
    EffectPlace place;
    AUD::EVENTmanager *manager = event_manager;

    place.RS_set(0, NO_HANDLE, 0, 0);
    RS_eventManagerTrigger(manager, event_name, EVENT_TURN_ON, &place);
}

// Turns on an event at a place.
void RS_eventTurnOnAtPlace(const Transform *transform, const char *event_name)
{
    EffectPlace place;
    AUD::EVENTmanager *manager = event_manager;

    place.RS_set(transform, NO_HANDLE, 0, 0);
    RS_eventManagerTrigger(manager, event_name, EVENT_TURN_ON, &place);
}

// Turns on an event at an object, for example the sound of its engine.
void RS_eventTurnOnAtObject(R3Object &object, const char *event_name)
{
    AUD::EVENTmanager *manager = event_manager;

    EffectPlace place(&object);
    RS_eventManagerTrigger(manager, event_name, EVENT_TURN_ON, &place);
}

// Turns off an event without a place.
void RS_eventTurnOff(const char *event_name)
{
    EffectPlace place;
    AUD::EVENTmanager *manager = event_manager;

    place.RS_set(0, NO_HANDLE, 0, 0);
    RS_eventManagerTrigger(manager, event_name, EVENT_TURN_OFF, &place);
}

// Turns off an event at a place.
void RS_eventTurnOffAtPlace(const Transform *transform, const char *event_name)
{
    EffectPlace place;
    AUD::EVENTmanager *manager = event_manager;

    place.RS_set(transform, NO_HANDLE, 0, 0);
    RS_eventManagerTrigger(manager, event_name, EVENT_TURN_OFF, &place);
}

// Turns off an event at an object.
void RS_eventTurnOffAtObject(R3Object &object, const char *event_name)
{
    AUD::EVENTmanager *manager = event_manager;

    EffectPlace place(&object);
    RS_eventManagerTrigger(manager, event_name, EVENT_TURN_OFF, &place);
}

// Starts an event without a place, for example a sound of the menus.
void RS_eventPlay(const char *event_name)
{
    EffectPlace place;
    AUD::EVENTmanager *manager = event_manager;

    place.RS_set(0, NO_HANDLE, 0, 0);
    RS_eventManagerTrigger(manager, event_name, EVENT_START, &place);
}

// Starts an event at a place, for example the sound of a shot.
void RS_eventPlayAtPlace(const void *transform, const char *event_name)
{
    EffectPlace place;
    AUD::EVENTmanager *manager = event_manager;

    place.RS_set((const Transform *)transform, NO_HANDLE, 0, 0);
    RS_eventManagerTrigger(manager, event_name, EVENT_START, &place);
}

// Starts an event at an object.
void RS_eventPlayAtObject(R3Object &object, const char *event_name)
{
    AUD::EVENTmanager *manager = event_manager;

    EffectPlace place(&object);
    RS_eventManagerTrigger(manager, event_name, EVENT_START, &place);
}

// Starts an event at an object, for example an explosion, because of a hit.
void RS_eventPlayFromHitAtObject(R3Object *object, const Message *message, const char *event_name)
{
    EffectPlace place;
    AUD::EVENTmanager *manager = event_manager;
    RS_fxSourceInit(&place, object, message);
    RS_eventManagerTrigger(manager, event_name, EVENT_START, &place);
}

// Starts an event at a place, because of a hit.
void RS_eventPlayFromHitAtPlace(const Transform *transform, const Message *message, const DebrisHit *debris_hit, const char *event_name)
{
    EffectPlace place;
    AUD::EVENTmanager *manager = event_manager;

    place.RS_set(transform, NO_HANDLE, message, debris_hit);
    RS_eventManagerTrigger(manager, event_name, EVENT_START, &place);
}
