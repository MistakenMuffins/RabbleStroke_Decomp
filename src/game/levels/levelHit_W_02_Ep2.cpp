#include "audio/events.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

void LEVEL_W_02_Ep2::RS_playHitEffects(Message *message)
{
    if (message->hit)
        RS_hitBoxesRunScripts(message);
    RS_worldHitShowEffects(message);
    RS_hitPlaySound(message);
}
