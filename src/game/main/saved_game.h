#ifndef SAVED_GAME_H
#define SAVED_GAME_H

// The player's progress and the settings, as the game works with them. RS_savePack makes a SaveFile (profile.h) from them for the memory card.

#include "common.h"
#include "player/stats.h"

// The upgrades that a player can find for his weapons and ships. In VersusSettings the first five are the kinds of rockets and bombs.
enum Upgrade {
    UPGRADE_CONCUSSION_MISSILES = 0,
    UPGRADE_CLUSTER_MISSILES = 1,
    UPGRADE_PROTON_TORPEDOES = 2,
    UPGRADE_BOMBS = 3,
    UPGRADE_MINES = 4, // only in VersusSettings: nobody finds an upgrade for them
    UPGRADE_LASERS = 5,
    UPGRADE_SHIELDS = 6, // more health
    UPGRADE_TARGETING = 7, // the advanced targeting computer: it can lock on to a target
    UPGRADE_COUNT = 8,
    UPGRADE_NONE = 255
};

// The rules of a multiplayer level that are on or off.
enum {
    // Each player's targeting computer (it becomes player_lock_settings): he has one with the first flag, and it is the advanced one, which can lock on to a
    // target, if the second flag is set as well.
    VERSUS_FLAG_TARGETING_1 = 0x2,
    VERSUS_FLAG_TARGETING_2 = 0x4,
    VERSUS_FLAG_ADVANCED_TARGETING_1 = 0x20,
    VERSUS_FLAG_ADVANCED_TARGETING_2 = 0x40,

    VERSUS_FLAG_WINGMEN_KILLS = 0x10, // what the wingmen destroy counts for their player
    VERSUS_FLAG_KEEPS_POINTS = 0x80, // without it a player loses points for what he destroys on his own side. Nothing sets it
    VERSUS_FLAG_WINGMEN = 0x100, // the players have wingmen
    VERSUS_FLAG_POWER_UPS = 0x200 // there are things to pick up
};

// What a multiplayer level is played with. The first fields are the rules that the main menu shows.
struct VersusSettings {
    u16 flags; // VERSUS_FLAG_...
    u16 target_score; // 0: none
    signed char has_droid[2]; // for each player: whether his craft has an R2 unit, which player_has_r2_unit gets
    unsigned char time_limit; // in minutes, 255: none
    unsigned char lives; // 255: any number
    unsigned char player_types[2]; // what each player starts as: a PLAYER::PLAYER_TYPE
    unsigned char first_upgrades[2]; // for each player: not 0: better lasers. If rockets are the first weapon: their kind, an Upgrade, plus 16 * the level
    unsigned char second_kinds[2]; // which rockets or bombs are the second weapon: an Upgrade, UPGRADE_NONE: no second weapon
    unsigned char second_levels[2]; // the level of the upgrade for them
    unsigned char health[2]; // in percent of what his ship usually has, for each player
};

enum {
    LEVEL_INDEX_COUNT = 40,
    LEVEL_INDEX_HANGARS = 39, // the four hangars and the level with the arcade games share this one
    LEVEL_NONE = 74,
    CUTSCENES_PER_PART = 20,
    CUTSCENE_BYTES = LEVEL_INDEX_COUNT * 5 * CUTSCENES_PER_PART / 8, // a level has up to five parts
    SEEN_MOVIE_COUNT = 64,
    MEDAL_REQUIREMENT_COUNT = 32,
    VERSUS_PROFILE_COUNT = 10,
    HIGH_SCORE_COUNT = 10
};

// The levels that a profile keeps something about, by the index that they have there; LEVEL_NONE is behind the last one. See RS_getLevelIndex for the others.
extern "C" const int saved_level_numbers[];

// One of the player's names with all that belongs to it.
struct Profile {
    int number; // SavedGame::next_number when it was made
    char name[6]; // three letters for each of the two players
    unsigned char is_used_coop; // it was made for two players, see FrontendCoreImpl::OrthoStateManager::RS_updateConfirmNames
    unsigned char is_used;
    unsigned char medals[LEVEL_INDEX_COUNT]; // the best one of each level: SAVED_MEDAL_...
    unsigned char ace_medals[LEVEL_INDEX_COUNT]; // whether he has the ace medal of each level, too
    unsigned char open_levels[LEVEL_INDEX_COUNT / 8]; // a bit for each, by its index
    unsigned char visible_levels[LEVEL_INDEX_COUNT / 8]; // the same: he can at least see it
    unsigned short medal_points; // for these he can buy bonus levels; he gets them for medals
    signed char coop_level; // the level that was chosen last with two players
    signed char campaign_level; // the same for one player
    unsigned char upgrades[2][UPGRADE_COUNT]; // a bit for each of its two levels that he has: 0 to 3; the first index is SavedGame::upgrade_set
    u16 flags; // SAVED_FLAG_...
    unsigned char lost_destroyer_guns[3]; // that he has destroyed on the star destroyer, a bit for each, see RS_starDestroyerSaveLosses
    unsigned char cutscenes[CUTSCENE_BYTES]; // that he has seen, a bit for each
    unsigned char unk_273;
    unsigned int movies[SEEN_MOVIE_COUNT]; // that he has seen: the checksums of their names, 0xffffffff: none
    unsigned int prizes; // that he has got, a bit for each PRIZE_...
};

// In Profile::medals. The ace medal is not among them: it is in ace_medals.
enum {
    SAVED_MEDAL_NOT_WON = 0, // he has not won the level yet
    SAVED_MEDAL_NONE = 1, // he has won it, but without a medal
    SAVED_MEDAL_BRONZE = 2,
    SAVED_MEDAL_SILVER = 3,
    SAVED_MEDAL_GOLD = 4
};

// Flags of a profile. The training sets four of them, each when a training area is complete, and the scripts of levels the other three.
enum {
    SAVED_FLAG_TIE_FIGHTER_1 = 1, // these two together give him PRIZE_COOP_TIE_FIGHTER
    SAVED_FLAG_TIE_FIGHTER_2 = 2,
    SAVED_FLAG_TRAINING_1 = 4,
    SAVED_FLAG_TRAINING_2 = 8,
    SAVED_FLAG_TRAINING_3 = 16,
    SAVED_FLAG_TRAINING_4 = 32,
    SAVED_FLAG_TRAINING_ALL = 60, // the four of them
    SAVED_FLAG_TIE_BOMBER = 64 // gives him PRIZE_TIE_BOMBER
};

// The prizes are crafts. Those for the missions of two players and those for one player are apart, and those for the multiplayer levels are for all
// profiles together. Nothing asks for the numbers that are missing.
enum {
    PRIZE_COOP_A_WING = 0,
    PRIZE_COOP_Y_WING = 1,
    PRIZE_COOP_B_WING = 2,
    PRIZE_COOP_FALCON = 4,
    PRIZE_COOP_SLAVE = 5,
    PRIZE_COOP_TIE_VADER = 6,
    PRIZE_COOP_TIE_FIGHTER = 7,
    PRIZE_COOP_NSF = 8,
    PRIZE_COOP_JSF = 9,
    PRIZE_COOP_RUDI = 10,
    PRIZE_A_WING = 11,
    PRIZE_NSF = 12,
    PRIZE_Y_WING = 13,
    PRIZE_B_WING = 14,
    PRIZE_TIE_BOMBER = 15,
    PRIZE_JSF = 16,
    PRIZE_SLAVE = 17,
    PRIZE_TIE_HUNTER = 18,
    PRIZE_FALCON = 19,
    PRIZE_VERSUS_NSF = 21,
    PRIZE_VERSUS_JSF = 22,
    PRIZE_VERSUS_TIE_HUNTER = 23,
    PRIZE_VERSUS_TIE_BOMBER = 24,
    PRIZE_VERSUS_SLAVE = 26,
    PRIZE_VERSUS_FALCON = 27,
    PRIZE_VERSUS_SHUTTLE = 28
};

enum { FOUND_UPGRADE_COUNT = 2 };

enum { PROFILE_COUNT = 10, FIRST_VERSUS_LEVEL = 38, VERSUS_LEVEL_COUNT = 24 };

// The settings that can be changed in the main menu, and the first six of them in the pause screen, too.
enum {
    GAME_SETTING_COCKPIT = 1, // the cockpit is drawn in the view from inside it
    GAME_SETTING_ENEMY_CAMERA = 2, // the player can use the chase camera (can_chase)
    GAME_SETTING_AUTO_ROLL = 4,
    GAME_SETTING_AUTO_LEVEL = 8,
    GAME_SETTING_CROSSHAIR = 16,
    GAME_SETTING_RUMBLE = 32,
    GAME_SETTING_CAPTIONS = 0x380, // three bits: the language of the captions, one of the next seven
    CAPTIONS_OFF = 0,
    CAPTIONS_ENGLISH = 0x80,
    CAPTIONS_FRENCH = 0x100,
    CAPTIONS_GERMAN = 0x180,
    CAPTIONS_ITALIAN = 0x200,
    CAPTIONS_SPANISH = 0x280,
    CAPTIONS_JAPANESE = 0x300,
    GAME_SETTING_SPEECH = 0xc00, // two bits: the language of the speech, one of the next four
    SPEECH_ENGLISH = 0,
    SPEECH_FRENCH = 0x400,
    SPEECH_GERMAN = 0x800,
    SPEECH_JAPANESE = 0xc00
};

enum { VOLUME_MUSIC = 0, VOLUME_EFFECTS = 1, VOLUME_SPEECH = 2 };

// In VersusProfile: the first three kinds are VERSUS_DOGFIGHT to VERSUS_TAG, then each race by itself.
enum { RECORD_ENDOR_RACE = 3, RECORD_DEATH_STAR_RACE, RECORD_TATOOINE_RACE, RECORD_KIND_COUNT };

// The name of somebody who plays against others, with his wins and so on.
struct VersusProfile {
    char name[3];
    unsigned char is_used;
    unsigned short wins[RECORD_KIND_COUNT]; // these four: for each kind of level
    unsigned short losses[RECORD_KIND_COUNT];
    unsigned short draws[RECORD_KIND_COUNT];
    float records[RECORD_KIND_COUNT]; // the most points, or the shortest time in a race; 0: none
};

// These three are copied as a whole into SaveFile.
struct SavedSound {
    int is_stereo; // see RS_saveSetStereo
    union { // up to 127
        struct {
            unsigned char music_volume;
            unsigned char effect_volume;
            unsigned char speech_volume;
        };
        unsigned char volumes[3]; // by VOLUME_...
    };
};

struct SavedNews {
    char player_names[4][3]; // UNUSED: nothing reads them
    int shared_prizes; // the prizes that all profiles have, a bit for each: PRIZE_VERSUS_..., which RS_profileAddPrize sets
};

enum { ARCADE_RECORD_COUNT = 10 };

// Each name has three letters. The scores are as the old games keep them.
struct ArcadeScores {
    u8 names[ARCADE_RECORD_COUNT][3];
    u8 scores[ARCADE_RECORD_COUNT][4];
};

struct ArcadeRecords {
    u8 jedi_memory[256]; // what the third game's machine keeps when it is off
    u8 has_star_wars; // whether there is something for each of the three games
    u8 has_empire;
    u8 has_jedi;
    unsigned char unk_103;
    ArcadeScores star_wars;
    ArcadeScores empire;
};

// A line of the list of the best players.
struct HighScore {
    int profile_number; // Profile::number, -1: a name that the game comes with
    char name[3];
    // The level whose name stands beside the line: the training for the names that the game comes with, LEVEL_NUMBER_L_01_YAVIN for all players
    unsigned char level;
    unsigned char bronze_count; // these three: how many medals he has
    unsigned char silver_count;
    unsigned char gold_count;
    unsigned char last_medal_count; // Profile::ace_medals that are not 0
    unsigned short flags; // Profile::flags; with one of the SAVED_FLAG_TRAINING_... he has a point more

    int RS_getPoints() const // what the list goes by
    {
        int points = bronze_count * 2 + silver_count * 4 + gold_count * 8;
        if (flags & SAVED_FLAG_TRAINING_ALL)
            points++;
        return points;
    }
};

struct SavedGame {
    int is_changed; // it has to be saved
    int unk_4; // UNUSED: only set to 0
    int has_requirements; // ace_requirements are read
    unsigned char profile; // which one is used
    unsigned char saved_profile; // the one that was in use when it was saved
    unsigned char unk_e[0x10 - 0xe];
    Profile profiles[PROFILE_COUNT];
    unsigned char menu_cutscenes[CUTSCENE_BYTES]; // the same as Profile::cutscenes, for the level with the menus
    MedalRequirements ace_requirements[MEDAL_REQUIREMENT_COUNT]; // see RS_saveGetAceIndex
    VersusProfile versus_profiles[VERSUS_PROFILE_COUNT];
    unsigned char versus_profile[2]; // which one each player uses; starts as 0 and 1
    HighScore high_scores[HIGH_SCORE_COUNT];
    int next_number; // for the next profile
    unsigned short settings; // GAME_SETTING_...; game_settings is another name for this place
    unsigned char unk_2ade[0x2ae0 - 0x2ade];
    SavedSound sound;
    unsigned char flags[5]; // a bit for each PROFILE_...: what all profiles share
    unsigned char unk_2aed[3];
    SavedNews news;
    VersusSettings versus_settings[VERSUS_LEVEL_COUNT];
    unsigned char found_upgrades[FOUND_UPGRADE_COUNT * 2]; // in this mission: an upgrade or UPGRADE_NONE, then its level. They are his when he has won it
    int found_flags; // for Profile::flags, set by the script of the mission
    int upgrade_set; // which of the two sets of Profile::upgrades counts: always 0
    ArcadeRecords arcade_records; // see RS_arcadeResetRecords

    const char *RS_getVersusName(int player) { return versus_profiles[versus_profile[player]].name; }
    // These two are for the name with this number.
    const char *RS_versusNameAt(int number) { return versus_profiles[number].name; }
    int RS_versusIsUsed(int number) { return (versus_profiles + number)->is_used ? 1 : 0; }
    int RS_hasVersusName(int player) { return (versus_profiles + versus_profile[player])->is_used ? 1 : 0; }

    // These five are for the names that play against others, see VersusProfile.
    void RS_countWin(int player, int kind);
    void RS_countDraw(int player, int kind);
    void RS_countLoss(int player, int kind);
    void RS_setMostPoints(int player, int kind, float points);
    void RS_setBestTime(int player, int kind, float time);

    // BUG: both compare with the level for two players. So the one for one player is not kept if it has the number of that one.
    void RS_setCoopLevel(int level)
    {
        if (profiles[profile].coop_level != level) {
            profiles[profile].coop_level = level;
            is_changed = 1;
        }
    }
    void RS_setCampaignLevel(int level)
    {
        if (profiles[profile].coop_level != level) {
            profiles[profile].campaign_level = level;
            is_changed = 1;
        }
    }

    // Three of the settings of a player in a level for several of them.
    void RS_setFirstUpgrade(int level, int player, int upgrade)
    {
        versus_settings[level - FIRST_VERSUS_LEVEL].first_upgrades[player] = upgrade;
        is_changed = 1;
    }
    void RS_setSecondKind(int level, int player, int kind)
    {
        versus_settings[level - FIRST_VERSUS_LEVEL].second_kinds[player] = kind;
        is_changed = 1;
    }
    void RS_setSecondLevel(int level, int player, int upgrade_level)
    {
        versus_settings[level - FIRST_VERSUS_LEVEL].second_levels[player] = upgrade_level;
        is_changed = 1;
    }

    int RS_isFlagOn(int bit) { return (flags[bit >> 3] >> (bit & 7)) & 1; } // the same as RS_saveIsFlagOn
    void RS_setFoundFlag(int flag) { found_flags |= flag; }
    int RS_isSettingOn(int setting) { return settings & setting ? 1 : 0; } // GAME_SETTING_...
    int RS_isSettingOff(int setting) { return (settings & setting) != setting; } // likewise
    Profile &RS_getProfile() { return profiles[profile]; } // the one that is used
    const HighScore *RS_getHighScore(int place) const { return &high_scores[place]; }
    void RS_addMedalPoints(int points, int old_points) // the points of the medal that he had before don't count again
    {
        profiles[profile].medal_points = profiles[profile].medal_points + points - old_points;
        is_changed = 1;
    }
    void RS_setVersusWeapons(int level, int player) NAMED(SavedGame__RS_setVersusWeapons); // what a player starts with, from what he flies
    void RS_unlockLevel(int level); // for the profile that is used
    unsigned char RS_getUpgrade(int upgrade); // of the profile that is used
};

extern "C" {

extern SavedGame current_saved_game;
// What the player needs for the ace medal of a level; unk_r4 is not used.
MedalRequirements *RS_saveGetAceRequirements(SavedGame *saved_game, int unk_r4, int level);
void RS_saveSetCutsceneSeen(SavedGame *saved_game, unsigned int cutscene); // of the level that is played

void RS_saveSetProfile(SavedGame *saved_game, int profile); // this one is used from now on
void RS_saveCheckProfileChanged(SavedGame *saved_game); // it has to be saved if another profile is used now
int RS_profileCountAceMedals(SavedGame *saved_game, int profile); // how many of its ace_medals are set, without that of LEVEL_INDEX_HANGARS
void RS_profileCountMedals(SavedGame *saved_game, unsigned char *bronze_count, unsigned char *silver_count, unsigned char *gold_count, int profile); // its medals
void RS_saveResetProfile(SavedGame *saved_game); // the one that is used is empty again
int RS_profileIsDestroyerGunLost(SavedGame *saved_game, int bit); // one of the lost_destroyer_guns of the profile that is used
void RS_profileSetDestroyerGunLost(SavedGame *saved_game, int bit, int is_on); // sets or clears it
int RS_saveWrite(SavedGame *saved_game); // saves it on the memory card
void RS_saveResetGameSettings(SavedGame *saved_game); // for the player who has the menu
int RS_saveIsVideoOptionOn(SavedGame *saved_game); // RS_videoOptionIsOn
void RS_saveSetVideoOption(SavedGame *saved_game, int is_on); // whether the picture is progressive, see RS_videoOptionSet
void RS_saveResetVideoSettings(SavedGame *saved_game);
// The rules of a level for several players.
void RS_saveResetVersusRules(SavedGame *saved_game, int level);
void RS_saveResetAllVersusRules(SavedGame *saved_game);
void RS_saveSetTimeLimit(SavedGame *saved_game, int level, int minutes);
void RS_saveSetTargetScore(SavedGame *saved_game, int level, int score);
void RS_saveSetLives(SavedGame *saved_game, int level, int lives);
void RS_saveSetVersusFlag(SavedGame *saved_game, int level, int flag); // VERSUS_FLAG_...
void RS_saveClearVersusFlag(SavedGame *saved_game, int level, int flag);
// What a player starts with, one part of VersusSettings each. sets_upgrades: his weapons become those that go with what he flies.
void RS_saveSetVersusPlayerType(SavedGame *saved_game, int level, int type, int player, int sets_upgrades);
void RS_saveSetVersusFirstUpgrade(SavedGame *saved_game, int level, int upgrade, int player); // first_upgrades
void RS_saveSetVersusDroid(SavedGame *saved_game, int level, int has_droid, int player); // has_droid
void RS_saveSetVersusSecondKind(SavedGame *saved_game, int level, int kind, int player); // second_kinds
void RS_saveSetVersusSecondLevel(SavedGame *saved_game, int level, int upgrade, int player); // second_levels
void RS_saveSetVersusHealth(SavedGame *saved_game, int level, int percent, int player); // health
void RS_saveResetSoundSettings(SavedGame *saved_game);
bool RS_saveIsMovieSeen(const SavedGame *saved_game, const char *movie); // whether this profile has seen the movie before
void RS_saveSetMovieSeen(SavedGame *saved_game, const char *movie); // remembers that it has seen it
void RS_saveApplyVolumes(SavedGame *saved_game); // plays with the volumes that are saved again
void RS_saveSetCaptions(SavedGame *saved_game, int captions); // CAPTIONS_...
void RS_saveSetSpeech(SavedGame *saved_game, int speech); // SPEECH_...
void RS_saveApplyLanguages(SavedGame *saved_game); // the game uses the languages that are chosen from now on
int RS_saveHasCardProblem(SavedGame *saved_game); // whether something is wrong with the memory card: always 0, no
void RS_saveCreateProfile(SavedGame *saved_game, const char *names); // a new game for these names, in the profile that is used
void RS_saveSetVolume(SavedGame *saved_game, int kind, unsigned char volume); // sets one of the volumes: VOLUME_...
void RS_saveSetGameSetting(SavedGame *saved_game, int is_on, int setting); // turns one of the settings on or off
void RS_saveSetStereo(SavedGame *saved_game, int is_stereo);
int RS_profileIsLevelLocked(SavedGame *saved_game, int profile, int level); // whether it is still locked
int RS_profileHasPrize(SavedGame *saved_game, int profile, int prize); // whether the player has it: PRIZE_...
int RS_profileCanSeeLevel(SavedGame *saved_game, int profile, int level); // whether it is open, or can at least be seen
int RS_levelIsForSale(int level); // whether it is a bonus level that has to be bought
int RS_levelGetPrice(int level); // how many medal points it costs
void RS_profileUnlockLevel(SavedGame *saved_game, int profile, int level); // a level is not locked any more
int RS_profileHasAceMedal(SavedGame *saved_game, int profile, int level); // whether he has its ace medal
void RS_saveSetAceRequirements(SavedGame *saved_game, int unk_r4, int level, const MedalRequirements *requirements); // sets them; unk_r4 is not used
void RS_saveSetVersusName(SavedGame *saved_game, int number, const char *name); // these two: one of the names for playing against others is used, or empty again
void RS_saveResetVersusProfile(SavedGame *saved_game, int number);
void RS_saveSetMedal(SavedGame *saved_game, int level, int medal); // the profile that is used gets a medal: SAVED_MEDAL_...
int RS_saveAddHighScore(SavedGame *saved_game); // see OrthoStateManager::high_score_place
// The flags that all profiles share. Passcodes set most of them, and what the player does some of the first ones (RS_saveCheckRewards). Nothing sets 14, 15, 16
// and 34 to 37, and nothing asks for 21, which has a passcode.
enum {
    // The special features that are not locked any more, and whether two of them are turned on:
    PROFILE_CREDITS = 0,
    PROFILE_MAKING_OF = 1,
    PROFILE_COMMENTARY = 3,
    PROFILE_COMMENTARY_TRAINING_2 = 4, // the training level has its second commentary
    PROFILE_COMMENTARY_ON = 5,
    PROFILE_ART_GALLERY = 6,
    PROFILE_MUSIC_MENU = 7,
    PROFILE_ACE_MODE = 8,
    PROFILE_ACE_MODE_ON = 9,
    PROFILE_BLACK_AND_WHITE = 10, // the picture has no colors
    PROFILE_ARCADE_1 = 11, // the three arcade games
    PROFILE_ARCADE_2 = 12,
    PROFILE_ARCADE_3 = 13,

    PROFILE_ALL_LEVELS = 14, // none is locked
    PROFILE_ALL_UPGRADES = 15,
    PROFILE_ALL_PRIZES = 16,
    PROFILE_KEEPS_LIVES = 17, // nobody loses any lives in a mission
    PROFILE_SOLO_MISSIONS = 18, // the missions for one player are open
    PROFILE_SOLO_ALL = 19, // and these with their bonus levels
    PROFILE_COOP_MISSIONS = 20, // the missions for two players are open

    // A craft can be used, wherever it is a prize:
    PROFILE_CRAFT_NSF = 22,
    PROFILE_CRAFT_JSF = 23,
    PROFILE_CRAFT_FALCON = 24,
    PROFILE_CRAFT_SLAVE = 25,
    PROFILE_CRAFT_TIE_FIGHTER = 26,
    PROFILE_CRAFT_TIE_VADER = 27,
    PROFILE_CRAFT_TIE_HUNTER = 28,
    PROFILE_CRAFT_TIE_BOMBER = 29,
    PROFILE_CRAFT_RUDI = 30,

    // A bonus level is open:
    PROFILE_LEVEL_FALCON_GUNNER = 31,
    PROFILE_LEVEL_ASTEROIDS = 32,
    PROFILE_LEVEL_COOP_ENDURANCE = 33,
    PROFILE_LEVEL_HOTH = 34,
    PROFILE_LEVEL_BESPIN = 35,
    PROFILE_LEVEL_EXECUTOR = 36,
    PROFILE_LEVEL_ENDURANCE = 37,

    PROFILE_VERSUS_SPECIAL = 38, // the levels of the kind VERSUS_SPECIAL are open
    PROFILE_FLAG_COUNT = 39
};
void RS_saveSetFlag(SavedGame *saved_game, int bit, int is_on); // sets or clears one of them
int RS_saveIsFlagOn(SavedGame *saved_game, int bit); // whether one of them is set
const VersusSettings *RS_saveGetVersusRules(SavedGame *saved_game, int level); // -1: the level that is played now. Returns 0 if it is not for several players
void RS_profileAddUpgrade(SavedGame *saved_game, int profile, int upgrade, unsigned char level); // adds a level (1, 2 or both) to an upgrade
void RS_profileSetFlags(SavedGame *saved_game, int profile, unsigned short flags); // sets some of Profile::flags
int RS_saveKeepFoundUpgrades(SavedGame *saved_game); // what was found in the mission belongs to the player now; returns whether he didn't have it yet
int RS_profileGetMedal(SavedGame *saved_game, int profile, int level); // the best medal of the level: SAVED_MEDAL_...
void RS_saveAddFoundUpgrade(SavedGame *saved_game, int upgrade, int level); // the player has found an upgrade
void RS_saveResetFound(SavedGame *saved_game); // he has found nothing yet
int RS_saveGetFoundUpgradeLevel(SavedGame *saved_game, unsigned char upgrade); // the level of an upgrade that he has found in this mission, or 0
int RS_profileGetUpgrade(SavedGame *saved_game, int profile, int upgrade); // its level, 0 to 3
void RS_savePack(SavedGame *saved_game); // puts everything into the form that it has on the memory card
void RS_saveReadDone(void *data, void *user); // when it has been read; user is the SavedGame
// Looks for everything that a player gets for what he has done. level: the one that he has played, or LEVEL_NONE. medal: above 0 if he has won it.
void RS_saveCheckRewards(SavedGame *saved_game, int level, int medal);
enum { NO_ACE_INDEX = 33 }; // from RS_saveGetAceIndex
int RS_saveGetAceIndex(SavedGame *saved_game, int level, int is_strict); // the index of a level in ace_requirements. If it has none: NO_ACE_INDEX if is_strict, else 0
void RS_profileShowLevel(SavedGame *saved_game, int profile, int level); // he can see it from now on
void RS_profileSetAceMedal(SavedGame *saved_game, int profile, int level); // he has got the ace medal of a level
int RS_profileBitNeedsSave(SavedGame *saved_game, int bit); // whether the game has to be saved when one of these flags changes
bool RS_saveIsCutsceneSeen(SavedGame *saved_game, unsigned int cutscene); // of the level that is played
void RS_saveLoadAceRequirements(SavedGame *saved_game); // reads ace_requirements from the registry

}

inline void SavedGame::RS_unlockLevel(int level)
{
    RS_profileUnlockLevel(this, profile, level);
}

inline unsigned char SavedGame::RS_getUpgrade(int upgrade)
{
    return RS_profileGetUpgrade(this, profile, upgrade);
}

#endif
