// The class FXCraftDamage.

class type_info;
#pragma implementation "FXCraftDamage"

#include "effects/craft_damage.h"
#include "effects/effect.h"
#include "effects/fx.h"
#include "effects/fx_events.h"
#include "globals.h"
#include "hud/target_computer.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player.h"

// Lets a large ship break up while it has little health left: for about a second there is an effect in each frame, then up to eight now and then, for some seconds, and
// so on. For each one a line from outside the ship to one of the volumes of its model looks for a place on its surface.
void RS_fxCraftDamageUpdate(FXCraftDamage &damage, float seconds)
{
    const CraftDamageSettings *settings = damage.RS_getDamageSettings();
    float health;

    if (damage.craft->max_health > 0)
        health = (float)damage.craft->health / (float)damage.craft->max_health;
    else
        health = 1.0f;
    if (health > settings->max_health)
        return;

    unsigned int count = 1;
    int makes_effects = 0;

    switch (damage.state) {
    case CRAFT_DAMAGE_STARTS:
        damage.state = CRAFT_DAMAGE_BURST;
        damage.effect_time = RS_randFloatMax(0.6f) + 0.4f;
        // it goes on with the next one
    case CRAFT_DAMAGE_BURST:
        damage.effect_time -= seconds;
        if (damage.effect_time >= 0.0f) {
            makes_effects = 1;
            break;
        }
        damage.state = CRAFT_DAMAGE_SINGLE;
        damage.pause_time = RS_randFloatMax(5.0f) + health / settings->max_health * 10.0f;
        // and here, too
    case CRAFT_DAMAGE_SINGLE:
        damage.pause_time -= seconds;
        if (damage.pause_time <= 0.0f)
            damage.state = CRAFT_DAMAGE_STARTS;
        damage.effect_time -= seconds;
        if (damage.effect_time <= 0.0f) {
            makes_effects = 1;
            damage.effect_time = settings->delay_range * settings->delay_range * (health / settings->max_health) + settings->min_delay;
            count = RS_randIntMax(8);
        }
        break;
    }
    if (!makes_effects)
        return;

    const Sphere *sphere = damage.craft->RS_getSphere();

    if (!sphere)
        return;

    int box_count;
    int sphere_count;
    float total_volume;
    PlacedVolume *volumes = RS_fxModelVolumes(&box_count, &sphere_count, &total_volume, &damage.craft->transform, damage.craft->model_handle, 0.0f);

    if (!volumes)
        return;

    for (unsigned int i = 0; i < count; i++) {
        const PlacedVolume &volume = volumes[RS_randIntMax(box_count + sphere_count - 1)];
        Vec3 start;
        Vec3 direction;

        RS_randDirection(&direction);
        start.RS_setAlong(sphere->center, direction, sphere->radius);

        const Vec3 *target = 0;

        switch (volume.kind) {
        case PLACED_BOX:
            target = &volume.center;
            break;
        case PLACED_SPHERE:
            target = &volume.center;
            break;
        }
        direction.RS_setDifference(*target, start);
        RS_vec3Normalize(&direction);

        GroundHit hit;

        if (RS_rayHitObject(damage.craft->handle, &start, &direction, sphere->radius * 2.0f, 0.0f, 0, &hit)) {
            int index = settings->effect_count > 1 ? RS_randIntMax(settings->effect_count - 1) : 0;
            const CraftDamageEffect &effect = settings->effects[index];
            Message message;
            EffectPlace place;

            RS_initMessage(message);
            message.hit = &hit;
            if (effect.explosions) {
                R3Object *craft = damage.craft;

                RS_fxSourceInit(&place, 0, &message);
                RS_fxAttachToObject(craft, place, effect.explosions);
            }
            if (effect.debris) {
                RS_fxSourceInit(&place, damage.craft, &message);
                RS_fxSpawnNewDebris(0, &place, effect.debris);
            }
        }
    }
}

// Constructor of the smoke and sparks of a damaged ship: there are none at first.
FXCraftDamage::FXCraftDamage(R3Object *craft) : state(0), effect_time(0.0f), pause_time(0.0f), craft(craft)
{
}

FXCraftDamage::~FXCraftDamage()
{
}
