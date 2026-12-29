#ifndef ARRAY_CODE_H
#define ARRAY_CODE_H

// The code of Array, the growable array.

#include "system/array.h"

extern "C" {

void *__builtin_vec_new(unsigned int size); // operator new[]
void __builtin_vec_delete(void *block); // operator delete[]

}

template <class ITEM>
Array<ITEM>::Array(int capacity)
{
    count = 0;
    this->capacity = capacity;
    grow_by = 16;
    if (capacity)
        items = new ITEM[capacity];
    else
        items = 0;
}

template <class ITEM>
Array<ITEM>::~Array()
{
    if (items) {
        delete[] items;
        items = 0;
    }
    capacity = count = 0;
}

template <class ITEM>
unsigned int Array<ITEM>::RS_getCount() const
{
    return count;
}

template <class ITEM>
ITEM &Array<ITEM>::operator[](int index)
{
    return items[index];
}

template <class ITEM>
const ITEM &Array<ITEM>::operator[](int index) const
{
    return items[index];
}

// Empties the array. It keeps its memory.
template <class ITEM>
void Array<ITEM>::RS_clear()
{
    count = 0;
}

// Gives the array room for another number of items. If keep is set, the old items are copied over (as many as fit); otherwise the array ends up empty.
// Nothing at all happens if it has that much room already.
template <class ITEM>
void Array<ITEM>::RS_resize(unsigned int new_capacity, int keep)
{
    if (new_capacity == capacity)
        return;

    if (new_capacity == 0) {
        if (items) {
            delete[] items;
            items = 0;
        }
        count = 0;
        capacity = 0;
    } else if (items == 0) {
        items = new ITEM[new_capacity];
        capacity = new_capacity;
        count = 0;
    } else {
        unsigned int new_count = 0;
        ITEM *new_items = new ITEM[new_capacity];

        if (keep) {
            new_count = new_capacity;
            if (count < new_capacity)
                new_count = count;
            for (unsigned int i = 0; i < new_count; i++)
                new_items[i] = items[i];
            if (items)
                delete[] items;
        } else {
            if (items)
                delete[] items;
        }
        items = new_items;
        count = new_count;
        capacity = new_capacity;
    }
}

// Makes room for so many items. The items that the array had are gone, unless it had just that much room already: then they stay.
template <class ITEM>
void Array<ITEM>::RS_reserve(unsigned int new_capacity)
{
    RS_resize(new_capacity, 0);
}

// Adds an item at the end.
template <class ITEM>
void Array<ITEM>::RS_add(const ITEM &item)
{
    if (count == capacity)
        RS_resize(count + grow_by, 1);
    items[count] = item;
    count++;
}

// Takes an item out. The later ones move up.
template <class ITEM>
void Array<ITEM>::RS_removeAt(unsigned int index)
{
    for (; index < count - 1; index++)
        items[index] = items[index + 1];
    count--;
}

#endif
