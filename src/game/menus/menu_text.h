#ifndef MENU_TEXT_H
#define MENU_TEXT_H

// The texts of the menu with the levels.

#include "menus/level_select.h"

// Finds a text of this menu; also as RS_levelSelectFindText.
inline const Text *RS_findMenuText(const char *name)
{
    char text_name[80];

    sprintf(text_name, "FrntEnd/rbr/%s", name);
    return RS_textFind(text_name);
}

#endif
