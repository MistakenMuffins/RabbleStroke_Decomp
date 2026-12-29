#include "audio/events.h"
#include "effects/effect.h"
#include "effects/fx_events.h"
#include "globals.h"
#include "player/player.h"

// The effect of a hit indoors: starts that event where it was hit, and adds four puffs of smoke that rise in front of it.
void RS_fxSpawnIndoorPortalHit(R3Object *, const EffectPlace *place, const void *, int)
{
    if (!place->message || !place->message->hit)
        return;

    Transform transform;
    Vec3 velocity; // of the smoke
    Vec3 smoke_position;
    Vec3 position;
    Vec3 normal;

    position = place->message->hit->position;
    transform.position = position;
    normal = place->message->hit->normal_2;
    transform.rotation[1] = normal;
    transform.rotation[0].RS_setPerpendicular(transform.rotation[1]);
    RS_vec3Cross(&transform.rotation[2], &transform.rotation[0], &transform.rotation[1]);
    transform.scale = 1.0f;
    transform.speed = 0.0f;
    transform.velocity.RS_clear();
    RS_eventPlayFromHitAtObject(0, place->message, "VFX_SparksIndoorPortalSmokeExplosion");

    for (unsigned int i = 0; i < 4; i++) {
        velocity.RS_setScaled(y_vector, (RS_randInt() & 0xfff) * (0.2f / 4096.0f));
        smoke_position.RS_setAlong(position, normal, (RS_randInt() & 0xff) * (0.02f / 255.0f) + 0.05f);
        RS_fxSpawnSmokePuff(&smoke_position, 0.15f, 0.07f, 0.0f, 35.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1, &indoor_portal_smoke_color, &velocity, 0);
    }
}
