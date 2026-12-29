#ifndef BOT_TARGETS_H
#define BOT_TARGETS_H

// Changing which objects a bot attacks: BotTargets in character.h.

#include "characters/character.h"
#include "globals.h"
#include "models/model.h"

// Lets it attack one object, or changes the priority of that; 0: it does not attack it, although it attacks the object's type. RS_botTargetsAddObject does
// the same.
inline void RS_setBotTarget(BotTargets *targets, int object, int priority)
{
    if (targets->object_count < MAX_BOT_TARGET_OBJECTS) {
        int i;
        for (i = 0; i < targets->object_count; i++) {
            if (targets->objects[i] == object)
                break;
        }
        if (i == targets->object_count)
            targets->object_count = i + 1;
        targets->objects[i] = object;
        targets->object_priorities[i] = priority;
        if (RS_isPlayer(object))
            targets->player_object = i;
    } else
        RS_debugPrint("Too many target objects for bot ai!\n");
}

#endif
