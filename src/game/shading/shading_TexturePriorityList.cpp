#include "data/texture_streamer.h"
#include "levels/level.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "shading/material_textures.h"
#include "shading/texture_bank.h"
#include "shading/texture_priority.h"

// Sorts the textures by how much they are needed. Of two that are needed as much, the one that is used more often now comes first. Those that were not used in this
// frame are not needed at all. order_count gets how many are needed enough.
void RS_texturePrioritiesSort(TexturePriorities *priorities)
{
    unsigned int i;
    unsigned int k;

    for (i = 0; i < TEXTURE_PRIORITY_COUNT; i++) {
        priorities->order[i] = i;
        if (priorities->uses[i] == 0)
            priorities->priorities[i] = 0.0f;
    }
    for (i = 0; i < TEXTURE_PRIORITY_COUNT; i++) {
        for (k = i + 1; k < TEXTURE_PRIORITY_COUNT; k++) {
            unsigned char a = priorities->order[i];
            unsigned char b = priorities->order[k];
            if (priorities->priorities[a] < priorities->priorities[b]) {
                priorities->order[i] = b;
                priorities->order[k] = a;
            } else if (priorities->priorities[a] == priorities->priorities[b] && priorities->uses[a] < priorities->uses[b]) {
                priorities->order[i] = b;
                priorities->order[k] = a;
            }
        }
    }
    for (i = 0; i < TEXTURE_PRIORITY_COUNT && priorities->priorities[priorities->order[i]] >= priorities->least_needed_priority; i++)
        ;
    priorities->order_count = i;
}

// Constructor of the list of how much each texture is needed: all count the same, and none is needed.
TexturePriorities::TexturePriorities(float new_boost_factor, float new_large_factor, float new_least_needed_priority)
{
    RS_memClear(this, sizeof(TexturePriorities));
    for (unsigned int i = 0; i < TEXTURE_PRIORITY_COUNT; i++)
        weights[i] = 1.0f;
    boost_factor = new_boost_factor;
    large_factor = new_large_factor;
    least_needed_priority = new_least_needed_priority;
}

// At the start of a level: no texture is needed yet, and all count the same.
void RS_texturePrioritiesReset(TexturePriorities *priorities)
{
    for (int i = 0; i < TEXTURE_PRIORITY_COUNT; i++) {
        priorities->weights[i] = 1.0f;
        priorities->priorities[i] = 0.0f;
        priorities->uses[i] = 0;
    }
}

// Before a frame is drawn: all textures are needed a little less than before, and nothing uses them yet.
void RS_texturePrioritiesStartFrame(TexturePriorities *priorities)
{
    for (int i = 0; i < TEXTURE_PRIORITY_COUNT; i++) {
        if (priorities->priorities[i] != 0.0f) {
            priorities->priorities[i] -= 0.05f;
            if (priorities->priorities[i] < 0.0f)
                priorities->priorities[i] = 0.0f;
        }
        priorities->uses[i] = 0;
    }
}

// After a frame is drawn: sorts the textures by how much they are needed.
void RS_texturePrioritiesEndFrame(TexturePriorities *priorities)
{
    RS_texturePrioritiesSort(priorities);
}

// Raises a priority, unless it is higher already. index counts from 0.
inline void RS_raisePriority(TexturePriorities *textures, unsigned char index, float priority)
{
    if (priority > 0.0f) {
        unsigned char number = index + 1;

        priority = RS_min(priority, 9.999f);
        priority *= textures->weights[index];
        if (RS_texMgrHasPriorityBoost(texture_manager, number))
            priority *= textures->boost_factor;
        if (RS_texMgrGetLongestSide(texture_manager, number) > LARGE_TEXTURE_SIDE)
            priority *= textures->large_factor;
        priority = RS_min(priority, 9.999f);
        if (priority > textures->priorities[index])
            textures->priorities[index] = priority;
    }
}

// Raises the priority of a texture that is about to be drawn, unless it is higher already.
void RS_texturePrioritiesRaise(TexturePriorities *textures, const TextureObject *texture, float priority)
{
    int number = GXGetTexObjUserData(texture) >> TEXTURE_NUMBER_SHIFT & TEXTURE_NUMBER_MASK;

    if (number)
        RS_raisePriority(textures, number - 1, priority);
}

extern "C" {

// Raises the priorities of all textures of a model that is about to be drawn, unless they are higher already.
void RS_modelRaiseTexturePriorities(TexturePriorities *textures, const MaterialList *materials, float priority)
{
    unsigned int count;
    const unsigned char *numbers = RS_texMgrGetTextureSet(texture_manager, materials, &count);

    for (unsigned int i = 0; i < count; i++)
        RS_raisePriority(textures, numbers[i] - 1, priority);
}

}

// Counts that a texture is used in this frame. number counts from 1.
void RS_texturePrioritiesCountUse(TexturePriorities *priorities, int number)
{
    unsigned char index = number - 1;
    priorities->uses[index]++;
}

// A texture is gone: nobody needs it any more, and the list of what is needed most is made again. index counts from 0.
void RS_texturePrioritiesRemoveTexture(TexturePriorities *priorities, int index)
{
    priorities->priorities[index] = 0.0f;
    priorities->uses[index] = 0;
    RS_texturePrioritiesSort(priorities);
}

// Sets how much every texture counts that the materials of a model use, if it has any.
void RS_texturePrioritiesSetModelWeight(TexturePriorities *priorities, const MaterialList *materials, float weight)
{
    if (materials->flags & MATERIALS_TEXTURE_COUNT) {
        unsigned int count;
        const unsigned char *numbers = RS_texMgrGetTextureSet(texture_manager, materials, &count);
        for (unsigned int i = 0; i < count; i++) {
            unsigned char index = numbers[i] - 1;
            priorities->weights[index] = weight;
        }
    }
}
