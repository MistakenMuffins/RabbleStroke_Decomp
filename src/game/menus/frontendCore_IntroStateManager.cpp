// The class IntroStateManager.

class type_info;
#pragma implementation "IntroStateManager"
#pragma implementation "StateManager"

#include "cutscene/cutscene.h"
#include "globals.h"
#include "main/saved_game.h"
#include "levels/level_numbers.h"
#include "menus/frontend.h"
#include "shading/texts.h"

FrontendCoreImpl::IntroStateManager::~IntroStateManager()
{
}

int FrontendCoreImpl::IntroStateManager::unk_20()
{
    return 2;
}

// Chooses the movie that IntroStateManager shows next.
void RS_frontendSetIntroMovie(unsigned char movie)
{
    frontend_intro_movie = movie;
}

// Starts one of the two movies of the intro. While the first one runs, effects and speech are silent. The second one can be ended with
// B or START instead of the usual buttons, and is remembered as seen.
int FrontendCoreImpl::IntroStateManager::RS_start()
{
    core->flags &= FRONTEND_LEVEL_WON;
    RS_dataManPreload(0);
    switch (frontend_intro_movie) {
    case INTRO_FIRST:
    default:
        RS_csServicesPlayNow(&current_game->cutscenes, INTRO_FIRST);
        RS_soundVolumesFade(&sound_volumes, 1.0f, 0.0f, 0.0f, 0.0f);
        break;
    case INTRO_SECOND:
        RS_csPlayerSetSkipButtons(1);
        RS_csServicesPlayNow(&current_game->cutscenes, INTRO_SECOND);
        RS_saveSetCutsceneSeen(&current_saved_game, INTRO_SECOND);
        break;
    }
    return 0;
}

// Ends the intro: after the first movie all sounds are heard again, after the second one the usual buttons end a cutscene again.
int FrontendCoreImpl::IntroStateManager::RS_end()
{
    switch (frontend_intro_movie) {
    case INTRO_FIRST:
    default:
        RS_soundVolumesFade(&sound_volumes, 1.0f, 1.0f, 1.0f, 0.0f);
        break;
    case INTRO_SECOND:
        RS_csPlayerSetSkipButtons(0);
        break;
    }
    return 0;
}

// Asks for the end of this menu at once, and for the main menu after it. The level waits with that until no movie runs any more (RS_gamehubIsEndPossible).
int FrontendCoreImpl::IntroStateManager::RS_update(float seconds)
{
    core->level = LEVEL_NUMBER_FRONTEND;
    core->next_menu = MENU_MAIN;
    core->flags |= FRONTEND_KEEPS_BRIGHTNESS | FRONTEND_DONE;
    return 0;
}
