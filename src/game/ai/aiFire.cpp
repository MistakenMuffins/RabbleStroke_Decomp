#include "ai/homing.h"
#include "characters/character.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "weapons/weapon.h"

// Sets up how something looks for its targets: in a cone from its muzzle. The level data may say what it attacks and how far it sees.
// All that look for targets are shared out to eight frames, so that they do not all look at once.
// kind: 1: the level data for missiles counts, else that for guns.
void RS_aiTargetingInit(TargetFinder *finder, R3Object *object, const void *record, int muzzle, int kind)
{
    L3Dobject *l3d_obj = (L3Dobject *)record;
    finder->settings_l3d_obj = l3d_obj;
    finder->start = 0;
    finder->object = object;
    finder->muzzle = muzzle;
    RS_targetFinderForgetTarget(finder);
    RS_targetFinderClear(finder);
    finder->shortest_time = 0.5f;
    finder->longest_time = 3.0f;
    int i = 1;
    int best = 0;
    for (; i < 8; i++) {
        if (target_finder_frame_counts[i] < target_finder_frame_counts[best])
            best = i;
    }
    target_finder_frame_counts[best]++;
    finder->update_frame = best;
    finder->max_cosine = 1.0f;
    finder->min_cosine = 0.70710677f;
    finder->range = 1000.0f;
    finder->min_distance = 0.0f;
    if (kind != 1) {
        if (l3d_obj) {
            L3DgunPart *part = l3d_obj->RS_getTargetPart();
            if (part) {
                finder->min_cosine = cosf(RS_toRadians(part->angle));
                finder->range = part->range;
                finder->min_distance = part->min_distance;
                RS_targetFinderAddKind(finder, part->targets);
            }
        }
    } else if (l3d_obj) {
        L3DmissilePart *part = l3d_obj->RS_getMissileTargetPart();
        if (part) {
            finder->min_cosine = cosf(RS_toRadians(part->angle));
            finder->range = part->range;
            RS_targetFinderAddKind(finder, part->targets);
        }
    }
}

// The same as RS_targetFinderAddType.
inline int RS_addTargetType(TargetFinder *finder, int type)
{
    int i;
    for (i = 0; i < 8 && finder->target_types[i] != OBJECT_TYPE_COUNT; i++) {
        if (finder->target_types[i] == type)
            return 1;
    }
    if (i >= 8)
        return 0;
    finder->target_types[i] = type;
    finder->target_types[i + 1] = OBJECT_TYPE_COUNT;
    if (type == GRP_AI_REBEL_CRAFTS)
        finder->prefers_players = 1;
    return 1;
}

// Sets which objects something attacks: a number from the level data says whether it is the craft of the other side, its ground units, its
// installations, several of these or the neutral objects. In a game of two players the other teams come on top. Returns 0 if the list is full.
int RS_targetFinderAddKind(TargetFinder *finder, unsigned int targets)
{
    int crafts;
    int ground_units;
    int installations;
    switch (finder->object->affiliation) {
    case SIDE_REBEL:
        crafts = GRP_AI_IMPERIAL_CRAFTS;
        ground_units = GRP_AI_IMPERIAL_GROUND;
        installations = GRP_AI_IMPERIAL_INSTALLATIONS;
        break;
    case SIDE_IMPERIAL:
        crafts = GRP_AI_REBEL_CRAFTS;
        ground_units = GRP_AI_REBEL_GROUND;
        installations = GRP_AI_REBEL_INSTALLATIONS;
        break;
    case SIDE_TEAM_1:
        RS_addTargetType(finder, GRP_AIMING_AID_TEAM_2);
        RS_addTargetType(finder, GRP_AIMING_AID_TEAM_3);
        RS_addTargetType(finder, GRP_AIMING_AID_TEAM_4);
        crafts = GRP_AI_REBEL_CRAFTS;
        ground_units = GRP_AI_REBEL_GROUND;
        installations = GRP_AI_REBEL_INSTALLATIONS;
        break;
    case SIDE_TEAM_2:
        RS_addTargetType(finder, GRP_AIMING_AID_TEAM_1);
        RS_addTargetType(finder, GRP_AIMING_AID_TEAM_3);
        RS_addTargetType(finder, GRP_AIMING_AID_TEAM_4);
        crafts = GRP_AI_REBEL_CRAFTS;
        ground_units = GRP_AI_REBEL_GROUND;
        installations = GRP_AI_REBEL_INSTALLATIONS;
        break;
    case SIDE_TEAM_3:
        RS_addTargetType(finder, GRP_AIMING_AID_TEAM_1);
        RS_addTargetType(finder, GRP_AIMING_AID_TEAM_2);
        RS_addTargetType(finder, GRP_AIMING_AID_TEAM_4);
        crafts = GRP_AI_REBEL_CRAFTS;
        ground_units = GRP_AI_REBEL_GROUND;
        installations = GRP_AI_REBEL_INSTALLATIONS;
        break;
    case SIDE_TEAM_4:
        // BUG: the first team twice, and never the second one.
        RS_addTargetType(finder, GRP_AIMING_AID_TEAM_1);
        RS_addTargetType(finder, GRP_AIMING_AID_TEAM_1);
        RS_addTargetType(finder, GRP_AIMING_AID_TEAM_3);
        crafts = GRP_AI_REBEL_CRAFTS;
        ground_units = GRP_AI_REBEL_GROUND;
        installations = GRP_AI_REBEL_INSTALLATIONS;
        break;
    default:
        crafts = OBJECT_TYPE_COUNT;
        ground_units = OBJECT_TYPE_COUNT;
        installations = OBJECT_TYPE_COUNT;
        break;
    }

    switch (targets) {
    case L3D_TARGETS_ENEMIES:
        if (!RS_addTargetType(finder, crafts) || !RS_addTargetType(finder, ground_units) || !RS_addTargetType(finder, installations))
            return 0;
        break;
    case L3D_TARGETS_ENEMIES_AND_NEUTRAL:
        if (!RS_addTargetType(finder, crafts) || !RS_addTargetType(finder, ground_units) || !RS_addTargetType(finder, installations)
            || !RS_addTargetType(finder, GRP_AI_NEUTRAL))
            return 0;
        break;
    case L3D_TARGETS_CRAFTS:
        if (!RS_addTargetType(finder, crafts))
            return 0;
        break;
    case L3D_TARGETS_GROUND_UNITS:
        if (!RS_addTargetType(finder, ground_units))
            return 0;
        break;
    case L3D_TARGETS_INSTALLATIONS:
        if (!RS_addTargetType(finder, installations))
            return 0;
        break;
    case L3D_TARGETS_CRAFTS_AND_GROUND_UNITS:
        if (!RS_addTargetType(finder, crafts) || !RS_addTargetType(finder, ground_units))
            return 0;
        break;
    case L3D_TARGETS_CRAFTS_AND_INSTALLATIONS:
        if (!RS_addTargetType(finder, crafts) || !RS_addTargetType(finder, installations))
            return 0;
        break;
    case L3D_TARGETS_GROUND_UNITS_AND_INSTALLATIONS:
        if (!RS_addTargetType(finder, ground_units) || !RS_addTargetType(finder, installations))
            return 0;
        break;
    case L3D_TARGETS_NEUTRAL:
        if (!RS_addTargetType(finder, GRP_AI_NEUTRAL))
            return 0;
        break;
    }
    return 1;
}

// Lets something that aims look for a target in its cone: first through the objects that it was told to attack, then through those of the types
// that it attacks. It only looks once in eight frames, and keeps a target for a while: the nearer, the longer. Returns whether it has one.
int RS_targetFinderUpdate(TargetFinder *finder, float seconds)
{
    RS_targetFinderDropLostTarget(finder);
    if (finder->target.object_handle != NO_HANDLE) {
        if (RS_handleToObject(finder->target.object_handle)) {
            finder->time_left -= seconds;
            if (finder->time_left > 0.0f || (frame_number & 7) != finder->update_frame)
                return 1;
        }
        finder->target.object_handle = NO_HANDLE;
        finder->target.point = 0;
    }
    if ((frame_number & 7) != finder->update_frame)
        return 0;

    Transform muzzle;
    const Transform *start;
    if (finder->start) {
        start = finder->start;
    } else if (finder->muzzle >= 0) {
        RS_modelGetNodeTransform(&muzzle, finder->object->model_handle, &finder->object->transform, finder->muzzle);
        start = &muzzle;
    } else {
        start = &finder->object->transform;
    }
    Vec3 line;
    ConeSearch cone;
    cone.flags = SEARCH_CONE | SEARCH_NEAREST_FIRST;
    cone.max_cosine = finder->max_cosine;
    cone.min_cosine = finder->min_cosine;
    cone.min_distance = finder->min_distance;
    line.RS_setScaled(start->rotation[2], finder->range);
    WeaponTarget points[10];
    int count = RS_targetFindListedInShape(points, 10, start, &line, &cone, finder->target_handles);
    if (!count)
        count = RS_targetFindInShape(points, 10, start, &line, &cone, finder->target_types);
    if (!count) {
        finder->time_left = RS_randIntMax(100) * 0.001f;
        return 0;
    }

    int i;
    if (finder->prefers_players) {
        // A player comes before all others.
        for (i = 0; i < count; i++) {
            R3Object *object = RS_handleToObject(points[i].object_handle);
            if (object && RS_objOwnerPlayerIndex(object) >= 0 && object->affiliation != finder->object->affiliation) {
                PLAYER *player = player_manager->RS_getOwner(object);
                if (player && RS_playerStateGet(&player->player_state) == PLAYER_PLAYS) {
                    finder->target = points[i];
                    finder->is_player_target = 1;
                    finder->time_left = 5.0f;
                    return 1;
                }
            }
        }
    }
    for (i = 0; i < count; i++) {
        R3Object *object = RS_handleToObject(points[i].object_handle);
        if (object && object->affiliation != finder->object->affiliation) {
            if (RS_objOwnerPlayerIndex(object) < 0 || RS_playerStateGet(&player_manager->RS_getOwner(object)->player_state) == PLAYER_PLAYS)
                break;
        }
    }
    if (i >= count) {
        finder->time_left = RS_randIntMax(100) * 0.001f;
        return 0;
    }
    finder->target = points[i];
    Transform *transform = RS_objectGetTransform(finder->target.object_handle);
    Vec3 way;
    way.RS_setDifference(transform->position, start->position);
    float share = RS_vec3Length(&way) / finder->range;
    if (share < 1.0f)
        finder->time_left = RS_clamp((1.0f - share) * finder->longest_time, finder->shortest_time, finder->longest_time);
    else
        finder->time_left = finder->shortest_time;
    return 1;
}

// The same as RS_targetFinderForgetTarget.
inline void RS_dropTarget(TargetFinder *finder)
{
    finder->target.object_handle = NO_HANDLE;
    finder->time_left = 0.0f;
    finder->is_player_target = 0;
}

// Lets a computer-controlled gun forget its target if that is a player who does not play at the moment, for example because he is destroyed. One that
// it has chosen because he is a player it also forgets when no player is left.
void RS_targetFinderDropLostTarget(TargetFinder *finder)
{
    if (finder->is_player_target) {
        ObjectIterator iterator;
        int handle = RS_objectIterFirst(GRP_PLAYER, &iterator);
        if (handle == NO_HANDLE)
            RS_dropTarget(finder);
    }
    R3Object *object = RS_handleToObject(finder->target.object_handle);
    if (object && RS_objOwnerPlayerIndex(object) >= 0) {
        PLAYER *player = player_manager->RS_getOwner(object);
        if (player && RS_playerStateGet(&player->player_state) != PLAYER_PLAYS)
            RS_dropTarget(finder);
    }
}

// Sets up how a computer-controlled object fires one of its weapons: from the settings in the level data, if it has some. All of them are shared out to eight
// frames in which they look whether they may fire.
//
// muzzle: see TargetFinder. kind: which weapon it is; see AIfire.
void AIfire::RS_set(R3Object *object, int muzzle, void *record, int kind)
{
    L3Dobject *l3d_obj = (L3Dobject *)record;
    RS_aiTargetingInit(this, object, l3d_obj, muzzle, kind);
    shot_count = 0;
    wait_time = 0.0f;
    gap_variation = 0.5f;
    ammo = -1;
    this->kind = kind;
    unk_98 = 0;
    is_firing = 0;
    fire_flags = 0;
    int i = 1;
    int best = 0;
    for (; i < 8; i++) {
        if (ai_fire_frame_counts[i] < ai_fire_frame_counts[best])
            best = i;
    }
    ai_fire_frame_counts[best]++;
    fire_frame = best;

    float side_angle; // in radians
    if (this->kind != 1) {
        L3DgunPart *gun;
        if (l3d_obj && (gun = l3d_obj->RS_getTargetPart()) != 0) {
            aim_cosine = cosf(RS_toRadians(gun->aim_angle));
            aim_range = gun->aim_range;
            burst_size = gun->burst_size;
            shot_gap = gun->shot_gap;
            burst_gap = gun->burst_gap;
            side_angle = RS_toRadians(gun->side_angle);
            if (RS_saveIsFlagOn(&current_saved_game, PROFILE_ACE_MODE_ON)) { // three times as fast; missiles are not
                burst_gap *= 0.33f;
                shot_gap *= 0.33f;
            }
        } else {
            aim_cosine = cosf(0.2617994f); // 15 degrees
            aim_range = 1000.0f;
            burst_size = 1;
            shot_gap = 0.0f;
            burst_gap = 0.0f;
            side_angle = 0.0f;
        }
    } else {
        L3DmissilePart *missiles;
        if (l3d_obj && (missiles = l3d_obj->RS_getMissileTargetPart()) != 0) {
            aim_cosine = cosf(RS_toRadians(missiles->aim_angle));
            aim_range = missiles->aim_range;
            burst_size = missiles->burst_size;
            shot_gap = missiles->shot_gap;
            burst_gap = missiles->burst_gap;
            side_angle = RS_toRadians(missiles->side_angle);
            ammo = missiles->ammo;
        } else {
            aim_cosine = cosf(0.2617994f); // 15 degrees
            aim_range = 1000.0f;
            burst_size = 1;
            shot_gap = 0.0f;
            burst_gap = 0.0f;
            side_angle = 0.0f;
        }
    }

    WPNbasic *weapons = dynamic_cast<WPNbasic *>(object);
    if (!weapons) {
        this->weapon = 0;
        weapon_kind = WEAPON_CONTROL_NONE;
        return;
    }
    int index;
    if (this->kind != 0) {
        if (this->kind == 2)
            index = 2;
        else
            index = 1;
    } else {
        index = 0;
    }
    WPNCtrlBase *control = RS_ownerGetWeapon(weapons, index);
    weapon_kind = control->RS_getKind();
    switch (weapon_kind) {
    case WEAPON_CONTROL_LASER:
    {
        this->weapon = control;
        float aim_limit = side_angle;
        if (aim_limit > 0.0f) {
            RS_laserSetSettings(static_cast<WPNCtrlLaser *>(control), 0, 0, &aim_limit);
            this->weapon->RS_setLeadsTarget(1);
        }
        break;
    }
    case WEAPON_CONTROL_SALVO_LASER:
    {
        this->weapon = control;
        float aim_limit = side_angle;
        if (aim_limit > 0.0f) {
            RS_laserSalvoSetSettings(static_cast<WPNCtrlLaser *>(control), 0, 0, &aim_limit);
            this->weapon->RS_setLeadsTarget(1);
        }
        break;
    }
    case WEAPON_CONTROL_BOMB:
        this->weapon = control;
        break;
    case WEAPON_CONTROL_ROCKET:
        this->weapon = control;
        break;
    }
}

// Lets a computer-controlled gun look for a target and fire at it when it may: when the time between its shots is over, and when the target is
// near enough and straight enough in front of its muzzle. The rest of a burst goes on without looking. Returns whether it fired.
int RS_aiFireUpdate(AIfire *weapon, float seconds)
{
    float min_squared = 0.5f;
    if (weapon->burst_size == 0) {
        weapon->is_firing = 0;
    } else {
        RS_targetFinderUpdate(weapon, seconds);
        weapon->wait_time -= seconds;
        if (weapon->shot_count) {
            weapon->is_firing = 1;
            if (weapon->wait_time <= 0.0f) {
                RS_aiFire(weapon);
                return 1;
            }
            return 0;
        } else {
            if (weapon->target.object_handle == NO_HANDLE) {
                weapon->is_firing = 0;
                return 0;
            }
            if ((frame_number & 7) != weapon->fire_frame)
                return 0;
            weapon->is_firing = 0;
            Transform muzzle;
            const Transform *start;
            if (weapon->start) {
                start = weapon->start;
            } else if (weapon->muzzle != -1) {
                RS_modelGetNodeTransform(&muzzle, weapon->object->model_handle, &weapon->object->transform, weapon->muzzle);
                start = &muzzle;
            } else {
                start = &weapon->object->transform;
            }
            Vec3 place;
            RS_handleToObject(weapon->target.object_handle)->RS_getAimPoint(weapon->target.point, &place);
            Vec3 way;
            Vec3 line;
            float length_squared = weapon->aim_range * weapon->aim_range;
            line.RS_setScaled(start->rotation[2], weapon->aim_range);
            way.RS_setDifference(place, start->position);
            // Compares squares that keep their sign, as RS_isInCone.
            float distance_squared = way.RS_dot(way);
            if (distance_squared >= length_squared || distance_squared < min_squared)
                return 0;
            float along = line.RS_dot(way);
            along = along < 0.0f ? -(along * along) : along * along;
            float low = weapon->aim_cosine;
            low = low * low * (low < 0.0f ? -distance_squared : distance_squared) * length_squared;
            if (along < low)
                return 0;
            weapon->is_firing = 1;
            if (weapon->wait_time > 0.0f)
                return 0;
            int can_fire;
            if (weapon->fire_flags & AI_FIRE_NEEDS_VIEW && RS_isPlayer(weapon->target.object_handle))
                can_fire = RS_sphereInAnyView(&weapon->object->transform.position, 4.0f);
            else
                can_fire = 1;
            if (can_fire) {
                RS_aiFire(weapon);
                return 1;
            }
        }
    }
    return 0;
}

// One more shot of the burst. Sets the time to the next one.
inline void RS_countShot(AIfire *weapon)
{
    weapon->shot_count++;
    if (weapon->shot_count >= weapon->burst_size) {
        weapon->wait_time = weapon->burst_gap;
        weapon->wait_time += weapon->burst_gap * weapon->gap_variation * RS_randIntMax(1000) * 0.001f;
        weapon->shot_count = 0;
    } else {
        weapon->wait_time = weapon->shot_gap;
        weapon->wait_time += weapon->shot_gap * weapon->gap_variation * RS_randIntMax(1000) * 0.001f;
    }
}

// The same for a weapon with salvos: the salvo has to be over first.
inline void RS_countSalvo(AIfire *weapon, float salvo_time)
{
    weapon->shot_count++;
    weapon->wait_time = salvo_time;
    if (weapon->shot_count >= weapon->burst_size) {
        weapon->wait_time = salvo_time + weapon->burst_gap;
        weapon->wait_time += weapon->burst_gap * weapon->gap_variation * RS_randIntMax(1000) * 0.001f;
        weapon->shot_count = 0;
    } else {
        weapon->wait_time = salvo_time + weapon->shot_gap;
        weapon->wait_time += weapon->shot_gap * weapon->gap_variation * RS_randIntMax(1000) * 0.001f;
    }
}

// Lets a computer-controlled object fire a weapon of any kind, if it has ammunition left, and works out when it may fire again: after the gap
// between two shots, or the longer one between two bursts, with a random share added to it.
void RS_aiFire(AIfire *weapon)
{
    if (weapon->ammo == 0)
        return;
    if (weapon->ammo > 0)
        weapon->ammo--;
    switch (weapon->weapon_kind) {
    case WEAPON_CONTROL_LASER:
        weapon->weapon->RS_aimAt(&weapon->target, 1);
        weapon->weapon->RS_fire();
        RS_countShot(weapon);
        break;
    case WEAPON_CONTROL_SALVO_LASER:
        weapon->weapon->RS_aimAt(&weapon->target, 1);
        weapon->weapon->RS_fire();
        RS_countSalvo(weapon, static_cast<WPNCtrlSalvoLaser *>(weapon->weapon)->RS_getSalvoTime());
        break;
    case WEAPON_CONTROL_BOMB:
        weapon->weapon->RS_fire();
        RS_countShot(weapon);
        break;
    case WEAPON_CONTROL_ROCKET:
        if (ai_rocket_count < current_game->max_rocket_count) {
            weapon->weapon->RS_aimAt(&weapon->target, 1);
            weapon->weapon->RS_fire();
        }
        RS_countShot(weapon);
        break;
    case WEAPON_CONTROL_GRENADE: // a grenade: these objects do not fire them this way
        break;
    }
    weapon->unk_98 = 0;
}

// Gives the place that a computer-controlled object has to aim at with a weapon, so that a shot from start hits the target although it moves.
int AIfire::RS_getTargetLeadPosition(Vec3 *result, const Vec3 *start)
{
    if (!start)
        start = &object->transform.position;
    switch (weapon_kind) {
    case WEAPON_CONTROL_LASER:
        return static_cast<WPNCtrlLaser *>(this->weapon)->RS_leadTarget(result, start, &target);
    case WEAPON_CONTROL_SALVO_LASER:
        return static_cast<WPNCtrlSalvoLaser *>(this->weapon)->RS_leadTarget(result, start, &target);
    case WEAPON_CONTROL_BOMB:
        return static_cast<WPNCtrlBomb *>(this->weapon)->RS_leadTarget(result, start, &target);
    case WEAPON_CONTROL_ROCKET:
        return static_cast<WPNCtrlRocket *>(this->weapon)->RS_leadTarget(result, start, &target);
    case WEAPON_CONTROL_GRENADE: // a grenade
        break;
    }
    return 0;
}

// Lets a weapon attack all objects of one more type. Returns 0 if there is no room for it.
int RS_targetFinderAddType(TargetFinder *weapon, int object_type)
{
    return RS_addTargetType(weapon, object_type);
}

// Lets a weapon attack one more object. Returns 0 if there is no room for it.
int RS_targetFinderAddObject(TargetFinder *weapon, int target)
{
    int i;
    for (i = 0; i < 4 && weapon->target_handles[i] != NO_HANDLE; i++)
        ;
    if (i >= 4)
        return 0;
    weapon->target_handles[i] = target;
    weapon->target_handles[i + 1] = NO_HANDLE;
    return 1;
}

// Removes all targets of a weapon.
void RS_targetFinderClear(TargetFinder *weapon)
{
    weapon->target_types[0] = OBJECT_TYPE_COUNT;
    weapon->target_handles[0] = NO_HANDLE;
    weapon->target.object_handle = NO_HANDLE;
    weapon->time_left = 0.0f;
    weapon->prefers_players = 0;
    weapon->is_player_target = 0;
}

// Lets a TargetFinder forget its target, so that it looks for another one at once.
void RS_targetFinderForgetTarget(TargetFinder *finder)
{
    finder->target.object_handle = NO_HANDLE;
    finder->time_left = 0.0f;
    finder->is_player_target = 0;
}

// Finds the target of a weapon that is nearest to its muzzle: one of the objects in target_handles if there is any, else one of the types.
int RS_aiFireFindNearestTarget(AIfire *weapon, WeaponTarget *result)
{
    Transform muzzle;
    const Transform *start;
    if (weapon->muzzle != -1) {
        RS_modelGetNodeTransform(&muzzle, weapon->object->model_handle, &weapon->object->transform, weapon->muzzle);
        start = &muzzle;
    } else
        start = &weapon->object->transform;
    if (!RS_targetFindNearestListed(result, 1, start, weapon->target_handles) && !RS_targetFindNearest(result, 1, start, weapon->target_types))
        return 0;
    return 1;
}

// Forgets how many objects look for targets in each frame.
void RS_targetFinderResetTurns()
{
    RS_memSet(target_finder_frame_counts, 0, sizeof(target_finder_frame_counts));
}

// Which players are among the targets of a weapon: 1 the first, 2 the second, 3 both, 0 none.
int RS_targetFinderGetPlayers(AIfire *weapon)
{
    int players = 0;
    for (int i = 0; i < 4 && weapon->target_handles[i] != NO_HANDLE; i++) {
        int player = RS_playerIndexFromHandle(&ai_shared, weapon->target_handles[i]);
        if (player != -1)
            players |= 1 << player;
    }
    return players;
}

// A computer-controlled object stops firing: with a burst of no shots RS_aiFireUpdate does nothing any more, until somebody sets burst_size again. A salvo that
// has begun does not go on.
void RS_aiFireStop(AIfire *weapon)
{
    weapon->burst_size = 0;
    switch (weapon->weapon_kind) {
    case WEAPON_CONTROL_LASER:
        weapon->weapon->RS_stopSalvo();
        break;
    case WEAPON_CONTROL_SALVO_LASER:
        weapon->weapon->RS_stopSalvo();
        break;
    case WEAPON_CONTROL_BOMB:
        weapon->weapon->RS_stopSalvo();
        break;
    case WEAPON_CONTROL_ROCKET:
        weapon->weapon->RS_stopSalvo();
        break;
    case WEAPON_CONTROL_GRENADE:
        break;
    }
}

// Forgets how many objects look whether they may fire in each frame.
void RS_aiFireResetTurns()
{
    RS_memSet(ai_fire_frame_counts, 0, sizeof(ai_fire_frame_counts));
}
