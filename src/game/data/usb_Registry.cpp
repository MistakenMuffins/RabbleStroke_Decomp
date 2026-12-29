#include "cutscene/cutscene.h"
#include "data/registry.h"
#include "graphics/image.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "stdlib.h"

// Destructor of a part of a registry that is not from a file: takes it out of the list of its parent and that of the registry, and deletes
// what is below it and its values. UNUSED: nothing in the game makes one.
RegistryNode::~RegistryNode()
{
    RegistryNode *node;

    if (parent) {
        node = parent->first_child;
        if (node != this) {
            while (node->next_sibling) {
                if (node->next_sibling == this) {
                    node->next_sibling = next_sibling;
                    break;
                }
                node = node->next_sibling;
            }
        } else {
            parent->first_child = next_sibling;
        }
    }

    node = first_child;
    while (node) {
        RegistryNode *next_node = node->next_sibling;
        delete node;
        node = next_node;
    }

    RegistryNode *previous = 0;
    for (node = level_registry->nodes; node; previous = node, node = node->next) {
        if (node == this) {
            if (previous)
                previous->next = next;
            else
                level_registry->nodes = next;
            break;
        }
    }

    RegistryNodeValue *value = values;
    while (value) {
        RegistryNodeValue *next_value = value->next;
        RS_memFree(value);
        value = next_value;
    }
}

// Finds a value in the registry by its name, in the group that the key stands for, or the start of a group by its whole path. The values of
// a group follow it in the file, up to the next group.
void *RS_regFindEntry(RegistryKey *key, const char *name, int type)
{
    char value_name[256];
    char path[256]; // of the group
    int i;
    int value_name_length = 0;

    if (type != REGISTRY_GROUP) {
        // The name can have groups in it, too.
        sprintf(path, "%s/%s", key->path ? key->path : key->name, name);
        i = RS_gsysStrlen(path);
        while (--i >= 0) {
            if (path[i] == '/') {
                path[i] = 0;
                break;
            }
        }
        RS_gsysStrcpy(value_name, &path[i + 1]);
        value_name_length = RS_gsysStrlen(value_name);
    } else {
        RS_gsysStrcpy(path, name);
    }

    int is_in_group = 1; // the values of the key itself come first
    int path_length = RS_gsysStrlen(path);
    RegistryEntry *entry = (RegistryEntry *)&key->bytes[key->group_offset];
    for (i = 0; i < path_length; i++) {
        if (path[i] == '/') {
            is_in_group = 0;
            break;
        }
    }
    do {
        int entry_type = entry->type;
        int name_length = entry->name_length;
        if (entry_type == REGISTRY_GROUP) {
            if (is_in_group)
                return 0;
            if (name_length == path_length)
                is_in_group = RS_stringCompareNoCase(entry->name, path) == 0;
            if (is_in_group && type == REGISTRY_GROUP)
                return entry;
        } else if (entry_type != REGISTRY_KEY && is_in_group && entry_type == type && name_length == value_name_length
            && RS_stringCompareNoCase(entry->name, value_name) == 0) {
            RS_skipName(entry, name_length);
            return entry;
        }
        RS_skipName(entry, name_length);
        RS_skipValue(entry, entry_type);
    } while (entry != key->end);
    return 0;
}

// Constructor of the registry: finds its two files and makes a list of the keys in each of them.
Registry::Registry(const char *new_name)
{
    for (unsigned int i = 0; i < REGISTRY_FILE_COUNT; i++) {
        unsigned int size;
        int type;
        int name_length;
        RegistryEntry *entry = (RegistryEntry *)RS_textureFind(i == 0 ? "globalRegistry" : "registry", &size);
        files[i].entries = entry;
        if (entry) {
            key_counts[i] = 0;
            do {
                type = entry->type;
                if (type == REGISTRY_KEY)
                    key_counts[i]++;
                name_length = entry->name_length;
                RS_skipName(entry, name_length);
                RS_skipValue(entry, type);
            } while (entry != (RegistryEntry *)&files[i].bytes[size]);

            keys[i] = (RegistryKey *)RS_memAlloc(key_counts[i] * sizeof(RegistryKey), 256);
            RegistryKey *key = 0;
            int count = 0;
            entry = files[i].entries;
            do {
                type = entry->type;
                if (type == REGISTRY_KEY) {
                    if (key)
                        key->end = entry;
                    key = &keys[i][count];
                    count++;
                    key->entry = entry;
                    key->name = entry->name;
                }
                name_length = entry->name_length;
                RS_skipName(entry, name_length);
                RS_skipValue(entry, type);
            } while (entry != (RegistryEntry *)&files[i].bytes[size]);
            key->end = entry;
        }
    }
    nodes = 0;
    RS_gsysStrcpy(name, new_name);
}

// Finds a key of the registry by the first part of a path, first in the file for the whole game, then in that of the level. If the path
// goes on, the key then stands for that group. Returns 0 if there is no such key or group.
RegistryKey *RS_regFind(Registry *registry, const char *path)
{
    char name[256];
    unsigned int i = 0;
    unsigned int length = RS_gsysStrlen(path);
    int has_group = 0;

    for (; i < length; i++) {
        name[i] = path[i];
        if (path[i] == '/') {
            has_group = 1;
            length = i;
            break;
        }
    }
    name[i] = 0;

    for (unsigned int file = 0; file < REGISTRY_FILE_COUNT; file++) {
        RegistryKey *key = registry->keys[file];
        for (i = 0; i < registry->key_counts[file]; i++, key++) {
            if (key->entry->name_length == length && RS_stringCompareNoCase(key->entry->name, name) == 0) {
                key->group_offset = 0;
                key->path = 0;
                if (!has_group)
                    return key;

                RegistryEntry *group = (RegistryEntry *)RS_regFindEntry(key, path, REGISTRY_GROUP);
                if (!group)
                    return 0;
                key->path = path;
                key->group_offset = (char *)group - key->bytes;
                return key;
            }
        }
    }
    return 0;
}

// Reads a yes or no from the registry. Returns whether it is there; else result stays as it was.
int RS_regGetBool(RegistryKey *key, const char *name, int *result)
{
    u8 *value = (u8 *)RS_regFindEntry(key, name, REGISTRY_BOOL);

    if (value)
        *result = *value ? 1 : 0;
    return value ? 1 : 0;
}

// Reads a number of 8 bits from the registry. Returns whether it is there; else result stays as it was.
int RS_regGetU8(RegistryKey *key, const char *name, u8 *result)
{
    u8 *value = (u8 *)RS_regFindEntry(key, name, REGISTRY_U8);

    if (value)
        *result = *value;
    return value ? 1 : 0;
}

// Reads a number of 16 bits from the registry. Returns whether it is there; else result stays as it was.
int RS_regGetU16(RegistryKey *key, const char *name, u16 *result)
{
    u16 *value = (u16 *)RS_regFindEntry(key, name, REGISTRY_U16);

    if (value)
        *result = *value;
    return value ? 1 : 0;
}

// Reads a number from the registry. Returns whether it is there; else result stays as it was.
int RS_regGetU32(RegistryKey *key, const char *name, unsigned int *result)
{
    unsigned int *value = (unsigned int *)RS_regFindEntry(key, name, REGISTRY_U32);

    if (value)
        *result = *value;
    return value ? 1 : 0;
}

// Reads a number of 8 bits with a sign from the registry. Returns whether it is there; else result stays as it was.
int RS_regGetS8(RegistryKey *key, const char *name, signed char *result)
{
    signed char *value = (signed char *)RS_regFindEntry(key, name, REGISTRY_S8);

    if (value)
        *result = *value;
    return value ? 1 : 0;
}

// Reads a number of 16 bits with a sign from the registry. Returns whether it is there; else result stays as it was.
int RS_regGetS16(RegistryKey *key, const char *name, short *result)
{
    short *value = (short *)RS_regFindEntry(key, name, REGISTRY_S16);

    if (value)
        *result = *value;
    return value ? 1 : 0;
}

// Reads a number with a sign from the registry. Returns whether it is there; else result stays as it was.
int RS_regGetS32(RegistryKey *key, const char *name, int *result)
{
    int *value = (int *)RS_regFindEntry(key, name, REGISTRY_S32);

    if (value)
        *result = *value;
    return value ? 1 : 0;
}

// Reads a number with a fraction from the registry. Returns whether it is there; else result stays as it was.
int RS_regGetFloat(RegistryKey *key, const char *name, float *result)
{
    float *value = (float *)RS_regFindEntry(key, name, REGISTRY_FLOAT);

    if (value)
        *result = *value;
    return value ? 1 : 0;
}

// Reads a color from the registry. Returns whether it is there; else result stays as it was.
int RS_regGetColor(RegistryKey *key, const char *name, Color *result)
{
    Color *value = (Color *)RS_regFindEntry(key, name, REGISTRY_COLOR);

    if (value)
        *result = *value;
    return value ? 1 : 0;
}

// Reads a vector from the registry. Returns whether it is there; else result stays as it was.
int RS_regGetVector(RegistryKey *key, const char *name, Vec3 *result)
{
    Vec3 *value = (Vec3 *)RS_regFindEntry(key, name, REGISTRY_VECTOR);

    if (value)
        *result = *value;
    return value ? 1 : 0;
}

// Destructor of the registry: frees its lists of keys. The files belong to the data manager.
Registry::~Registry()
{
    RegistryNode *node = nodes;
    while (node) {
        RegistryNode *next_node = node->next;
        delete node;
        node = next_node;
    }
    for (unsigned int i = 0; i < REGISTRY_FILE_COUNT; i++)
        RS_memFree(keys[i]);
    level_registry = 0;
}
