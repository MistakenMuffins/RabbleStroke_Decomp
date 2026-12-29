#include "audio/events.h"
#include "effects/impact.h"
#include "graphics/view.h"
#include "levels/level.h"
#include "player/player.h"

// What the battle of Ralltiir does when something is hit. The laser of the star destroyer has its own mark and its own sound; all others go the usual way.
void LEVEL_L_03_Ralltiir::RS_playHitEffects(Message *message)
{
    if (message->hit) {
        if (message->type == MESSAGE_ROCKET_HIT && message->weapon == 10) {
            if (RS_fxIsSphereVisible(&message->hit->position, 50.0f, 1500.0f))
                RS_worldHitExplosionLarge(message);

            Transform transform;
            RS_transformReset(&transform);
            transform.position = message->hit->position;
            RS_eventPlayAtPlace(&transform, "ralltiir_stardestroyer_laser_impact");
        } else {
            RS_worldHitShowEffects(message);
            RS_hitPlaySound(message);
        }
    }
}
