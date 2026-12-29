#include "audio/events.h"
#include "effects/impact.h"
#include "levels/level.h"
#include "models/model.h"
#include "player/player.h"

// The version of the third bonus level for the effect of a hit: in its first part, hits on tiles have effects only on the conduits.
void LEVEL_W_03_Omega3and4::RS_playHitEffects(Message *message)
{
    RS_hitPlaySound(message);
    if (part == 0) {
        int has_effect = 1;
        if (message && message->hit && message->hit->kind == HIT_KIND_ROOM) {
            HitNode node;
            has_effect = 0;
            if (RS_hitGetRoomModel(&node, message->hit)) {
                for (int i = 0; gas_conduit_names[i]; i++) {
                    if (!RS_stringCompareNoCase(node.name, gas_conduit_names[i])) {
                        has_effect = 1;
                        break;
                    }
                }
            }
        }
        if (has_effect)
            RS_worldHitShowEffects(message);
    } else {
        RS_worldHitShowEffects(message);
    }
}
