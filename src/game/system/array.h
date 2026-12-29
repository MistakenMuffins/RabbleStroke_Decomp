#ifndef ARRAY_H
#define ARRAY_H

#include "common.h"

struct Item4 {
    int a;
};

// Growable array. Its code is in array_code.h.
template <class ITEM>
struct Array {
    ITEM *items;
    unsigned int count;
    unsigned int capacity; // how many items there is room for
    int grow_by; // for how many more items RS_add makes room when it is full

    Array(int capacity);
    ~Array(); // frees the items
    unsigned int RS_getCount() const;
    ITEM &operator[](int index);
    const ITEM &operator[](int index) const;
    void RS_clear(); // empties it; keeps the memory
    void RS_resize(unsigned int new_capacity, int keep); // keep: the items stay, as many as fit
    void RS_reserve(unsigned int new_capacity); // makes room and empties it, unless it has just that much room already
    void RS_add(const ITEM &item); // at the end
    void RS_removeAt(unsigned int index); // the later ones move up

    // The version of [] for an array that is const.
    const ITEM &RS_get(int index) const { return (*this)[index]; }
};

typedef Array<Item4> Array4; // for items of 4 bytes

extern "C" void RS_arrayResize(Array4 *array, unsigned int new_capacity, int keep); // Array::RS_resize for them

#endif
