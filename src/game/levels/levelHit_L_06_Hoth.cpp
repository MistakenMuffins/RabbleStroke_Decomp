#include "audio/events.h"
#include "levels/level.h"
#include "player/player.h"

void LEVEL_L_06_Hoth::RS_playHitEffects(Message *message)
{
    if (message->hit)
        RS_hitBoxesRunScripts(message);
    RS_worldHitShowEffects(message);
    RS_hitPlaySound(message);
}
