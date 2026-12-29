#include "audio/narrator.h"
#include "cutscene/cs_game.h"
#include "cutscene/cutscene.h"
#include "data/texture_streamer.h"
#include "levels/level.h"
#include "main/game_state.h"
#include "models/model.h"
#include "movie/video.h"
#include "shading/movie_screen.h"
#include "stdlib.h"
#include "system/pad.h"

extern "C" {

// Finds out which version of the game is on the disc, which movies it has and which language the console has.
void RS_gamehubInit()
{
    RestartState *saved = RS_restartStateGet();
    DVDDir folder;
    DVDDirEntry entry;
    int language;

    RS_memClear(&game_state, sizeof(game_state));
    game_state.region = REGION_USA;
    DVDOpenDir("/Rogue3", &folder);
    game_state.movie_count = 0;
    while (DVDReadDir(&folder, &entry)) {
        if (entry.isDir)
            continue;
        if (!RS_stringCompareNoCase(entry.name, "disk.jp"))
            game_state.region = REGION_JAPAN;
        if (!RS_stringCompareNoCase(entry.name, "disk.eu"))
            game_state.region = REGION_EUROPE;
        if (!RS_stringCompareNoCase(entry.name, "disk.de"))
            game_state.region = REGION_GERMANY;
        if (!RS_stringCompareNoCase(entry.name, "disk.fr"))
            game_state.region = REGION_FRANCE;

        const char *clip = RS_gsysStrstr(entry.name, "clip");

        if (clip == entry.name && clip[4] >= '0' && clip[4] <= '9' && clip[5] >= '0' && clip[5] <= '9')
            game_state.movies[game_state.movie_count++] = (clip[4] - '0') * 10 + (clip[5] - '0');
    }
    game_state.next_movie = game_state.movie_count + 1; // past the end: they are mixed before the first one is shown
    if (game_state.region >= REGION_EUROPE && game_state.region <= REGION_FRANCE) {
        switch (OSGetLanguage()) {
        case CONSOLE_LANGUAGE_GERMAN:
            language = LANGUAGE_GERMAN;
            break;
        case CONSOLE_LANGUAGE_FRENCH:
            language = LANGUAGE_FRENCH;
            break;
        case CONSOLE_LANGUAGE_SPANISH:
            language = LANGUAGE_SPANISH;
            break;
        case CONSOLE_LANGUAGE_ITALIAN:
            language = LANGUAGE_ITALIAN;
            break;
        case CONSOLE_LANGUAGE_ENGLISH:
        default:
            language = LANGUAGE_ENGLISH;
            break;
        }
    } else {
        language = LANGUAGE_US_ENGLISH;
        if (game_state.region == REGION_JAPAN)
            language = LANGUAGE_JAPANESE;
    }
    if (saved->is_language_set)
        language = saved->language;
    else
        saved->language = language;
    RS_gamehubSetLanguage(language, SETTING_LANGUAGE);
    RS_gamehubSetLanguage(language, SETTING_CAPTIONS);
    RS_gamehubSetLanguage(language, SETTING_SPEECH);
}

// For one frame: counts it, fades the picture to black once the end of the level has been requested, and sets how bright it is.
void RS_gamehubUpdate(float seconds)
{
    game_state.frame++;
    if (game_state.is_ending && (!game_state.is_stopped || game_state.is_cutscene_done)) {
        if (!game_state.keeps_brightness)
            game_state.brightness -= seconds * 1.5f;
    }

    float brightness = RS_getBrightness();

    RS_screenSetBrightness(RS_screenGet(), RS_clamp(brightness, 0.0f, 1.0f));
}

// Returns the file of the next movie for the background. When all have been shown, it mixes their order again.
char *RS_gamehubNextMovieFile()
{
    if (game_state.next_movie >= game_state.movie_count) {
        unsigned char last = game_state.movies[game_state.movie_count - 1];

        for (unsigned int i = 0; i < game_state.movie_count; i++) {
            int other = RS_randIntMax(game_state.movie_count - 1);
            unsigned char movie = game_state.movies[i];

            game_state.movies[i] = game_state.movies[other];
            game_state.movies[other] = movie;
        }
        // not the same one twice
        game_state.next_movie = game_state.movies[0] == last;
    }
    sprintf(background_movie_name, "clip%02d.vid", game_state.movies[game_state.next_movie]);
    game_state.next_movie++;
    return background_movie_name;
}

// Sets back what the game knows about itself, before a level starts.
void RS_gamehubReset()
{
    game_state.is_ending = false;
    game_state.brightness = 1.0f;
    game_state.max_brightness = 1.0f;
    game_state.max_brightness_2 = 1.0f;
    game_state.keeps_brightness = false;
    game_state.is_stopped = false;
    game_state.is_cutscene_done = false;
    game_state.is_cutscene_requested = false;
    game_state.flags = 0;
    game_state.time_scale = 1.0f;
}

// Sets some of the flags of the game (GAME_FLAG_HELD or GAME_FLAG_MESSAGE_BOX), or clears them.
void RS_gameFlagsSet(int is_set, int flags)
{
    if (is_set)
        game_state.flags |= flags;
    else
        game_state.flags &= ~flags;
}

// Whether any of these flags of the game is set.
int RS_gameFlagsTest(int flags)
{
    return (game_state.flags & flags) != 0;
}

// Makes the picture black at once.
void RS_gamehubSetBlack()
{
    game_state.brightness = 0.0f;
}

// Returns how bright the picture is, from 1 (as usual) down to 0 (black) or less.
float RS_gamehubGetBrightness()
{
    return RS_getBrightness();
}

// Returns the number of the frame.
int RS_gamehubGetFrame()
{
    return game_state.frame;
}

// Stops the game for a cutscene, or lets it go on. At the end of a level the time of the cutscene is used: it starts to load the texts of the next part
// (if the level is won) or of the menus, and textures are streamed until the game goes on. RS_gamehubRequestEnd has paused that.
void RS_gamehubSetStopped(int is_stopped)
{
    if (RS_gamehubWasEndRequested() && is_stopped && !game_state.is_stopped) {
        if (current_level->end_state == LEVEL_END_WON)
            RS_dataManPreload(4); // the next part
        else
            RS_dataManPreload(0); // the menus
    }
    game_state.is_stopped = is_stopped;
    if (RS_gamehubWasEndRequested())
        RS_textureStreamingSetPaused(is_stopped ^ 1);
}

// Remembers whether the cutscene that was asked for has been played.
void RS_gameSetCutsceneDone(int is_done)
{
    game_state.is_cutscene_done = is_done;
}

// Returns whether the game is stopped.
int RS_gamehubIsStopped()
{
    return game_state.is_stopped;
}

// Remembers whether a cutscene is waiting to be played.
void RS_gameSetCutsceneRequested(int is_requested)
{
    game_state.is_cutscene_requested = is_requested;
}

// Returns whether a cutscene has been asked for.
int RS_gameIsCutsceneRequested()
{
    return game_state.is_cutscene_requested;
}

// Sets a language. If this version of the game doesn't have it, it takes another one.
void RS_gamehubSetLanguage(int language, int setting)
{
    // there is only one English for the captions and the speech
    if (setting && language == LANGUAGE_ENGLISH)
        language = LANGUAGE_US_ENGLISH;
    if (setting == SETTING_SPEECH) {
        switch (RS_gamehubGetRegion()) {
        case REGION_USA:
            if (language != LANGUAGE_NONE && language != LANGUAGE_US_ENGLISH && language != LANGUAGE_FRENCH)
                language = LANGUAGE_US_ENGLISH;
            break;
        case REGION_EUROPE:
            if (language != LANGUAGE_NONE && language != LANGUAGE_US_ENGLISH)
                language = LANGUAGE_US_ENGLISH;
            break;
        case REGION_GERMANY:
            if (language != LANGUAGE_NONE && language != LANGUAGE_US_ENGLISH && language != LANGUAGE_GERMAN)
                language = LANGUAGE_GERMAN;
            break;
        case REGION_FRANCE:
            if (language != LANGUAGE_NONE && language != LANGUAGE_US_ENGLISH && language != LANGUAGE_FRENCH)
                language = LANGUAGE_FRENCH;
            break;
        case REGION_JAPAN:
            if (language != LANGUAGE_NONE && language != LANGUAGE_US_ENGLISH && language != LANGUAGE_JAPANESE)
                language = LANGUAGE_JAPANESE;
            break;
        }
    }
    if (game_state.languages[setting] != language) {
        game_state.languages[setting] = language;
        if (setting == SETTING_SPEECH)
            RS_speechReloadList();
    }
}

// Returns a language: SETTING_...
int RS_gamehubGetLanguage(int setting)
{
    return game_state.languages[setting];
}

// Returns the two letters for a language.
const char *RS_gamehubGetLanguageCode(int setting)
{
    switch (game_state.languages[setting]) {
    case LANGUAGE_US_ENGLISH:
    case LANGUAGE_NONE:
        return "us";
    case LANGUAGE_ENGLISH:
        return "gb";
    case LANGUAGE_GERMAN:
        return "de";
    case LANGUAGE_SPANISH:
        return "sp";
    case LANGUAGE_FRENCH:
        return "fr";
    case LANGUAGE_ITALIAN:
        return "it";
    case LANGUAGE_JAPANESE:
        return "jp";
    }
    return "us";
}

// Returns which version of the game this is: REGION_....
int RS_gamehubGetRegion()
{
    return game_state.region;
}

// Whether START opens the pause menu only while Z is held. Always 0: it opens the menu only while Z is not held.
int RS_pauseNeedsZ()
{
    return 0;
}

// Sets how bright a cutscene lets the picture be: 1 as usual, 0 black.
void RS_gameSetCutsceneBrightness(float letterbox)
{
    game_state.max_brightness_2 = letterbox;
}

// Sets how bright the picture is: 1 as usual, 0 black. When the level ends, it goes down from here.
void RS_gamehubSetBrightness(float brightness)
{
    game_state.brightness = brightness;
}

// Sets how bright the picture may be at most: 1 as usual, 0 black.
void RS_gamehubSetMaxBrightness(float max_brightness)
{
    game_state.max_brightness = max_brightness;
}

// The level ends: the picture fades to black, unless it is told to stay as bright as it is. The speech stops, and no more textures are streamed; during a
// cutscene they are until it is over.
void RS_gamehubRequestEnd(int keeps_brightness)
{
    game_state.keeps_brightness = keeps_brightness;
    game_state.is_ending = 1;
    game_state.brightness = 1.0f;
    RS_movieShadersPrepareShutdown();
    if (!game_state.is_stopped)
        RS_textureStreamingSetPaused(1);
    RS_speechEnd();
}

// Returns whether a level whose end has been requested may be left now: the game isn't stopped, no movie runs, no texture is read, the speech is
// quiet, and the picture has gone black (unless the level ends without a fade).
int RS_gamehubIsEndPossible()
{
    int is_busy = false;

    if (game_state.is_stopped || game_state.is_cutscene_requested)
        is_busy = true;
    if (!RS_movieShadersShutdownComplete())
        is_busy = true;
    if (RS_textureStreamingIsReading())
        is_busy = true;
    if (!RS_speechHasEnded())
        is_busy = true;
    if (!game_state.keeps_brightness && game_state.brightness > -0.1f)
        is_busy = true;
    return !is_busy;
}

// Returns whether the end of the level has been requested.
int RS_gamehubWasEndRequested()
{
    return game_state.is_ending;
}

// Makes the level end without a fade.
void RS_gamehubEndWithoutFade()
{
    game_state.keeps_brightness = true;
}

// Multiplies a value by how fast the time goes.
void RS_gamehubApplyTimeScale(float *value)
{
    *value *= game_state.time_scale;
}

// Sets how fast the time in the game goes.
void RS_gamehubSetTimeScale(float time_scale)
{
    game_state.time_scale = time_scale;
}

// Empties the list of the functions that are told the priority of the disc.
void RS_streamPrioritiesInit()
{
    RS_memClear(&priority_watchers, sizeof(priority_watchers));
}

// Adds a function to this list, which has room for four.
void RS_streamPrioritiesAdd(void (*changed)(int priority))
{
    priority_watchers.functions[priority_watchers.count++] = changed;
}

// Takes a function out of the list again. UNUSED: nothing calls it.
// BUG: if the function is not in the list, the size of what is moved is far too big.
void RS_streamPrioritiesRemove(void (*changed)(int priority))
{
    unsigned int i = 0;

    while (i < priority_watchers.count && priority_watchers.functions[i] != changed)
        i++;
    RS_memCopy(&priority_watchers.functions[i], &priority_watchers.functions[i + 1],
                (priority_watchers.count - i - 1) * sizeof(priority_watchers.functions[0]));
    priority_watchers.count--;
}

// Tells all functions in the list a new priority, except one.
void RS_streamPrioritiesTellOthers(void (*except)(int priority), int priority)
{
    RS_callWatchers(except, priority);
}

// Tells all functions in the list that there is no priority any more, except one.
void RS_streamPrioritiesClearOthers(void (*except)(int priority))
{
    RS_callWatchers(except, -1);
}

}
