#ifndef PROFILE_H
#define PROFILE_H

// What only the functions of SavedGame need.

#include "../zlib/zlib.h"
#include "audio/audio.h"
#include "cutscene/cutscene.h"
#include "levels/level.h"
#include "objects/object_table.h"
#include "main/saved_game.h"
#include "levels/level_numbers.h"
#include "shading/texts.h"

extern "C" void RS_saveInit(SavedGame *saved_game); // its first values, when the game starts
extern "C" unsigned int OSGetSoundMode(); // 1: stereo
extern "C" void RS_arcadeResetRecords(ArcadeRecords *records); // the records of the arcade games get their first values
extern "C" void RS_saveResetLevels(SavedGame *saved_game); // the profile that is used has no levels and medals any more
extern "C" void RS_saveResetSettings(SavedGame *saved_game); // the first values of all settings
extern "C" void RS_saveSetPlayerName(SavedGame *saved_game, int index, const char *name);
extern "C" void OSSetSoundMode(unsigned int mode);

enum { SAVE_FILE_VERSION = 36 };

// What is on the memory card, in SaveData::data: SavedGame without what only counts while the game runs.
struct SaveFile {
    unsigned short unk_0; // UNUSED: always 324, nothing reads it
    unsigned short version; // SAVE_FILE_VERSION, and the region of the game in the upper four bits
    Profile profiles[PROFILE_COUNT];
    VersusProfile versus_profiles[VERSUS_PROFILE_COUNT];
    HighScore high_scores[HIGH_SCORE_COUNT];
    unsigned short settings;
    SavedSound sound;
    unsigned char menu_cutscenes[CUTSCENE_BYTES];
    int next_number;
    unsigned char profile;
    unsigned char versus_profile[2];
    unsigned char flags[5];
    SavedNews news;
    VersusSettings versus_settings[VERSUS_LEVEL_COUNT];
    MedalRequirements ace_requirements[MEDAL_REQUIREMENT_COUNT];
    ArcadeRecords arcade_records;
    int has_requirements;
};

// A level and the one that comes after it.
struct LevelLink {
    unsigned char level;
    unsigned char next;
};

extern "C" const LevelLink level_links[]; // LEVEL_NONE as the next one is behind the last one; as the level, it also stands between groups of missions
extern "C" const LevelLink shown_bonus_levels[]; // the bonus levels that a level shows; LEVEL_NONE is behind the last one, as in the next ones
extern "C" const unsigned char coop_missions[]; // the missions for two players
extern "C" const unsigned char coop_bonus_missions[4]; // their bonus levels
extern "C" const unsigned char solo_missions[]; // the missions for one player
extern "C" const unsigned char solo_bonus_missions[6]; // their bonus levels
extern "C" void RS_profileAddPrize(SavedGame *saved_game, int profile, int prize); // he gets a prize

// The index of a level in the lists of a profile, or -1. The hangars and the arcade games count as one.
inline int RS_getLevelIndex(int level)
{
    if ((level >= LEVEL_NUMBER_HANGAR_CALAMARI && level <= LEVEL_NUMBER_HANGAR_YAVIN) || level == LEVEL_NUMBER_ARCADE)
        return LEVEL_INDEX_HANGARS;
    int i = 0;
    while (saved_level_numbers[i] != LEVEL_NONE && saved_level_numbers[i] != level)
        i++;
    if (saved_level_numbers[i] == LEVEL_NONE)
        return -1;
    return i;
}

// Whether a player can choose a level, or can at least see it: the same as RS_profileCanSeeLevel.
inline int RS_isLevelVisible(SavedGame *saved_game, int profile, int level)
{
    if (!RS_profileIsLevelLocked(saved_game, profile, level))
        return 1;
    int index = RS_getLevelIndex(level);
    return (saved_game->profiles[profile].visible_levels[index >> 3] >> (index & 7)) & 1;
}

#endif
