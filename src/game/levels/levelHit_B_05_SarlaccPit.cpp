#include "audio/events.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

void LEVEL_B_05_SarlaccPit::RS_playHitEffects(Message *message)
{
    RS_hitPlaySound(message);
    if (message->hit)
        RS_hitBoxesRunScripts(message);
    RS_worldHitShowEffects(message);
}
