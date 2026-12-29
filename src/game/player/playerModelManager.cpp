#include "audio/audio.h"
#include "audio/level_audio.h"
#include "globals.h"
#include "hud/hud.h"
#include "levels/hangar.h"
#include "main/license_screen.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/player_models.h"
#include "stdlib.h"

// Adds a type to a list that has each one only once.
#define RS_ADD_TYPE(types, count, type) \
    { \
        unsigned int place; \
\
        for (place = 0; place < (count); place++) { \
            if ((types)[place] == (type)) \
                break; \
        } \
        if (place >= (count)) \
            (types)[(count)++] = (type); \
    }

// The start of a level: gets the memory for the models of the players and begins to load them. It has to be large enough for every craft that a player
// can choose in the hangars that lead to the level, or can change to in it.
void RS_playerModelsInit(void)
{
    unsigned char types[PLAYER::PLAYER_TYPE_COUNT];
    char group[PLAYER_FILE_NAME_LENGTH];
    int level;
    int type;
    int i; // at first a player
    unsigned int size;
    unsigned int player_count = 0;
    int hangars = 0;
    int is_other = 0; // the level has no hangar, or a player is something that no hangar has
    unsigned int type_count = 0;

    for (i = 0; i < sizeof(player_model_types) / sizeof(player_model_types[0]); i++) {
        player_model_types[i] = PLAYER::PLAYER_TYPE_COUNT;
        player_base_buffers[i] = player_anim_buffers[i] = 0;
        player_base_buffer_sizes[i] = player_anim_buffer_sizes[i] = 0;
    }
    RS_memClear(player_model_use_counts, sizeof(player_model_use_counts));
    RS_memSet(player_model_buffers, PLAYER_MODELS_NO_BUFFER, sizeof(player_model_buffers));
    level = RS_levelHistoryGet(0, 0);
    switch (level) { // the four hangars themselves
    case 11:
    case 12:
    case 13:
    case 14:
        break;
    default:
        RS_buildHangar(level, &level, 1); // gives the hangar of the level
        switch (level) {
        case 11:
            hangars |= IN_HANGAR_11;
            break;
        case 14:
            hangars |= IN_HANGAR_14;
            break;
        case 12:
            hangars |= IN_HANGAR_12;
            break;
        case 13:
            hangars |= IN_HANGAR_13;
            break;
        default:
            is_other = 1;
            break;
        }
        break;
    }
    for (i = 0; i < sizeof(player_model_types) / sizeof(player_model_types[0]); i++) {
        type = RS_playerGetCraftType(i);
        if (type != PLAYER::PLAYER_TYPE_COUNT) {
            if (!(player_models[RS_findPlayerModels(type)].hangars & IN_ANY_HANGAR))
                is_other = 1;
            RS_ADD_TYPE(types, type_count, type);
            player_count++;
        }
    }
    if (!is_other) {
        for (i = 0; player_models[i].type != PLAYER::PLAYER_TYPE_COUNT; i++) {
            if (player_models[i].hangars & hangars) {
                type = player_models[i].type;
                RS_ADD_TYPE(types, type_count, type);
            }
        }
    }
    RS_levelHistoryGet(&i, 0);

    const int *others = RS_levelGetCraftTypes(current_level, i);

    if (others) {
        for (i = 0; others[i] != PLAYER::PLAYER_TYPE_COUNT; i++) {
            type = others[i];
            RS_ADD_TYPE(types, type_count, type);
        }
    }

    unsigned int base_size = 0;
    unsigned int anim_size = 0;

    for (i = 0; i < type_count; i++) {
        const char *name = player_models[RS_findPlayerModels(types[i])].name;

        sprintf(group, "pl_%s_base", name);
        RS_packageGetSizes(group, 0, &size);
        if (base_size < size)
            base_size = size;
        sprintf(group, "pl_%s_anim", name);
        if (RS_packageGetSizes(group, 0, &size) && anim_size < size)
            anim_size = size;
    }
    // 128 bytes to spare.
    base_size += 128;
    anim_size = anim_size ? anim_size + 128 : 0;
    for (i = 0; i < player_count; i++) {
        player_base_buffer_sizes[i] = base_size;
        player_base_buffers[i] = RS_memAlloc(base_size, 6);
        player_anim_buffer_sizes[i] = anim_size;
        if (anim_size)
            player_anim_buffers[i] = RS_memAlloc(anim_size, 0);
        else
            player_anim_buffers[i] = 0;
    }
    for (; i < sizeof(player_model_types) / sizeof(player_model_types[0]); i++) {
        player_base_buffers[i] = player_anim_buffers[i] = 0;
        player_base_buffer_sizes[i] = player_anim_buffer_sizes[i] = 0;
    }
    for (i = 0; i < sizeof(player_model_types) / sizeof(player_model_types[0]); i++) {
        type = RS_playerGetCraftType(i);
        if (type != PLAYER::PLAYER_TYPE_COUNT)
            RS_playerModelsLoad(i, type, 1);
    }
}

// A player gets this craft or character: its models are loaded into the memory that is free, if nobody has them yet.
void RS_playerModelsLoad(int player, int type, int is_preloading)
{
    char path[PLAYER_FILE_NAME_LENGTH];
    char group[PLAYER_FILE_NAME_LENGTH];
    unsigned int size;

    player_model_types[player] = type;
    int index = RS_findPlayerModels(type);

    if (!player_model_use_counts[type]) {
        unsigned int buffer;

        for (buffer = 0; buffer < 2; buffer++) {
            unsigned int user;

            for (user = 0; user < PLAYER::PLAYER_TYPE_COUNT; user++) {
                if (player_model_buffers[user] == buffer)
                    break;
            }
            if (user >= PLAYER::PLAYER_TYPE_COUNT)
                break;
        }
        player_model_buffers[type] = buffer;

        const char *name = player_models[index].name;

        sprintf(path, "plCraft/%s_base", name);
        sprintf(group, "pl_%s_base", name);
        RS_packageGetSizes(group, 0, &size);
        RS_streamOpen(player_base_buffers[buffer], path, group, 2, 0, 0);
        sprintf(path, "plCraft/%s_anim", name);
        sprintf(group, "pl_%s_anim", name);
        if (RS_packageGetSizes(group, 0, &size))
            RS_streamOpen(player_anim_buffers[buffer], path, group, 2, 0, 0);
        if (!is_preloading) {
            RS_loadingWait(0, 0, 1);
            sprintf(group, "pl_%s_base", name);
            RS_packageRegister(group);
        }
    } else if (!is_preloading && player_model_use_counts[type] == PLAYER_MODELS_LOADING) {
        sprintf(group, "pl_%s_base", player_models[index].name);
        RS_packageRegister(group);
        player_model_use_counts[type] = 0;
    }

    unsigned char *use_counts = player_model_use_counts;
    if (is_preloading)
        use_counts[type] = PLAYER_MODELS_LOADING;
    else
        use_counts[type]++;
}

// A player does not use his models any more. If nobody else does either, they are freed.
void RS_playerModelsFree(int player)
{
    char group[PLAYER_FILE_NAME_LENGTH];

    if (player_model_types[player] != PLAYER::PLAYER_TYPE_COUNT) {
        if (player_model_use_counts[player_model_types[player]] == 1) {
            RS_frameQueueWaitForLastPicture();
            int index = RS_findPlayerModels(player_model_types[player]);
            const char *name = player_models[index].name;
            sprintf(group, "pl_%s_base", name);
            RS_packageFree(group);
            sprintf(group, "pl_%s_anim", name);
            if (RS_packageGetSizes(group, 0, 0))
                RS_packageFree(group);
            player_model_buffers[player_model_types[player]] = PLAYER_MODELS_NO_BUFFER;
        }
        player_model_use_counts[player_model_types[player]]--;
        player_model_types[player] = PLAYER::PLAYER_TYPE_COUNT;
    }
}

PlayerTables::PlayerTables(int)
{
}

// Frees the memory that the models of the players were loaded into.
PlayerTables::~PlayerTables()
{
    for (unsigned int i = 0; i < 2; i++) {
        if (player_base_buffers[i])
            RS_memFree(player_base_buffers[i]);
        if (player_anim_buffers[i])
            RS_memFree(player_anim_buffers[i]);
        player_model_types[i] = PLAYER::PLAYER_TYPE_COUNT;
        player_base_buffers[i] = player_anim_buffers[i] = 0;
        player_base_buffer_sizes[i] = player_anim_buffer_sizes[i] = 0;
    }
}

// Gives the name of the model that a craft or character has from outside.
const char *RS_playerModelsGetName(int type)
{
    return player_models[RS_playerModelsFind(type)].model;
}

// Gives the name of the cockpit of a craft, or 0.
const char *RS_playerModelsGetCockpitName(int type)
{
    return player_models[RS_playerModelsFind(type)].cockpit;
}

// Finds the models of a craft or character. An unknown type gives the end of the table.
int RS_playerModelsFind(int type)
{
    return RS_findPlayerModels(type);
}

// Loads the models of what the players start as. PLAYER_TYPE_COUNT: there is no such player.
void RS_playerModelsLoadBoth(int first_type, int second_type)
{
    if (first_type != PLAYER::PLAYER_TYPE_COUNT)
        RS_playerModelsLoad(0, first_type, 0);
    if (second_type != PLAYER::PLAYER_TYPE_COUNT)
        RS_playerModelsLoad(1, second_type, 0);
}

// Makes the model of what a player is, as others see it.
unsigned int PlayerTables::RS_makeModel(int player, int track_count, ModelNameEntry *names)
{
    int index = RS_findPlayerModels(player_model_types[player]);
    unsigned int instance = RS_modelInstanceCreate(player_models[index].model, track_count, 0, names);

    if (current_game->flags & PLAYERS_GROW_FAR_AWAY)
        RS_modelInstanceSetCounterScale(instance, current_game->player_counter_scale);
    return instance;
}

// Makes the model of who sits on the bike of a player, or 0.
unsigned int PlayerTables::RS_makePilot(int player, int track_count, ModelNameEntry *names)
{
    int index = RS_findPlayerModels(player_model_types[player]);
    const char *name = player_models[index].pilot;
    unsigned int instance;

    if (name)
        instance = RS_modelInstanceCreate(name, track_count, 0, names);
    else
        instance = 0;
    return instance;
}

// Makes the small wire model of what a player is, for the display of his health.
int PlayerTables::RS_makeWireModel(int player)
{
    char name[PLAYER_FILE_NAME_LENGTH];
    int index = RS_findPlayerModels(player_model_types[player]);

    sprintf(name, "wireOverlay%s", player_models[index].name);
    unsigned int instance = RS_modelInstanceCreate(name, 0, 0, 0);
    RS_modelInstanceUseDisplayList(instance);
    return instance;
}
