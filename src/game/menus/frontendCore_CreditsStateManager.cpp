// The class CreditsStateManager.

class type_info;
#pragma implementation "CreditsStateManager"
#pragma implementation "StateManager"

#include "audio/events.h"
#include "cutscene/cutscene.h"
#include "hud/pause.h"
#include "menus/frontend.h"
#include "objects/scroller.h"
#include "sky/sky.h"
#include "levels/level_numbers.h"

FrontendCoreImpl::CreditsStateManager::~CreditsStateManager()
{
}

int FrontendCoreImpl::CreditsStateManager::unk_20()
{
    return 2;
}

// Starts the credits in the menus: stars behind them, and the music for one or two players.
int FrontendCoreImpl::CreditsStateManager::RS_start()
{
    core->flags &= FRONTEND_LEVEL_WON;
    RS_skyStarsCreate(GRP_ROCKETS);
    frontend_credits = new OBJcredits(GRP_ROCKETS);
    if (RS_creditsIsSinglePlayer() == 1) {
        frontend_credits->RS_init(1);
        RS_eventTurnOn("mus_credits");
    } else {
        frontend_credits->RS_init(0);
        RS_eventTurnOn("mus_credits_coop");
    }
    return 0;
}

// Ends the credits in the menus: the music of the main menu comes back.
int FrontendCoreImpl::CreditsStateManager::RS_end()
{
    if (RS_creditsIsSinglePlayer() == 1)
        RS_eventTurnOff("mus_credits");
    else
        RS_eventTurnOff("mus_credits_coop");
    RS_eventTurnOn("mus_rogue_title");
    return 0;
}

// Goes back to the main menu when the credits are over: the level with the menus is chosen, and its first part is the main menu.
int FrontendCoreImpl::CreditsStateManager::RS_update(float seconds)
{
    if (frontend_credits->is_finished && !RS_gamehubWasEndRequested()) {
        core->flags |= FRONTEND_LEVEL_CHOSEN;
        core->level = LEVEL_NUMBER_FRONTEND;
        core->level_part = 0;
        core->flags |= FRONTEND_KEEPS_BRIGHTNESS | FRONTEND_DONE;
    }
    return 0;
}
