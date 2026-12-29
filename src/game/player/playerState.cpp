// The class PLAYERforce.

class type_info;
#pragma implementation "PLAYERforce"

#include "audio/events.h"
#include "audio/narrator.h"
#include "camera/camera.h"
#include "characters/character.h"
#include "globals.h"
#include "hud/hud.h"
#include "hud/target_computer.h"
#include "level_data/level_data.h"
#include "objects/object_table.h"
#include "particles/pdl_manager.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/player.h"
#include "player/stats.h"
#include "player_craft/player_gun.h"
#include "player_craft/player_walker.h"
#include "shading/texts.h"
#include "system/pad.h"
#include "tiles/tile_map.h"
#include "vehicles/speeder_bike.h"

// Whether a hit does nothing to the player: one from his own side or from a player. With flag 8 of current_game the players can harm each
// other.
int PLAYER::RS_ignoresHit(const Message *message)
{
    if (message->type == MESSAGE_FLAK)
        return 0;

    R3Object *sender = RS_handleToObject(message->sender_handle);

    if (current_game->flags & 8 && sender && RS_objOwnerPlayerIndex(sender) != player)
        return 0;
    if (message->shot_handle == -1 && message->sender_handle != -1) {
        int side = RS_getObject()->affiliation;

        return message->side == side;
    }
    if (!sender)
        return 0;
    if (RS_objOwnerPlayerIndex(sender) >= 0)
        return 1;
    if (message->type == MESSAGE_CLOSE_HIT) {
        if (RS_objectHasType(sender, GRP_WINGMEN))
            return 1;
        if (RS_ignoresOwnSideBlasts()) {
            int side = sender->affiliation;

            if (side == RS_getObject()->affiliation)
                return 1;
        }
    }
    return 0;
}

// Something has hit the player, or flags wants something from him. Returns the health that he has left, or -1 if an ion weapon has switched his
// ship off.
int PLAYER::RS_playerHandleMessage(Message *message, int flags, int kind)
{
    if (!message) {
        if (flags & 1 && (RS_getInvulnerableTime() <= 0.0f || flags & 2)) {
            RS_die(0, kind);
            return 0;
        }
        return RS_getHealthLeft();
    }

    object->RS_showHit(message);
    if (message->weapon == WEAPON_ID_EXPLOSION)
        RS_playerManagerShake(player_manager, player, 1, 0, -1.0f);
    RS_aiOnPlayerHit(&ai_shared, object);
    if (body_turn_wait <= 0.0f) {
        OBJcharacterType2 *character = dynamic_cast<OBJcharacterType2 *>(object);

        if (character)
            character->body_turn += 1.5707964f;
        body_turn_wait = 2.0f;
    }
    if (RS_getCarrier())
        return (int)RS_getCarrier()->RS_getHealth();
    if (RS_playerStateGet(&player_state) == PLAYER_TURNS_BACK && !(message->type == MESSAGE_FLAK || message->type == MESSAGE_CLOSE_HIT))
        return RS_getHealthLeft();
    if (RS_playerStateGet(&player_state)) {
        if (RS_getDamageState() == DAMAGE_FALLS)
            RS_die(message, 0);
        return RS_getHealthLeft();
    }
    if ((!(flags & 2) && RS_getInvulnerableTime() > 0.0f) || RS_ignoresHit(message))
        return (int)RS_getHealth();

    if (message->type == MESSAGE_ION_HIT) {
        if (!RS_objectChangeHealth(RS_getObject(), message->damage, 1)) {
            RS_getObject()->object_flags |= OBJECT_ION_DISABLED;
            if (!RS_getObject()->RS_ionDisabled(message))
                RS_startIonSparks(PLAYER_SPARKS_ION);
            ion_off_time_left = RS_getConfig()->ion_off_time;
        }
        if (message->weapon != WEAPON_ID_TURRET)
            return -1;
    }

    int damage = message->damage;

    if (message->type == MESSAGE_LASER_HIT) {
        R3Object *sender = RS_handleToObject(message->sender_handle);

        if (sender && RS_objOwnerPlayerIndex(sender) >= 0)
            damage = (int)(damage * player_manager->player_laser_damage_scale);
    }
    if (flags & 1)
        damage = (int)RS_playerGetHealthStep(this, 6);
    RS_rumbleStartForHit(rumble, message);
    if (RS_getPassenger())
        RS_getPassenger()->RS_onCarrierHit(message, flags, kind);
    unk_580(message);
    RS_setHealth(RS_getHealth() - damage);
    RS_healthDisplayShowHit(&health_display_switch, player, RS_getTransform(), message);

    if (RS_getHealth() <= 0.0f) {
        RS_die(message, 0);

        int killer;
        int sender_player = RS_playerManagerFindPlayerOfObject(player_manager, message->sender_handle);

        if (sender_player >= 0) {
            killer = sender_player;
        } else {
            int leader = RS_wingmanGetPlayer(&ai_shared, message->sender_handle);

            if (leader >= 0)
                killer = leader + 4;
            else
                killer = message->type == MESSAGE_FLAK || message->type == MESSAGE_CLOSE_HIT ? 9 : 8;
        }

        L3DplayerStart *start = RS_playerFindStart(player);

        if (start)
            RS_destroyedCountsAdd(start, killer);
    }
    return RS_getHealthLeft();
}

// The player has no health left. His craft falls (kind 2 of RS_getDeathKind), or it is destroyed at once. If it falls already and hits something, it can bounce
// off, with another turn than before; else it is destroyed.
void PLAYER::RS_die(Message *message, int kind)
{
    if (RS_playerStateGet(&player_state) == PLAYER_IS_DESTROYED || RS_playerStateGet(&player_state) == PLAYER_IN_SHOT)
        return;

    const GroundHit *hit = 0;

    if (message)
        hit = message->hit;
    if (RS_playerStateGet(&player_state) == PLAYER_FALLS) {
        if (RS_getDamageState() != DAMAGE_FALLS)
            return;
        if (RS_isNearZero(RS_getTransform()->speed) || RS_getTransform()->speed < RS_getConfigMinSpeed() * 0.5f) {
            RS_destroy(hit, message);
            return;
        }
        if (RS_canBounceWhenFalling() && hit && (hit->kind == HIT_KIND_LANDSCAPE || hit->kind == HIT_KIND_TILE) && !RS_isNearZero(RS_getTransform()->speed)
            && RS_getTransform()->speed > RS_getConfigMinSpeed()) {
            for (unsigned int i = 0; i < RS_getForceCount(); i++) {
                if (forces[i].flags & FORCE_IS_ON && forces[i].kind == FORCE_KIND_FALL) {
                    float turn_speed = -RS_randRange(200.0f, 400.0f) * (RS_getSpeedPart() + 1.0f);
                    Vec3 way = RS_getTransform()->velocity;

                    RS_vec3Normalize(&way);
                    if (RS_abs(way.RS_dot(hit->normal)) >= 0.95f) {
                        RS_destroy(hit, message);
                        return;
                    }
                    if (RS_canSpinWhenFalling() && RS_abs(forces[i].RS_getTurnSpeed()) > 100.0f) {
                        forces[i].flags &= ~FORCE_LOOKS_AHEAD;
                        RS_vec3Cross(&way, &way, &hit->normal);
                        RS_vec3Normalize(&way);
                        forces[i].RS_setTurn(way, turn_speed, 0);
                    } else {
                        forces[i].flags &= ~FORCE_TURNS;
                    }
                    break;
                }
            }
            RS_setDeathTimeLeft(RS_getDefaultDeathTime());
            return;
        }
        if (!RS_keepsFallingAfterHit(message))
            RS_destroy(hit, message);
        return;
    }

    Vec3 place;

    RS_getInput()->RS_ignoreHeldButtons();
    RS_speechQueueRemoveSpeaker(1);
    RS_speechStopSpeaker(1);
    RS_playerStateSet(&player_state, PLAYER_FALLS);
    RS_setDeathTimeLeft(RS_getDefaultDeathTime());
    RS_setDeathTime(0.0f);
    RS_rumbleStart(rumble, RUMBLE_DESTROYED);

    kind = RS_getDeathKind(message, kind, &place);
    switch (kind) {
    case 2:
        RS_startDeathFall(hit);
        break;
    case 4: {
        RS_destroy(hit, message);
        RS_setDeathTimeLeft(1.0f);

        float unk_value = 0.5f;

        if (!RS_livesGet(&player_lives, player))
            unk_value = 0.0f;
        player_manager->RS_playerManagerFadePicture(-1, 0.5f, 0.5f, unk_value);
        break;
    }
    case 1:
    default:
        RS_destroy(hit, message);
        break;
    }

    const GroundHit *shown_hit = hit;

    if (is_on_foot == 1)
        shown_hit = 0;
    RS_getCameraManager()->RS_startDeathCamera(&place, shown_hit, kind);
    RS_hudHide(&game_hud, 1, player);
    RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_11, 0);
    if (RS_getPassenger())
        RS_getPassenger()->RS_onCarrierDeath(hit, kind, &place);
    if (!RS_livesGet(&player_lives, player))
        RS_dataManPreload(0);
}

// The player sits on the object of another one who has no health left: he falls with him.
void PLAYER::RS_onCarrierDeath(const GroundHit *hit, int kind, const Vec3 *place)
{
    if (RS_getCarrier() && RS_playerStateGet(&RS_getCarrier()->player_state) == PLAYER_FALLS) {
        const GroundHit *shown_hit = hit;

        RS_getInput()->RS_ignoreHeldButtons();
        RS_playerStateSet(&player_state, PLAYER_FALLS);
        RS_setDamageState(kind);
        RS_setDeathTimeLeft(RS_getDefaultDeathTime());
        RS_setDeathTime(0.0f);
        RS_rumbleStart(rumble, RUMBLE_DESTROYED);
        if (is_on_foot == 1)
            shown_hit = 0;
        RS_getCameraManager()->RS_startDeathCamera(place, shown_hit, kind);
        RS_hudHide(&game_hud, 1, player);
        RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_11, 0);
    }
}

// The time that the player falls, or waits after he was destroyed, is over.
void PLAYER::RS_endDeath()
{
    RS_playerStateSet(&player_state, PLAYER_IS_DESTROYED);
    player_flags &= ~PLAYER_FLAG_IS_HIDDEN;
    RS_resetValues(PLAYER_RESET_RUMBLE, 0);
    RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_12, 0);
    if (!RS_livesGet(&player_lives, player)) {
        if (is_on_foot == 1)
            RS_takeObjectTypes(1);
        else
            RS_takeObjectTypes(0);
    }
    if (RS_getPassenger())
        RS_getPassenger()->RS_endDeath();
    PDLManager::RS_deleteAttached(RS_getObject()->handle);
}

// The player is destroyed: his object explodes, the force that let it fall ends, and it stands still. hit: what he ran into, or 0.
void PLAYER::RS_destroy(const GroundHit *hit, Message *)
{
    if (RS_getDamageState() == DAMAGE_FALLS)
        RS_setDeathTimeLeft(RS_getDefaultDeathTime());

    Sphere sphere;

    RS_getObject()->RS_calcSphere(&sphere); // the result is not used

    Message message;

    RS_initMessage(message);
    if (hit) {
        message.sender_handle = message.shot_handle = hit->object_handle;
        message.direction = 0;
        message.hit = hit;
        if (hit->hit_part == 0)
            message.type = MESSAGE_CLOSE_HIT;
        else
            message.type = MESSAGE_FLAK;
    }
    PDLManager::RS_stopAttached(RS_getObject()->handle);
    RS_getObject()->RS_destroyed(&message);
    RS_setVelocity(zero_vector);
    RS_setDamageState(DAMAGE_DESTROYED);
    RS_rumbleStart(rumble, RUMBLE_DESTROYED);
    player_flags |= PLAYER_FLAG_IS_HIDDEN;
    RS_takeObjectTypes(0);
    for (unsigned int i = 0; i < RS_getForceCount(); i++) {
        if (forces[i].flags & FORCE_IS_ON && forces[i].kind == FORCE_KIND_FALL)
            forces[i].flags &= ~FORCE_IS_ON;
    }
}

// Destructor of a force on a player: takes everything back that it does.
PLAYERforce::~PLAYERforce()
{
    RS_reset();
}

// How fast he turns, to either side.
static inline float RS_randSpin(float low, float high)
{
    float speed = RS_randRange(low, high);

    return RS_randFloat() <= 0.5f ? -speed : speed;
}

// The player begins to fall because he was shot down. If he moves, a force pulls him down, and in most cases it also turns him around his own axis.
// If he hardly moves, it turns his velocity around instead (FORCE_TURNS_BACK).
void PLAYER::RS_createFallForce()
{
    PLAYERforce force;

    force.RS_reset();
    force.kind = FORCE_KIND_FALL;
    force.RS_setFlags(FORCE_IS_ENDLESS);

    Vec3 down;

    down.RS_setScaled(RS_getUpTransform()->rotation[1], -1.0f);
    if (RS_abs(RS_getTransform()->speed) > 1.0f) {
        force.RS_setPull(down, -0.1f);
        force.RS_setPushStrength(19.6f);
        if (RS_canSpinWhenFalling() && RS_randFloat() > 0.2f) {
            float speed = RS_randSpin(145.0f, 200.0f);

            // He is not on his back: often slower.
            if (RS_getTransform()->rotation[1].RS_dot(RS_getUpTransform()->rotation[1]) >= 0.5f && RS_randFloat() >= 0.5f)
                speed = RS_randSpin(45.0f, 90.0f);
            force.RS_setTurn(z_vector, speed, 1);
        }
        force.RS_setFlags(FORCE_LOOKS_AHEAD);
    } else {
        force.RS_setFlags(FORCE_TURNS_BACK);
    }
    force.RS_setFlags(FORCE_KEEPS_SPEED | FORCE_NO_TURN);
    RS_addForce(&force);
}

// The player falls, for one frame, or waits after he was destroyed. That ends after a while, or when he presses one of two buttons.
void PLAYER::RS_updateDeath(float seconds)
{
    player_flags |= 4;
    if (RS_getCarrier()) {
        RS_setDeathTimeLeft(RS_getCarrier()->RS_getDeathTimeLeft());
        RS_setDeathTime(RS_getCarrier()->RS_getDeathTime());
        return;
    }
    if (RS_getDamageState() == DAMAGE_DESTROYED) {
        RS_setVelocity(zero_vector);
        player_flags |= 2;
    }
    RS_setDeathTimeLeft(RS_getDeathTimeLeft() - seconds);
    RS_setDeathTime(RS_getDeathTime() + seconds);
    if (RS_getDeathTime() >= 2.0f && RS_getInput()->RS_isPadPressed(PAD_BUTTON_A | PAD_BUTTON_B)) {
        RS_endDeath();
        return;
    }
    if (RS_getDeathTimeLeft() <= 0.0f || RS_getDeathTime() > 5.0f) {
        if (RS_getDamageState() != DAMAGE_DESTROYED)
            RS_destroy(0, 0);
        else
            RS_endDeath();
    }
}

// The player's health for one frame: the time in which nothing can harm him goes by, an ion weapon that has switched his ship off loses its effect, and the
// display shows it.
void PLAYER::RS_updateHealth(float seconds)
{
    if (!RS_playerStateGet(&player_state)) {
        if (RS_getInvulnerableTime() > 0.0f) {
            float time_left = RS_getInvulnerableTime() - seconds;

            if (time_left < 0.0f)
                time_left = 0.0f;
            RS_setInvulnerableTime(time_left);
        }
        body_turn_wait -= seconds;
        if (body_turn_wait < 0.0f)
            body_turn_wait = 0.0f;
    }
    if (ion_off_time_left > 0.0f) {
        float sparks_end = RS_getConfig()->ion_off_time - 0.5f;

        if (ion_off_time_left > sparks_end) {
            ion_off_time_left -= seconds;
            if (ion_off_time_left <= sparks_end)
                RS_removeIonSparks(PLAYER_SPARKS_ION);
        } else {
            ion_off_time_left -= seconds;
        }
        if (ion_off_time_left <= 0.0f) {
            ion_off_time_left = 0.0f;
            RS_getObject()->object_flags &= ~OBJECT_ION_DISABLED;
            RS_getObject()->RS_ionEnded();
            RS_removeIonSparks(PLAYER_SPARKS_ION);
        }
    }
    RS_healthDisplaySetHealth(&health_display_switch, player, RS_getHealthPart(), RS_getTransform());
    if (RS_getHealth() > 0.0f) {
        RS_getHealth();
        RS_getConfig();
    }
}

// The player's targeting computer comes on, and he looks out of the cockpit for it.
void PLAYER::RS_startTargetingComputer(int kind)
{
    if (!is_view_on || (kind != targeting_kind && kind != 1)) {
        is_view_on = 1;
        targeting_kind = kind;
        RS_targetDisplaySetMode(&target_display_switch, player, kind);
        if (!RS_getCameraManager()->RS_isInCockpitView()) {
            RS_getCameraManager()->RS_toggleCockpit(0);
            was_inside_view = 0;
        } else {
            was_inside_view = 1;
        }
        RS_getCameraManager()->RS_startCockpitCamera();
    }
}

// The player's targeting computer goes off. He looks from outside again if he did when it came on (with is_now only if looks_outside is set too). The display
// goes away at once if is_now is set or if he looks from outside then.
void PLAYER::RS_endTargetingComputer(int is_now, int looks_outside)
{
    if (!is_view_on) {
        if (is_now && RS_targetDisplayIsMoving(&target_display_switch, player))
            RS_targetDisplayTurnOff(&target_display_switch, player, 1);
    } else {
        is_view_on = 0;
        targeting_kind = 0;
        if (!was_inside_view && (!is_now || looks_outside))
            RS_getCameraManager()->RS_toggleCockpit(1);

        int fades = RS_getCameraManager()->RS_isInCockpitView();

        if (is_now)
            fades = 0;
        RS_targetDisplayTurnOff(&target_display_switch, player, fades ^ 1);
    }
}

// Switches the player's targeting computer on or off with its button, for one frame.
void PLAYER::RS_updateTargetingComputer()
{
    if (!RS_canUseTargetingComputer()) {
        if (is_view_on)
            RS_endTargetingComputer(1, 0);
        return;
    }
    if (RS_playerStateGet(&player_state)) {
        if (is_view_on)
            RS_endTargetingComputer(1, 0);
        else if (RS_targetDisplayIsOn(&target_display_switch, player) && !RS_targetDisplayIsMoving(&target_display_switch, player))
            RS_targetDisplayTurnOff(&target_display_switch, player, 1);
        return;
    }
    if (targeting_button_toggles) {
        if (RS_getInput()->RS_getButton(BUTTON_TARGETING) != 0.0f) {
            if (!is_view_on)
                RS_startTargetingComputer(1);
            else
                RS_endTargetingComputer(0, 0);
            return;
        }
    } else if (!RS_targetDisplayIsMoving(&target_display_switch, player)) {
        if (RS_getInput()->RS_getButton(BUTTON_TARGETING) != 0.0f) {
            if (!is_view_on) {
                RS_startTargetingComputer(1);
                return;
            }
        } else if (is_view_on && targeting_kind != 2) {
            RS_endTargetingComputer(0, 0);
            return;
        }
    }
    if (is_view_on && !RS_getCameraManager()->RS_isInCockpitView())
        RS_endTargetingComputer(1, 0);
}

// The player starts to aim his bombs: with his targeting computer if he looks out of the cockpit, else with a camera of its own.
void PLAYER::RS_startBombView()
{
    if (!RS_getCameraManager()->RS_isBombActive()) {
        if (RS_getCameraManager()->RS_isInCockpitView())
            RS_startTargetingComputer(2);
        else
            RS_getCameraManager()->RS_startBombCamera();
    }
}

// The player no longer aims his bombs.
void PLAYER::RS_endBombView()
{
    if (RS_getCameraManager()->RS_isBombActive() || RS_getCameraManager()->active_kind == PLAYER_CAMERA_BOMB)
        RS_getCameraManager()->RS_endBombCamera();
    else if (targeting_kind == 2)
        RS_endTargetingComputer(0, 0);
}

// The player stops: a camera shot shows him, the game is paused, or a versus mode is over. His weapons and the HUD go away.
void PLAYER::RS_stopPlaying()
{
    PlayerStates *states = &player_state;

    RS_getInput()->RS_ignoreHeldButtons();
    RS_takeObjectTypes(0);
    if (RS_playerStateGet(states) == PLAYER_CHANGES_CRAFT)
        RS_playerStateSet(states, PLAYER_WAITS);
    else if (RS_playerStateGet(states) == PLAYER_TAKES_OFF)
        RS_finishCraftSwitch();
    RS_playerStateSet(&player_state, PLAYER_IN_SHOT);
    RS_hudHide(&game_hud, 1, player);
    RS_endTargetingComputer(1, 1);
    RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_11, 0);
    RS_resetValues(PLAYER_RESET_RUMBLE, 4);
}

// The player goes on after RS_stopPlaying.
void PLAYER::RS_resumePlaying(int resets_state)
{
    PlayerStates *states = &player_state;

    RS_getInput()->RS_ignoreHeldButtons();
    RS_giveObjectTypes();
    if (RS_playerStateGet(states) == PLAYER_IN_SHOT)
        RS_playerStateGoBack(states);
    RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_12, 0);
    if (RS_playerStateGet(states) == PLAYER_PLAYS || RS_playerStateGet(states) == PLAYER_STARTS) {
        RS_hudShow(&game_hud, 1, player);
        RS_targetCompSetTapFlag(&target_computer_switch, player, 0, 1);
    }
    RS_resetValues(PLAYER_RESET_RUMBLE, 4);
    if (resets_state)
        RS_resetActorState(4);
}

// Starts a special camera shot: of an object such as an AT-AT that falls, of another player, or of something that a player on foot does.
void PLAYER::RS_startCameraShot(int kind, int target_handle, float seconds, const Transform *place)
{
    if (shot_state != PLAYER_SHOT_NONE)
        return;

    int stops = 1;

    switch (kind) {
    case PLAYER_SHOT_OBJECT: {
        WObject *object = RS_handleResolve(target_handle);

        if (!object)
            return;

        int direction_count = 4;

        RS_resetValues(PLAYER_RESET_RUMBLE, 4);

        float distance = object->RS_getSphere()->radius * 2.0f;
        OBJaTATAI *walker = dynamic_cast<OBJaTATAI *>(object);

        // One that falls ahead is always seen from the same side.
        if (walker && !walker->fall_kind) {
            direction_count = 1;
            distance *= 1.3f;
        }

        const Transform &transform = object->transform;
        Vec3 camera_place;
        Matrix34 matrix;
        Matrix34 inverse;
        Vec3 offset;

        camera_place.RS_setScaled(transform.rotation[2], distance);
        RS_rotateAroundAxisDeg(camera_place, camera_place, y_vector, RS_randIntMax(direction_count) * 90.0f - 45.0f);
        camera_place.RS_add(transform.position);
        camera_place.u.values[1] = RS_groundFindHeightNear(&camera_place, 0, 0) + 10.0f;
        Mtx43ToMtxScaled(&transform, matrix);
        RS_mtxInverse(inverse, matrix);
        PSMTXMultVec(&offset, inverse, &camera_place);
        if (walker) {
            // Not on the side that it falls to.
            switch (walker->fall_kind) {
            case 1:
                if (offset.u.values[0] > 0.0f)
                    offset.u.values[0] = -offset.u.values[0];
                break;
            case 2:
                if (offset.u.values[0] < 0.0f)
                    offset.u.values[0] = -offset.u.values[0];
                break;
            }
        }
        PSMTXMultVec(&camera_place, matrix, &offset);

        Vec3 target_offset;

        target_offset.RS_set(0.0f, object->RS_getSphere()->radius * 0.5f, 0.0f);
        shot_camera_id = RS_getCameraManager()->RS_createShotCamera(target_handle, &offset, &target_offset)->id;
        break;
    }
    case PLAYER_SHOT_CUTSCENE: {
        if (!is_on_foot) {
            stops = 1;
            break;
        }
        RS_getInput()->RS_ignoreHeldButtons();
        RS_resetActorState(1);
        RS_putOnGround(0, 0.0f);

        LegIK *legs = dynamic_cast<LegIK *>(RS_getObject());

        if (legs) {
            legs->last_height = RS_getTransform()->position.u.values[1];
            legs->height_offset = 0.0f;
        }
        RS_playerStateSet(&player_state, PLAYER_IN_SHOT);
        stops = 0;
        RS_hudHide(&game_hud, 1, player);
        RS_endTargetingComputer(1, 1);
        RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_11, 0);
        RS_resetValues(PLAYER_RESET_RUMBLE, 4);
        break;
    }
    case PLAYER_SHOT_ANIMATION: {
        if (RS_playerStateGet(&player_state) == PLAYER_IS_DESTROYED || RS_playerStateGet(&player_state) == PLAYER_FALLS)
            return;

        PLAYERactor *actor = dynamic_cast<PLAYERactor *>(this);

        RS_getInput()->RS_ignoreHeldButtons();
        RS_resetActorState(1);
        if (place) {
            Vec3 way;

            way.RS_setDifference(place->position, RS_getTransform()->position);
            if (!RS_isNear(way, zero_vector)) {
                float length = RS_vec3Normalize(&way);
                Matrix34 matrix;
                Vec3 new_place;

                Mtx43ToMtxScaled(RS_getTransform(), matrix);
                RS_getClsnHandler()->RS_moveInDirection(matrix, &way, length, &new_place, 1);
                RS_setPosition(new_place);
            } else {
                RS_setPositionFromTransform(*place);
            }
            RS_setRotationFromTransform(place);
        }
        RS_putOnGround(0, 0.0f);

        LegIK *legs = dynamic_cast<LegIK *>(RS_getObject());

        if (legs) {
            legs->last_height = RS_getTransform()->position.u.values[1];
            legs->height_offset = 0.0f;
        }
        RS_playerStateSet(&player_state, PLAYER_IN_SHOT);
        stops = 0;
        RS_hudHide(&game_hud, 1, player);
        RS_endTargetingComputer(1, 1);
        RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_11, 0);
        RS_resetValues(PLAYER_RESET_RUMBLE, 4);
        RS_setActorState(ACTOR_IN_SHOT);
        RS_astPlay(*RS_playerGetAnimation(), actor->RS_getCharacter()->RS_getPlaceBombAnimation(), 1.0f, 16);
        break;
    }
    }
    if (stops)
        RS_stopPlaying();
    shot_state = kind;
    camera_shot_time_left = seconds;
    RS_setShotEnd(place);
}

// The special camera shot that RS_startCameraShot started is over. The player goes on, at another place if it gave one.
void PLAYER::RS_endCameraShot()
{
    CAMERA *camera = RS_cameraManagerFindCamera(current_camera_manager, shot_camera_id);

    if (camera) {
        camera->RS_setPriority(0);
        shot_camera_id = -1;
    }
    if (RS_getShotEnd() && shot_state != PLAYER_SHOT_ANIMATION)
        player_manager->RS_getInfo(player)->RS_moveTo(RS_getShotEnd(), 1, 0);
    if (shot_state == PLAYER_SHOT_ANIMATION) {
        if (RS_getCameraManager()->RS_getActiveCamera())
            RS_getCameraManager()->RS_getActiveCamera()->lens.is_letterboxed = 0;
    }
    RS_resumePlaying(1);
    if (shot_state == PLAYER_SHOT_OBJECT && is_on_foot == 1) {
        RS_getInput()->RS_releaseAll(1);
        RS_getInput()->RS_ignoreHeldButtons();

        PLAYERactor *actor = dynamic_cast<PLAYERactor *>(this);

        actor->RS_setWeaponButtons(0, 1);
    }
    if (shot_state == PLAYER_SHOT_START) {
        CAMERAviewport *viewport = current_camera_manager->viewports[RS_getCameraManager()->viewport_index];

        viewport->is_view_held = 0;
        RS_cameraViewportSetUpdatesLetterbox(viewport, 0);
        current_camera_manager->viewports[RS_getCameraManager()->viewport_index]->updates_letterbox = 0;
    }
    shot_state = PLAYER_SHOT_NONE;
}

// The special camera shot of the player, for one frame. It ends after its time, or when his animation is over.
void PLAYER::RS_updateCameraShot(float seconds)
{
    if (shot_state == PLAYER_SHOT_NONE)
        return;
    if (shot_state == PLAYER_SHOT_CUTSCENE) {
        RS_getCameraManager()->RS_update(seconds);
    } else if (shot_state == PLAYER_SHOT_ANIMATION) {
        if (RS_getCameraManager()->RS_getActiveCamera())
            RS_getCameraManager()->RS_getActiveCamera()->lens.is_letterboxed = 1;
        if (RS_astGetProgress(RS_playerGetAnimation()) >= 1.0f)
            RS_endCameraShot();
    } else if (shot_state != PLAYER_SHOT_START) {
        camera_shot_time_left -= seconds;
        if (camera_shot_time_left <= 0.0f)
            RS_endCameraShot();
    }
}

// Whether the player goes on falling after this hit: only one of a weapon or an explosion lets him.
int PLAYER::RS_keepsFallingAfterHit(Message *message)
{
    if (!message)
        return 0;
    switch (message->type) {
    case MESSAGE_LASER_HIT:
    case MESSAGE_ION_HIT:
    case MESSAGE_ROCKET_HIT:
    case MESSAGE_EXPLOSION:
        return 1;
    default:
        return 0;
    }
}

extern "C" {

void fn_7F4375B4(PLAYER *,  Message *)
{
}

}

// Something has hit the one that the player sits on. Returns the health of the player.
int PLAYER::RS_onCarrierHit(Message *message, int, int)
{
    RS_rumbleStartForHit(rumble, message);
    RS_getObject()->RS_showHit(message);
    return (int)RS_getHealth();
}

// The player does not fall, and does not wait to start again.
void PLAYER::RS_resetDeath(int)
{
    RS_setDeathTimeLeft(0.0f);
    RS_setDeathTime(0.0f);
}

// What happens when the player has no health left, and where.
int PLAYER::RS_getDeathKind(const Message *, int kind, Vec3 *place)
{
    *place = RS_getTransform()->position;
    return kind ? kind : RS_getDefaultDeathKind();
}

// The player and the one who sits on his object are destroyed, and their controllers shake.
void PLAYER::RS_destroyAtOnce(int unk_r4, int unk_r5)
{
    RS_playerStateSet(&player_state, PLAYER_IS_DESTROYED);
    RS_rumbleStart(rumble, RUMBLE_DESTROYED);
    if (RS_getPassenger())
        RS_getPassenger()->RS_destroyAtOnce(unk_r4, unk_r5);
}

// The player falls with fire and smoke behind him. If he does already, he is destroyed.
void PLAYER::RS_startDeathFall(const GroundHit *hit)
{
    if (RS_getDamageState() == DAMAGE_FALLS) {
        RS_setDeathTimeLeft(2.0f);
        RS_destroy(hit, 0);
    } else {
        RS_createFallForce();
        RS_setDamageState(DAMAGE_FALLS);
        RS_eventPlayAtObject(*RS_getObject(), "VFX_playerDeathFireSmoke");
    }
}

// Sets whether locks are made in the targeting computer of the player. Never for one on foot or on a speeder bike.
void RS_playerSetTargetLocking(PLAYER *player, int is_locking)
{
    if (player->is_on_foot == 1 || dynamic_cast<PLAYERcraftBikeBase *>(player))
        is_locking = 0;
    if (!is_locking)
        player->RS_getInput()->RS_setUseOtherButtons(BUTTON_TARGETING, 0);
    else
        player->RS_getInput()->RS_setUseOtherButtons(BUTTON_TARGETING, 1);
    player->targeting_button_toggles = is_locking;
    RS_targetDisplaySetLocking(&target_display_switch, player->player, is_locking);
}

// Whether the player may switch his targeting computer on: he may look out of the cockpit, and the level does not forbid it.
int PLAYER::RS_canUseTargetingComputer()
{
    if (!RS_getCameraManagerConst()->RS_canUseCockpit() || player_manager->RS_getInfo(player)->has_no_inside_view)
        return 0;
    return 1;
}

// Sets where the player is after a special camera shot. place 0: he stays where he was.
void RS_playerSetShotEnd(PLAYER *player, const Transform *place)
{
    if (place) {
        player->shot_end = *place;
        player->has_shot_end = 1;
    } else {
        player->has_shot_end = 0;
    }
}
