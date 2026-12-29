// The class AI.

class type_info;
#pragma implementation "AI"

#include "ai/homing.h"
#include "audio/atmosphere.h"
#include "audio/events.h"
#include "characters/character.h"
#include "collision/model_ray.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/target_computer.h"
#include "landscape/water.h"
#include "level_data/level_data.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/health.h"
#include "objects/object.h"
#include "objects/object_health.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "player/player_models.h"
#include "player/stats.h"
#include "scripts/script.h"
#include "tiles/tile_map.h"

// Sets up a computer-controlled object from its level data: place, health, how much it stands of ion weapons, its model, its side and the types that
// go with that, its color on the radar and in the target computer. AI::RS_aiInit does this. flags: AI_SETS_MODEL and the others with it. track_count:
// see RS_objectSetModelByName.
void RS_objectInitHealth(AI *ai, L3Dobject *l3d_obj, int flags, int track_count)
{
    ai->ai_flags = 0;
    ai->is_object_destroyed = 0;
    ai->weapons = 0;
    ai->spawner = 0;
    ai->ion_time_left = 0.0f;
    ai->second_life = 0;
    ai->l3d_obj = l3d_obj;
    if (!l3d_obj)
        return;
    RS_l3dGetTransform(&ai->object->RS_changeTransform(), l3d_obj);
    ai->object->RS_applyTransform();

    L3DpickupPart *part = l3d_obj->RS_getPickupPart();
    if (part) {
        if (part->ion.ion_health == 0 && part->ion.seconds == 0.0f) // ion weapons do nothing to it
            RS_setHealth(ai->object, 32767, part->health);
        else
            RS_setHealth(ai->object, part->ion.ion_health ? part->ion.ion_health : 150, part->health);
    } else {
        L3DhealthPart *health_part = l3d_obj->RS_getHealthPart();
        if (health_part)
            RS_setHealth(ai->object, 0, health_part->health);
    }

    if (flags & AI_SETS_MODEL) {
        RS_aiSetModel(ai, track_count, (flags & AI_MODEL_NO_EXTRA) != 0, (flags & AI_MODEL_MINI) != 0);
        RS_objectFindAimNodes(ai->object, 0);
    }
    if (flags & AI_SETS_SIDE) {
        L3DaiModePart *mode_part = l3d_obj->RS_getAiModePart();
        RS_objectAddType(ai->object, GRP_AI);
        if (mode_part) {
            int craft_type;
            int ground_type;
            int installation_type;
            switch (mode_part->side) {
            case L3D_SIDE_IMPERIAL:
                ai->object->affiliation = SIDE_IMPERIAL;
                craft_type = GRP_AI_IMPERIAL_CRAFTS;
                ground_type = GRP_AI_IMPERIAL_GROUND;
                installation_type = GRP_AI_IMPERIAL_INSTALLATIONS;
                break;
            case L3D_SIDE_REBEL:
                craft_type = GRP_AI_REBEL_CRAFTS;
                ground_type = GRP_AI_REBEL_GROUND;
                installation_type = GRP_AI_REBEL_INSTALLATIONS;
                ai->object->affiliation = SIDE_REBEL;
                break;
            case L3D_SIDE_NEUTRAL:
            default:
                ai->object->affiliation = SIDE_NEUTRAL;
                craft_type = ground_type = installation_type = GRP_AI_NEUTRAL;
                break;
            case L3D_SIDE_TEAM_1:
                ai->object->affiliation = SIDE_TEAM_1;
                craft_type = ground_type = installation_type = GRP_AI_NEUTRAL;
                break;
            case L3D_SIDE_TEAM_2:
                ai->object->affiliation = SIDE_TEAM_2;
                craft_type = ground_type = installation_type = GRP_AI_NEUTRAL;
                break;
            case L3D_SIDE_TEAM_3:
                ai->object->affiliation = SIDE_TEAM_3;
                craft_type = ground_type = installation_type = GRP_AI_NEUTRAL;
                break;
            case L3D_SIDE_TEAM_4:
                ai->object->affiliation = SIDE_TEAM_4;
                craft_type = ground_type = installation_type = GRP_AI_NEUTRAL;
                break;
            case L3D_SIDE_8:
                ai->object->affiliation = SIDE_8;
                craft_type = GRP_AI_IMPERIAL_CRAFTS;
                ground_type = GRP_AI_IMPERIAL_GROUND;
                installation_type = GRP_AI_IMPERIAL_INSTALLATIONS;
                break;
            }
            switch (mode_part->radar_color) {
            case L3D_RADAR_RED:
                RS_objectAddType(ai->object, GRP_RADAR_RED);
                break;
            case L3D_RADAR_GREEN:
                RS_objectAddType(ai->object, GRP_RADAR_GREEN);
                break;
            case L3D_RADAR_BLUE:
                RS_objectAddType(ai->object, GRP_RADAR_BLUE);
                break;
            case L3D_RADAR_SPECIAL:
                RS_objectAddType(ai->object, GRP_RADAR_SPECIAL);
                break;
            }
            // The second call counts: it takes the number itself.
            if (mode_part->mode >= 1 && mode_part->mode <= 9)
                RS_objectSetAiMode(ai->object, ai_modes_by_l3d_mode[mode_part->mode - 1]);
            if (mode_part->mode)
                RS_objectSetAiMode(ai->object, mode_part->mode);
            if (ai->object->object_flags & OBJECT_GLANCES_OFF)
                RS_objectAddType(ai->object, craft_type);
            else if (ai->object->object_flags & OBJECT_ON_GROUND)
                RS_objectAddType(ai->object, ground_type);
            else
                RS_objectAddType(ai->object, installation_type);
        } else {
            ai->object->affiliation = SIDE_NEUTRAL;
            RS_objectAddType(ai->object, GRP_AI_NEUTRAL);
        }

        switch (ai->object->affiliation) {
        case SIDE_IMPERIAL:
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_1);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_2);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_3);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_4);
            break;
        case SIDE_TEAM_1:
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_2);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_3);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_4);
            break;
        case SIDE_TEAM_2:
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_1);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_3);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_4);
            break;
        case SIDE_TEAM_3:
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_1);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_2);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_4);
            break;
        case SIDE_TEAM_4:
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_1);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_2);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_3);
            break;
        case SIDE_8:
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_1);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_2);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_3);
            RS_objectAddType(ai->object, GRP_AIMING_AID_TEAM_4);
            break;
        }
        RS_objectAddType(ai->object, GRP_DRAW_IN_TGT_COMP);

        L3DroamingPart *roaming = l3d_obj->RS_getRoamingPart();
        if (roaming) {
            if (roaming->has_closed_wings == 1) {
                WINGbase *wings = ai->RS_getWings();
                if (wings)
                    wings->RS_setWingsClosed();
            }
            if (roaming->is_special)
                RS_objectAddType(ai->object, GRP_AI_SPECIAL_FLAG);
        }
    }
    RS_statsOnObjectSpawned(&level_stats, ai->object, l3d_obj);
}

// Updates a computer-controlled object for one frame. One that a spawner has made becomes visible within a second. When an ion weapon has switched it
// off its time runs down, and in the end a script may run; otherwise its weapons look for targets and fire.
void AI::RS_aiUpdate(float seconds)
{
    if (ai_flags & AI_APPEARS) {
        int opacity = spawn_opacity + (int)(frame_seconds * 255.0f);
        if (opacity >= 255) {
            ai_flags &= ~AI_APPEARS;
            opacity = 255;
        }
        spawn_opacity = opacity;
        if (object->model_handle)
            RS_modelInstanceSetOpacity(object->model_handle, spawn_opacity);
    }
    if (is_object_destroyed)
        return;
    if (ion_time_left > 0.0f) {
        ion_time_left -= seconds;
        if (ion_time_left <= 0.0f) {
            ion_time_left = 0.0f;
            object->RS_ionEnded();
            object->object_flags &= ~OBJECT_ION_DISABLED;
            if (l3d_obj) {
                L3DpickupPart *part = l3d_obj->RS_getPickupPart();
                if (part && part->ion.end_script)
                    RS_scriptRun(l3d_obj->RS_getAddress(part->ion.end_script), 1, l3d_obj, l3d_obj);
            }
            RS_eventTurnOffAtObject(*object, "ion_disabled");
        }
    } else if (object->health > 0) {
        for (AIfire *weapon = weapons; weapon; weapon = weapon->next)
            RS_aiFireUpdate(weapon, seconds);
    }
}

// Something has hit a computer-controlled object. A hit from its own side does no harm. An ion weapon switches it off for a while when it can stand no
// more of them; anything else takes health from it. When none is left it is destroyed, and the scripts of the level data run. AI::RS_takeHit does this and
// says what the result means.
int RS_aiTakeHit(AI *ai, Message *message, int *is_removed)
{
    if (is_removed)
        *is_removed = 0;
    R3Object *sender = (R3Object *)RS_handleToObject(message->sender_handle);
    int player = sender ? RS_objOwnerPlayerIndex(sender) : -1;
    if (player >= 0 && message->type != MESSAGE_CLOSE_HIT && message->type != 0)
        RS_statsAddHit(&level_stats, player);

    if (sender && ai->object->affiliation == sender->affiliation) {
        if (message->type != MESSAGE_ION_HIT)
            ai->object->RS_showHit(message);
        return -1;
    }

    if (message->type == MESSAGE_ION_HIT) {
        if (ai->RS_canBeIonDisabled() && ai->object->ion_health != 32767) {
            int was_disabled = (ai->object->object_flags & OBJECT_ION_DISABLED) != 0;
            if (!RS_objectChangeHealth(ai->object, -message->damage, 1)) {
                ai->object->object_flags |= OBJECT_ION_DISABLED;
                if (ai->l3d_obj) {
                    L3DpickupPart *part = ai->l3d_obj->RS_getPickupPart();
                    if (part) {
                        RS_objectSetHealth(ai->object, ai->object->max_ion_health, 1);
                        if (part->ion.ion_health == 0)
                            ai->ion_time_left = 0.25f;
                        else {
                            ai->ion_time_left = part->ion.seconds;
                            if (ai->ion_time_left == 0.0f) // for good
                                ai->ion_time_left = 1e8f;
                        }
                        if (was_disabled)
                            return -1;
                        if (part->ion.hit_script) {
                            ai->object->flags |= OBJECT_LOCKED;
                            RS_scriptRunByHandle(ai->l3d_obj->RS_getAddress(part->ion.hit_script), 1, ai->l3d_obj, message->sender_handle);
                            ai->object->flags &= ~OBJECT_LOCKED;
                        }
                        if (!ai->object->RS_ionDisabled(message)) {
                            RS_ionSparksAdd(ai->object->handle, 0, 1);
                            RS_eventTurnOnAtObject(*ai->object, "ion_disabled");
                        }
                    }
                }
            }
        }
        return -1;
    }

    int health = ai->object->health;
    if (health > 0) {
        int damage = health; // the other types destroy it, whatever damage they say
        if (message->type < MESSAGE_SELF_DESTRUCT) {
            damage = message->damage;
            if (damage > health)
                damage = health;
        }
        AIMOVE *move = ai->RS_aiGetMove();
        if (move && move->bot) {
            int flags = move->bot->flags;
            if (flags & BOT_TAKES_NO_DAMAGE
                || (flags & BOT_TAKES_NO_LASER_DAMAGE && (message->weapon == WEAPON_ID_LASER || message->weapon == WEAPON_ID_TURRET
                                                         || message->weapon == WEAPON_ID_SMALL_LASER)))
                damage = 0;
        }

        L3DpickupPart *part = ai->l3d_obj ? ai->l3d_obj->RS_getPickupPart() : 0;
        health = RS_objectChangeHealth(ai->object, -damage, 0);
        if (health == 0) {
            if (ai->second_life <= 1) {
                if (ai->l3d_obj && !(ai->object->object_flags & OBJECT_IS_COUNTED)) {
                    if (player >= 0)
                        RS_destroyedCountsAdd(ai->l3d_obj, player);
                    else {
                        int owner = RS_wingmanGetPlayer(&ai_shared, message->sender_handle);
                        if (owner >= 0)
                            RS_destroyedCountsAdd(ai->l3d_obj, owner + 4);
                        else
                            RS_destroyedCountsAdd(ai->l3d_obj, 8);
                    }
                }
                RS_statsOnObjectKilled(&level_stats, ai->object, ai->l3d_obj, message);
                if (ai->l3d_obj && !(ai->object->object_flags & OBJECT_IS_COUNTED)) {
                    if (part) {
                        if (part->pickup_script)
                            RS_scriptRunByHandle(ai->l3d_obj->RS_getAddress(part->pickup_script), 1, ai->l3d_obj, message->sender_handle);
                    } else {
                        L3DhealthPart *health_part = ai->l3d_obj->RS_getHealthPart();
                        if (health_part && health_part->destroyed_script)
                            RS_scriptRunByHandle(ai->l3d_obj->RS_getAddress(health_part->destroyed_script), 1, ai->l3d_obj, message->sender_handle);
                    }
                    ai->object->object_flags |= OBJECT_IS_COUNTED;
                }
                RS_aiSetRadarColor(ai, 4); // none
            }
            if (ai->second_life == 1) {
                if (ai->l3d_obj && (part = ai->l3d_obj->RS_getPickupPart()) != 0)
                    health = part->health;
                else
                    health = 1000;
                ai->second_life = 2;
                RS_objectSetHealth(ai->object, health, 0);
            }
        } else if (ai->object->target_mode == TARGET_FRIENDLY) {
            if (RS_getHealthShare(ai->object) < 0.1f)
                RS_objectSetAiMode(ai->object, TARGET_ENEMY_BLINK);
        }
        if (health > 0 && damage > 0 && part && part->hit_script) {
            if (versus_level)
                RS_scriptRunByHandle(ai->l3d_obj->RS_getAddress(part->hit_script), 1, ai->l3d_obj, message->sender_handle);
            else
                RS_scriptRun(ai->l3d_obj->RS_getAddress(part->hit_script), 1, ai->l3d_obj, ai->l3d_obj);
        }
    } else
        health = -1;

    ai->object->RS_showHit(message);
    if (health == 0) {
        RS_aiOnDestroyed(ai);
        if (message->type == MESSAGE_FROM_SCRIPT || ai->RS_destroyObject(message) != 1) {
            RS_objectRemove(ai->object);
            if (is_removed)
                *is_removed = 1;
            return 0;
        }
    }
    return health;
}

// Takes the object of an AI out of all groups that others look for, and off the radar.
void RS_aiRemoveFromGroups(AI *ai)
{
    if (RS_objectHasType(ai->object, GRP_AI_IMPERIAL_CRAFTS))
        RS_objectRemoveType(ai->object, GRP_AI_IMPERIAL_CRAFTS);
    if (RS_objectHasType(ai->object, GRP_AI_IMPERIAL_GROUND))
        RS_objectRemoveType(ai->object, GRP_AI_IMPERIAL_GROUND);
    if (RS_objectHasType(ai->object, GRP_AI_IMPERIAL_INSTALLATIONS))
        RS_objectRemoveType(ai->object, GRP_AI_IMPERIAL_INSTALLATIONS);
    if (RS_objectHasType(ai->object, GRP_AI_REBEL_CRAFTS))
        RS_objectRemoveType(ai->object, GRP_AI_REBEL_CRAFTS);
    if (RS_objectHasType(ai->object, GRP_AI_REBEL_GROUND))
        RS_objectRemoveType(ai->object, GRP_AI_REBEL_GROUND);
    if (RS_objectHasType(ai->object, GRP_AI_REBEL_INSTALLATIONS))
        RS_objectRemoveType(ai->object, GRP_AI_REBEL_INSTALLATIONS);
    if (RS_objectHasType(ai->object, GRP_TARGET_CLASS_REBEL_TROOPER))
        RS_objectRemoveType(ai->object, GRP_TARGET_CLASS_REBEL_TROOPER);
    if (RS_objectHasType(ai->object, GRP_TARGET_CLASS_REBEL_OFFICER))
        RS_objectRemoveType(ai->object, GRP_TARGET_CLASS_REBEL_OFFICER);
    if (RS_objectHasType(ai->object, GRP_TARGET_CLASS_REBEL_GROUND_UNIT))
        RS_objectRemoveType(ai->object, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    if (RS_objectHasType(ai->object, GRP_TARGET_CLASS_IMPERIAL_TROOPER))
        RS_objectRemoveType(ai->object, GRP_TARGET_CLASS_IMPERIAL_TROOPER);
    if (RS_objectHasType(ai->object, GRP_TARGET_CLASS_IMPERIAL_OFFICER))
        RS_objectRemoveType(ai->object, GRP_TARGET_CLASS_IMPERIAL_OFFICER);
    if (RS_objectHasType(ai->object, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT))
        RS_objectRemoveType(ai->object, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
    if (RS_objectHasType(ai->object, GRP_RADAR_RED))
        RS_objectRemoveType(ai->object, GRP_RADAR_RED);
    if (RS_objectHasType(ai->object, GRP_RADAR_GREEN))
        RS_objectRemoveType(ai->object, GRP_RADAR_GREEN);
    if (RS_objectHasType(ai->object, GRP_RADAR_BLUE))
        RS_objectRemoveType(ai->object, GRP_RADAR_BLUE);
    if (RS_objectHasType(ai->object, GRP_RADAR_SPECIAL))
        RS_objectRemoveType(ai->object, GRP_RADAR_SPECIAL);
    RS_objectRemoveType(ai->object, GRP_AIMING_AID_TEAM_1);
    RS_objectRemoveType(ai->object, GRP_AIMING_AID_TEAM_2);
    RS_objectRemoveType(ai->object, GRP_AIMING_AID_TEAM_3);
    RS_objectRemoveType(ai->object, GRP_AIMING_AID_TEAM_4);
    RS_objectSetAiMode(ai->object, TARGET_OFF);
}

// Gives the object of an AI its model from the level data, or for a wingman the one of the craft that his player has; if the player flies Darth Vader's
// TIE fighter or the Slave I, the wingman keeps his own. no_extra and is_mini: whether RS_objectSetModelByName gets INSTANCE_NO_EXTRA and INSTANCE_MINI.
// Returns whether the model is loaded.
int RS_aiSetModel(AI *ai, int track_count, int no_extra, int is_mini)
{
    L3Dcommon *common = ai->l3d_obj->RS_getCommon();
    if (common && common->vrml) {
        int flags = 0; // for RS_objectSetModelByName
        if (no_extra)
            flags = INSTANCE_NO_EXTRA;
        if (is_mini)
            flags |= INSTANCE_MINI;
        const char *model_name;
        if (ai->object->object_flags & OBJECT_USES_PLAYER_MODEL) {
            int player = RS_getLeadingPlayer(ai->l3d_obj);
            PLAYERinfo *info = &player_manager->entries[player];
            int type = info->player->type;
            if (type == PLAYER::PLAYER_TYPE_TIE_VADER || type == PLAYER::PLAYER_TYPE_SLAVE)
                model_name = ((L3Dwingman *)ai->l3d_obj)->RS_getModelName();
            else
                model_name = RS_playerModelsGetName(type);
        } else {
            model_name = common->vrml;
        }
        int is_loaded = RS_objectSetModelByName(ai->object, model_name, track_count, flags);
        if (current_game->flags & WINGMEN_GROW_FAR_AWAY) {
            if (ai->l3d_obj->RS_getWingmanPart())
                RS_modelInstanceSetCounterScale(ai->object->model_handle, current_game->wingman_counter_scale);
        }
        return is_loaded;
    }
    return 0;
}

// What happens to all objects of the AI when they are destroyed: nobody attacks them any more, their weapons stop, and the bots and the
// AIMOVEfreeRoaming of their side less than 50 metres away lose courage.
void RS_aiOnDestroyed(AI *ai)
{
    ai->is_object_destroyed = 1;
    if (ai->l3d_obj) {
        L3Dcommon *common = ai->l3d_obj->RS_getCommon();
        if (common && !(common->flags & L3D_COMMON_NOT_MARKED))
            common->flags |= L3D_COMMON_IS_DESTROYED;
    }
    RS_aiRemoveFromGroups(ai);
    ai->RS_setTargetObject(0, NO_HANDLE);
    if (RS_objectHasType(ai->object, GRP_DESTRUCTIBLE) && !(ai->object->object_flags & OBJECT_HAS_DESTROYED_MODEL))
        RS_objectRemoveType(ai->object, GRP_DESTRUCTIBLE);
    RS_botsForgetObject(ai->object->handle);
    for (AIfire *weapon = ai->weapons; weapon; weapon = weapon->next)
        RS_aiFireStop(weapon);
    ai->object->RS_setAimNodes(0, 0);

    if (ai->l3d_obj) {
        float courage = 0.0f;
        if (ai->l3d_obj->RS_getBotInfo()) {
            courage = RS_objectGetCourageLoss(ai->l3d_obj);
        } else {
            L3DroamingPart *roaming = ai->l3d_obj->RS_getRoamingPart();
            if (roaming)
                courage = roaming->courage_loss;
        }
        if (courage != 0.0f) {
            int handles[50];
            const int types[2] = { GRP_AI, OBJECT_TYPE_COUNT };
            int side = ai->object->affiliation;
            int count = RS_objectFindInRange(handles, 50, &ai->object->transform, 50.0f, types);
            for (int i = 0; i < count; i++) {
                R3Object *object = RS_handleToObject(handles[i]);
                if (object && side == object->affiliation) {
                    AIMOVE *move = dynamic_cast<AIMOVE *>(object);
                    if (move) {
                        if (move->bot)
                            RS_botLoseCourage(move->bot, courage + RS_randFloatMax(5.0f));
                        else if (move->free_roaming)
                            RS_roamLoseCourage(move->free_roaming, courage);
                    }
                }
            }
        }
    }
}

// An object changes to another side: it gets the type of its new side, and becomes a target for the aiming aid of the teams that it does not belong to.
// One of the Empire becomes a target only for team 1 here, but for all four in RS_objectInitHealth.
void RS_objectChangeSide(int handle, int side)
{
    R3Object *object = RS_handleToObject(handle);
    if (!object || object->affiliation == side)
        return;
    object->affiliation = side;

    // Each row is for one side: the craft, what is on the ground, and the rest.
    static const int types[3][3] = {
        { GRP_AI_REBEL_CRAFTS, GRP_AI_REBEL_GROUND, GRP_AI_REBEL_INSTALLATIONS },
        { GRP_AI_IMPERIAL_CRAFTS, GRP_AI_IMPERIAL_GROUND, GRP_AI_IMPERIAL_INSTALLATIONS },
        { GRP_AI_NEUTRAL, GRP_AI_NEUTRAL, GRP_AI_NEUTRAL }
    };
    int row = side == SIDE_REBEL ? 0 : side == SIDE_IMPERIAL ? 1 : 2;
    for (int i = 0; i < 9; i++) {
        int type = types[i / 3][i % 3];
        if (RS_objectHasType(object, type)) {
            RS_objectRemoveType(object, type);
            if (object->object_flags & OBJECT_GLANCES_OFF)
                RS_objectAddType(object, types[row][0]);
            else if (object->object_flags & OBJECT_ON_GROUND)
                RS_objectAddType(object, types[row][1]);
            else
                RS_objectAddType(object, types[row][2]);
            break;
        }
    }

    RS_objectRemoveType(object, GRP_AIMING_AID_TEAM_1);
    RS_objectRemoveType(object, GRP_AIMING_AID_TEAM_2);
    RS_objectRemoveType(object, GRP_AIMING_AID_TEAM_3);
    RS_objectRemoveType(object, GRP_AIMING_AID_TEAM_4);
    switch (side) {
    case SIDE_IMPERIAL:
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_1);
        break;
    case SIDE_TEAM_1:
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_2);
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_3);
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_4);
        break;
    case SIDE_TEAM_2:
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_1);
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_3);
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_4);
        break;
    case SIDE_TEAM_3:
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_1);
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_2);
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_4);
        break;
    case SIDE_TEAM_4:
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_1);
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_2);
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_3);
        break;
    case SIDE_8:
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_1);
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_2);
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_3);
        RS_objectAddType(object, GRP_AIMING_AID_TEAM_4);
        break;
    }
}

// An explosion that only does damage: to all objects near it that can be destroyed, and to the flocks. Nothing that is more than height above or below it
// is hit. damage: below 0: it destroys everything, but does nothing to flocks; hits_players: 0: it spares the players and their wingmen; is_less_far_away:
// the damage falls with the distance: it is multiplied by the difference between the squares of the radius and of the distance; except_handle: an object
// that it spares; is_cylinder: the height does not count for the distance; sender: who has caused it, or -1.
void RS_damageArea(const Vec3 *place, float radius, float height, int damage, int hits_players, int is_less_far_away, int except_handle,
                   int is_cylinder, int sender)
{
    Message message;
    Vec3 way;
    GroundHit hit;
    ObjectIterator iterator;

    RS_messageInit(&message);
    float radius_squared = radius * radius;
    for (int handle = RS_objectIterFirst(GRP_DESTRUCTIBLE, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        if (handle == except_handle)
            continue;
        R3Object *object = RS_handleToObject(handle);
        if (!object)
            continue;
        if (!hits_players && (RS_objectHasType(object, GRP_PLAYER) || RS_objectHasType(object, GRP_WINGMEN)))
            continue;
        way.RS_setDifference(object->transform.position, *place);
        float height_difference = way.u.values[1];
        if (is_cylinder)
            way.u.values[1] = 0.0f;
        float left = radius_squared - way.RS_lengthSquared(); // above 0 inside the radius
        if (left <= 0.0f || RS_abs(height_difference) > height)
            continue;
        if (damage < 0) {
            message.type = MESSAGE_FROM_SCRIPT;
            message.damage = 1000000;
        } else if (!is_less_far_away) {
            message.damage = damage;
        } else {
            message.damage = (int)(damage * left);
        }
        if (message.damage > 0) {
            message.sender_handle = sender;
            RS_objectSendMessage(&message, object);
        }
    }

    if (damage > 0) {
        hit.RS_setNoObject(*place);
        message.damage = damage;
        message.hit = &hit;
        RS_flocksTakeAreaDamage(&message, radius, height, is_less_far_away, 0);
    }
}

// Makes an object from level data and puts it at a node of a model that stands at transform. The level data gets the place, too. Returns the handle of
// the object, or -1 if there is no such level data.
int RS_objectCreateAtNode(unsigned int l3d_handle, int model, const Transform *transform, int node)
{
    L3DmodelObject *l3d_obj = static_cast<L3DmodelObject *>(RS_l3dObjectFromHandle(l3d_handle));
    if (l3d_obj) {
        l3d_obj->common.flags |= L3D_COMMON_NOT_MARKED;
        Transform place;
        RS_modelGetNodeTransform(&place, model, transform, node);
        l3d_obj->position = place.position;
        RS_transformToAngles(&place, &l3d_obj->angles);
        l3d_obj->angles.RS_scale(57.29578f); // from radians to degrees
        return RS_objectCreateFromRecord(l3d_obj);
    }
    return -1;
}

// Makes several objects from the same level data and puts them at nodes of a model that stands at transform. handles: gets those of the objects, or -1 for
// each if there is no such level data; whether there is any is returned.
int RS_objectsCreateAtNodes(int *handles, unsigned int l3d_handle, int model, const Transform *transform, const int *nodes, int count)
{
    int i;
    L3Dobject *l3d_obj = RS_l3dFromHandle(l3d_handle);
    if (l3d_obj) {
        L3Dcommon *common = l3d_obj->RS_getCommon();
        if (common)
            common->flags |= L3D_COMMON_NOT_MARKED;
        for (i = 0; i < count; i++) {
            Transform place;
            RS_modelGetNodeTransform(&place, model, transform, nodes[i]);
            l3d_obj->position = place.position;
            RS_transformToAngles(&place, &l3d_obj->angles);
            l3d_obj->angles.RS_scale(57.29578f); // from radians to degrees
            handles[i] = RS_objectCreateFromRecord(l3d_obj);
        }
        return 1;
    }
    for (i = 0; i < count; i++)
        handles[i] = -1;
    return 0;
}

// Moves objects to nodes of a model that stands at transform, for example the guns of a ship; without a model all of them get transform itself.
void RS_objectsMoveToNodes(const int *handles, int model, const Transform *transform, const int *nodes, int count)
{
    for (int i = 0; i < count; i++) {
        if (handles[i] != -1) {
            R3Object *object = (R3Object *)RS_handleToObject(handles[i]);
            if (object) {
                Transform &place = object->RS_changeTransform();
                if (!model) {
                    place = *transform;
                } else {
                    Transform node_place;
                    RS_modelGetNodeTransform(&node_place, model, transform, nodes[i]);
                    place = node_place;
                }
                object->RS_applyTransform();
            }
        }
    }
}

// How high the ground is at a place. If object_handle knows the height itself, that counts. Else, in a room or where the level says so, it is the first
// thing below the place. If there is nothing, it is the landscape, the water or the bloke plane, whichever is the highest; without a landscape there, the
// tiles or the water below the place, or else the bloke plane, or -1000. stand_on is only set by the search in a room or for has_ground_objects.
// uses_boxes: that search takes the boxes around tiles and buildings, not their models.
float RS_groundGetHeight(float x, float y, float z, Vec3 *normal, int bloke_plane, Room *room, int object_handle, StandOnBase **stand_on,
                         int ignores_water, int uses_boxes)
{
    Vec3 place;
    Vec3 plane_normal;
    GroundHit hit;
    int hidden_type = GRP_WALKABLE;
    float height;
    int is_known = 0;

    if (object_handle != NO_HANDLE) {
        OBJcraft *object = (OBJcraft *)RS_handleToObject(object_handle);
        if (object && !object->RS_hasNoFloorHeight()) {
            is_known = 1;
            height = object->RS_getFloorHeight(x, z);
            if (normal) {
                normal->u.values[0] = 0.0f;
                normal->u.values[1] = 1.0f;
                normal->u.values[2] = 0.0f;
            }
        }
    }

    if (!is_known) {
        float plane_height;
        if (bloke_plane != -1) {
            RS_blokePlaneGet(&ai_shared, bloke_plane, &place, &plane_normal);
            plane_height = place.u.values[1]
                - ((x - place.u.values[0]) * plane_normal.u.values[0]
                   + (z - place.u.values[2]) * plane_normal.u.values[2]) / plane_normal.u.values[1];
        } else {
            plane_height = -1000.0f;
        }

        if (room || current_game->has_ground_objects) {
            place.u.values[0] = x;
            place.u.values[1] = y + (current_game->has_no_landscape ? 50.0f : 1.0f);
            place.u.values[2] = z;
            if (RS_collideRay(&place, &minus_y_vector, 5000.0f, uses_boxes ? RAY_USUAL | RAY_BOXES | RAY_DEFAULT_SHAPE : RAY_USUAL, &hit, &hidden_type, 1, 0, 0)) {
                if (normal)
                    *normal = hit.normal;
                if (stand_on) {
                    *stand_on = 0;
                    if (hit.kind == HIT_KIND_OBJECT) {
                        WObject *object = RS_handleResolve(hit.object_handle);
                        if (object)
                            *stand_on = dynamic_cast<StandOnBase *>(object);
                    }
                }
                const Vec3 &ground = hit.position;
                return ground.u.values[1];
            }
        }

        if (!RS_landscapeSampleHeight(x, z, &height, normal)) {
            if (!room && !current_game->has_ground_objects) {
                place.u.values[0] = x;
                place.u.values[1] = y + 1.0f;
                place.u.values[2] = z;
                if (RS_collideRay(&place, &minus_y_vector, 5000.0f, RAY_TILES | RAY_WATER, &hit, &hidden_type, 1, 0, 0)) {
                    if (normal)
                        *normal = hit.normal;
                    const Vec3 &ground = hit.position;
                    return ground.u.values[1];
                }
            }
            plane_normal.u.values[0] = 0.0f;
            plane_normal.u.values[1] = 1.0f;
            plane_normal.u.values[2] = 0.0f;
            if (normal)
                *normal = plane_normal;
            return plane_height;
        }

        if (!ignores_water) {
            float water_height = RS_landscapeGetWaterHeight();
            if (water_height > height)
                height = water_height;
        }
        if (bloke_plane != -1 && plane_height > height) {
            if (normal)
                *normal = plane_normal;
            height = plane_height;
        }
    }
    return height;
}

extern "C" {

// The first weapon of what controls an object; the others follow in the list.
AIfire *RS_aiGetWeapons(AI *ai)
{
    return ai->weapons;
}

}

// Destructor of what controls an object: takes the object off the list of its level data, and counts it out if its spawner counts what it has made.
AI::~AI()
{
    if (l3d_obj)
        RS_l3dRemoveObject(l3d_obj, object->handle);
    if (spawner && spawner->object_class == L3D_CLASS_SPAWNER)
        RS_changeCounter(spawner->spawner_events.counter, -1);
}

// An object gets the spawner that it came from. Returns the spawner. AI::RS_setSpawner does this; for objects that move see RS_aiMoveSetSpawner.
L3Dspawner *RS_aiSetSpawner(AI *ai, L3Dspawner *spawner)
{
    ai->spawner = spawner;
    return spawner;
}

// Lets all weapons of an AI attack one object. is_added: next to what they attack already, and not instead of it.
void RS_aiSetTargetObject(AI *ai, int is_added, int target)
{
    for (AIfire *weapon = ai->weapons; weapon; weapon = weapon->next) {
        if (!is_added)
            RS_targetFinderClear(weapon);
        RS_targetFinderAddObject(weapon, target);
    }
}

// Lets all weapons of an AI attack all objects of a type. is_added: next to what they attack already, and not instead of it.
void RS_aiSetTargetType(AI *ai, int is_added, int target)
{
    for (AIfire *weapon = ai->weapons; weapon; weapon = weapon->next) {
        if (!is_added)
            RS_targetFinderClear(weapon);
        RS_targetFinderAddType(weapon, target);
    }
}

// Sets which kind of targets the weapons of a computer-controlled object attack, or adds it to what they attack already.
void RS_aiSetTargetKind(AI *ai, int is_added, int kind)
{
    for (AIfire *weapon = ai->weapons; weapon; weapon = weapon->next) {
        if (!is_added)
            RS_targetFinderClear(weapon);
        RS_targetFinderAddKind(weapon, kind);
    }
}

// Puts a weapon in front of the others in the list of an AI.
void RS_aiAddWeapon(AI *ai, AIfire *weapon)
{
    weapon->next = ai->weapons;
    ai->weapons = weapon;
}

extern "C" {

// Lets an object fire its first weapon of one kind: a laser, or missiles if is_laser is 0.
void RS_aiFireLaserOrMissile(AI *ai, int is_laser)
{
    for (AIfire *weapon = ai->RS_aiGetWeapons(); weapon; weapon = weapon->next) {
        if ((weapon->kind == 0 && is_laser) || (weapon->kind == 1 && !is_laser)) {
            RS_aiFire(weapon);
            return;
        }
    }
}

// What the first weapon of an AI that is not for missiles aims at, or 0 if it has no such weapon.
WeaponTarget *RS_aiGetWeaponTarget(AI *ai)
{
    for (AIfire *weapon = ai->weapons; weapon; weapon = weapon->next) {
        if (!weapon->kind)
            return &weapon->target;
    }
    return 0;
}

// Looks for the nearest target of the first laser that an object has. Returns 0 if there is none.
int RS_aiFindWeaponTarget(AI *ai, WeaponTarget *result)
{
    for (AIfire *weapon = ai->weapons; weapon; weapon = weapon->next) {
        if (weapon->kind == 0)
            return RS_aiFireFindNearestTarget(weapon, result);
    }
    return 0;
}

// Puts the object of an AI into one of the four groups that the level data has for objects, or into none: see RS_objectSetRadarColor.
void RS_aiSetRadarColor(AI *ai, int group)
{
    RS_objectSetRadarColor(ai->object->handle, group);
}

// Takes an object out of the war: nobody finds it as an ally or as a target any more. It loses the types of the sides, of the groups of the level
// data (see RS_objectSetRadarColor) and of the targets of the teams.
void RS_aiRemoveFromSides(AI *ai)
{
    RS_objectRemoveType(ai->object, GRP_AI_IMPERIAL_CRAFTS);
    RS_objectRemoveType(ai->object, GRP_AI_IMPERIAL_GROUND);
    RS_objectRemoveType(ai->object, GRP_AI_IMPERIAL_INSTALLATIONS);
    RS_objectRemoveType(ai->object, GRP_AI_REBEL_CRAFTS);
    RS_objectRemoveType(ai->object, GRP_AI_REBEL_GROUND);
    RS_objectRemoveType(ai->object, GRP_AI_REBEL_INSTALLATIONS);
    RS_objectRemoveType(ai->object, GRP_AI_NEUTRAL);
    RS_objectRemoveType(ai->object, GRP_RADAR_RED);
    RS_objectRemoveType(ai->object, GRP_RADAR_GREEN);
    RS_objectRemoveType(ai->object, GRP_RADAR_BLUE);
    RS_objectRemoveType(ai->object, GRP_RADAR_SPECIAL);
    RS_objectRemoveType(ai->object, GRP_AIMING_AID_TEAM_1);
    RS_objectRemoveType(ai->object, GRP_AIMING_AID_TEAM_2);
    RS_objectRemoveType(ai->object, GRP_AIMING_AID_TEAM_3);
    RS_objectRemoveType(ai->object, GRP_AIMING_AID_TEAM_4);
    RS_objectSetAiMode(ai->object, TARGET_OFF);
}

// Where an object is and how it is turned.
void RS_aiGetTransform(AI *ai, Transform *result)
{
    *result = ai->object->transform;
}

// Where a passenger starts: for an object that carries nobody that is 0, 0, 0.
void RS_aiGetPassengerStart(AI *, Vec3 *place)
{
    place->RS_set(0.0f, 0.0f, 0.0f);
}

// From here to RS_aiEndBoarding: for objects that carry troops; others have nothing of their own for it.
void RS_aiGetBoardingPlace(AI *, Vec3 *place)
{
    place->RS_set(0.0f, 0.0f, 0.0f);
}

void RS_aiStartBoarding(AI *)
{
}

void RS_aiEndBoarding(AI *)
{
}

// What a script command calls so that an object picks up another one: nothing happens unless its class has its own.
void RS_aiPickUpObject(AI *, int, int)
{
}

// Hides an object when a spawner has made it: its model becomes transparent.
void RS_aiHide(AI *ai)
{
    ai->spawn_opacity = 0;
    ai->ai_flags |= AI_APPEARS;
    if (ai->object->model_handle)
        RS_modelInstanceSetOpacity(ai->object->model_handle, 0);
}

// Sets flags of a computer-controlled object (AI_APPEARS, AI_FIRES_UNSEEN). With AI_FIRES_UNSEEN its main weapon loses the flag that lets it fire at a
// player only when it can be seen.
void RS_aiSetFlags(AI *ai, int flags)
{
    ai->ai_flags |= flags;
    if (flags & AI_FIRES_UNSEEN) {
        AIfire *weapon = ai->RS_getMainWeapon();
        if (weapon)
            weapon->fire_flags &= ~AI_FIRE_NEEDS_VIEW;
    }
}

// From here to RS_aiGetMuzzleTransform: what AI itself answers. Classes that have or can do more have functions of their own.
int RS_aiCanBeIonDisabled(AI *)
{
    return 1;
}

void RS_aiReleaseCargo(AI *, AIMOVE *)
{
}

Vec3 *RS_aiGetLean(AI *)
{
    return 0;
}

int RS_aiGetRoamingFlags(AI *)
{
    return 0;
}

AIfire *RS_aiGetMainWeapon(AI *ai)
{
    return ai->weapons;
}

// Tells an object that something has destroyed it: its RS_destroyed. AI::RS_destroyObject does this.
int RS_aiDestroyObject(AI *ai, Message *message)
{
    ai->object->RS_destroyed(message);
    return 0;
}

WINGbase *RS_aiGetWings(AI *)
{
    return 0;
}

AstHandler *RS_aiGetAnimation(AI *)
{
    return 0;
}

float RS_aiGetHoverHeight(AI *)
{
    return 0.0f;
}

void RS_aiSetHoverHeight(AI *, float)
{
}

AIMOVE *RS_aiGetMove(AI *)
{
    return 0;
}

// Where an object shoots from: one without a gun of its own from its place.
void RS_aiGetMuzzleTransform(AI *ai, Transform *result)
{
    *result = ai->object->transform;
}

}

// Sends an object the same message that another one has got, with another damage. The side of the sender and the direction of the shot are left out.
void RS_objectPassOnHit(int handle, int damage, const Message *from)
{
    Message message = *from;
    if (handle != -1) {
        R3Object *object = RS_handleToObject(handle);
        if (object) {
            message.damage = damage;
            message.direction = 0;
            message.side = 0;
            RS_objectSendMessage(&message, object);
        }
    }
}

// Damages an object. sender: who does it, or -1.
void RS_objectDamageByHandle(int handle, int damage, int sender, int is_ion)
{
    if (handle != -1) {
        R3Object *object = RS_handleToObject(handle);
        if (object) {
            Message message;
            message.RS_setHit(sender, 0, sender, 0, damage, 0, 0);
            if (is_ion)
                message.type = MESSAGE_ION_HIT;
            RS_objectSendMessage(&message, object);
        }
    }
}

// Puts an object into one of the four groups that the level data has for objects (L3D_RADAR_...), or into none: any other number. RS_scriptSetRadarColor is
// the command of the scripts for it. Each group has a type of its own.
void RS_objectSetRadarColor(int handle, int group)
{
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        RS_objectRemoveType(object, GRP_RADAR_RED);
        RS_objectRemoveType(object, GRP_RADAR_GREEN);
        RS_objectRemoveType(object, GRP_RADAR_BLUE);
        RS_objectRemoveType(object, GRP_RADAR_SPECIAL);
        switch (group) {
        case L3D_RADAR_RED:
            RS_objectAddType(object, GRP_RADAR_RED);
            break;
        case L3D_RADAR_GREEN:
            RS_objectAddType(object, GRP_RADAR_GREEN);
            break;
        case L3D_RADAR_BLUE:
            RS_objectAddType(object, GRP_RADAR_BLUE);
            break;
        case L3D_RADAR_SPECIAL:
            RS_objectAddType(object, GRP_RADAR_SPECIAL);
            break;
        }
    }
}

// Destroys an object, by a message of type 7 with a very high damage. sender: who does it, or -1.
void RS_objectDestroyByHandle(int handle, int sender)
{
    if (handle != -1) {
        R3Object *object = RS_handleToObject(handle);
        if (object) {
            Message message;
            message.RS_setHit(sender, 0, sender, MESSAGE_DESTROY, 1000000, 0, 0);
            RS_objectSendMessage(&message, object);
        }
    }
}

// Runs a script command for every object with the type GRP_AI_SPECIAL_FLAG: those whose L3DroamingPart says is_special (RS_objectInitHealth).
void RS_scriptRunForAllObjects(ScriptObjectFunction run, const ScriptItem *command, L3Dobject *sender)
{
    ObjectIterator iterator;
    for (int handle = RS_objectIterFirst(GRP_AI_SPECIAL_FLAG, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator))
        run(handle, command, sender);
}

// Whether nothing stands between two places, seen from some height above both. An object that is given does not count, for example the target. radius: how
// much room there has to be around the line; it ends so far before the second place if is_whole is 0. hit: gets what is in the way; may be 0.
int RS_lineIsFree(const Vec3 *from, const Vec3 *to, float height, float radius, GroundHit *hit, int target, const int *types, int type_count,
    const int *hidden_handles, int hidden_count, int flags, int is_whole)
{
    Vec3 start;
    start.u.values[0] = from->u.values[0];
    start.u.values[1] = from->u.values[1] + height;
    start.u.values[2] = from->u.values[2];
    Vec3 end;
    end.u.values[0] = to->u.values[0];
    end.u.values[1] = to->u.values[1] + height;
    end.u.values[2] = to->u.values[2];
    Vec3 way;
    way.RS_setDifference(end, start);
    float length = RS_vec3Normalize(&way);
    if ((is_whole & 1) == 0)
        length -= radius;
    if (length > 0.1f) {
        GroundHit own_hit;
        if (!hit)
            hit = &own_hit;
        if (!types) {
            types = line_blocker_types;
            type_count = 1;
        }
        int is_hit = RS_collideSweep(&start, &way, length, radius, flags | RAY_USUAL, hit, types, type_count, hidden_handles, hidden_count);
        if (is_hit && target != -1 && hit->kind == HIT_KIND_OBJECT && hit->object_handle == target)
            is_hit = 0;
        return !is_hit;
    }
    return 1;
}

// Whether a sphere is in the view of any player.
int RS_sphereInAnyView(const Vec3 *center, float radius)
{
    int count = RS_viewGetCount();
    for (int i = 0; i < count; i++) {
        if (RS_sphereInView(center, radius, &RS_viewGet(i)->camera->planes))
            return 1;
    }
    return 0;
}
