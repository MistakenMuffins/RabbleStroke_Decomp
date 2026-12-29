#include "audio/events.h"
#include "hud/hud.h"
#include "models/model.h"
#include "physics/physics.h"
#include "player/player.h"
#include "player_craft/cockpit.h"

// The health of a craft, for one frame. Its shields load again by themselves if it can do that. R2 offers to repair more than that when much is lost;
// with too little health left he is destroyed.
void PLAYERcraft::RS_updateHealth(float seconds)
{
    PLAYER::RS_updateHealth(seconds);

    float full = RS_getConfig()->health;

    if (!RS_rechargesShields())
        return;
    if (RS_hasDroid() && !RS_isDroidSafe()) {
        if (RS_getHealth() / RS_getConfig()->health < RS_getCraftConfig()->r2_dead_ratio) {
            RS_setHasDroid(0);

            CharacterSpeech speech;

            speech.kind = SPEECH_KIND_R2D2;
            speech.chance = 100;
            speech.unk_20 = 0;
            speech.unk_24 = 255;
            RS_speechPlayForCharacter(&speech, 0);
            return;
        }
        if (RS_canRepair()) {
            float limit = RS_getMaxHealth() * RS_getR2DeadRatio() + RS_getMaxHealth() / RS_getRepairRatio();

            if (limit >= RS_getHealth())
                RS_commandCrossesOpenRepair(&command_cross_switch, 1, player);
            else if (limit * 2.0f < RS_getHealth())
                RS_commandCrossesOpenRepair(&command_cross_switch, 0, player);
        }
    }
    if (RS_getHealth() < full) {
        float health = RS_getHealth() + full / RS_getHealTime() * seconds;

        if (health > full)
            health = full;
        RS_setHealth(health);
    }
}

// What happens to a craft with no health left, and where. If nothing has decided that yet it depends on the ground: one that is fast enough and has
// nothing below it falls.
int PLAYERcraft::RS_getDeathKind(const Message *message, int kind, Vec3 *place)
{
    if (kind == 4) {
        if (place)
            *place = RS_getTransform()->position;
        return 4;
    }

    Vec3 way;
    GroundHit hit;

    way.RS_setScaledBy(y_vector, -19.6f);

    float part = RS_getTimeToHit(&way, -0.1f, RS_getDefaultDeathTime(), &hit, 0.3f);

    *place = hit.position_2;
    if (kind)
        return kind;
    if (!(part > 0.2f) || RS_isNearZero(RS_getTransform()->speed) || !(RS_getTransform()->speed > RS_getConfig()->min_speed * 0.5f))
        return PLAYER::RS_getDeathKind(message, kind, place);
    return 2;
}

// The player cannot look around in his cockpit from now on.
void PLAYERcraft::RS_startTargetingComputer(int kind)
{
    PLAYER::RS_startTargetingComputer(kind);
    if (cockpit)
        cockpit->look_flags |= COCKPIT_LOOKS_AHEAD;
}

// He can look around again.
void PLAYERcraft::RS_endTargetingComputer(int is_now, int looks_outside)
{
    PLAYER::RS_endTargetingComputer(is_now, looks_outside);
    if (cockpit)
        cockpit->look_flags &= ~COCKPIT_LOOKS_AHEAD;
}
