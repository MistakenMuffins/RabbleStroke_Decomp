#include "audio/events.h"
#include "levels/level.h"

void LEVEL_L_02_Dantooine::RS_playHitEffects(Message *message)
{
    RS_worldHitShowEffects(message);
    RS_hitPlaySound(message);
}
