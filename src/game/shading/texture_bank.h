#ifndef TEXTURE_BANK_H
#define TEXTURE_BANK_H

// The files with the pictures of the models' materials ("_tpd"), each with a list ("_tpi") of what is in it, and what the texture manager
// (TextureManager in texture_priority.h) keeps about those pictures whose larger sizes stay on the disc.

#include "common.h"
#include "shading/texture_priority.h"
#include "shading/usage_list.h"

enum {
    TEXTURE_PLACE_MASK = 0xffffff, // in units of TEXTURE_PLACE_UNIT bytes
    TEXTURE_PLACE_UNIT = 32,
    TEXTURE_PLACE_SHIFTS = 24 // from this bit on: how many times the sides are doubled or halved (RS_textureBanksFindPixels)
};

// One picture in a file.
struct TextureBankEntry {
    TextureChecksum checksum;
    unsigned int place; // TEXTURE_PLACE_...
    unsigned char level_count; // how many of its largest sizes are only on the disc
    unsigned char number; // that of the texture manager, or 0; set when the file is loaded
    unsigned char unk_1a[2];
};

// The list of a file. The pool has one, too, with the places of the largest sizes in its own file.
struct TextureBankFile {
    int unk_0;
    unsigned int count;
    TextureBankEntry entries[1]; // count of them
};

// A file that is loaded.
struct TextureBank {
    unsigned char *pixels;
    TextureBankFile *file;
    char name[64];
    int is_used;
};

enum { TEXTURE_BANK_COUNT = 32 };

// What the texture manager knows about one picture.
struct TextureRecord {
    const TextureBankEntry *entry;
    unsigned char *pixels; // of the sizes that are always in memory
    unsigned char *all_pixels; // with the larger sizes, or 0
    unsigned short first_node; // of the textures that use it, or TEXTURE_NODE_NONE
    unsigned short width; // of the largest size, also if that is not in memory
    unsigned short height;
    unsigned char mipmap_count; // without the sizes that are only on the disc
    unsigned char has_priority_boost; // its priority is multiplied by TexturePriorities::boost_factor
    unsigned int pool_offset; // where the pool's file has the larger sizes
    float blend_range; // how many sizes the texture still starts below the largest one that it has
    float blend; // 0 to 1: how far it has come to that largest one, so that it gets sharp smoothly
};

enum { TEXTURE_NODE_NONE = 0xffff };

struct TextureNode {
    unsigned short next; // of the same picture, or that is not used; TEXTURE_NODE_NONE: it is the last one
    TextureObject *texture;
};

// The numbers of the textures that one model uses, see RS_texMgrGetTextureSet.
struct TextureNumberList {
    unsigned char count;
    unsigned char numbers[31]; // nothing checks whether there are more
    const MaterialList *materials; // of the model
};

enum { TEXTURE_NUMBER_LIST_COUNT = 128 };

struct TextureNumberLists {
    unsigned short count; // TEXTURE_NUMBER_LIST_COUNT
    UsageList *order; // the one that was not needed for the longest time makes room for the next
    TextureNumberList *items;
};

extern "C" {

extern TextureBank texture_banks[TEXTURE_BANK_COUNT];

void RS_textureBanksInit(); // no file is loaded yet
// Makes the pictures of a file known. Returns what RS_textureBankRemove gets, or 0 if the file is empty or there is no room.
unsigned int RS_textureBankAdd(const char *name, TextureBankFile *file, unsigned char *pixels);
void RS_textureBankRemove(unsigned int number); // the file is about to be freed

// Makes a picture with sizes on the disc known, and returns its number.
int RS_texMgrAddRecord(TextureManager *manager, const TextureBankFile *file, const TextureBankEntry *entry, unsigned char *pixels);
void RS_texMgrRemoveRecord(TextureManager *manager, unsigned char number); // the opposite
unsigned int RS_texMgrFindPoolOffset(TextureManager *manager, const TextureBankEntry *entry, const TextureBankFile *file); // finds its place in the pool's file
// Gives a texture other pixels, and keeps everything else as it is. mipmap_count: how many sizes there are. min_lod: the largest one that the graphics chip may take.
void RS_textureReplacePixels(TextureObject *texture, void *pixels, unsigned short width, unsigned short height, unsigned char mipmap_count, float min_lod);
void RS_texturePrioritiesRemoveTexture(TexturePriorities *priorities, int index); // a texture is gone; index: from 0
void RS_texturePrioritiesCountUse(TexturePriorities *priorities, int number); // a texture is used in this frame

}

#endif
