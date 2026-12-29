// The class LEVELendorCommon.

class type_info;
#pragma implementation "LEVELendorCommon"

#include "audio/events.h"
#include "effects/effect.h"
#include "globals.h"
#include "graphics/view.h"
#include "levels/level.h"
#include "levels/levels.h"
#include "player/player.h"
#include "weapons/laser.h"

// What LEVEL_E_02_Han and LEVELendorCommon do when something is hit: in the first part an explosion if a player can see the place. Between 40 and 400 meters
// away it sometimes has pieces of fire that fly away.
void LEVELendorCommon::RS_playHitEffects(Message *message)
{
    if (part != 0) {
        if (message->hit)
            RS_hitBoxesRunScripts(message);
        RS_worldHitShowEffects(message);
        RS_hitPlaySound(message);
        return;
    }
    if (message->hit) {
        int is_visible = 0;
        float nearest = 1e37f;
        for (unsigned int i = 0; i < RS_viewGetCount(); i++) {
            ViewCamera *camera = RS_viewGet(i)->camera;
            if (RS_sphereInView(&message->hit->position, 4.0f, &camera->planes)) {
                float distance = RS_vec3DistanceSquared(&message->hit->position, &camera->draw_position) * camera->distance_factor_squared;
                if (distance < nearest)
                    nearest = distance;
                is_visible = 1;
            }
        }
        if (is_visible) {
            if (nearest > 160000.0f) {
                if (message->type != MESSAGE_CLOSE_HIT)
                    RS_fxSpawnExplo(-1, &message->hit->position, 4.0f, 0.0f, 3.0f, 0.0f, 0.0f, true, true);
            } else if (message->type != MESSAGE_CLOSE_HIT) {
                if (nearest > 1600.0f && (unsigned int)(RS_randInt() & 0xfff) < 384) {
                    Transform place;
                    Matrix34 matrix;
                    RS_mtxFromRotY(matrix, (RS_randInt() & 0xfff) * (360.0f / 4096.0f));
                    RS_setPosition(matrix, message->hit->position);
                    RS_transformFromMtxWithSpeed(&place, matrix);
                    RS_fxSpawnPlumeExplo(&place, 0.3f);
                } else {
                    RS_fxSpawnExplo(-1, &message->hit->position, 4.0f, 0.0f, 3.0f, 0.0f, 0.0f, true, true);
                }
            }
        }
    }
    RS_hitPlaySound(message);
}

// The settings of the class LEVELendorCommon: more smoke than usual, 768 instead of 256. Only LEVEL_E_02_Han has this base class; Luke's
// level on Endor does without it.
void LEVELendorCommon::RS_overrideDefaults()
{
    LEVELcamp::RS_overrideDefaults();
    effects.smoke_count = 768;
}
