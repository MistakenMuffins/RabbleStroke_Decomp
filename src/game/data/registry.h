#ifndef REGISTRY_H
#define REGISTRY_H

// The registry: settings by name, from two files. "globalRegistry" is for the whole game, "registry" belongs to a level. A path such as
// "Weapon_Settings/Laser" names a group of settings; its first part is a key.

#include "globals.h"
#include "math/vector.h"

enum { REGISTRY_FILE_COUNT = 2 };

// What an entry of a file is. Whole numbers have the size and the sign that their getters show.
enum RegistryType {
    REGISTRY_BOOL = 0,
    REGISTRY_U8 = 1,
    REGISTRY_U16 = 2,
    REGISTRY_U32 = 3,
    REGISTRY_S8 = 4,
    REGISTRY_S16 = 5,
    REGISTRY_S32 = 6,
    REGISTRY_FLOAT = 7,
    REGISTRY_COLOR = 8,
    REGISTRY_VECTOR = 9,
    REGISTRY_KEY = 254, // the next key starts here
    REGISTRY_GROUP = 255 // the values of a group start here; the name is its whole path
};

// An entry as it is in the file, where they stand one after the other: this, then its value at the next multiple of four.
struct RegistryEntry {
    union {
        struct {
            u8 type; // a RegistryType
            u8 name_length;
            char name[1]; // the real length is name_length, and a 0
        };
        u8 bytes[1];
    };
};

// Goes from an entry to its value. Keys and groups have an unused one.
inline void RS_skipName(RegistryEntry *&entry, int name_length)
{
    entry = (RegistryEntry *)&entry->bytes[name_length + 3];
    entry = (RegistryEntry *)(((u32)entry + 3) & ~3);
}

// Goes from a value to the next entry.
inline void RS_skipValue(RegistryEntry *&entry, int type)
{
    if (type == REGISTRY_VECTOR)
        entry = (RegistryEntry *)&entry->bytes[sizeof(Vec3)];
    else
        entry = (RegistryEntry *)&entry->bytes[sizeof(int)];
}

struct RegistryKey {
    union {
        RegistryEntry *entry; // its first one
        char *bytes;
    };
    RegistryEntry *end;
    const char *name;
    int group_offset; // where the group is that RS_regFind has found, in bytes from entry
    const char *path; // of that group, or 0
};

// These two are only used by their destructors, nothing in the game makes them.
struct RegistryNodeValue {
    unsigned char unk_0[0xc];
    RegistryNodeValue *next;
};

struct RegistryNode {
    unsigned char unk_0[0x8];
    RegistryNodeValue *values;
    RegistryNode *next; // in the list of the registry
    RegistryNode *parent;
    RegistryNode *first_child;
    RegistryNode *next_sibling;

    ~RegistryNode();
};

struct Registry {
    union {
        RegistryEntry *entries;
        char *bytes;
    } files[REGISTRY_FILE_COUNT];
    unsigned int key_counts[REGISTRY_FILE_COUNT];
    RegistryKey *keys[REGISTRY_FILE_COUNT];
    char name[64];
    RegistryNode *nodes; // always empty

    Registry(const char *name) NAMED(Registry__ctor);
    ~Registry();
};

extern "C" {

// The value of an entry in the group of a key, or 0. With REGISTRY_GROUP: the entry of a group, by its whole path.
void *RS_regFindEntry(RegistryKey *key, const char *name, int type);

// These return whether the setting is there; else result stays as it was.
int RS_regGetU8(RegistryKey *key, const char *name, u8 *result);
int RS_regGetU16(RegistryKey *key, const char *name, u16 *result);
int RS_regGetS8(RegistryKey *key, const char *name, signed char *result);
int RS_regGetS16(RegistryKey *key, const char *name, short *result);
int RS_regGetS32(RegistryKey *key, const char *name, int *result);
int RS_regGetColor(RegistryKey *key, const char *name, Color *result);
int RS_regGetVector(RegistryKey *key, const char *name, Vec3 *result);

}

#endif
