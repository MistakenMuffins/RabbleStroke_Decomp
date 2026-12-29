#include "audio/level_audio.h"
#include "audio/narrator.h"
#include "characters/character.h"
#include "effects/impact.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "hud/pause.h"
#include "hud/target_computer.h"
#include "level_data/level_data.h"
#include "levels/level.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "objects/multiplayer.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "scripts/script.h"
#include "weapons/rocket.h"
#include "weapons/weapon.h"

struct AttackWaypointsCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    u16 waypoints[10]; // one for each member of the squad
    signed char place; // where the command goes on the bot's list: see BOT_COMMAND_...
    signed char is_once;
};

struct WaitOnPathCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char flag;
};

struct OrderTargetCommand {
    unsigned char type;
    unsigned char size;
    u16 object; // the handle of its level data
    unsigned char is_single; // 0: all objects of its class
    unsigned char is_for_ground;
    unsigned char is_first_list;
};

struct LastOrderCondition {
    unsigned char type;
    unsigned char size;
    unsigned char order_kind; // see ORDER_KIND_...
    unsigned char order; // 0 to 3: one of the four directions, 4: the time for it was over
};

struct SetModeCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char mode; // 0 to 4: see TARGET_...; 5: lets the target computer show the object blinking, 6: no longer
};

struct TargetLockedCondition {
    unsigned char type;
    unsigned char size;
    u16 object_id;
    unsigned char is_locked;
    unsigned char player;
};

struct EndVersusCommand {
    unsigned char type;
    unsigned char size;
    unsigned char kind; // which arguments GAMElevel::RS_setResult gets
    unsigned char result; // VersusGame::result
};

struct FoundUpgradeCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id; // the OBJtechUpgrade, for RS_scriptResolveId
    int speech; // how many bytes behind this number the name of the speech starts
    unsigned char kind; // see FOUND_...
};

// In kind of FoundUpgradeCommand: which upgrade, and which level of it if there are two.
enum {
    FOUND_LASERS = 0,
    FOUND_SHIELDS = 1,
    FOUND_PROTON_TORPEDOES_1 = 2,
    FOUND_PROTON_TORPEDOES_2 = 3,
    FOUND_CONCUSSION_MISSILES_1 = 4,
    FOUND_CONCUSSION_MISSILES_2 = 5,
    FOUND_CLUSTER_MISSILES_1 = 6,
    FOUND_CLUSTER_MISSILES_2 = 7,
    FOUND_BOMBS_1 = 8,
    FOUND_BOMBS_2 = 9,
    FOUND_UPGRADE_TARGETING = 10
};

struct HasMedalCondition {
    unsigned char type;
    unsigned char size;
    unsigned char unk_2; // the condition only holds with 0 here
    unsigned char medal; // 0: he has none, 1 to 4: this one or a better one
};

// Script command: gives the squad of a bot the waypoints from which it attacks.
int RS_scriptBotSetAttackWaypoints(const AttackWaypointsCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, owner) != 1)
        return 0;
    if (RS_handleResolve(handle)) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_handleResolve(handle));
        if (move && move->bot)
            RS_botAddSetAttackWaypointCommand(RS_botGetSquadLeader(move->bot), command->place, command->is_once, command->waypoints[0],
                                              command->waypoints[1], command->waypoints[2], command->waypoints[3], command->waypoints[4], command->waypoints[5], command->waypoints[6], command->waypoints[7], command->waypoints[8], command->waypoints[9]);
    }
    return 0;
}

// The number of a flag that does not have the highest bit set.
static inline void RS_getLowFlag(int &number, unsigned char flag)
{
    number = 0;
    if (flag != 0x80)
        number = flag;
}

// Script command: lets objects stop on their paths until a flag of the level is set.
int RS_scriptWaitOnPath(const WaitOnPathCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int flag;
    if (command->flag & 0x80)
        flag = command->flag & 0x7f;
    else
        RS_getLowFlag(flag, command->flag);
    if (flag > 0) {
        L3Dobject *l3d_objects[20];
        int count = RS_scriptResolveIdList(l3d_objects, 20, command->object_id, owner);
        for (int i = 0; i < count; i++) {
            RecordObjectIterator iterator;
            for (int handle = RS_recordObjectIterFirst(l3d_objects[i], &iterator); handle != -1; handle = RS_recordObjectIterNext(&iterator)) {
                R3Object *object = RS_handleToObject(handle);
                if (object) {
                    AIMOVE *move = dynamic_cast<AIMOVE *>(object);
                    if (move && move->path)
                        RS_pathWaitForFlag(move->path, flag, 0.0f);
                }
            }
        }
    }
    return 0;
}

// Script command: adds an object of the level data to those that can be attacked with the orders for the wingmen, or with those for the ground.
int RS_scriptAddOrderTarget(const OrderTargetCommand *command)
{
    unsigned int handle = command->object;
    if (RS_getHandleKind(handle) == HANDLE_LEVEL_DATA) {
        if (command->is_for_ground == 0)
            RS_commandCrossesAddWingmenTarget(&command_cross_switch, handle, command->is_first_list == 0, command->is_single == 0, -1);
        else
            RS_commandCrossesAddGroundTarget(&command_cross_switch, handle, command->is_first_list == 0, command->is_single == 0, -1);
    }
    return 0;
}

// Script condition: whether this order is the last one that a player gave with the command cross.
int RS_scriptCondLastOrder(const LastOrderCondition *condition)
{
    if (condition->order_kind == ORDER_KIND_WINGMEN && RS_commandCrossesGetOrderKind(&command_cross_switch, -1) != ORDER_KIND_WINGMEN)
        return 0;
    if (condition->order_kind == ORDER_KIND_EWOKS && RS_commandCrossesGetOrderKind(&command_cross_switch, -1) != ORDER_KIND_EWOKS)
        return 0;
    switch (RS_commandCrossesGetOrder(&command_cross_switch, -1)) {
    case 1:
        return condition->order == 0;
    case 2:
        return condition->order == 1;
    case 3:
        return condition->order == 2;
    case 4:
        return condition->order == 3;
    case ORDER_TIME_OVER:
        return condition->order == 4;
    }
    return 0;
}

// Script command: sets the mode of computer-controlled objects, also of those that are made later.
int RS_scriptSetAiMode(const SetModeCommand *command, L3Dobject *area, L3Dobject *owner)
{
    int mode;
    switch (command->mode) {
    case 1:
        mode = 1;
        break;
    case 2:
        mode = 2;
        break;
    case 3:
        mode = 3;
        break;
    case 4:
        mode = 4;
        break;
    case 0:
    default:
        mode = 0;
        break;
    }

    L3Dobject *l3d_objects[20];
    int count = RS_scriptResolveIdList(l3d_objects, 20, command->object_id, owner);
    for (int i = 0; i < count; i++) {
        L3DaiModePart *part = l3d_objects[i]->RS_getAiModePart();
        if (part) {
            int new_mode = command->mode;
            int old_mode = part->mode;
            if (new_mode == 5) {
                switch (old_mode) {
                case 1:
                    mode = 5;
                    break;
                case 2:
                    mode = 6;
                    break;
                case 3:
                    mode = 7;
                    break;
                default:
                    mode = old_mode;
                    break;
                }
            } else if (new_mode == 6) {
                switch (old_mode) {
                case 5:
                    mode = 1;
                    break;
                case 6:
                    mode = 2;
                    break;
                case 7:
                    mode = 3;
                    break;
                default:
                    mode = old_mode;
                    break;
                }
            }
            part->mode = mode;
            RecordObjectIterator iterator;
            for (int handle = RS_recordObjectIterFirst(l3d_objects[i], &iterator); handle != -1; handle = RS_recordObjectIterNext(&iterator)) {
                R3Object *object = RS_handleToObject(handle);
                if (object)
                    RS_objectSetAiMode(object, mode);
            }
        }
    }
    return 0;
}

// Script condition: whether a player has locked on to an object, or has not.
int RS_scriptCondTargetLockedByPlayer(const TargetLockedCondition *condition, L3Dobject *area, L3Dobject *owner)
{
    int handle;
    int count;
    const WeaponTarget *targets;
    if (!RS_scriptResolveId(&handle, 1, condition->object_id, owner) || condition->player >= player_manager->RS_getCount()
        || !RS_targetCompHasViewLocks(&target_computer_switch, condition->player) || !(targets = RS_targetCompGetLockTargets(&target_computer_switch,
            condition->player, &count)) || !count)
        return condition->is_locked == 0;

    for (unsigned int i = 0; i < count; i++) {
        if (targets[i].object_handle == handle)
            return condition->is_locked == 1;
    }
    return condition->is_locked == 0;
}

// Script command: a versus mode is over, and the level ends.
int RS_scriptEndVersus(const EndVersusCommand *command)
{
    GAMElevel *level = dynamic_cast<GAMElevel *>(RS_getGame());
    if (!RS_gamehubWasEndRequested()) {
        switch (command->kind) {
        case 0:
            level->RS_setResult(1, 0);
            break;
        case 2:
            level->RS_setResult(1, 1);
            break;
        default:
            level->RS_setResult(0, 0);
            break;
        }
        RS_frontendGetVersusGame()->result = command->result;
        RS_gamehubRequestEnd(0);
    }
    return 0;
}

// Fires a laser at an object from out of the picture, with nobody there who fires it: at a player from behind his camera, at anything else from
// 50 metres behind it.
void RS_scriptFireLaserAt(R3Object *object, int damage)
{
    Transform *transform = &object->transform;
    const Sphere *sphere = object->RS_getSphere();
    LaserShot shot;
    shot.width = 0.65f;
    shot.length = 100.0f;
    shot.speed = 1200.0f;
    shot.damage = damage;
    shot.acceleration = 0.0f;
    shot.acceleration_start = 1000.0f;
    if (object->affiliation == SIDE_IMPERIAL)
        shot.color = 1;
    else
        shot.color = 0;
    switch (RS_levelHistoryGet(0, 0)) {
    case 67:
        shot.speed += 1000.0f;
        break;
    case 19:
        shot.color = 1;
        break;
    }

    Transform start;
    Vec3 target;
    float angle;
    if (RS_objOwnerPlayerIndex(object) >= 0) {
        // Somewhere to the left or right of where the player looks, behind the sides of the picture.
        ViewCamera *camera = RS_viewGet(RS_objOwnerPlayerIndex(object))->camera;
        RS_vec3RemoveAxis(&target, &transform->rotation[1], &camera->forward[0]);
        RS_vec3CrossNormalized(&target, &target, &camera->forward[0]);
        angle = RS_randIntRange(-10, 10);
        if (RS_randIntMax(100) > 50)
            angle += 180.0f;
        RS_rotateAroundAxisDeg(target, target, camera->forward[0], angle);
        float nearest = 1000.0f;
        for (int i = 1; i < 5; i++) {
            float distance = camera->plane_distances[i] - camera->plane_normals[i].RS_dot(sphere->center);
            float slope = camera->plane_normals[i].RS_dot(target);
            if (RS_abs(slope) >= 0.00001) {
                distance = RS_abs(distance / slope);
                if (distance >= 0.0f && distance < nearest)
                    nearest = distance;
            }
        }
        start.position.RS_setAlong(sphere->center, target, nearest + shot.length);
        start.rotation[2] = target;
        start.rotation[1] = transform->rotation[1];
        start.rotation[0] = camera->forward[0];
        RS_transformStraighten(&start);
    } else {
        start = *transform;
        angle = RS_randIntRange(-10, 10);
        if (angle < 0.0f)
            angle -= 5.0f;
        else
            angle += 5.0f;
        RS_mtxRotateLocalAxisDeg(&start, 1, angle);
        RS_mtxRotateLocalAxisDeg(&start, 0, -10.0f);
        start.position.RS_addScaled(start.rotation[2], -50.0f);
    }
    start.velocity.RS_set(0.0f, 0.0f, 0.0f);
    start.speed = 0.0f;

    // Where it hits the object if that flies on like this; see WPNCtrlLaser::RS_leadTarget.
    object->RS_getAimPoint(object->RS_chooseAimPoint(&start.position, &start.rotation[2]), &target);
    Vec3 way;
    way.RS_setDifference(target, start.position);
    float a = transform->speed * transform->speed - shot.speed * shot.speed;
    float b = 2.0f * (way.u.values[0] + way.u.values[1] + way.u.values[2]);
    float c = 4.0f * way.RS_lengthSquared();
    float time = b * b - a * c; // not a time yet: what the root is taken of
    if (time > 0.0f) {
        time = RS_sqrt(time);
        if (a >= 0.0f)
            time = (time - b) / (2.0f * a);
        else
            time = (-b - time) / (2.0f * a);
        target.RS_addScaled(transform->rotation[2], time * transform->speed * 1.2f);
    }
    RS_transformTurnTowards(&start, &target, 180.0f);
    RS_laserShotCreate(&shot, &start, -1, 0.0f, 0.0f, 0, -1, 0);
}

// Script command: fires a rocket at the first player, who can't shake it off: it is faster than he is and turns by up to 360 degrees in a second.
// An object fires it with its launcher; when there is no such object, it comes from a place near the camera.
int RS_scriptFireUnfairMissile(const FireRocketCommand *command, L3Dobject *area, L3Dobject *sender)
{
    WPNbaseRocket *rocket = 0;
    int handle;

    if (!RS_scriptResolveId(&handle, 1, command->launcher, sender)) {
        int smoke;
        switch (command->smoke) {
        case ROCKET_SMOKE_RED:
            smoke = 2;
            break;
        case ROCKET_SMOKE_BLUE:
            smoke = 0;
            break;
        case ROCKET_SMOKE_WHITE:
            smoke = 1;
            break;
        case 0:
        case 2:
        case 5: // like any other value
            smoke = 3;
            break;
        default:
            smoke = 3;
            break;
        }

        Transform place;
        place.scale = 1.0f;
        place.position = RS_viewGet(0)->camera->draw_position;
        place.rotation[2] = RS_viewGet(0)->camera->forward[0];
        place.rotation[1] = RS_viewGet(0)->camera->up[0];
        place.rotation[0] = RS_viewGet(0)->camera->side[0];
        place.velocity = place.rotation[2];
        place.speed = 1.0f;

        // Somewhere behind the camera, as seen from the player.
        Vec3 way;
        way.RS_setDifference(place.position, player_manager->entries[0].object->transform.position);
        RS_randDirectionNear(&way, &way, 35.0f);
        place.position.RS_add(way);

        switch (command->kind) {
        case 1:
            rocket = WPNprotonTorpedoEx::RS_create(&place, command->damage, -1, 0, 5);
            break;
        case 0:
        case 2:
            rocket = WPNconcussionMissileEx::RS_create(&place, command->damage, -1, 0, smoke, 6);
            break;
        }
    } else {
        R3Object *object = RS_handleToObject(handle);
        if (object) {
            WPNbasic *weapons = dynamic_cast<WPNbasic *>(object);
            if (weapons) {
                int count = weapons->RS_getWeaponCount();
                for (int i = 0; i < count; i++) {
                    WPNCtrlBase *weapon = weapons->RS_getWeapon((unsigned char)i);
                    if (weapon) {
                        // BUG (probably): it does not look at the other weapons when the first one is no launcher for rockets.
                        WPNCtrlRocket *launcher = dynamic_cast<WPNCtrlRocket *>(weapon);
                        if (launcher && launcher->RS_fire()) {
                            WPNbaseRocket *fired = dynamic_cast<WPNbaseRocket *>(RS_handleToObject(launcher->rocket_handle));
                            if (fired)
                                rocket = fired;
                        }
                        break;
                    }
                }
            }
        }
    }

    if (rocket) {
        WPNrocketHoming *homing = dynamic_cast<WPNrocketHoming *>(rocket);
        WeaponTarget target;
        target.point = 1;
        target.object_handle = player_manager->entries[0].object->handle;

        float speed;
        if (current_game->has_no_landscape) {
            speed = player_manager->entries[0].player->RS_getMaxSpeed() * 1.2f;
            if (speed < 100.0f)
                speed = 100.0f;
        } else {
            speed = player_manager->entries[0].player->RS_getMaxSpeed() * 1.2f;
            if (speed < 40.0f)
                speed = 40.0f;
        }
        RS_rocketSetSpeed(rocket, speed);
        rocket->only_target = target.object_handle;
        rocket->damage = command->damage;
        rocket->cannot_be_shot_down = 1;
        rocket->time_left = 120.0f;
        rocket->launch_time = 0.0f;
        if (homing) {
            RS_homingInit(*homing, &target, 360.0f);
            homing->accurate_time = 0.0f;
            homing->drift_speed = 0.0f;
            homing->drift_amount = 0.0f;
        }
    }
    return 0;
}

// Script command: the player has found an upgrade. The narrator says so, and the object for it goes away.
int RS_scriptCollectTechItem(const FoundUpgradeCommand *command)
{
    int upgrade;
    int level;
    switch (command->kind) {
    case FOUND_LASERS:
        upgrade = UPGRADE_LASERS;
        level = 1;
        break;
    case FOUND_SHIELDS:
        upgrade = UPGRADE_SHIELDS;
        level = 1;
        break;
    case FOUND_PROTON_TORPEDOES_1:
        upgrade = UPGRADE_PROTON_TORPEDOES;
        level = 1;
        break;
    case FOUND_PROTON_TORPEDOES_2:
        upgrade = UPGRADE_PROTON_TORPEDOES;
        level = 2;
        break;
    case FOUND_CONCUSSION_MISSILES_1:
        upgrade = UPGRADE_CONCUSSION_MISSILES;
        level = 1;
        break;
    case FOUND_CONCUSSION_MISSILES_2:
        upgrade = UPGRADE_CONCUSSION_MISSILES;
        level = 2;
        break;
    case FOUND_CLUSTER_MISSILES_1:
        upgrade = UPGRADE_CLUSTER_MISSILES;
        level = 1;
        break;
    case FOUND_CLUSTER_MISSILES_2:
        upgrade = UPGRADE_CLUSTER_MISSILES;
        level = 2;
        break;
    case FOUND_BOMBS_1:
        upgrade = UPGRADE_BOMBS;
        level = 1;
        break;
    case FOUND_BOMBS_2:
        upgrade = UPGRADE_BOMBS;
        level = 2;
        break;
    case FOUND_UPGRADE_TARGETING:
        upgrade = UPGRADE_TARGETING;
        level = 1;
        break;
    default:
        return 0;
    }
    RS_saveAddFoundUpgrade(&current_saved_game, upgrade, level);
    RS_startSpeech(RS_getScriptText(command, command->speech), 0.0f);

    int handle;
    if (RS_scriptResolveId(&handle, 1, command->object_id, 0) == 1) {
        R3Object *object = RS_handleToObject(handle);
        if (object) {
            OBJtechUpgrade *pickup = dynamic_cast<OBJtechUpgrade *>(object);
            if (pickup)
                pickup->RS_pickUp();
        }
    }
    return 0;
}

// Script condition: whether the player has a medal in this level.
int RS_scriptCondHasMedal(const HasMedalCondition *condition)
{
    if (condition->unk_2 != 0)
        return 0;
    int level = RS_levelHistoryGet(0, 0);
    int medal = RS_profileGetMedal(&current_saved_game, current_saved_game.profile, level);
    switch (condition->medal) {
    case 0:
        return medal == 0;
    case 1:
        return medal > 0 ? 1 : 0;
    case 2:
        return medal > 1;
    case 3:
        return medal > 2;
    case 4:
        return medal > 3;
    }
    return 0;
}
