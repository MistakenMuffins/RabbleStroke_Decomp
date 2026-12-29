#ifndef MODEL_FILE_H
#define MODEL_FILE_H

// The files of models have offsets where the game needs addresses. These turn one into the other; all of them leave 0 as it is.

#include "models/model.h"

template <class T>
inline T *RS_offsetToAddress(T *offset, const void *file)
{
    int address = (int)offset + (int)file;
    return (T *)address;
}

template <class T>
inline T *RS_addressToOffset(T *address, const void *file)
{
    int offset = (int)address - (int)file;
    return (T *)offset;
}

// In a file a pointer is an offset from its start: makes an address of it. 0 stays 0.
#define RS_FIX_OFFSET(pointer, file) \
    if (pointer) \
        pointer = RS_offsetToAddress(pointer, file)
#define RS_FIX_ADDRESS(pointer, file) \
    if (pointer) \
        pointer = RS_addressToOffset(pointer, file)

// Vertices can be in the file of another model: then the highest bit of the offset is set.
inline void RS_vertexOffsetToAddress(void *&pointer, const void *file, const void *other_file)
{
    int offset = (int)pointer & 0x7fffffff;
    if (offset) {
        if ((int)pointer < 0)
            pointer = RS_offsetToAddress((void *)offset, other_file);
        else
            pointer = RS_offsetToAddress(pointer, file);
    } else {
        pointer = 0;
    }
}

#endif
