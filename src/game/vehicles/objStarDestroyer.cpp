// The classes OBJsdShieldGen, OBJsdComDeck, OBJstarDestroyer, OBJstarDestroyerAI, OBJsdSmallGunWeapons and more.

class type_info;
#pragma implementation "OBJsdShieldGen"
#pragma implementation "OBJsdComDeck"
#pragma implementation "OBJstarDestroyer"
#pragma implementation "OBJstarDestroyerAI"
#pragma implementation "OBJsdSmallGunWeapons"
#pragma implementation "OBJsdSmallGun"
#pragma implementation "OBJsdSmallGunAI"
#pragma implementation "OBJcrashedStarDestroyer"
#pragma implementation "OBJcrashedStarDestroyerAI"
#pragma implementation "OBJsdBombTarget"
#pragma implementation "OBJsdBombTargetAI"

#include "asteroids/asteroid_field.h"
#include "audio/events.h"
#include "characters/character.h"
#include "effects/engine_glow.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "level_data/object_create.h"
#include "levels/level_numbers.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_health.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "vehicles/sd_bomb_target.h"
#include "vehicles/star_destroyer.h"
#include "vehicles/star_destroyer_setup.h"

extern const EngineGlows star_destroyer_engine_glows;
extern const LaserParams sd_small_gun_laser_params;
extern const SalvoShotParams sd_small_gun_shot_params;
extern const float sd_small_gun_aim_limit;

// Removes what belongs to a star destroyer: the noise of its engines, the objects on it and its model.
void OBJstarDestroyer::RS_free()
{
    int i;

    RS_eventTurnOffAtObject(*this, "stardestroyer_engine");
    for (i = 0; i < 4; i++) {
        if (RS_handleResolve(part_handles[i]))
            RS_objectRemoveByHandle(part_handles[i]);
    }
    for (i = 0; i < 8; i++) {
        if (RS_handleResolve(ion_cannon_handles[i]))
            RS_objectRemoveByHandle(ion_cannon_handles[i]);
    }
    for (i = 0; i < 42; i++) {
        if (RS_handleResolve(small_gun_handles[i]))
            RS_objectRemoveByHandle(small_gun_handles[i]);
    }
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

// Remembers in the saved game which ion cannons and which of the small guns of a star destroyer are destroyed: the crashed one in the next level
// lacks them (OBJcrashedStarDestroyerAI::RS_update).
void RS_starDestroyerSaveLosses(OBJstarDestroyer *ship)
{
    unsigned int i;
    int is_lost;
    int handle;
    R3Object *object;

    // A gun is lost if it has no object any more, or one without health.
    for (i = 0; i < 8; i++) {
        handle = ship->ion_cannon_handles[i];
        is_lost = handle == NO_HANDLE || !(object = RS_handleToObject(handle)) || object->health <= 0;
        RS_profileSetDestroyerGunLost(&current_saved_game, i, is_lost);
    }
    for (i = 0; saved_small_gun_numbers[i] != 255; i++) {
        handle = ship->small_gun_handles[saved_small_gun_numbers[i] - 1];
        is_lost = handle == NO_HANDLE || !(object = RS_handleToObject(handle)) || object->health <= 0;
        RS_profileSetDestroyerGunLost(&current_saved_game, i + 8, is_lost);
    }
    if (current_saved_game.is_changed)
        RS_saveWrite(&current_saved_game);
}

// Hides it or shows it again, with all objects that belong to it. In a cutscene these stay as they are.
void OBJstarDestroyer::RS_setHidden(int is_hidden, int is_in_cutscene)
{
    unsigned int i;
    R3Object *object;

    CSObjServices::RS_setHidden(is_hidden, is_in_cutscene);
    if (is_in_cutscene)
        return;

    if (is_hidden) {
        for (i = 0; i < 4; i++) {
            object = RS_handleToObject(part_handles[i]);
            if (object && !object->RS_isHidden()) {
                object->RS_setHidden(1, is_in_cutscene);
                object->RS_hide(1);
            }
        }
        for (i = 0; i < 8; i++) {
            object = RS_handleToObject(ion_cannon_handles[i]);
            if (object && !object->RS_isHidden()) {
                object->RS_setHidden(1, is_in_cutscene);
                object->RS_hide(1);
            }
        }
        for (i = 0; i < 42; i++) {
            object = RS_handleToObject(small_gun_handles[i]);
            if (object && !object->RS_isHidden()) {
                object->RS_hide(1);
                object->RS_setHidden(1, is_in_cutscene);
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            object = RS_handleToObject(part_handles[i]);
            if (object && object->RS_isHidden()) {
                object->RS_hide(0);
                object->RS_setHidden(0, is_in_cutscene);
            }
        }
        for (i = 0; i < 8; i++) {
            object = RS_handleToObject(ion_cannon_handles[i]);
            if (object && object->RS_isHidden()) {
                object->RS_hide(0);
                object->RS_setHidden(0, is_in_cutscene);
            }
        }
        for (i = 0; i < 42; i++) {
            object = RS_handleToObject(small_gun_handles[i]);
            if (object && object->RS_isHidden()) {
                object->RS_setHidden(0, is_in_cutscene);
                object->RS_hide(0);
            }
        }
    }
}

// Sets up a star destroyer that the computer flies: makes the objects that belong to it, and what looks for the asteroids in front of it.
void OBJstarDestroyerAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_starDestroyerSetUp(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_modelInstanceUpdatePose(model_handle);

    unsigned int cannons = RS_l3dFindByClass(L3D_CLASS_GUN_56, 0);
    if (RS_l3dObjectFromHandle(cannons)) {
        RS_objectsCreateAtNodes(ion_cannon_handles, cannons, model_handle, &transform, star_destroyer_ion_cannon_nodes, 8);
        for (int i = 0; i < 8; i++) {
            OBJsdIonCannon *cannon = dynamic_cast<OBJsdIonCannon *>(RS_handleToObject(ion_cannon_handles[i]));
            if (cannon)
                cannon->ship_handle = WObject::handle;
        }
    }

    OBJsdShieldGen *part;

    part_handles[0] = RS_objectCreateAtNode(((L3DstarDestroyer *)l3d_obj)->parts[0], model_handle, &transform, star_destroyer_part_nodes[0]);
    part = (OBJsdShieldGen *)RS_handleResolve(part_handles[0]);
    if (part)
        part->generator_number = 0;
    part_handles[1] = RS_objectCreateAtNode(((L3DstarDestroyer *)l3d_obj)->parts[1], model_handle, &transform, star_destroyer_part_nodes[1]);
    part = (OBJsdShieldGen *)RS_handleResolve(part_handles[1]);
    if (part)
        part->generator_number = 1;
    part_handles[2] = RS_objectCreateAtNode(((L3DstarDestroyer *)l3d_obj)->parts[2], model_handle, &transform, star_destroyer_part_nodes[2]);
    part = (OBJsdShieldGen *)RS_handleResolve(part_handles[2]);
    if (part)
        part->generator_number = 2;
    part_handles[3] = RS_objectCreateAtNode(((L3DstarDestroyer *)l3d_obj)->parts[3], model_handle, &transform, star_destroyer_part_nodes[3]);
    RS_objectsCreateAtNodes(small_gun_handles, ((L3DstarDestroyer *)l3d_obj)->small_guns, model_handle, &transform,
                            star_destroyer_small_gun_nodes, 42);

    asteroids = new AsteroidTrackers;
    asteroids->RS_make(10, 2000.0f, 1000.0f, GRP_AI_REBEL_CRAFTS);

    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_CAM_COLLIDES);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_objectRemoveType(this, GRP_AIMING_AID_TEAM_1);
    RS_objectRemoveType(this, GRP_AIMING_AID_TEAM_2);
    RS_objectRemoveType(this, GRP_AIMING_AID_TEAM_3);
    RS_objectRemoveType(this, GRP_AIMING_AID_TEAM_4);
}

// Updates a star destroyer that the computer flies for one frame: its engines, its AI, the objects that belong to it and the search for asteroids.
void OBJstarDestroyerAI::RS_update()
{
    RS_updateEngine(frame_seconds);
    if (!RS_csServicesIsPlaying(&current_game->cutscenes))
        RS_aiUpdate(frame_seconds);
    RS_objectsMoveToNodes(ion_cannon_handles, model_handle, &transform, star_destroyer_ion_cannon_nodes, 8);
    RS_objectsMoveToNodes(small_gun_handles, model_handle, &transform, star_destroyer_small_gun_nodes, 42);
    RS_objectsMoveToNodes(part_handles, model_handle, &transform, star_destroyer_part_nodes, 4);
    if (asteroids)
        asteroids->RS_update(&transform.position, &transform.rotation[2], frame_seconds);
    RS_starDestroyerBurnPlayers(this);
}

// An event of the level's script for a star destroyer: 0 lets all of its guns stop firing. The others choose how the targeting computer shows one of its
// ion cannons: 1 not at all, 2 and 3 in one of two ways (RS_objectSetAiMode).
void OBJstarDestroyerAI::RS_userEvent(unsigned int event, int unk_cannon, float)
{
    unsigned int cannon = unk_cannon;
    unsigned int i;
    R3Object *object;
    AI *ai;

    switch (event) {
    case 0:
        for (i = 0; i < 8; i++) {
            if (ion_cannon_handles[i] != NO_HANDLE) {
                object = RS_handleToObject(ion_cannon_handles[i]);
                if (object) {
                    ai = dynamic_cast<AI *>(object);
                    if (ai)
                        RS_aiFireStop(ai->RS_aiGetWeapons());
                }
            }
        }
        for (i = 0; i < 42; i++) {
            if (small_gun_handles[i] != NO_HANDLE) {
                object = RS_handleToObject(small_gun_handles[i]);
                if (object) {
                    ai = dynamic_cast<AI *>(object);
                    if (ai)
                        RS_aiFireStop(ai->RS_aiGetWeapons());
                }
            }
        }
        break;
    case 1:
    case 2:
    case 3:
        if (cannon < 8 && ion_cannon_handles[cannon] != NO_HANDLE) {
            object = RS_handleToObject(ion_cannon_handles[cannon]);
            if (object)
                RS_objectSetAiMode(object, event == 1 ? 0 : event == 2 ? 2 : 1);
        }
        break;
    }
}

// Damages the players who come nearer than 100 to one of its three large engines: 120 per second.
void RS_starDestroyerBurnPlayers(OBJstarDestroyer *ship)
{
    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        PLAYER *player = player_manager->RS_getPlayer(i);

        if (player) {
            for (unsigned int j = 0; j < 3; j++) {
                Vec3 way;
                Vec3 engine;

                RS_modelGetNodePosition(&engine, ship->model_handle, &ship->transform, star_destroyer_engine_nodes[j]);
                way.RS_setDifference(player->RS_getTransform()->position, engine);
                if (RS_vec3Length(&way) <= 100.0f) {
                    float damage = frame_seconds * 120.0f;
                    Message message;

                    RS_initMessage(message);
                    message.sender_handle = ship->WObject::handle;
                    message.side = ship->affiliation;
                    message.shot_handle = NO_HANDLE;
                    message.damage = (int)damage;
                    message.hit = 0;
                    message.type = 0;
                    message.direction = 0;
                    RS_objectSendMessageByHandle(&message, player->RS_getObject()->handle);
                    break;
                }
            }
        }
    }
}

// It can turn 90 degrees to each side.
static inline void RS_setTurnLimits(OBJturret *turret)
{
    turret->min_turn = -1.5707964f;
    turret->max_turn = 1.5707964f;
}

// Sets up a small gun of a star destroyer. It can turn 90 degrees to each side. In the second part of level 24, and in level 67, nobody of the other side attacks it
// or aims at it.
void OBJsdSmallGunAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    int part;

    node_names = &sd_small_gun_node_names;
    RS_initWeapons(this);
    OBJturret::RS_init(1, 2, 0);
    ::RS_setTurnLimits(this);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, -1);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);

    int level = RS_levelHistoryGet(&part, 0);
    if ((level == LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS || level == LEVEL_NUMBER_B_06_EXECUTOR) && part == 1 && RS_objectHasType(this, GRP_AI)) {
        RS_objectRemoveType(this, GRP_AI);
        RS_objectAddType(this, GRP_HARMLESS);
    }
}

// Updates a crashed star destroyer for one frame: its health is what its three bomb targets have left, in percent. Once they have lost 90, one of them stays as a
// wreck, the others are removed, and the ship counts as destroyed. When the ship is what the players shall destroy, its targets are that instead.
void OBJcrashedStarDestroyer::RS_update()
{
    int i;
    R3Object *object;
    OBJsdBombTarget *target;

    if (!is_destroyed) {
        if (target_mode == 1) {
            RS_objectSetAiMode(this, 0);
            for (i = 0; i < SD_BOMB_TARGET_COUNT; i++) {
                if (target_handles[i] != NO_HANDLE) {
                    object = RS_handleToObject(target_handles[i]);
                    if (object)
                        RS_objectSetAiMode(object, 1);
                }
            }
        }

        int damage = 0;
        for (i = 0; i < SD_BOMB_TARGET_COUNT; i++) {
            if (target_handles[i] != NO_HANDLE) {
                object = RS_handleToObject(target_handles[i]);
                if (object) {
                    target = dynamic_cast<OBJsdBombTarget *>(object);
                    if (target)
                        damage += target->stage * 10;
                }
            }
        }

        if (damage >= 90) {
            for (i = 0; i < SD_BOMB_TARGET_COUNT; i++) {
                if (target_handles[i] == NO_HANDLE)
                    continue;
                object = RS_handleToObject(target_handles[i]);
                if (!object)
                    continue;
                if (!is_destroyed) {
                    target = dynamic_cast<OBJsdBombTarget *>(object);
                    if (target) {
                        RS_sdBombTargetSetStage(target, SD_BOMB_TARGET_DESTROYED);
                        AI *ai = dynamic_cast<AI *>(target);
                        if (ai)
                            RS_aiRemoveFromSides(ai);
                        RS_objectSetAiMode(target, 0);
                        is_destroyed = 1;
                        continue;
                    }
                }
                RS_objectRemoveByHandle(target_handles[i]);
                target_handles[i] = NO_HANDLE;
            }
        }
        RS_objectSetHealth(this, 100 - damage, 0);
    } else {
        RS_objectSetHealth(this, 0, 0);
    }
}

static inline OBJsdBombTargetAI *RS_makeBombTarget(int priority)
{
    return new OBJsdBombTargetAI(priority);
}

// Sets up a crashed star destroyer: makes the objects on it and its three bomb targets. Its hull can be ground that people walk on.
void OBJcrashedStarDestroyerAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    int i;

    node_names = &crashed_star_destroyer_node_names;
    for (i = 7; i >= 0; i--)
        ion_cannon_handles[i] = NO_HANDLE;
    for (i = 13; i >= 0; i--)
        small_gun_handles[i] = NO_HANDLE;
    for (i = SD_BOMB_TARGET_COUNT - 1; i >= 0; i--)
        target_handles[i] = NO_HANDLE;
    is_destroyed = 0;
    RS_objectClearDrawFlags(this, 0, DRAW_ENGINES);
    RS_objectAddDrawFlags(this, 0, DRAW_SINKS);
    RS_aiInit(l3d_obj, AI_SETS_ALL, 0);
    RS_modelInstanceUpdatePose(model_handle);
    RS_modelInstanceChangeFlags(model_handle, 2, 0);

    unsigned int guns = RS_l3dFindByClass(L3D_CLASS_GUN_57, 0);
    if (RS_l3dObjectFromHandle(guns))
        RS_objectsCreateAtNodes(ion_cannon_handles, guns, model_handle, &transform, crashed_star_destroyer_ion_cannon_nodes, 8);
    RS_objectsCreateAtNodes(small_gun_handles, ((L3DcrashedStarDestroyer *)l3d_obj)->parts, model_handle, &transform,
                            crashed_star_destroyer_small_gun_nodes, 14);

    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    damages_hit_target = 0;
    damage_wait = 12;

    for (i = 0; i < SD_BOMB_TARGET_COUNT; i++) {
        OBJsdBombTargetAI *target = RS_makeBombTarget(priority);
        target->RS_init(this, i);
        target_handles[i] = target->RS_getHandle();
    }

    if (((L3DcrashedStarDestroyer *)l3d_obj)->plane != -1) {
        Vec3 corner_0;
        Vec3 corner_1;
        Vec3 corner_2;

        RS_modelGetNodePosition(&corner_0, model_handle, &transform, 22);
        RS_modelGetNodePosition(&corner_1, model_handle, &transform, 23);
        RS_modelGetNodePosition(&corner_2, model_handle, &transform, 24);
        RS_blokePlaneSet(&ai_shared, ((L3DcrashedStarDestroyer *)l3d_obj)->plane, &corner_0, &corner_1, &corner_2, WObject::handle);
    }
}

// Also damages what can't be damaged at the moment.
static inline void RS_damagePart(int handle, int damage, int sender, const Vec3 *direction)
{
    if (handle != NO_HANDLE) {
        R3Object *object = RS_handleToObject(handle);
        if (object) {
            Message message;

            message.RS_setHit(sender, 0, sender, 0, damage, direction, 0);
            if (object->object_flags & OBJECT_INVULNERABLE) {
                object->object_flags &= ~OBJECT_INVULNERABLE;
                RS_objectSendMessage(&message, object);
                object->object_flags |= OBJECT_INVULNERABLE;
            } else {
                RS_objectSendMessage(&message, object);
            }
        }
    }
}

// Updates a crashed star destroyer for one frame, with its AI. Its script runs when it is destroyed. The ion cannons and small guns that the player has destroyed
// in the level before (RS_starDestroyerSaveLosses) are destroyed here after some frames.
void OBJcrashedStarDestroyerAI::RS_update()
{
    int health = this->health;

    OBJcrashedStarDestroyer::RS_update();
    RS_aiUpdate(frame_seconds);
    if (health > 0 && this->health <= 0) {
        L3DpickupPart *part = AI::l3d_obj->RS_getPickupPart();
        if (part && part->pickup_script)
            RS_scriptRun(AI::l3d_obj->RS_getAddress(part->pickup_script), 1, AI::l3d_obj, AI::l3d_obj);
    }

    if (damage_wait > 0 && --damage_wait <= 0) {
        unsigned int i;

        for (i = 0; i < 8; i++) {
            if (RS_profileIsDestroyerGunLost(&current_saved_game, i))
                RS_damagePart(ion_cannon_handles[i], 10000, NO_HANDLE, 0);
        }
        for (i = 0; i < 14; i++) {
            if (RS_profileIsDestroyerGunLost(&current_saved_game, i + 8))
                RS_damagePart(small_gun_handles[i], 10000, NO_HANDLE, 0);
        }
    }
}

// A bomb has hit one of the targets of a crashed star destroyer. It damages the target with the least damage, or the one that it has hit if damages_hit_target is set.
int RS_crashedStarDestroyerPassOnHit(OBJcrashedStarDestroyerAI *ship, Message *message, int target_handle)
{
    OBJsdBombTargetAI *target;
    R3Object *object;

    if (ship->damages_hit_target) {
        object = RS_handleToObject(target_handle);
        if (!object || !(target = dynamic_cast<OBJsdBombTargetAI *>(object)))
            target = 0;
    } else {
        int least_damage = 0;

        target = 0;
        for (int i = 0; i < SD_BOMB_TARGET_COUNT; i++) {
            if (ship->target_handles[i] != NO_HANDLE) {
                object = RS_handleToObject(ship->target_handles[i]);
                if (object) {
                    OBJsdBombTargetAI *other = dynamic_cast<OBJsdBombTargetAI *>(object);
                    if (other) {
                        int damage = other->stage * SD_BOMB_TARGET_HEALTH + SD_BOMB_TARGET_HEALTH; // all that it had in these stages
                        damage -= other->health;
                        if (!target || damage < least_damage) {
                            least_damage = damage;
                            target = other;
                        }
                    }
                }
            }
        }
    }
    if (target)
        return RS_sdBombTargetDamage(target, message);
    return -1;
}

inline unsigned char RS_getOpacity(OBJcrashedStarDestroyer *object)
{
    ViewCamera *camera = current_view->camera;
    float distance = RS_vec3Distance(&object->transform.position, &camera->position) * camera->distance_factor;
    unsigned char opacity;

    if (distance < 7100.0f)
        opacity = 255;
    else if (distance < 7400.0f)
        opacity = 255 - (unsigned char)(RS_clamp((distance - 7100.0f) / 300.0f, 0.0f, 1.0f) * 255.0f);
    else
        opacity = 0;
    return opacity;
}

// Draws a crashed star destroyer. It fades far away, and is gone from 7400 on. OBJsdBombTarget does the same.
void OBJcrashedStarDestroyer::RS_draw(int mode)
{
    unsigned char opacity = RS_getOpacity(this);

    if (opacity) {
        RS_modelInstanceSetOpacity(model_handle, opacity);
        RS_objectDrawModel(*this, mode, model_handle);
    }
}

// Draws a crashed star destroyer. It fades far away, and is gone from 7400 on. OBJsdBombTarget does the same.
void OBJsdBombTarget::RS_draw(int mode)
{
    unsigned char opacity = RS_getOpacity((OBJcrashedStarDestroyer *)this);

    if (opacity) {
        RS_modelInstanceSetOpacity(model_handle, opacity);
        RS_objectDrawModel(*this, mode, model_handle);
    }
}

// Sets up a bomb target of a crashed star destroyer. It stands where the ship is.
void OBJsdBombTargetAI::RS_init(OBJcrashedStarDestroyer *ship, int number)
{
    this->number = number;
    RS_changeTransform() = ship->transform;
    RS_applyTransform();
    ship_handle = ship->WObject::handle;
    stage = 0;
    RS_objectSetModelByName(this, RS_getBombTargetModel(this, 0), 0, 0);
    RS_objectAddDrawFlags(this, 0, DRAW_SINKS);
    RS_modelInstanceUpdatePose(model_handle);
    affiliation = SIDE_IMPERIAL;
    RS_objectAddType(this, GRP_AI_IMPERIAL_GROUND);
    RS_objectAddType(this, GRP_AI);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    RS_objectAddType(this, GRP_DRAW_IN_TGT_COMP);
    RS_aiInit(0, AI_SETS_ALL, 0);
    RS_setHealth(this, 32767, SD_BOMB_TARGET_HEALTH);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// A stage of a bomb target's health is used up: it explodes and gets to the next stage. After the last one it doesn't belong to a side any more.
int OBJsdBombTargetAI::RS_destroyObject(Message *message)
{
    RS_destroyed(message);
    if (stage < SD_BOMB_TARGET_DAMAGED_STAGES)
        RS_setBombTargetStage(this, stage + 1);
    if (stage == SD_BOMB_TARGET_DESTROYED) {
        AI &ai = *this;
        RS_aiSetRadarColor(&ai, SIDE_NEUTRAL);
    }
    return 1;
}

OBJsdSmallGunAI::OBJsdSmallGunAI(int type) : OBJsdSmallGun(type), AIturret(this)
{
}

int OBJsdSmallGunAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// Marks the level data of a star destroyer's shield generator before the object is made.
int RS_sdShieldGenDisableCreate(L3Dobject *l3d_obj)
{
    L3DcommonObject *part = static_cast<L3DcommonObject *>(l3d_obj);

    part->common.flags |= L3D_COMMON_NEVER_FAR;
    return 0;
}

OBJsdShieldGen *OBJsdShieldGen::RS_create(int type)
{
    return new OBJsdShieldGen(type);
}

// The update of a star destroyer's shield generator for one frame: only what every simple object with an AI does.
void OBJsdShieldGen::RS_update()
{
    OBJsimpleAI::RS_update();
}

// Removes the object: stops its sound, releases what all simple objects have and deletes it.
void OBJsdShieldGen::RS_delete()
{
    RS_eventTurnOffAtObject(*this, "stardestroyer_shield_generator_burning");
    OBJsimple::RS_free();
    delete this;
}

// Something has hit a shield generator of a star destroyer. It takes twice the damage while an ion weapon has switched it off.
int OBJsdShieldGen::RS_handleMessage(Message *message)
{
    int health;

    if (object_flags & OBJECT_ION_DISABLED) {
        int damage = message->damage;

        message->damage = damage * 2;
        health = OBJsimpleAI::RS_handleMessage(message);
        message->damage = damage;
    } else {
        health = OBJsimpleAI::RS_handleMessage(message);
    }
    return health;
}

// A shield generator of a star destroyer explodes. The ones on top burn on.
int OBJsdShieldGen::RS_destroyed(Message *message)
{
    if (generator_number != 2) {
        RS_eventPlayFromHitAtObject(this, message, "VFX_sdtopshieldgenXplo");
        RS_eventPlayFromHitAtObject(this, message, "stardestroyer_shield_generator_xplo");
        RS_eventTurnOnAtObject(*this, "stardestroyer_shield_generator_burning");
    } else {
        RS_eventPlayFromHitAtObject(this, message, "VFX_sdbotshieldgenXplo");
        RS_eventPlayFromHitAtObject(this, message, "stardestroyer_shield_generator_xplo");
    }
    return 1;
}

// Marks the level data of a star destroyer's command deck before the object is made.
int RS_sdComDeckDisableCreate(L3Dobject *l3d_obj)
{
    L3DcommonObject *part = static_cast<L3DcommonObject *>(l3d_obj);

    part->common.flags |= L3D_COMMON_NEVER_FAR;
    return 0;
}

OBJsdComDeck *OBJsdComDeck::RS_create(int type)
{
    return new OBJsdComDeck(type);
}

void OBJsdComDeck::RS_delete()
{
    OBJsimple::RS_free();
    delete this;
}

extern "C" {

int RS_sdCommandDeckDestroyed(OBJsdComDeck *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_SDCommandDeckXplo");
    RS_eventPlayFromHitAtObject(object, message, "stardestroyer_command_deck_xplo");
    return 1;
}

}

const EngineGlows *OBJstarDestroyer::RS_getEngineGlows()
{
    return &star_destroyer_engine_glows;
}

void OBJstarDestroyer::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up a star destroyer: none of the objects that belong to it are there yet.
void OBJstarDestroyer::RS_init()
{
    RS_starDestroyerSetUp(this);
}

// Draws a star destroyer. Mode 1 is the normal drawing of the model itself. The other modes, such as the one for the shadow (0) and the one for the
// engine effects (2), are the same as for most objects: see RS_objectDrawModel, which has a mode 1 for those that need nothing special.
// What is special here:
// - The lights are found for each part of the model.
// - From 250 on, measured from the camera to the sphere around the ship, it has only as much detail as other models have at 35 to 75 times their
//   radius (RS_modelGetDetailFlags).
// - bump_scale is a factor for how strongly the materials use their indirect textures (RS_materialSetupDraw, RS_gfxLoadBumpMatrices). It is 1 up to 400
//   from the camera and then rises to 6 at 950. Other things are drawn with 1, so it is set back.
void OBJstarDestroyer::RS_draw(int mode)
{
    if (mode == 1) {
        int flags = MODEL_LIGHTS_BY_PART;
        const Sphere *sphere = RS_getSphere();
        BoundingBox box;

        RS_modelInstanceGetBox(model_handle, &box);
        shading_state->bump_scale = RS_boxDistanceFactor(matrix, 400.0f, 550.0f, 5.0f, &box);
        if (RS_vec3Distance(&sphere->center, &current_view->camera->draw_position) - sphere->radius > 250.0f)
            flags |= MODEL_FIXED_DETAIL;
        RS_modelInstanceDraw(model_handle, 0, 0, matrix, flags, 0.0f, 0);
        shading_state->bump_scale = 1.0f;
    } else {
        RS_objectDrawModel(*this, mode, model_handle);
    }
}

void OBJstarDestroyer::RS_update()
{
    RS_updateEngine(frame_seconds);
}

// When the level is loaded: what the small guns of a star destroyer are made from is not made into an object of its own. Returns 0.
int RS_starDestroyerDisableGunCreate(L3Dobject *l3d_obj)
{
    L3Dobject *guns = RS_l3dFromHandle(((L3DstarDestroyer *)l3d_obj)->small_guns);

    if (guns) {
        L3Dcommon *common = guns->RS_getCommon();
        if (common)
            common->flags |= L3D_COMMON_NEVER_FAR;
    }
    return 0;
}

OBJstarDestroyerAI *OBJstarDestroyerAI::RS_create(int type)
{
    return new OBJstarDestroyerAI(type);
}

// Deletes a star destroyer that the computer flies, with all that belongs to it.
void OBJstarDestroyerAI::RS_delete()
{
    OBJstarDestroyer::RS_free();
    delete asteroids;
    delete this;
}

// It takes the damage of a message.
int OBJstarDestroyerAI::RS_handleMessage(Message *message)
{
    RS_showHit(message);
    return -1;
}

// What a script condition asks it. Question 0: whether one of eight objects that belong to it is destroyed.
int OBJstarDestroyerAI::RS_answerCondition(int question, int unk_number, float)
{
    unsigned int number = unk_number;

    if (question == 0 && number <= 7) {
        R3Object *object;

        if (ion_cannon_handles[number] == NO_HANDLE || !(object = RS_handleToObject(ion_cannon_handles[number])) || object->health <= 0)
            return 1;
    }
    return 0;
}

// Gives where one of its generators is, or another place on it. place: see L3Dspawner::carrier_place.
void OBJstarDestroyerAI::RS_getTransform(Transform *result, int place)
{
    int node;

    switch (place) {
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        node = place + 52;
        break;
    case 18:
        node = 65;
        break;
    case 19:
        node = 70;
        break;
    default:
        RS_debugPrint("star destroyer unknown generator location!\n");
    case 0:
        node = 61;
        break;
    }
    RS_modelGetNodeTransform(result, model_handle, &transform, node);
}

void OBJsdSmallGunWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &sd_small_gun_laser_params, &sd_small_gun_shot_params, &sd_small_gun_aim_limit);
    laser.weapon_type = WEAPON_ID_LASER;
}

// Releases its weapons, then does what all these turrets do.
void OBJsdSmallGun::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
}

void OBJsdSmallGun::RS_update()
{
    RS_weaponsUpdate(*this);
}

extern "C" {

int RS_ds2turretDestroyed_7F2CE4A8(OBJsdSmallGun *object, Message *message)
{
    RS_eventPlayFromHitAtObject(object, message, "VFX_ds2turretXplo");
    RS_eventPlayFromHitAtObject(object, message, "stardestroyer_small_gun_xplo");
    return 1;
}

}

void OBJsdSmallGun::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    RS_eventPlayAtPlace(sound_object, "stardestroyer_small_gun_shot");
}

OBJsdSmallGunAI *OBJsdSmallGunAI::RS_create(int type)
{
    return new OBJsdSmallGunAI(type);
}

void OBJsdSmallGunAI::RS_delete()
{
    RS_weaponsRelease(*this);
    OBJturret::RS_delete();
    delete this;
}

void OBJsdSmallGunAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}

// Deletes a crashed star destroyer, with its model and the objects on it.
void OBJcrashedStarDestroyerAI::RS_delete()
{
    int i;

    for (i = 0; i < 8; i++) {
        if (RS_handleResolve(ion_cannon_handles[i]))
            RS_objectRemoveByHandle(ion_cannon_handles[i]);
    }
    for (i = 0; i < 14; i++) {
        if (RS_handleResolve(small_gun_handles[i]))
            RS_objectRemoveByHandle(small_gun_handles[i]);
    }
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Something has hit a crashed star destroyer. It cannot be destroyed as a whole.
int OBJcrashedStarDestroyerAI::RS_handleMessage(Message *message)
{
    RS_flocksTakeLandscapeHit(message);
    RS_showHit(message);
    return -1;
}

void OBJsdBombTarget::RS_update()
{
}

// Sets how damaged a bomb target of a crashed star destroyer is: it gets another model, and all of its health for the new stage.
void RS_sdBombTargetSetStage(OBJsdBombTarget *target, int stage)
{
    RS_setBombTargetStage(target, stage);
}

// Starts a single effect at the object and returns 1.
int OBJsdBombTarget::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_sdbombtargetXplo");
    return 1;
}

// Lets go of what the object holds in model_handle, then deletes the object.
void OBJsdBombTargetAI::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

void OBJsdBombTargetAI::RS_update()
{
}

// Something has hit it. Only an explosion does something, and the ship decides which of its targets is damaged.
int OBJsdBombTargetAI::RS_handleMessage(Message *message)
{
    if (message->type != MESSAGE_EXPLOSION)
        return -1;

    R3Object *object = RS_handleToObject(ship_handle);
    if (object) {
        OBJcrashedStarDestroyerAI *ship = dynamic_cast<OBJcrashedStarDestroyerAI *>(object);
        if (ship)
            RS_crashedStarDestroyerPassOnHit(ship, message, WObject::handle);
    }
    return health;
}

// Damages a bomb target of a crashed star destroyer. Its AI is told when this stage has no health left.
int RS_sdBombTargetDamage(OBJsdBombTargetAI *target, Message *message)
{
    if (!RS_objectChangeHealth(target, -message->damage, 0))
        target->RS_destroyObject(message);
    return target->health;
}
