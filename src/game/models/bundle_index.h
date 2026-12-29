#ifndef BUNDLE_INDEX_H
#define BUNDLE_INDEX_H

// For RS_modelBundleChangeByteIndices and RS_modelBundleChangeShortIndices, which change the indices in the drawing commands of a bundle's parts.

#include "models/mesh_draw.h"
#include "objects/object_table.h"
#include "vegetation/vegetation.h"

// One of a list of items whose size is only known when it runs, as each level's bundle has its own formats.
inline const unsigned char *RS_getItem(const void *items, unsigned int index, unsigned char size)
{
    const unsigned char *bytes = (const unsigned char *)items;

    return &bytes[index * size];
}

// Where the bundle has an item of the batch: returns its new index, or 0xffff if there is none.
inline unsigned short RS_findItem(const void *items, unsigned short count, const void *batch_items, unsigned int batch_index, unsigned char size)
{
    const unsigned char *item = RS_getItem(batch_items, batch_index, size);

    for (unsigned short i = 0; i < count; i++) {
        if (!RS_memCompare(RS_getItem(items, i, size), item, size))
            return i;
    }
    return 0xffff;
}

#endif
