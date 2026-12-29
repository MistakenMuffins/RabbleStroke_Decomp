#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "disc_drive.h"
#include "globals.h"
#include "math_asm.h"
#include "main/message_box.h"
#include "shading/movie_screen.h"
#include "hud/pause.h"
#include "graphics/rendering.h"
#include "shading/texts.h"
#include "data/texture_streamer.h"
#include "graphics/view.h"

// What the whole game knows about itself: languages, movies for the background, and whether it is stopped or fades out.

enum { MAX_BACKGROUND_MOVIES = 20, LANGUAGE_NONE = 7 };
enum { REGION_EUROPE = 1, REGION_GERMANY = 2, REGION_FRANCE = 3 }; // the others are in shading/texts.h

// The languages that the console can be set to, as OSGetLanguage gives them
enum { CONSOLE_LANGUAGE_ENGLISH = 0, CONSOLE_LANGUAGE_GERMAN = 1, CONSOLE_LANGUAGE_FRENCH = 2, CONSOLE_LANGUAGE_SPANISH = 3, CONSOLE_LANGUAGE_ITALIAN = 4 };

// GameState::flags. 2 is set while the box for messages is open: then nothing that waits for the disc may go on.
enum {
    GAME_FLAG_HELD = 1,
    GAME_FLAGS_STOPPED = 3 // with one of the two the game stands still
};

struct GameState {
    int languages[3]; // SETTING_...
    int region; // REGION_...
    unsigned char movies[MAX_BACKGROUND_MOVIES]; // the numbers of the files clip%02d.vid, in the order in which they are shown
    unsigned char movie_count;
    unsigned char next_movie;
    unsigned char unk_26;
    unsigned char unk_27;
    int flags; // GAME_FLAG_..., see RS_gameFlagsSet
    int is_ending; // the end of the level has been requested (RS_gamehubRequestEnd)
    int is_stopped; // by a cutscene
    int is_cutscene_done; // the one that was requested has been played
    int is_cutscene_requested; // one waits to be played
    // How bright the picture is (1: as usual, 0: black): the lowest of these three.
    float brightness; // goes down while is_ending, so that the picture fades to black
    float max_brightness; // for the fades of a viewport (RS_cameraViewportUpdateFade)
    float max_brightness_2; // set by what plays the cutscenes
    int keeps_brightness; // the level ends without a fade: brightness doesn't go down
    int frame; // the number of the frame, from the start of the game on
    float time_scale; // how fast the time in the game goes: 1 as usual
};

// The functions that are called when what is read from the disc first changes (RS_streamPrioritiesTellOthers).
struct PriorityWatchers {
    unsigned int count;
    void (*functions[4])(int priority);
};

extern "C" {

extern GameState game_state;
extern PriorityWatchers priority_watchers;
extern char background_movie_name[]; // the name of the movie for the background

unsigned char OSGetLanguage();
void RS_speechReloadList(); // the language of the speech has changed
int RS_speechHasEnded(); // whether the speech is quiet after RS_speechEnd has stopped it

void RS_gamehubUpdate(float seconds); // for one frame
const char *RS_gamehubGetLanguageCode(int setting); // two letters for a language, as in the names of files
int RS_gamehubIsEndPossible(); // whether a level that is_ending may be left now
void RS_streamPrioritiesInit(); // there are no such functions yet
void RS_streamPrioritiesRemove(void (*changed)(int priority)); // takes one out of the list
void RS_streamPrioritiesTellOthers(void (*except)(int priority), int priority); // calls all others
void RS_streamPrioritiesClearOthers(void (*except)(int priority)); // the same with priority -1

}

// How bright the picture is: the lowest of the three values.
inline float RS_getBrightness()
{
    float brightness = game_state.max_brightness;

    if (brightness > game_state.brightness)
        brightness = game_state.brightness;
    if (game_state.max_brightness_2 < brightness)
        brightness = game_state.max_brightness_2;
    return brightness;
}

// Tells all functions in the list a priority, except one.
inline void RS_callWatchers(void (*except)(int priority), int priority)
{
    for (unsigned int i = 0; i < priority_watchers.count; i++) {
        if (priority_watchers.functions[i] != except)
            priority_watchers.functions[i](priority);
    }
}

#endif
