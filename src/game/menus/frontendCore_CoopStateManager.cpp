// The classes CoopStateManager and SwitchState.

class type_info;
#pragma implementation "CoopStateManager"
#pragma implementation "SwitchState"
#pragma implementation "StateManager"

#include "main/saved_game.h"
#include "menus/frontend.h"
#include "menus/level_select.h"

// Updates the menu with the levels for two players. When it has closed, what was chosen there goes to the other menus: a level, or back to the main menu.
int FrontendCoreImpl::CoopStateManager::RS_update(float seconds)
{
    if (level_select->RS_update(seconds)) {
        int level;
        int level_part;
        int is_level = level_select->RS_getChoice(level, level_part);

        if (!is_level) {
            core->next_menu = MENU_MAIN;
        } else {
            core->flags |= FRONTEND_LEVEL_CHOSEN;
            if (level_select->skips_hangar)
                core->flags |= FRONTEND_SKIPS_HANGAR;
            current_saved_game.RS_setCoopLevel(level);
        }
        core->level = level;
        core->level_part = level_part;
        core->flags |= FRONTEND_KEEPS_BRIGHTNESS | FRONTEND_DONE;
    }
    return 0;
}

FrontendCoreImpl::CoopStateManager::~CoopStateManager()
{
}

int FrontendCoreImpl::CoopStateManager::unk_20()
{
    return 2;
}

// Starts the menu with the levels for two players.
int FrontendCoreImpl::CoopStateManager::RS_start()
{
    core->flags &= FRONTEND_LEVEL_WON;
    level_select = new FElevelSelectCoop;
    level_select->was_level_won = (core->flags & FRONTEND_LEVEL_WON) != 0;
    level_select->RS_start();
    return 0;
}

// Ends the menu with the levels for two players.
int FrontendCoreImpl::CoopStateManager::RS_end()
{
    level_select->RS_end();
    delete level_select;
    return 0;
}
