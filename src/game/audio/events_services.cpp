#include "audio/audio.h"
#include "audio/events.h"
#include "cutscene/cutscene.h"
#include "effects/effect.h"
#include "levels/level.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/object.h"
#include "stdlib.h"

// Adds a name with its number to a table. Returns the number, or NAME_TABLE_NONE if the table is full or has the name already, with the same capital letters.
int RS_nameTableAdd(NameTable *table, const char *name, int value)
{
    int place = RS_placeListTake(table->places);

    if (place != NAME_TABLE_NONE) {
        table->items[place].value = value;
        table->items[place].name = name;

        u32 count = 0; // of the letters

        // The same hash value as from NameTable::RS_hash.
        int hash = (unsigned char)name[0] >> 8;

        if (name[0]) {
            do {
                char letter = name[count] >= 'A' && name[count] <= 'Z' ? name[count] + ('a' - 'A') : name[count];

                hash = (hash << 8) + letter;
                hash %= table->size;
                count++;
            } while (name[count]);
        }

        u32 slot = hash;

        for (u32 i = 1; i < table->size; i++) {
            if (table->first[slot] == NAME_TABLE_NONE) {
                table->items[place].next = NAME_TABLE_NONE;
                table->items[place].prev = NAME_TABLE_NONE;
                table->first[slot] = place;
                return value;
            }

            u16 item = table->first[slot];

            do {
                if (!fn_8003D4C8(table->items[item].name, name)) {
                    RS_placeListGiveBack(table->places, place);
                    return NAME_TABLE_NONE;
                }
                item = table->items[item].next;
            } while (item != NAME_TABLE_NONE);
            slot = RS_nameTableProbe(hash, i) % table->size;
        }

        // No free place was found: it becomes the first one at the place of its hash value.
        table->items[place].next = table->first[hash];
        table->items[table->first[hash]].prev = place;
        table->items[place].prev = NAME_TABLE_NONE;
        table->first[hash] = place;
        return value;
    }
    return NAME_TABLE_NONE;
}

// Takes a name out of a table and returns its number, or NAME_TABLE_NONE if it isn't in the table.
u16 RS_nameTableRemove(NameTable *table, const char *name)
{
    u32 hash = table->RS_hash(name);
    u32 slot = hash;

    for (u32 i = 1; i < table->size; i++) {
        u16 item = table->first[slot];

        if (item != NAME_TABLE_NONE) {
            do {
                if (!fn_8003D4C8(table->items[item].name, name)) {
                    if (table->items[item].prev == NAME_TABLE_NONE)
                        table->first[slot] = table->items[item].next;
                    else
                        table->items[table->items[item].prev].next = table->items[item].next;
                    if (table->items[item].next != NAME_TABLE_NONE)
                        table->items[table->items[item].next].prev = table->items[item].prev;

                    u16 value = table->items[item].value;

                    RS_placeListGiveBack(table->places, item);
                    return value;
                }
                item = table->items[item].next;
            } while (item != NAME_TABLE_NONE);
        }
        slot = RS_nameTableProbe(hash, i) % NAME_TABLE_SIZE;
    }
    return NAME_TABLE_NONE;
}

// Finds the number of a name; large and small letters count as the same. Returns NAME_TABLE_NONE if it isn't in the table.
u16 RS_nameTableFind(const NameTable *table, const char *name)
{
    u32 hash = table->RS_hash(name);
    u32 slot = hash;

    for (u32 i = 1; i < table->size; i++) {
        if (table->first[slot] != NAME_TABLE_NONE) {
            u16 item = table->first[slot];

            do {
                if (!RS_stringCompareNoCase(table->items[item].name, name))
                    return table->items[item].value;
                item = table->items[item].next;
            } while (item != NAME_TABLE_NONE);
        }
        slot = RS_nameTableProbe(hash, i) % NAME_TABLE_SIZE;
    }
    return NAME_TABLE_NONE;
}

// Adds an event that goes on, after the first one with the same name. Its callback is called at once and may refuse it. Returns 0 if it isn't added.
RunningEvent *RS_eventManagerAdd(AUD::EVENTmanager *manager, const char *event_name, EventCallback callback, int is_on, void *user, int object)
{
    int place = RS_placeListTake(manager->places);

    if (place != NAME_TABLE_NONE) {
        manager->events[place].name = event_name;
        manager->events[place].callback = callback;
        manager->events[place].user = user;
        manager->events[place].object = object;
        manager->events[place].is_on = is_on;
        if (manager->events[place].callback(manager->events[place].user, EVENT_CALLBACK_CHANGED, manager->events[place].is_on)) {
            u16 first = RS_nameTableFind(&manager->names, event_name);

            if (first == NAME_TABLE_NONE) {
                RS_nameTableAdd(&manager->names, event_name, place);
                manager->events[place].prev = NAME_TABLE_NONE;
                manager->events[place].next = NAME_TABLE_NONE;
            } else {
                manager->events[place].prev = first;
                if ((manager->events[place].next = manager->events[first].next) != NAME_TABLE_NONE)
                    manager->events[manager->events[first].next].prev = place;
                manager->events[first].next = place;
            }
            return &manager->events[place];
        }
        RS_placeListGiveBack(manager->places, place);
    }
    return 0;
}

// Removes an event that goes on. If it was the first one with its name, the next one takes its place in the table of names.
void RS_eventManagerRemove(AUD::EVENTmanager *manager, RunningEvent *event)
{
    if (!event)
        return;

    if (event->next == NAME_TABLE_NONE && event->prev == NAME_TABLE_NONE) {
        RS_nameTableRemove(&manager->names, event->name);
        RS_placeListGiveBack(manager->places, manager->RS_getPlace(event));
    } else if (event->prev == NAME_TABLE_NONE) {
        u16 place = RS_nameTableRemove(&manager->names, event->name);

        manager->events[event->next].prev = NAME_TABLE_NONE;
        RS_nameTableAdd(&manager->names, event->name, event->next);
        RS_placeListGiveBack(manager->places, place);
    } else {
        if ((manager->events[event->prev].next = event->next) != NAME_TABLE_NONE)
            manager->events[event->next].prev = event->prev;
        RS_placeListGiveBack(manager->places, manager->RS_getPlace(event));
    }
}

// Tells the handlers about an event. With EVENT_TURN_ON and EVENT_TURN_OFF it also turns those on or off that go on already and have this name: if there is an
// object, only its own and those without one.
void RS_eventManagerTrigger(AUD::EVENTmanager *manager, const char *event_name, int action, const EffectPlace *place)
{
    int is_known = 0; // UNUSED: never read

    for (u32 i = 0; i < EVENT_MAX_HANDLERS; i++) {
        if (manager->RS_getHandler(i))
            is_known = (is_known != 0) | (manager->handlers[i](event_name, action, place) != 0);
    }

    switch (action) {
    case EVENT_TURN_ON:
        manager->RS_setOn(event_name, place->owner, 1);
        break;
    case EVENT_TURN_OFF:
        manager->RS_setOn(event_name, place->owner, 0);
        break;
    }
}

// Where an effect starts: at an object. One that has not been updated yet gives no place.
EffectPlace::EffectPlace(const R3Object *object)
{
    owner = object->handle;
    message = 0;
    debris_hit = 0;
    transform = object->flags & OBJECT_NEW ? 0 : &object->transform;
}

// Fills in where an effect starts, with the hit that it is for: at an object, if there is one. One that has not been updated yet gives no place.
EffectPlace *RS_fxSourceInit(EffectPlace *place, const R3Object *object, const Message *message)
{
    place->owner = object ? object->handle : NO_HANDLE;
    place->message = message;
    place->debris_hit = 0;
    place->transform = object && !(object->flags & OBJECT_NEW) ? &object->transform : 0;
    return place;
}

extern "C" {

// Makes the manager of events.
void RS_eventManagerCreate()
{
    event_manager = RS_eventManagerInit(new AUD::EVENTmanager);
}

}

// Sets the names by which the sounds and effects of the level that is played are found: "lvl_" and its folder.
void RS_eventsSetLevel()
{
    if (current_level) {
        char set_name[256];

        RS_gsysStrcpy(set_name, "lvl_");
        RS_gsysStrcat(set_name, current_level->folder);
        RS_eventsSetLevelName(set_name);
    } else {
        RS_eventsSetLevelName("");
    }
}

// Ends all events that go on.
void RS_eventsEndAll()
{
    RS_eventManagerEndAll(event_manager);
}

// Keeps the name of a SoundSet, and the same with the number of the part of the level behind it.
void RS_eventsSetLevelName(const char *set_name)
{
    RS_gsysStrcpy(event_level_name, set_name);
    if (current_level)
        sprintf(event_mission_name, "%s:%02ld", event_level_name, RS_levelGetPart(current_level));
    else
        RS_gsysStrcpy(event_mission_name, event_level_name);
}

// Returns the name of the level's SoundSet, or "" if it has none.
const char *RS_eventsGetLevelName()
{
    return event_level_name;
}

// Returns the name of the level and its mission.
const char *RS_eventsGetMissionName()
{
    return event_mission_name;
}
