#include "globals.h"
#include "main/memory_card.h"
#include "main/message_box.h"
#include "main/profile.h"
#include "main/saved_game.h"
#include "levels/level_numbers.h"
#include "main/game_state.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"

// The names that the list of the best players starts with.
static const HighScore first_scores[HIGH_SCORE_COUNT] = {
    { -1, { 'J', 'U', 'E' }, LEVEL_NUMBER_TRAINING, 4, 0, 0, 0, 0 },
    { -1, { 'H', 'O', 'L' }, LEVEL_NUMBER_TRAINING, 3, 0, 0, 0, 0 },
    { -1, { 'T', 'O', 'M' }, LEVEL_NUMBER_TRAINING, 2, 0, 0, 0, 0 },
    { -1, { 'S', 'I', 'R' }, LEVEL_NUMBER_TRAINING, 1, 0, 0, 0, 0 },
    { -1, { 'F', 'L', 'O' }, LEVEL_NUMBER_TRAINING, 0, 0, 0, 0, 0 },
    { -1, { 'M', 'I', 'K' }, LEVEL_NUMBER_TRAINING, 0, 0, 0, 0, 0 },
    { -1, { 'S', 'I', 'G' }, LEVEL_NUMBER_TRAINING, 0, 0, 0, 0, 0 },
    { -1, { 'T', 'T', 'F' }, LEVEL_NUMBER_TRAINING, 0, 0, 0, 0, 0 },
    { -1, { 'P', 'C', 'T' }, LEVEL_NUMBER_TRAINING, 0, 0, 0, 0, 0 },
    { -1, { 'T', 'H', 'G' }, LEVEL_NUMBER_TRAINING, 0, 0, 0, 0, 0 }
};

// Gives everything that is saved its first values.
void RS_saveInit(SavedGame *saved_game)
{
    int i;

    RS_saveResetSettings(saved_game);
    saved_game->unk_4 = 0;
    saved_game->is_changed = 0;
    saved_game->has_requirements = 0;
    for (i = 0; i < PROFILE_COUNT; i++) {
        RS_saveSetProfile(saved_game, i);
        RS_saveResetProfile(saved_game);
    }
    for (i = 0; i < VERSUS_PROFILE_COUNT; i++)
        RS_saveResetVersusProfile(saved_game, i);
    RS_memClear(saved_game->menu_cutscenes, sizeof(saved_game->menu_cutscenes));
    // BUG: all four go into the first place, where only the last one stays; the other three are never set.
    RS_saveSetPlayerName(saved_game, 0, "pl1");
    RS_saveSetPlayerName(saved_game, 0, "pl2");
    RS_saveSetPlayerName(saved_game, 0, "pl3");
    RS_saveSetPlayerName(saved_game, 0, "pl4");
    saved_game->news.shared_prizes = 0;
    RS_memCopy(saved_game->high_scores, first_scores, sizeof(first_scores));
    saved_game->next_number = 0;
    RS_memClear(saved_game->flags, sizeof(saved_game->flags));
    saved_game->is_changed = 0;
    saved_game->upgrade_set = 0;
    saved_game->saved_profile = 255;
    RS_arcadeResetRecords(&saved_game->arcade_records);
    RS_saveSetProfile(saved_game, 0);
    unsigned char *versus_profile = saved_game->versus_profile;
    versus_profile[0] = 0;
    versus_profile[1] = 1;
    RS_savePack(saved_game);
}

// Puts everything that is saved into the form that it has on the memory card, and hands it over.
void RS_savePack(SavedGame *saved_game)
{
    SaveFile file;

    file.unk_0 = 324;
    file.version = (RS_gamehubGetRegion() << 12) | SAVE_FILE_VERSION;
    RS_memCopy(file.profiles, saved_game->profiles, sizeof(file.profiles));
    RS_memCopy(file.versus_profiles, saved_game->versus_profiles, sizeof(file.versus_profiles));
    RS_memCopy(file.high_scores, saved_game->high_scores, sizeof(file.high_scores));
    RS_memCopy(file.menu_cutscenes, saved_game->menu_cutscenes, sizeof(file.menu_cutscenes));
    file.next_number = saved_game->next_number;
    file.settings = saved_game->settings;
    file.sound = saved_game->sound;
    file.profile = saved_game->profile;
    file.versus_profile[0] = saved_game->versus_profile[0];
    file.versus_profile[1] = saved_game->versus_profile[1];
    int i;
    unsigned char *to = file.flags;
    unsigned char *from = saved_game->flags;
    for (i = 0; i < sizeof(file.flags); i++)
        *to++ = *from++;
    file.news = saved_game->news;
    RS_memCopy(file.versus_settings, saved_game->versus_settings, sizeof(file.versus_settings));
    file.arcade_records = saved_game->arcade_records;
    RS_memCopy(file.ace_requirements, saved_game->ace_requirements, sizeof(file.ace_requirements));
    file.has_requirements = saved_game->has_requirements;
    RS_memCardSetData(&file, sizeof(file), file.version);
}

// Takes over what was read from the memory card. Stereo is what the console is set to now, not what was saved.
void RS_saveReadDone(void *data, void *user)
{
    const SaveFile *file = (const SaveFile *)data;
    SavedGame *saved_game = (SavedGame *)user;

    RS_memCopy(saved_game->profiles, file->profiles, sizeof(file->profiles));
    RS_memCopy(saved_game->versus_profiles, file->versus_profiles, sizeof(file->versus_profiles));
    RS_memCopy(saved_game->high_scores, file->high_scores, sizeof(file->high_scores));
    RS_memCopy(saved_game->menu_cutscenes, file->menu_cutscenes, sizeof(file->menu_cutscenes));
    saved_game->next_number = file->next_number;
    saved_game->settings = file->settings;
    saved_game->sound = file->sound;
    saved_game->profile = file->profile;
    saved_game->versus_profile[0] = file->versus_profile[0];
    saved_game->versus_profile[1] = file->versus_profile[1];
    saved_game->saved_profile = saved_game->profile;
    for (unsigned int i = 0; i < PROFILE_FLAG_COUNT; i++) {
        if ((file->flags[i >> 3] >> (i & 7)) & 1 && RS_profileBitNeedsSave(saved_game, i))
            RS_saveSetFlag(saved_game, i, 1);
        else
            RS_saveSetFlag(saved_game, i, 0);
    }
    saved_game->news = file->news;
    RS_memCopy(saved_game->versus_settings, file->versus_settings, sizeof(file->versus_settings));
    saved_game->arcade_records = file->arcade_records;
    RS_memCopy(saved_game->ace_requirements, file->ace_requirements, sizeof(file->ace_requirements));
    RS_saveApplyVolumes(saved_game);
    RS_saveSetStereo(saved_game, OSGetSoundMode() ? 1 : 0);
    RS_saveApplyLanguages(saved_game);
    saved_game->has_requirements = file->has_requirements;
}

// Gives all settings their first values: the languages by those of the console and the game, all switches on, the volumes, and the
// rules of the levels for several players.
void RS_saveResetSettings(SavedGame *saved_game)
{
    saved_game->settings = 0;
    switch (RS_gamehubGetLanguage(SETTING_SPEECH)) {
    case LANGUAGE_US_ENGLISH:
    case LANGUAGE_ENGLISH:
        break;
    case LANGUAGE_FRENCH:
        saved_game->settings |= SPEECH_FRENCH;
        break;
    case LANGUAGE_GERMAN:
        saved_game->settings |= SPEECH_GERMAN;
        break;
    case LANGUAGE_JAPANESE:
        saved_game->settings |= SPEECH_JAPANESE;
        break;
    }
    switch (RS_gamehubGetRegion()) {
    case REGION_EUROPE:
    case REGION_GERMANY:
    case REGION_FRANCE:
        // there is no speech in the player's language, so he gets captions
        if (RS_gamehubGetLanguage(SETTING_LANGUAGE) != RS_gamehubGetLanguage(SETTING_SPEECH)) {
            RS_gamehubSetLanguage(RS_gamehubGetLanguage(SETTING_LANGUAGE), SETTING_CAPTIONS);
            switch (RS_gamehubGetLanguage(SETTING_LANGUAGE)) {
            case LANGUAGE_US_ENGLISH:
            case LANGUAGE_ENGLISH:
                saved_game->settings |= CAPTIONS_ENGLISH;
                break;
            case LANGUAGE_FRENCH:
                saved_game->settings |= CAPTIONS_FRENCH;
                break;
            case LANGUAGE_GERMAN:
                saved_game->settings |= CAPTIONS_GERMAN;
                break;
            case LANGUAGE_ITALIAN:
                saved_game->settings |= CAPTIONS_ITALIAN;
                break;
            case LANGUAGE_SPANISH:
                saved_game->settings |= CAPTIONS_SPANISH;
                break;
            case LANGUAGE_JAPANESE:
                saved_game->settings |= CAPTIONS_JAPANESE;
                break;
            }
        }
        break;
    }
    RS_saveResetGameSettings(saved_game);
    RS_saveResetSoundSettings(saved_game);
    RS_saveResetAllVersusRules(saved_game);
}

// Takes all levels and medals from the profile that is used; the training and the first mission
// for one and for two players are open again, and he can see three more.
void RS_saveResetLevels(SavedGame *saved_game)
{
    for (int i = 0; i < LEVEL_INDEX_COUNT; i++) {
        saved_game->profiles[saved_game->profile].medals[i] = 0;
        saved_game->profiles[saved_game->profile].ace_medals[i] = 0;
    }
    RS_memClear(saved_game->profiles[saved_game->profile].open_levels, sizeof(saved_game->profiles[saved_game->profile].open_levels));
    RS_memClear(saved_game->profiles[saved_game->profile].visible_levels, sizeof(saved_game->profiles[saved_game->profile].visible_levels));
    RS_profileUnlockLevel(saved_game, saved_game->profile, LEVEL_NUMBER_TRAINING);
    RS_profileUnlockLevel(saved_game, saved_game->profile, LEVEL_NUMBER_L_01_YAVIN);
    RS_profileUnlockLevel(saved_game, saved_game->profile, LEVEL_NUMBER_COOP_01_DS1);
    RS_profileShowLevel(saved_game, saved_game->profile, LEVEL_NUMBER_L_02_DANTOOINE);
    RS_profileShowLevel(saved_game, saved_game->profile, LEVEL_NUMBER_W_01_BAKURA);
    RS_profileShowLevel(saved_game, saved_game->profile, LEVEL_NUMBER_COOP_02_ISON);
}

// Gives the profile that is used its first values: it has no name, no levels and nothing else.
void RS_saveResetProfile(SavedGame *saved_game)
{
    saved_game->profiles[saved_game->profile].name[0] = '-';
    saved_game->profiles[saved_game->profile].name[1] = '-';
    saved_game->profiles[saved_game->profile].name[2] = '-';
    saved_game->profiles[saved_game->profile].name[3] = '-';
    saved_game->profiles[saved_game->profile].name[4] = '-';
    saved_game->profiles[saved_game->profile].name[5] = '-';
    saved_game->profiles[saved_game->profile].is_used_coop = 0;
    saved_game->profiles[saved_game->profile].is_used = 0;
    saved_game->profiles[saved_game->profile].prizes = 0;
    RS_saveResetLevels(saved_game);
    saved_game->profiles[saved_game->profile].medal_points = 0;
    saved_game->profiles[saved_game->profile].coop_level = saved_game->profiles[saved_game->profile].campaign_level = -1;
    for (unsigned char i = 0; i < UPGRADE_COUNT; i++)
        saved_game->profiles[saved_game->profile].upgrades[0][i] = saved_game->profiles[saved_game->profile].upgrades[1][i] = 0;
    saved_game->profiles[saved_game->profile].flags = 0;
    RS_memClear(saved_game->profiles[saved_game->profile].cutscenes, sizeof(saved_game->profiles[saved_game->profile].cutscenes));
    for (int movie = 0; movie < SEEN_MOVIE_COUNT; movie++)
        saved_game->profiles[saved_game->profile].movies[movie] = 0xffffffff;
    RS_memClear(saved_game->profiles[saved_game->profile].lost_destroyer_guns, sizeof(saved_game->profiles[saved_game->profile].lost_destroyer_guns));
    saved_game->is_changed = 1;
}

// The best medal of a level, with the ace medal, which is kept on its own.
inline int RS_getBestMedal(SavedGame *saved_game, int level)
{
    int medal = RS_profileGetMedal(saved_game, saved_game->profile, level);
    if (RS_profileHasAceMedal(saved_game, saved_game->profile, level))
        medal = 6; // better than all others
    return medal;
}

// Looks for everything that a player gets for what he has done: the levels that open, the prizes and the flags that all profiles share.
// level: the one that he has got a medal in, or LEVEL_NONE if only the flags of the profile have changed.
// BUG: LEVEL_NONE also stands in the list of the levels, in front of LEVEL_NUMBER_E_01_LUKE, so any new flag opens that level. LEVEL_NONE itself is opened
// then, too: it has the index -1, and a bit in front of open_levels is set.
void RS_saveCheckRewards(SavedGame *saved_game, int level, int medal)
{
    if (level == LEVEL_NUMBER_TRAINING && medal > 0) {
        switch (time_of_day) {
        case TIME_MORNING:
            RS_profileSetFlags(saved_game, saved_game->profile, SAVED_FLAG_TRAINING_4);
            break;
        case TIME_DAY:
            RS_profileSetFlags(saved_game, saved_game->profile, SAVED_FLAG_TRAINING_1);
            break;
        case TIME_EVENING:
            RS_profileSetFlags(saved_game, saved_game->profile, SAVED_FLAG_TRAINING_2);
            break;
        case TIME_NIGHT:
            RS_profileSetFlags(saved_game, saved_game->profile, SAVED_FLAG_TRAINING_3);
            break;
        }
    }

    int i;
    int j; // the place that a search in the list has reached
    for (i = 0; level_links[i].next != LEVEL_NONE; i++) {
        if (level_links[i].level == level) {
            RS_profileUnlockLevel(saved_game, saved_game->profile, level_links[i].next);
            // All levels before this one are open, too: follow the links back to the first one.
            // BUG: this search and the one below begin at the start of the list and stop at the first LEVEL_NONE, which stands behind the
            // missions for two players and the link from the training. The later missions for one player are never found: the ones before them don't
            // open here, and the one after the next can't be seen yet.
            int k = i;
            for (;;) {
                RS_profileUnlockLevel(saved_game, saved_game->profile, level_links[k].level);
                j = 0;
                while (level_links[j].next != level_links[k].level && level_links[j].level != LEVEL_NONE)
                    j++;
                if (level_links[j].level == LEVEL_NONE)
                    break;
                k = j;
            }
            // The level after the next one can be seen already.
            j = 0;
            while (level_links[j].level != level_links[i].next && level_links[j].level != LEVEL_NONE)
                j++;
            if (level_links[j].level != LEVEL_NONE)
                RS_profileShowLevel(saved_game, saved_game->profile, level_links[j].next);
        }
    }
    for (j = 0; shown_bonus_levels[j].level != LEVEL_NONE; j++) {
        if (shown_bonus_levels[j].level == level)
            RS_profileShowLevel(saved_game, saved_game->profile, shown_bonus_levels[j].next);
    }

    // UNUSED: best is worked out here and below, but never read. worst is the least that he has in all missions, bonus the same for their bonus levels.
    // Both start at gold, so they are never more than that.
    int best = 0;
    int worst = 4;
    for (i = 0; coop_missions[i] != LEVEL_NONE; i++) {
        int medal = RS_getBestMedal(saved_game, coop_missions[i]);
        worst = medal > worst ? worst : medal;
        best = medal < best ? best : medal;
    }
    int bonus = 4;
    for (i = 0; coop_bonus_missions[i] != LEVEL_NONE; i++) {
        int medal = RS_getBestMedal(saved_game, coop_bonus_missions[i]);
        bonus = medal > bonus ? bonus : medal;
    }
    if (RS_profileGetMedal(saved_game, saved_game->profile, LEVEL_NUMBER_COOP_02_ISON) > 0)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_COOP_A_WING);
    if (RS_profileGetMedal(saved_game, saved_game->profile, LEVEL_NUMBER_COOP_04_MAW) > 0)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_COOP_Y_WING);
    if (RS_profileGetMedal(saved_game, saved_game->profile, LEVEL_NUMBER_COOP_05_RAZOR) > 0)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_COOP_B_WING);
    if (RS_profileGetMedal(saved_game, saved_game->profile, LEVEL_NUMBER_COOP_10_DS2) > 0)
        RS_profileAddPrize(saved_game, saved_game->profile, 3);
    if (worst > 0)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_COOP_FALCON);
    if (worst > 1)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_COOP_TIE_VADER);
    if (worst > 2)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_COOP_NSF);
    if (worst > 3 && bonus > 3)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_COOP_JSF);
    // BUG: never true, see above, so nobody gets this prize here: it is meant for the ace medals of all levels.
    if (worst > 5 && bonus > 5)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_COOP_SLAVE);
    // The scripts of missions set these two flags of the profile, and 64.
    if ((saved_game->profiles[saved_game->profile].flags & SAVED_FLAG_TIE_FIGHTER_1) && (saved_game->profiles[saved_game->profile].flags & SAVED_FLAG_TIE_FIGHTER_2))
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_COOP_TIE_FIGHTER);

    best = 0;
    worst = 4;
    for (i = 0; solo_missions[i] != LEVEL_NONE; i++) {
        int medal = RS_getBestMedal(saved_game, solo_missions[i]);
        worst = medal > worst ? worst : medal;
        best = medal < best ? best : medal;
    }
    bonus = 4;
    for (i = 0; solo_bonus_missions[i] != LEVEL_NONE; i++) {
        int medal = RS_getBestMedal(saved_game, solo_bonus_missions[i]);
        bonus = medal > bonus ? bonus : medal;
    }
    if ((saved_game->profiles[saved_game->profile].flags & SAVED_FLAG_TRAINING_ALL) == SAVED_FLAG_TRAINING_ALL)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_NSF);
    if (RS_profileGetMedal(saved_game, saved_game->profile, LEVEL_NUMBER_L_01_YAVIN) > 0)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_Y_WING);
    if (RS_profileGetMedal(saved_game, saved_game->profile, LEVEL_NUMBER_W_01_BAKURA) > 0)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_B_WING);
    if (RS_profileGetMedal(saved_game, saved_game->profile, LEVEL_NUMBER_W_03_OMEGA3AND4) > 0)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_A_WING);
    if (worst > 1) {
        if (bonus > 1)
            RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_FALCON);
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_SLAVE);
    }
    if (worst > 2 && bonus > 2)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_JSF);
    if (worst > 3 && bonus > 3)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_TIE_HUNTER);
    if (saved_game->profiles[saved_game->profile].flags & SAVED_FLAG_TIE_BOMBER)
        RS_profileAddPrize(saved_game, saved_game->profile, PRIZE_TIE_BOMBER);

    if (RS_profileGetMedal(saved_game, saved_game->profile, LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE) > 0)
        RS_saveSetFlag(saved_game, PROFILE_ARCADE_1, 1);
    if (worst > 0)
        RS_saveSetFlag(saved_game, PROFILE_ARCADE_2, 1);
    if (RS_profileGetMedal(saved_game, saved_game->profile, LEVEL_NUMBER_E_02_HAN) > 0)
        RS_saveSetFlag(saved_game, PROFILE_MAKING_OF, 1);
    if (worst > 1)
        RS_saveSetFlag(saved_game, PROFILE_COMMENTARY, 1);
    if ((saved_game->profiles[saved_game->profile].flags & SAVED_FLAG_TRAINING_ALL) == SAVED_FLAG_TRAINING_ALL && worst > 3 && bonus > 3)
        RS_saveSetFlag(saved_game, PROFILE_ACE_MODE, 1);
    if (RS_profileGetMedal(saved_game, saved_game->profile, LEVEL_NUMBER_E_02_HAN) > 0)
        RS_saveSetFlag(saved_game, PROFILE_CREDITS, 1);
}

// Tells the game the languages of the captions and of the speech, from the settings. RS_gamehubSetLanguage takes both kinds of English for the same here.
void RS_saveApplyLanguages(SavedGame *saved_game)
{
    int language;
    int captions = saved_game->settings & GAME_SETTING_CAPTIONS;
    if (captions) {
        switch (captions) {
        case CAPTIONS_ENGLISH:
            language = RS_gamehubGetRegion() == REGION_EUROPE ? LANGUAGE_US_ENGLISH : LANGUAGE_ENGLISH;
            break;
        case CAPTIONS_FRENCH:
            language = LANGUAGE_FRENCH;
            break;
        case CAPTIONS_GERMAN:
            language = LANGUAGE_GERMAN;
            break;
        case CAPTIONS_ITALIAN:
            language = LANGUAGE_ITALIAN;
            break;
        case CAPTIONS_SPANISH:
            language = LANGUAGE_SPANISH;
            break;
        case CAPTIONS_JAPANESE:
            language = LANGUAGE_JAPANESE;
            break;
        default:
            language = LANGUAGE_US_ENGLISH;
            break;
        }
        RS_gamehubSetLanguage(language, SETTING_CAPTIONS);
    }
    switch (saved_game->settings & GAME_SETTING_SPEECH) {
    case SPEECH_ENGLISH:
        language = RS_gamehubGetRegion() == REGION_EUROPE ? LANGUAGE_US_ENGLISH : LANGUAGE_ENGLISH;
        break;
    case SPEECH_FRENCH:
        language = LANGUAGE_FRENCH;
        break;
    case SPEECH_GERMAN:
        language = LANGUAGE_GERMAN;
        break;
    case SPEECH_JAPANESE:
        language = LANGUAGE_JAPANESE;
        break;
    default:
        language = LANGUAGE_US_ENGLISH;
        break;
    }
    RS_gamehubSetLanguage(language, SETTING_SPEECH);
}

// Returns the index of a level in SavedGame::ace_requirements. If it has none: NO_ACE_INDEX if is_strict, else 0.
int RS_saveGetAceIndex(SavedGame *saved_game, int level, int is_strict)
{
    switch (level) {
    case LEVEL_NUMBER_E_01_LUKE:
        return 0;
    case LEVEL_NUMBER_E_02_HAN:
        return 1;
    case LEVEL_NUMBER_L_01_YAVIN:
        return 2;
    case LEVEL_NUMBER_L_02_DANTOOINE:
        return 3;
    case LEVEL_NUMBER_L_03_RALLTIIR:
        return 4;
    case LEVEL_NUMBER_L_04_RALLTIIR_PART2:
        return 5;
    case LEVEL_NUMBER_L_06_HOTH:
        return 6;
    case LEVEL_NUMBER_W_01_BAKURA:
        return 7;
    case LEVEL_NUMBER_W_02_EP2:
        return 8;
    case LEVEL_NUMBER_W_03_OMEGA3AND4:
        return 9;
    case LEVEL_NUMBER_W_04_OMEGA4:
        return 10;
    case LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS:
        return 11;
    case LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE:
        return 12;
    case LEVEL_NUMBER_B_02_HOTH:
        return 13;
    case LEVEL_NUMBER_B_03_BESPIN:
        return 14;
    case LEVEL_NUMBER_B_04_DAGOBAH:
        return 15;
    case LEVEL_NUMBER_B_05_SARLACC_PIT:
        return 16;
    case LEVEL_NUMBER_B_06_EXECUTOR:
        return 17;
    case LEVEL_NUMBER_B_07_ENDURANCE:
        return 18;
    case LEVEL_NUMBER_COOP_01_DS1:
        return 19;
    case LEVEL_NUMBER_COOP_02_ISON:
        return 20;
    case LEVEL_NUMBER_COOP_03_HOTH:
        return 21;
    case LEVEL_NUMBER_COOP_04_MAW:
        return 22;
    case LEVEL_NUMBER_COOP_05_RAZOR:
        return 23;
    case LEVEL_NUMBER_COOP_06_KOTHLIS:
        return 24;
    case LEVEL_NUMBER_COOP_07_ACADEMY:
        return 25;
    case LEVEL_NUMBER_COOP_08_BESPIN:
        return 26;
    case LEVEL_NUMBER_COOP_09_ENDOR:
        return 27;
    case LEVEL_NUMBER_COOP_10_DS2:
        return 28;
    case LEVEL_NUMBER_COOP_11_FALCON_GUNNER:
        return 29;
    case LEVEL_NUMBER_COOP_12_ASTEROIDS:
        return 30;
    case LEVEL_NUMBER_COOP_15_ENDURANCE:
        return 31;
    }
    if (is_strict)
        return NO_ACE_INDEX;
    return 0;
}

// Returns whether a level is still locked for a player. There are flags that open all levels of a kind, and one for most of the bonus levels.
int RS_profileIsLevelLocked(SavedGame *saved_game, int profile, int level)
{
    int index = RS_getLevelIndex(level);
    int is_open = ((saved_game->profiles[profile].open_levels[index >> 3] >> (index & 7)) & 1);
    int is_locked = !is_open;
    if (RS_saveIsFlagOn(saved_game, PROFILE_ALL_LEVELS))
        is_locked = 0;
    switch (level) {
    case LEVEL_NUMBER_COOP_01_DS1:
    case LEVEL_NUMBER_COOP_02_ISON:
    case LEVEL_NUMBER_COOP_03_HOTH:
    case LEVEL_NUMBER_COOP_04_MAW:
    case LEVEL_NUMBER_COOP_05_RAZOR:
    case LEVEL_NUMBER_COOP_06_KOTHLIS:
    case LEVEL_NUMBER_COOP_07_ACADEMY:
    case LEVEL_NUMBER_COOP_08_BESPIN:
    case LEVEL_NUMBER_COOP_09_ENDOR:
    case LEVEL_NUMBER_COOP_10_DS2:
        if (RS_saveIsFlagOn(saved_game, PROFILE_COOP_MISSIONS))
            is_locked = 0;
        break;
    case LEVEL_NUMBER_COOP_11_FALCON_GUNNER:
        if (RS_saveIsFlagOn(saved_game, PROFILE_LEVEL_FALCON_GUNNER))
            is_locked = 0;
        break;
    case LEVEL_NUMBER_COOP_12_ASTEROIDS:
        if (RS_saveIsFlagOn(saved_game, PROFILE_LEVEL_ASTEROIDS))
            is_locked = 0;
        break;
    case LEVEL_NUMBER_COOP_15_ENDURANCE:
        if (RS_saveIsFlagOn(saved_game, PROFILE_LEVEL_COOP_ENDURANCE))
            is_locked = 0;
        break;
    case LEVEL_NUMBER_E_01_LUKE:
    case LEVEL_NUMBER_E_02_HAN:
    case LEVEL_NUMBER_L_01_YAVIN:
    case LEVEL_NUMBER_L_02_DANTOOINE:
    case LEVEL_NUMBER_L_03_RALLTIIR:
    case LEVEL_NUMBER_L_04_RALLTIIR_PART2:
    case LEVEL_NUMBER_L_06_HOTH:
    case LEVEL_NUMBER_W_01_BAKURA:
    case LEVEL_NUMBER_W_02_EP2:
    case LEVEL_NUMBER_W_03_OMEGA3AND4:
    case LEVEL_NUMBER_W_04_OMEGA4:
    case LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS:
    case LEVEL_NUMBER_B_04_DAGOBAH:
    case LEVEL_NUMBER_B_05_SARLACC_PIT:
        if (RS_saveIsFlagOn(saved_game, PROFILE_SOLO_MISSIONS))
            is_locked = 0;
        if (RS_saveIsFlagOn(saved_game, PROFILE_SOLO_ALL))
            is_locked = 0;
        break;
    case LEVEL_NUMBER_B_02_HOTH:
        if (RS_saveIsFlagOn(saved_game, PROFILE_LEVEL_HOTH) || RS_saveIsFlagOn(saved_game, PROFILE_SOLO_ALL))
            is_locked = 0;
        break;
    case LEVEL_NUMBER_B_03_BESPIN:
        if (RS_saveIsFlagOn(saved_game, PROFILE_LEVEL_BESPIN) || RS_saveIsFlagOn(saved_game, PROFILE_SOLO_ALL))
            is_locked = 0;
        break;
    case LEVEL_NUMBER_B_06_EXECUTOR:
        if (RS_saveIsFlagOn(saved_game, PROFILE_LEVEL_EXECUTOR) || RS_saveIsFlagOn(saved_game, PROFILE_SOLO_ALL))
            is_locked = 0;
        break;
    case LEVEL_NUMBER_B_07_ENDURANCE:
        if (RS_saveIsFlagOn(saved_game, PROFILE_LEVEL_ENDURANCE) || RS_saveIsFlagOn(saved_game, PROFILE_SOLO_ALL))
            is_locked = 0;
        break;
    case LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE:
        if (RS_saveIsFlagOn(saved_game, PROFILE_SOLO_ALL))
            is_locked = 0;
        break;
    }
    return is_locked;
}

// A player can see a level from now on.
void RS_profileShowLevel(SavedGame *saved_game, int profile, int level)
{
    int index = RS_getLevelIndex(level);
    if (!RS_isLevelVisible(saved_game, profile, level)) {
        saved_game->profiles[profile].visible_levels[index >> 3] |= 1 << (index & 7);
        saved_game->is_changed = 1;
    }
}

// After a mission: the upgrades that the player found in it and the flags that its script set belong to him now. Returns whether anything of it is new.
int RS_saveKeepFoundUpgrades(SavedGame *saved_game)
{
    int is_new = 0;

    for (unsigned int i = 0; i < FOUND_UPGRADE_COUNT; i++) {
        if (saved_game->found_upgrades[i * 2] != UPGRADE_NONE &&
            !(saved_game->found_upgrades[i * 2 + 1] & RS_profileGetUpgrade(saved_game, saved_game->profile, saved_game->found_upgrades[i * 2]))) {
            unsigned char upgrade = saved_game->found_upgrades[i * 2];
            int level = RS_profileGetUpgrade(saved_game, saved_game->profile, upgrade);

            RS_profileAddUpgrade(saved_game, saved_game->profile, upgrade, saved_game->found_upgrades[i * 2 + 1] | level);
            is_new = 1;
        }
    }
    if (saved_game->found_flags) {
        const Profile *profiles = saved_game->profiles;

        if ((profiles[saved_game->profile].flags & saved_game->found_flags) != saved_game->found_flags) {
            RS_profileSetFlags(saved_game, saved_game->profile, saved_game->found_flags);
            is_new = 1;
        }
    }
    return is_new;
}

// Counts how many medals of each kind a player has. The ace medals are not among them, see RS_profileCountAceMedals.
void RS_profileCountMedals(SavedGame *saved_game, unsigned char *bronze_count, unsigned char *silver_count, unsigned char *gold_count, int profile)
{
    *bronze_count = 0;
    *silver_count = 0;
    *gold_count = 0;
    for (int level = 0; level < LEVEL_NONE; level++) {
        if (RS_getLevelIndex(level) >= 0) {
            if (saved_game->profiles[profile].medals[RS_getLevelIndex(level)] == SAVED_MEDAL_BRONZE)
                (*bronze_count)++;
            else if (saved_game->profiles[profile].medals[RS_getLevelIndex(level)] == SAVED_MEDAL_SILVER)
                (*silver_count)++;
            else if (saved_game->profiles[profile].medals[RS_getLevelIndex(level)] == SAVED_MEDAL_GOLD)
                (*gold_count)++;
        }
    }
}

// HighScore::level of a player.
inline int RS_getPlayerKind() { return LEVEL_NUMBER_L_01_YAVIN; }

// Puts the profile that is used into the list of the best players, if it is good enough. Returns its place there, or -1.
int RS_saveAddHighScore(SavedGame *saved_game)
{
    HighScore score;

    RS_profileCountMedals(saved_game, &score.bronze_count, &score.silver_count, &score.gold_count, saved_game->profile);
    score.last_medal_count = RS_profileCountAceMedals(&current_saved_game, current_saved_game.profile);
    score.flags = (unsigned char)saved_game->profiles[saved_game->profile].flags;
    int points = score.RS_getPoints();
    for (int place = 0; place < HIGH_SCORE_COUNT; place++) {
        if (points >= saved_game->high_scores[place].RS_getPoints()) {
            int i;
            // His old line goes away: the ones behind it move up.
            for (i = 0; i < HIGH_SCORE_COUNT; i++) {
                if (saved_game->high_scores[i].name[0] == saved_game->profiles[saved_game->profile].name[0]
                    && saved_game->high_scores[i].name[1] == saved_game->profiles[saved_game->profile].name[1]
                    && saved_game->high_scores[i].name[2] == saved_game->profiles[saved_game->profile].name[2]
                    && saved_game->high_scores[i].profile_number == saved_game->profiles[saved_game->profile].number) {
                    for (; i < HIGH_SCORE_COUNT - 1; i++)
                        saved_game->high_scores[i] = saved_game->high_scores[i + 1];
                    break;
                }
            }
            // Makes room for the new line. At place 0 this also copies what is in front of the list, but the new line goes there.
            for (i = HIGH_SCORE_COUNT - 1; i >= place; i--)
                saved_game->high_scores[i] = saved_game->high_scores[i - 1];
            score.level = RS_getPlayerKind();
            score.profile_number = saved_game->profiles[saved_game->profile].number;
            score.name[0] = saved_game->profiles[saved_game->profile].name[0];
            score.name[1] = saved_game->profiles[saved_game->profile].name[1];
            score.name[2] = saved_game->profiles[saved_game->profile].name[2];
            saved_game->high_scores[place] = score;
            saved_game->is_changed = 1;
            return place;
        }
    }
    return -1;
}

// Counts the levels of which a player has the ace medal. The hangars and the level of the arcade games share the last index, which does not count.
int RS_profileCountAceMedals(SavedGame *saved_game, int profile)
{
    int count = 0;
    for (int level = 0; level < LEVEL_NONE; level++) {
        int index = RS_getLevelIndex(level);
        if (index >= 0 && index != LEVEL_INDEX_HANGARS) {
            if (saved_game->profiles[profile].ace_medals[RS_getLevelIndex(level)])
                count++;
        }
    }
    return count;
}

// SavedGame::RS_setVersusWeapons: gives a player of a multiplayer level the weapons that belong to the craft that he starts with.
void SavedGame::RS_setVersusWeapons(int level, int player)
{
    int index = level - FIRST_VERSUS_LEVEL;

    // both ways do the same
    if (versus_settings[index].player_types[player] == PLAYER::PLAYER_TYPE_BWING)
        RS_setFirstUpgrade(level, player, 0);
    else
        RS_setFirstUpgrade(level, player, 0);

    switch (versus_settings[index].player_types[player]) {
    case PLAYER::PLAYER_TYPE_XWING:
    case PLAYER::PLAYER_TYPE_BWING:
    case PLAYER::PLAYER_TYPE_YWING:
    case PLAYER::PLAYER_TYPE_TIE_HUNTER:
    case PLAYER::PLAYER_TYPE_SKY_HOPPER:
    case PLAYER::PLAYER_TYPE_NSF:
    case PLAYER::PLAYER_TYPE_RUDI:
        RS_setSecondKind(level, player, UPGRADE_PROTON_TORPEDOES);
        break;
    case PLAYER::PLAYER_TYPE_AWING:
    case PLAYER::PLAYER_TYPE_FALCON:
    case PLAYER::PLAYER_TYPE_ATST:
        RS_setSecondKind(level, player, UPGRADE_CONCUSSION_MISSILES);
        break;
    case PLAYER::PLAYER_TYPE_TIE_VADER:
        RS_setSecondKind(level, player, UPGRADE_CLUSTER_MISSILES);
        break;
    case PLAYER::PLAYER_TYPE_TIE_BOMBER:
        RS_setSecondKind(level, player, UPGRADE_BOMBS);
        break;
    case PLAYER::PLAYER_TYPE_CLOUD_CAR:
    case PLAYER::PLAYER_TYPE_SNOW_SPEEDER:
    case PLAYER::PLAYER_TYPE_TIE_FIGHTER:
    case PLAYER::PLAYER_TYPE_TIE_INTERCEPTOR:
    case PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE:
    case PLAYER::PLAYER_TYPE_SPEEDER_BIKE:
    case PLAYER::PLAYER_TYPE_SWOOP_BIKE:
    case PLAYER::PLAYER_TYPE_ATPT:
    case PLAYER::PLAYER_TYPE_LAND_SPEEDER:
        RS_setSecondKind(level, player, UPGRADE_NONE);
        break;
    case PLAYER::PLAYER_TYPE_SLAVE:
    case PLAYER::PLAYER_TYPE_JSF:
        RS_setSecondKind(level, player, UPGRADE_MINES);
        break;
    }

    switch (versus_settings[index].player_types[player]) {
    case PLAYER::PLAYER_TYPE_XWING:
    case PLAYER::PLAYER_TYPE_BWING:
    case PLAYER::PLAYER_TYPE_AWING:
    case PLAYER::PLAYER_TYPE_YWING:
    case PLAYER::PLAYER_TYPE_FALCON:
    case PLAYER::PLAYER_TYPE_TIE_BOMBER:
    case PLAYER::PLAYER_TYPE_TIE_HUNTER:
    case PLAYER::PLAYER_TYPE_TIE_VADER:
    case PLAYER::PLAYER_TYPE_SKY_HOPPER:
    case PLAYER::PLAYER_TYPE_NSF:
    case PLAYER::PLAYER_TYPE_RUDI:
    case PLAYER::PLAYER_TYPE_ATST:
        RS_setSecondLevel(level, player, 2);
        break;
    case PLAYER::PLAYER_TYPE_SLAVE:
    case PLAYER::PLAYER_TYPE_JSF:
    default:
        RS_setSecondLevel(level, player, 0);
        break;
    }
}

// Returns whether a player has a prize: he has got it, one of the profiles has got it for the levels where the players fight each other, or one of
// the flags that all profiles share gives it to everybody.
int RS_profileHasPrize(SavedGame *saved_game, int profile, int prize)
{
    int mask = 1 << prize;
    int has = saved_game->profiles[profile].prizes & mask ? 1 : 0;

    if (saved_game->news.shared_prizes & mask)
        has = 1;
    if (saved_game->RS_isFlagOn(PROFILE_ALL_PRIZES))
        has = 1;
    switch (prize) {
    case PRIZE_COOP_A_WING:
    case PRIZE_COOP_Y_WING:
    case PRIZE_COOP_B_WING:
    case PRIZE_A_WING:
    case PRIZE_Y_WING:
    case PRIZE_B_WING:
    case 25:
    case PRIZE_VERSUS_SHUTTLE:
        break; // no flag gives these
    case 3:
        if (saved_game->RS_isFlagOn(PROFILE_CRAFT_FALCON))
            has = 1;
        break;
    case PRIZE_COOP_FALCON:
    case PRIZE_FALCON:
    case PRIZE_VERSUS_FALCON:
        if (saved_game->RS_isFlagOn(PROFILE_CRAFT_FALCON))
            has = 1;
        break;
    case PRIZE_COOP_SLAVE:
    case PRIZE_SLAVE:
    case PRIZE_VERSUS_SLAVE:
        if (saved_game->RS_isFlagOn(PROFILE_CRAFT_SLAVE))
            has = 1;
        break;
    case PRIZE_COOP_TIE_VADER:
        if (saved_game->RS_isFlagOn(PROFILE_CRAFT_TIE_VADER))
            has = 1;
        break;
    case PRIZE_COOP_TIE_FIGHTER:
        if (saved_game->RS_isFlagOn(PROFILE_CRAFT_TIE_FIGHTER))
            has = 1;
        break;
    case PRIZE_COOP_NSF:
    case PRIZE_NSF:
    case PRIZE_VERSUS_NSF:
        if (saved_game->RS_isFlagOn(PROFILE_CRAFT_NSF))
            has = 1;
        break;
    case PRIZE_COOP_RUDI:
    case 20:
        if (saved_game->RS_isFlagOn(PROFILE_CRAFT_RUDI))
            has = 1;
        break;
    case PRIZE_TIE_BOMBER:
    case PRIZE_VERSUS_TIE_BOMBER:
        if (saved_game->RS_isFlagOn(PROFILE_CRAFT_TIE_BOMBER))
            has = 1;
        break;
    case PRIZE_COOP_JSF:
    case PRIZE_JSF:
    case PRIZE_VERSUS_JSF:
        if (saved_game->RS_isFlagOn(PROFILE_CRAFT_JSF))
            has = 1;
        break;
    case PRIZE_TIE_HUNTER:
    case PRIZE_VERSUS_TIE_HUNTER:
        if (saved_game->RS_isFlagOn(PROFILE_CRAFT_TIE_HUNTER))
            has = 1;
        break;
    }
    return has;
}

// Returns whether a cutscene of the level that is played was seen before; then it can be skipped. The level with the menus has its own bits.
bool RS_saveIsCutsceneSeen(SavedGame *saved_game, unsigned int cutscene)
{
    int part;
    int level = RS_levelHistoryGet(&part, 0);
    int index = RS_getLevelIndex(level);
    if (index < 0)
        return false;
    unsigned int bit = (index * 5 + part) * CUTSCENES_PER_PART + cutscene; // a level has up to five parts
    if (level == LEVEL_NUMBER_FRONTEND)
        return (saved_game->menu_cutscenes[bit >> 3] >> (bit & 7)) & 1;
    return (saved_game->profiles[saved_game->profile].cutscenes[bit >> 3] >> (bit & 7)) & 1;
}

// Remembers that a cutscene of the level that is played was seen.
void RS_saveSetCutsceneSeen(SavedGame *saved_game, unsigned int cutscene)
{
    if (!RS_saveIsCutsceneSeen(saved_game, cutscene)) {
        int part;
        int level = RS_levelHistoryGet(&part, 0);
        int index = RS_getLevelIndex(level);
        if (index >= 0) {
            unsigned int bit = (index * 5 + part) * CUTSCENES_PER_PART + cutscene; // a level has up to five parts
            if (level == LEVEL_NUMBER_FRONTEND)
                saved_game->menu_cutscenes[bit >> 3] |= 1 << (bit & 7);
            else
                saved_game->profiles[saved_game->profile].cutscenes[bit >> 3] |= 1 << (bit & 7);
            saved_game->is_changed = 1;
        }
    }
}

// Remembers that the profile that is used has seen a movie. The first part is RS_saveIsMovieSeen.
void RS_saveSetMovieSeen(SavedGame *saved_game, const char *movie)
{
    bool is_seen = false;
    unsigned long checksum = adler32(0, 0, 0);
    checksum = adler32(checksum, (const unsigned char *)movie, RS_gsysStrlen(movie));
    unsigned int i;
    for (i = 0; i < SEEN_MOVIE_COUNT; i++) {
        if (saved_game->profiles[saved_game->profile].movies[i] == checksum) {
            is_seen = true;
            break;
        }
    }
    if (!is_seen) {
        unsigned long checksum = adler32(0, 0, 0);
        checksum = adler32(checksum, (const unsigned char *)movie, RS_gsysStrlen(movie));
        for (i = 0; i < SEEN_MOVIE_COUNT; i++) {
            if (saved_game->profiles[saved_game->profile].movies[i] == 0xffffffff) {
                saved_game->profiles[saved_game->profile].movies[i] = checksum;
                break;
            }
        }
        saved_game->is_changed = 1;
    }
}

// Whether something is wrong with the memory card. Always 0.
int RS_saveHasCardProblem(SavedGame *saved_game)
{
    return 0;
}

// Loads the game from the memory card.
void RS_saveLoad(SavedGame *saved_game)
{
    RS_memCardLoad(RS_saveReadDone, saved_game);
}

// Saves the game on the memory card.
int RS_saveWrite(SavedGame *saved_game)
{
    RS_savePack(saved_game);
    RS_memCardSave();
    saved_game->is_changed = 0;
    return 1;
}

// Turns all settings of the game on.
void RS_saveResetGameSettings(SavedGame *saved_game)
{
    RS_saveSetGameSetting(saved_game, 1, GAME_SETTING_COCKPIT);
    RS_saveSetGameSetting(saved_game, 1, GAME_SETTING_ENEMY_CAMERA);
    RS_saveSetGameSetting(saved_game, 1, GAME_SETTING_AUTO_ROLL);
    RS_saveSetGameSetting(saved_game, 1, GAME_SETTING_AUTO_LEVEL);
    RS_saveSetGameSetting(saved_game, 1, GAME_SETTING_CROSSHAIR);
    RS_saveSetGameSetting(saved_game, 1, GAME_SETTING_RUMBLE);
}

// Gives the video settings their first values: the picture is not progressive.
void RS_saveResetVideoSettings(SavedGame *saved_game)
{
    RS_saveSetVideoOption(saved_game, 0);
}

// Gives the settings of the sound their first values: stereo if the console is set to it, and the volumes.
void RS_saveResetSoundSettings(SavedGame *saved_game)
{
    int is_stereo = OSGetSoundMode() ? 1 : 0;
    saved_game->sound.is_stereo = is_stereo;
    saved_game->sound.music_volume = 115;
    saved_game->sound.effect_volume = 103;
    saved_game->sound.speech_volume = 100;
    float music_part = saved_game->sound.music_volume / 127.0f;
    float effect_part = saved_game->sound.effect_volume / 127.0f;
    float speech_part = saved_game->sound.speech_volume / 127.0f;
    RS_soundVolumesSetSettings(&sound_volumes, music_part, effect_part, speech_part);
    RS_audioSetStereo(saved_game->sound.is_stereo);
}

// Gives the rules of all levels for several players their first values.
void RS_saveResetAllVersusRules(SavedGame *saved_game)
{
    for (int level = FIRST_VERSUS_LEVEL; level < FIRST_VERSUS_LEVEL + VERSUS_LEVEL_COUNT; level++)
        RS_saveResetVersusRules(saved_game, level);
}

// Gives the rules of a level for several players their first values: five minutes, no target score, any
// number of lives, and things to pick up, but not in the two RAM_W levels.
void RS_saveResetVersusRules(SavedGame *saved_game, int level)
{
    int index = level - FIRST_VERSUS_LEVEL;

    saved_game->versus_settings[index].flags = VERSUS_FLAG_POWER_UPS | VERSUS_FLAG_TARGETING_1 | VERSUS_FLAG_TARGETING_2;
    if (level == LEVEL_NUMBER_VS_RAM_W_ENDOR || level == LEVEL_NUMBER_VS_RAM_W_TATOOINE)
        saved_game->versus_settings[index].flags = VERSUS_FLAG_TARGETING_1 | VERSUS_FLAG_TARGETING_2;
    saved_game->versus_settings[index].has_droid[1] = 1;
    saved_game->versus_settings[index].has_droid[0] = 1;
    saved_game->versus_settings[index].target_score = 0;
    saved_game->versus_settings[index].time_limit = 5;
    saved_game->versus_settings[index].lives = 255;
    for (int player = 0; player < 2; player++) {
        saved_game->versus_settings[index].player_types[player] = 0;
        saved_game->RS_setVersusWeapons(index + FIRST_VERSUS_LEVEL, player);
        saved_game->versus_settings[index].health[player] = 100;
    }
}

// Reads what the player needs for the ace medal of every level from the registry.
void RS_saveLoadAceRequirements(SavedGame *saved_game)
{
    for (int level = 0; level < LEVEL_NONE; level++) {
        int index = RS_saveGetAceIndex(saved_game, level, 1);
        if (index != NO_ACE_INDEX)
            RS_medalLoadRequirements(&saved_game->ace_requirements[index], level, 3, 1); // 3: the ace medal
    }
    saved_game->has_requirements = 1;
}

// Chooses the profile that is used.
void RS_saveSetProfile(SavedGame *saved_game, int profile)
{
    saved_game->profile = profile;
}

// Makes sure that the game is saved if another profile is used now.
void RS_saveCheckProfileChanged(SavedGame *saved_game)
{
    if (saved_game->profile != saved_game->saved_profile)
        saved_game->is_changed = 1;
}

// Makes a new profile with this name in the place of the one that is used.
void RS_saveCreateProfile(SavedGame *saved_game, const char *name)
{
    RS_saveResetProfile(saved_game);
    saved_game->profiles[saved_game->profile].name[0] = name[0];
    saved_game->profiles[saved_game->profile].name[1] = name[1];
    saved_game->profiles[saved_game->profile].name[2] = name[2];
    saved_game->profiles[saved_game->profile].name[3] = name[3];
    saved_game->profiles[saved_game->profile].name[4] = name[4];
    saved_game->profiles[saved_game->profile].name[5] = name[5];
    saved_game->profiles[saved_game->profile].is_used = 1;
    saved_game->profiles[saved_game->profile].number = saved_game->next_number++;
    saved_game->is_changed = 1;
}

// Clears one of the names that play against others, with its results: it is three dashes then.
void RS_saveResetVersusProfile(SavedGame *saved_game, int number)
{
    saved_game->versus_profiles[number].name[0] = '-';
    saved_game->versus_profiles[number].name[1] = '-';
    saved_game->versus_profiles[number].name[2] = '-';
    saved_game->versus_profiles[number].is_used = 0;
    for (int i = 0; i < RECORD_KIND_COUNT; i++) {
        saved_game->versus_profiles[number].wins[i] = 0;
        saved_game->versus_profiles[number].losses[i] = 0;
        saved_game->versus_profiles[number].draws[i] = 0;
        saved_game->versus_profiles[number].records[i] = 0.0f;
    }
    saved_game->is_changed = 1;
}

// Gives one of the places for those who play against others a name.
void RS_saveSetVersusName(SavedGame *saved_game, int number, const char *name)
{
    saved_game->versus_profiles[number].is_used = 1;
    saved_game->versus_profiles[number].name[0] = name[0];
    saved_game->versus_profiles[number].name[1] = name[1];
    saved_game->versus_profiles[number].name[2] = name[2];
    saved_game->is_changed = 1;
}

// Returns the best medal that a player has got in a level.
int RS_profileGetMedal(SavedGame *saved_game, int profile, int level)
{
    return saved_game->profiles[profile].medals[RS_getLevelIndex(level)];
}

// The player has got a medal in a level.
void RS_saveSetMedal(SavedGame *saved_game, int level, int medal)
{
    int index = RS_getLevelIndex(level);
    if (index >= 0 && saved_game->profiles[saved_game->profile].medals[index] != medal) {
        saved_game->profiles[saved_game->profile].medals[index] = medal;
        RS_saveCheckRewards(saved_game, level, medal);
        saved_game->is_changed = 1;
    }
}

// Turns one of the settings of the game on or off.
void RS_saveSetGameSetting(SavedGame *saved_game, int is_on, int setting)
{
    if (saved_game->RS_isSettingOn(setting) != is_on) {
        if (is_on)
            saved_game->settings |= setting;
        else
            saved_game->settings &= ~setting;
        saved_game->is_changed = 1;
    }
}

// Sets the language of the captions in the settings, or turns them off.
void RS_saveSetCaptions(SavedGame *saved_game, int captions)
{
    saved_game->settings = (saved_game->settings & ~GAME_SETTING_CAPTIONS) | captions;
}

// Sets the language of the speech in the settings.
void RS_saveSetSpeech(SavedGame *saved_game, int speech)
{
    saved_game->settings = (saved_game->settings & ~GAME_SETTING_SPEECH) | speech;
}

// Whether progressive mode or 60 Hz is on. The player's progress has nothing to do with it, like in RS_saveSetVideoOption.
int RS_saveIsVideoOptionOn(SavedGame *saved_game)
{
    return RS_videoOptionIsOn();
}

// Turns progressive mode or 60 Hz on or off, if that changes anything. The player's progress, its first parameter, has nothing to do
// with it.
void RS_saveSetVideoOption(SavedGame *saved_game, int is_on)
{
    if (RS_videoOptionIsOn() != is_on)
        RS_videoOptionSet(is_on);
}

// Chooses stereo or mono, also for the console itself.
void RS_saveSetStereo(SavedGame *saved_game, int is_stereo)
{
    if (saved_game->sound.is_stereo != is_stereo) {
        saved_game->sound.is_stereo = is_stereo;
        saved_game->is_changed = 1;
        RS_audioSetStereo(is_stereo);
        OSSetSoundMode(is_stereo ? 1 : 0);
    }
}

// Sets one of the volumes.
void RS_saveSetVolume(SavedGame *saved_game, int kind, unsigned char volume)
{
    if (saved_game->sound.volumes[kind] != volume) {
        saved_game->sound.volumes[kind] = volume;
        float music = saved_game->sound.music_volume / 127.0f;
        float effects = saved_game->sound.effect_volume / 127.0f;
        float speech = saved_game->sound.speech_volume / 127.0f;
        saved_game->is_changed = 1;
        RS_soundVolumesSetSettings(&sound_volumes, music, effects, speech);
    }
}

// Gives the volumes that are saved to the sound system.
void RS_saveApplyVolumes(SavedGame *saved_game)
{
    float music = saved_game->sound.music_volume / 127.0f;
    float effects = saved_game->sound.effect_volume / 127.0f;
    float speech = saved_game->sound.speech_volume / 127.0f;
    RS_soundVolumesSetSettings(&sound_volumes, music, effects, speech);
}

// A level is not locked any more.
void RS_profileUnlockLevel(SavedGame *saved_game, int profile, int level)
{
    int index = RS_getLevelIndex(level);
    if (RS_profileIsLevelLocked(saved_game, profile, level)) {
        saved_game->profiles[profile].open_levels[index >> 3] |= 1 << (index & 7);
        saved_game->is_changed = 1;
    }
    RS_profileShowLevel(saved_game, profile, level);
}

// Returns what the player needs for the ace medal of a level.
MedalRequirements *RS_saveGetAceRequirements(SavedGame *saved_game, int unk_r4, int level)
{
    int index = RS_saveGetAceIndex(saved_game, level, 1);
    if (index == NO_ACE_INDEX)
        index = 0;
    return &saved_game->ace_requirements[index];
}

// Sets what the player needs for the ace medal of a level.
void RS_saveSetAceRequirements(SavedGame *saved_game, int unk_r4, int level, const MedalRequirements *requirements)
{
    saved_game->ace_requirements[RS_saveGetAceIndex(saved_game, level, 0)] = *requirements;
    saved_game->is_changed = 1;
}

// Returns whether a player can choose a level, or can at least see it.
int RS_profileCanSeeLevel(SavedGame *saved_game, int profile, int level)
{
    if (!RS_profileIsLevelLocked(saved_game, profile, level))
        return 1;
    int index = RS_getLevelIndex(level);
    return (saved_game->profiles[profile].visible_levels[index >> 3] >> (index & 7)) & 1;
}

// Returns whether a level is a bonus level that has to be bought.
int RS_levelIsForSale(int level)
{
    switch (level) {
    case LEVEL_NUMBER_COOP_11_FALCON_GUNNER:
    case LEVEL_NUMBER_COOP_12_ASTEROIDS:
    case LEVEL_NUMBER_COOP_15_ENDURANCE:
    case LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE:
    case LEVEL_NUMBER_B_02_HOTH:
    case LEVEL_NUMBER_B_03_BESPIN:
    case LEVEL_NUMBER_B_06_EXECUTOR:
    case LEVEL_NUMBER_B_07_ENDURANCE:
        return 1;
    }
    return 0;
}

// Returns how many medal points a bonus level costs.
int RS_levelGetPrice(int level)
{
    int points = 0;
    switch (level) {
    case LEVEL_NUMBER_COOP_11_FALCON_GUNNER:
        points = 15;
        break;
    case LEVEL_NUMBER_COOP_12_ASTEROIDS:
        points = 35;
        break;
    case LEVEL_NUMBER_COOP_15_ENDURANCE:
        points = 50;
        break;
    case LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE:
        points = 10;
        break;
    case LEVEL_NUMBER_B_02_HOTH:
        points = 20;
        break;
    case LEVEL_NUMBER_B_03_BESPIN:
        points = 20;
        break;
    case LEVEL_NUMBER_B_06_EXECUTOR:
        points = 30;
        break;
    case LEVEL_NUMBER_B_07_ENDURANCE:
        points = 30;
        break;
    }
    return points;
}

// Gives a level of an upgrade to a player's name.
void RS_profileAddUpgrade(SavedGame *saved_game, int profile, int upgrade, unsigned char level)
{
    if ((saved_game->profiles[profile].upgrades[saved_game->upgrade_set][upgrade] & level) != level) {
        saved_game->profiles[profile].upgrades[saved_game->upgrade_set][upgrade] |= level;
        saved_game->is_changed = 1;
    }
}

// How good a player's weapon or ship is: the level of one of his upgrades. With the flag for all upgrades he has all levels of them.
int RS_profileGetUpgrade(SavedGame *saved_game, int profile, int upgrade)
{
    int all = RS_saveIsFlagOn(saved_game, PROFILE_ALL_UPGRADES) ? 3 : 0;
    return saved_game->profiles[profile].upgrades[saved_game->upgrade_set][upgrade] | all;
}

// Sets some of the flags of a profile; then he may get a prize.
void RS_profileSetFlags(SavedGame *saved_game, int profile, unsigned short flags)
{
    if ((saved_game->profiles[profile].flags & flags) != flags) {
        saved_game->profiles[profile].flags |= flags;
        RS_saveCheckRewards(saved_game, LEVEL_NONE, 1);
        saved_game->is_changed = 1;
    }
}

// The player has found an upgrade in this mission.
void RS_saveAddFoundUpgrade(SavedGame *saved_game, int upgrade, int level)
{
    for (unsigned int i = 0; i < FOUND_UPGRADE_COUNT; i++) {
        if (saved_game->found_upgrades[i * 2] == UPGRADE_NONE) {
            saved_game->found_upgrades[i * 2] = upgrade;
            saved_game->found_upgrades[i * 2 + 1] = level;
            break;
        }
    }
}

// Forgets what the player has found in a mission.
void RS_saveResetFound(SavedGame *saved_game)
{
    for (unsigned int i = 0; i < FOUND_UPGRADE_COUNT; i++) {
        saved_game->found_upgrades[i * 2] = UPGRADE_NONE;
        saved_game->found_upgrades[i * 2 + 1] = 0;
    }
    saved_game->found_flags = 0;
}

// Gives the level of an upgrade that the player has found in this mission, or 0.
int RS_saveGetFoundUpgradeLevel(SavedGame *saved_game, unsigned char upgrade)
{
    for (unsigned int i = 0; i < FOUND_UPGRADE_COUNT; i++) {
        if (saved_game->found_upgrades[i * 2] == upgrade)
            return saved_game->found_upgrades[i * 2 + 1];
    }
    return 0;
}

// Returns whether one of the guns of the star destroyer is gone in the profile that is used.
int RS_profileIsDestroyerGunLost(SavedGame *saved_game, int bit)
{
    return (saved_game->profiles[saved_game->profile].lost_destroyer_guns[bit >> 3] >> (bit & 7)) & 1;
}

// Remembers whether one of the guns of the star destroyer is gone.
void RS_profileSetDestroyerGunLost(SavedGame *saved_game, int bit, int is_on)
{
    if (((saved_game->profiles[saved_game->profile].lost_destroyer_guns[bit >> 3] >> (bit & 7)) & 1) != is_on) {
        if (is_on)
            saved_game->profiles[saved_game->profile].lost_destroyer_guns[bit >> 3] |= 1 << (bit & 7);
        else
            saved_game->profiles[saved_game->profile].lost_destroyer_guns[bit >> 3] &= ~(1 << (bit & 7));
        saved_game->is_changed = 1;
    }
}

// Returns whether one of the flags that all profiles share is set: PROFILE_...
int RS_saveIsFlagOn(SavedGame *saved_game, int bit)
{
    return (saved_game->flags[bit >> 3] >> (bit & 7)) & 1;
}

// Sets or clears one of the flags that all profiles share.
void RS_saveSetFlag(SavedGame *saved_game, int bit, int is_on)
{
    if (((saved_game->flags[bit >> 3] >> (bit & 7)) & 1) != is_on) {
        if (is_on)
            saved_game->flags[bit >> 3] |= 1 << (bit & 7);
        else
            saved_game->flags[bit >> 3] &= ~(1 << (bit & 7));
        if (RS_profileBitNeedsSave(saved_game, bit))
            saved_game->is_changed = 1;
    }
}

// Returns whether the game has to be saved when this flag has changed. Those that need no saving are off again when the saved game is loaded.
int RS_profileBitNeedsSave(SavedGame *saved_game, int bit)
{
    switch (bit) {
    case PROFILE_COMMENTARY_ON:
    case PROFILE_ACE_MODE_ON:
    case PROFILE_BLACK_AND_WHITE:
    case PROFILE_KEEPS_LIVES:
    case PROFILE_CRAFT_RUDI:
        return 0;
    }
    return 1;
}

// The player has got the ace medal of a level.
void RS_profileSetAceMedal(SavedGame *saved_game, int profile, int level)
{
    int index = RS_getLevelIndex(level);
    if (saved_game->profiles[profile].ace_medals[index] != 1) {
        saved_game->profiles[profile].ace_medals[index] = 1;
        saved_game->is_changed = 1;
    }
}

// Returns whether a player has the ace medal of a level.
int RS_profileHasAceMedal(SavedGame *saved_game, int profile, int level)
{
    return saved_game->profiles[profile].ace_medals[RS_getLevelIndex(level)];
}

// Gives the settings that a multiplayer level is played with; 0 for the other levels.
const VersusSettings *RS_saveGetVersusRules(SavedGame *saved_game, int level)
{
    if (level < 0)
        level = RS_levelHistoryGet(0, 0);
    level -= FIRST_VERSUS_LEVEL;
    if (level < 0 || level >= VERSUS_LEVEL_COUNT)
        return 0;
    return &saved_game->versus_settings[level];
}

// Turns a rule of a level for several players on.
void RS_saveSetVersusFlag(SavedGame *saved_game, int level, int flag)
{
    saved_game->versus_settings[level - FIRST_VERSUS_LEVEL].flags |= flag;
    saved_game->is_changed = 1;
}

// Turns a rule of a level for several players off.
void RS_saveClearVersusFlag(SavedGame *saved_game, int level, int flag)
{
    saved_game->versus_settings[level - FIRST_VERSUS_LEVEL].flags &= ~flag;
    saved_game->is_changed = 1;
}

// Sets VersusSettings::has_droid of a player in the rules of a level.
void RS_saveSetVersusDroid(SavedGame *saved_game, int level, int has_droid, int player)
{
    saved_game->versus_settings[level - FIRST_VERSUS_LEVEL].has_droid[player] = has_droid;
    saved_game->is_changed = 1;
}

// Sets how many points win a level for several players; 0: any number.
void RS_saveSetTargetScore(SavedGame *saved_game, int level, int score)
{
    saved_game->versus_settings[level - FIRST_VERSUS_LEVEL].target_score = score;
    saved_game->is_changed = 1;
}

// Sets how long a level for several players takes, in minutes; 255: there is no limit.
void RS_saveSetTimeLimit(SavedGame *saved_game, int level, int minutes)
{
    saved_game->versus_settings[level - FIRST_VERSUS_LEVEL].time_limit = minutes;
    saved_game->is_changed = 1;
}

// Sets how many lives each player has in a level for several players; 255: any number.
void RS_saveSetLives(SavedGame *saved_game, int level, int lives)
{
    saved_game->versus_settings[level - FIRST_VERSUS_LEVEL].lives = lives;
    saved_game->is_changed = 1;
}

// Sets what a player starts as in the rules of a level, and if wanted what weapons he has then.
void RS_saveSetVersusPlayerType(SavedGame *saved_game, int level, int type, int player, int sets_upgrades)
{
    level -= FIRST_VERSUS_LEVEL; // the number among the versus levels
    saved_game->versus_settings[level].player_types[player] = type;
    saved_game->is_changed = 1;
    if (sets_upgrades)
        saved_game->RS_setVersusWeapons(level + FIRST_VERSUS_LEVEL, player);
}

// Sets the upgrade of the first weapon of a player in the rules of a level.
void RS_saveSetVersusFirstUpgrade(SavedGame *saved_game, int level, int upgrade, int player)
{
    saved_game->versus_settings[level - FIRST_VERSUS_LEVEL].first_upgrades[player] = upgrade;
    saved_game->is_changed = 1;
}

// Sets which rockets are the second weapon of a player in the rules of a level.
void RS_saveSetVersusSecondKind(SavedGame *saved_game, int level, int kind, int player)
{
    saved_game->versus_settings[level - FIRST_VERSUS_LEVEL].second_kinds[player] = kind;
    saved_game->is_changed = 1;
}

// Sets the level of the second weapon of a player in the rules of a level.
void RS_saveSetVersusSecondLevel(SavedGame *saved_game, int level, int upgrade, int player)
{
    saved_game->versus_settings[level - FIRST_VERSUS_LEVEL].second_levels[player] = upgrade;
    saved_game->is_changed = 1;
}

// Sets how much health a player has in the rules of a level.
void RS_saveSetVersusHealth(SavedGame *saved_game, int level, int percent, int player)
{
    saved_game->versus_settings[level - FIRST_VERSUS_LEVEL].health[player] = percent;
    saved_game->is_changed = 1;
}

// Remembers a name that was typed in.
void RS_saveSetPlayerName(SavedGame *saved_game, int index, const char *name)
{
    saved_game->news.player_names[index][0] = name[0];
    saved_game->news.player_names[index][1] = name[1];
    saved_game->news.player_names[index][2] = name[2];
}

// A player gets a prize. With some crafts, all profiles get the same craft for the levels for several players, too.
void RS_profileAddPrize(SavedGame *saved_game, int profile, int prize)
{
    if (!(saved_game->profiles[profile].prizes & (1 << prize))) {
        saved_game->profiles[profile].prizes |= 1 << prize;
        switch (prize) {
        case PRIZE_NSF:
            saved_game->news.shared_prizes |= 1 << PRIZE_VERSUS_NSF;
            break;
        case PRIZE_JSF:
            saved_game->news.shared_prizes |= 1 << PRIZE_VERSUS_JSF;
            break;
        case PRIZE_TIE_HUNTER:
            saved_game->news.shared_prizes |= 1 << PRIZE_VERSUS_TIE_HUNTER;
            break;
        case PRIZE_TIE_BOMBER:
            saved_game->news.shared_prizes |= 1 << PRIZE_VERSUS_TIE_BOMBER;
            break;
        case PRIZE_SLAVE:
            saved_game->news.shared_prizes |= 1 << PRIZE_VERSUS_SLAVE;
            break;
        case PRIZE_FALCON:
            saved_game->news.shared_prizes |= 1 << PRIZE_VERSUS_FALCON;
            break;
        }
        saved_game->is_changed = 1;
    }
}

// Returns whether the profile that is used has seen a movie before. The movies are kept as the checksums of their names.
bool RS_saveIsMovieSeen(const SavedGame *saved_game, const char *movie)
{
    bool is_seen = false;
    unsigned long checksum = adler32(0, 0, 0);
    checksum = adler32(checksum, (const unsigned char *)movie, RS_gsysStrlen(movie));
    for (unsigned int i = 0; i < SEEN_MOVIE_COUNT; i++) {
        if (saved_game->profiles[saved_game->profile].movies[i] == checksum) {
            is_seen = true;
            break;
        }
    }
    return is_seen;
}
