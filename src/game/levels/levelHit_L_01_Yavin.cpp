#include "audio/events.h"
#include "levels/level.h"
#include "player/player.h"

// What the level on Yavin does when something is hit: the scripts for it are only in its fourth part.
void LEVEL_L_01_Yavin::RS_playHitEffects(Message *message)
{
    RS_hitPlaySound(message);
    if (part == 3) {
        if (message->hit)
            RS_hitBoxesRunScripts(message);
        RS_worldHitShowEffects(message);
    } else {
        RS_worldHitShowEffects(message);
    }
}
