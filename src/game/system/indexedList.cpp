#include "hud/target_computer.h"
#include "models/model.h"

// Takes the first free place of a list and returns its number, or NO_INDEX if there is none. It becomes the last one of those in use.
unsigned int RS_placeListTake(PlaceList *list)
{
    int first = list->first_free;
    if (first != NO_INDEX) {
        int place = first;

        list->first_free = list->places[place].next;
        if (list->first_free != NO_INDEX)
            list->places[list->first_free].previous = NO_INDEX;
        else
            list->last_free = NO_INDEX;

        if (list->last_used != NO_INDEX) {
            list->places[place].next = NO_INDEX;
            list->places[place].previous = list->last_used;
            list->places[list->last_used].next = place;
            list->last_used = place;
        } else {
            list->first_used = list->last_used = place; // its previous is NO_INDEX already: it was the first free one
            list->places[place].next = NO_INDEX;
        }
        list->free_count--;
        return place;
    }
    return NO_INDEX;
}

// Gives a place of a list back: it becomes the last one of the free ones.
void RS_placeListGiveBack(PlaceList *list, int place)
{
    if (list->places[place].previous != NO_INDEX)
        list->places[list->places[place].previous].next = list->places[place].next;
    else if (list->first_used == place)
        list->first_used = list->places[place].next;

    if (list->places[place].next != NO_INDEX)
        list->places[list->places[place].next].previous = list->places[place].previous;
    else if (list->last_used == place)
        list->last_used = list->places[place].previous;

    if (list->last_free != NO_INDEX) {
        list->places[place].previous = list->last_free;
        list->places[place].next = NO_INDEX;
        list->places[list->last_free].next = place;
        list->last_free = place;
    } else {
        list->last_free = list->first_free = place;
        list->places[place].previous = list->places[place].next = NO_INDEX;
    }
    list->free_count++;
}

// Makes a list of free places for a number of things. Returns 0 if count is 0 or there is no memory for it.
PlaceList *RS_placeListCreate(int count)
{
    if (!count)
        return 0;
    PlaceList *list = (PlaceList *)RS_memAlloc(sizeof(PlaceList) + count * sizeof(Place), 0);
    if (list) {
        list->count = count;
        list->first_used = 0; // not NO_INDEX, else RS_placeListClear takes it for one that has only free places
        RS_placeListClear(list);
    }
    return list;
}

// Frees a list of places.
void RS_placeListDestroy(PlaceList *list)
{
    RS_memFree(list);
}

// Makes all places of a list free, unless they are already.
void RS_placeListClear(PlaceList *list)
{
    if (list->first_used == NO_INDEX)
        return;

    list->places = list->storage;
    int i;
    for (i = 0; i < list->count; i++) {
        list->places[i].previous = i - 1;
        list->places[i].next = i + 1;
    }
    list->first_free = 0;
    list->last_free = i - 1;
    list->places[i - 1].next = list->first_used = list->last_used = NO_INDEX;
    list->free_count = list->count;
}

// The first place in use of a list of places, or NO_INDEX.
int RS_placeListFirst(const PlaceList *list)
{
    return list->first_used;
}

// The place in use that comes after another one in a list of places, or NO_INDEX.
int RS_placeListNext(const PlaceList *list, int place)
{
    if (place == NO_INDEX)
        return NO_INDEX;
    return list->places[place].next;
}
