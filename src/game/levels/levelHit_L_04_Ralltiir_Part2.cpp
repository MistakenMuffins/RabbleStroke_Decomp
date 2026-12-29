#include "audio/events.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"

void LEVEL_L_04_Ralltiir_Part2::RS_playHitEffects(Message *message)
{
    RS_hitPlaySound(message);
    if (message->hit)
        RS_hitBoxesRunScripts(message);
    RS_worldHitShowEffects(message);
}
