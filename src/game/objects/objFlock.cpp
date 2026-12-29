// The classes AIMOVEflock, AIMOVEfreeRoamingFlock and OBJflock.

class type_info;
#pragma implementation "AIMOVEflock"
#pragma implementation "AIMOVEfreeRoamingFlock"
#pragma implementation "OBJflock"

#include "asteroids/asteroid_field.h"
#include "characters/character.h"
#include "globals.h"
#include "graphics/view.h"
#include "level_data/level_data.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/flock.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "scripts/script.h"
#include "sky/sky.h"
#include "weapons/weapon.h"

extern "C" {

// Lets the whole flock leave the fight when one of its members does. Every member runs its script for that first; the leader then goes
// away, unless the level data says that it only runs its script.
void RS_flockStartLeaving(AIMOVEfreeRoamingFlock *roaming)
{
    if (roaming->state == ROAMING_LEAVE || roaming->has_left)
        return;
    roaming->has_left = 1;

    AIMOVE *leader = roaming->flock->members[0];
    if (leader) {
        L3DroamingPart *part = leader->free_roaming->l3d_part;
        if (part && part->flock_leave_script) {
            L3Dobject *l3d_obj = leader->l3d_obj;
            RS_scriptRun(l3d_obj->RS_getAddress(part->flock_leave_script), 1, l3d_obj, l3d_obj);
        }
        for (int i = 0; i < RS_flockSize(roaming); i++) {
            AIMOVE *member = roaming->flock->members[i];
            if (member && member->free_roaming)
                RS_roamRunLeaveScript(member->free_roaming);
        }
        if (part->leave_way == L3D_LEAVE_NOT)
            return;
        leader->free_roaming->RS_stopAttack();
        leader->free_roaming->RS_startLeaving();
    }
    roaming->state = ROAMING_LEAVE;
    roaming->flock->state = FLOCK_LEAVES;
}

}

// Sets up a flock from the level data: makes its leader, and gives the other members their places. Returns 0 if that fails.
int OBJflock::RS_initFromLevel(L3Dflock *l3d_flock)
{
    int i;

    RS_aiInit(l3d_flock, AI_SETS_ALL, 0);
    AIMOVEflock &move = *this;
    free_roaming = new AIMOVEfreeRoamingFlock(&move);
    free_roaming->flock = this;
    model_handle = 0;
    RS_objectAddType(this, GRP_HARMLESS);
    box_start = transform.position;
    box_end = box_start;
    places = 0;
    picture = 0;
    members = 0;
    sorted_members = 0;
    sorted_places = 0;
    is_wide = 0;
    stays_when_empty = 0;
    state = 0;
    wait_flag = RS_getFlagNumber(l3d_flock->wait_flag);
    member_count = l3d_flock->member_count;
    living_count = member_count;
    AI &ai = *this;
    RS_aiRemoveFromSides(&ai);
    next_formation = 9;
    formation_time = 0.0f;
    formation = l3d_flock->formation;
    if (formation == 0 || formation == 2 || formation == 8)
        row_size = member_count / 2;
    else
        row_size = l3d_flock->row_size;
    if (formation == 6 && member_count > 4) {
        RS_debugPrint("Error! diamond formation has %d obj!\n", member_count);
        member_count = 4;
    }
    spacing = l3d_flock->spacing;
    side_spacing = l3d_flock->spacing * 0.5f;

    flock_flags = 0;
    if (l3d_flock->is_loss_ignored)
        flock_flags = FLOCK_FLAG_LOSS_IGNORED;
    if (l3d_flock->unk_dc)
        flock_flags |= FLOCK_FLAG_TURNS_BACK;
    if (l3d_flock->unk_e0)
        flock_flags |= FLOCK_FLAG_10;
    player_distance = l3d_flock->player_distance;
    if (player_distance != 0.0f && player_distance < 45.0f)
        player_distance = 45.0f;
    flock_target = NO_HANDLE;

    if (member_count > 10) {
        sorted_members = (unsigned char *)RS_memAlloc(member_count * 2, 0);
        if (sorted_members) {
            sorted_places = &sorted_members[member_count];
            for (i = 0; i < member_count; i++) {
                sorted_members[i] = i;
                sorted_places[i] = i;
            }
        }
    }

    members = (AIMOVE **)RS_memAlloc(member_count * sizeof(AIMOVE *), 0);
    if (!members) {
        RS_objectRemove(this);
        return 0;
    }
    for (i = 0; i < member_count; i++)
        members[i] = 0;

    int has_places = 0;
    L3Dobject *l3d_member = RS_l3dObjectFromHandle(l3d_flock->member);
    if (l3d_member->object_class == 141 || l3d_member->object_class == 139 || l3d_member->object_class == 142 ||
        l3d_member->object_class == 143 || l3d_member->object_class == 146 || l3d_member->object_class == 153) {
        flock_flags |= FLOCK_FLAG_ATTACKS;
        has_places = 1;
    }
    if (member_count == 1)
        has_places = 0;
    if (!has_places) {
        places = 0;
        members_state = FLOCK_MEMBERS_OBJECTS;
    } else {
        places = (FlockPlace *)RS_memAlloc(member_count * sizeof(FlockPlace), 0);
        if (!places) {
            RS_objectRemove(this);
            return 0;
        }
        members_state = FLOCK_MEMBERS_PLACES;
    }
    if (!RS_flockCreateMembers(this, 1))
        return 0;

    R3Object *leader = members[0]->object;
    if (leader && dynamic_cast<OBJwalker *>(leader) && !current_game->has_no_landscape)
        flock_flags |= FLOCK_FLAG_AVOIDS_ALL;

    if (places) {
        places[0].position.u.values[0] = 0.0f;
        places[0].position.u.values[1] = 0.0f;
        places[0].position.u.values[2] = 0.0f;

        int kind;
        if (l3d_member->object_class == 139)
            kind = 4;
        else if (l3d_member->object_class == 141)
            kind = 0;
        else if (l3d_member->object_class == 142)
            kind = 2;
        else if (l3d_member->object_class == 146)
            kind = 1;
        else
            kind = 3;
        float burst_gap;
        if (members[0]->RS_getMainWeapon())
            burst_gap = members[0]->RS_getMainWeapon()->burst_gap;
        else
            burst_gap = 0.0f;
        for (i = 0; i < member_count; i++) {
            RS_flockPlaceMember(this, i, 0);
            places[i].wait_time = RS_randFloatMax(burst_gap);
            places[i].figure_kind = kind;
            int health = members[0]->object->health;
            places[i].health = health;
        }
        RS_objectAddType(this, GRP_AI_FLOCK_BLOKE);
        OBJcharacter *character = dynamic_cast<OBJcharacter *>(members[0]->object);
        if (character)
            picture = character->RS_getPicture() + 1;
        RS_worldDummyAddHandler(RS_flocksTakeLandscapeHit);
    }

    if (formation == 5 && free_roaming->area) {
        leader = members[0]->object;
        if (leader) {
            RS_changeTransform().position = leader->transform.position;
            RS_applyTransform();
        }
    }

    if (l3d_flock->has_width) {
        switch (formation) {
        case 0:
        case 2:
            width = ((member_count + 1) >> 1) * spacing;
            break;
        case 3:
            width = row_size * spacing;
            break;
        case 4:
            width = ((member_count + 3) >> 2) * spacing;
            break;
        case 5:
            width = spacing * RS_sqrt(member_count) * 0.5f;
            break;
        case 6:
            width = spacing * 2.0f;
            break;
        case 7:
            width = (RS_triangleGetRow(member_count - 1) + 1) * spacing;
            break;
        case 8:
            width = spacing * 2.0f;
            break;
        case 1:
            width = 0.0f;
            break;
        }
    } else {
        width = 0.0f;
    }
    if (free_roaming->area)
        free_roaming->RS_startStayInArea(free_roaming->area);
    return 1;
}

// Makes the objects of a flock's members: just the one of the leader, or those of all others once they come near enough to a player.
// Returns 0 if nothing is left of the flock.
int RS_flockCreateMembers(OBJflock *flock, int is_leader)
{
    int failed = 0;
    L3Dobject *l3d_member = RS_l3dObjectFromHandle(((L3Dflock *)flock->l3d_obj)->member);

    if (!l3d_member) {
        flock->stays_when_empty = 0;
        flock->living_count = 0;
        return 0;
    }

    for (int i = 0; i < flock->member_count; i++) {
        if (i == 0 && is_leader != 1)
            continue;
        if (flock->places && !flock->places[i].health && is_leader != 1)
            continue;

        int handle = RS_objectCreateFromRecord(l3d_member);
        if (handle != NO_HANDLE) {
            R3Object *object = RS_handleToObject(handle);
            AIMOVE *move = dynamic_cast<AIMOVE *>(object);
            flock->radar_color = RS_objectHasDrawFlags(object, 0x200) ? object->target_mode : 0;
            flock->members[i - failed] = move;

            Transform &transform = object->RS_changeTransform();
            transform = flock->transform;
            if (is_leader) {
                RS_flockPlaceMember(flock, i - failed, object);
            } else {
                const R3Object *leader = flock->members[0]->object;
                transform.rotation[2] = leader->transform.rotation[2];
                transform.rotation[1] = leader->transform.rotation[1];
                transform.rotation[0] = leader->transform.rotation[0];
                AIfire *fire = move->RS_getMainWeapon();
                if (fire)
                    fire->wait_time = RS_randFloatMax(fire->burst_gap);
                transform.position.RS_setSum(flock->places[i].position, leader->transform.position);
            }

            if (!move->free_roaming)
                RS_aiMoveWake(move, 1);
            AIMOVEfreeRoaming *roaming = move->free_roaming;
            RS_roamChangeState(roaming, 0);
            roaming->flock = flock;
            if (i == 0) {
                flock->free_roaming->turn_speed = roaming->turn_speed;
                flock->free_roaming->attack_turn_speed = roaming->attack_turn_speed;
                flock->free_roaming->speed = roaming->speed;
                flock->free_roaming->low_speed = roaming->low_speed;
                flock->free_roaming->high_speed = roaming->high_speed;
                flock->free_roaming->acceleration = roaming->acceleration;
                flock->free_roaming->area = roaming->area;
                if (flock->path) {
                    float speed;
                    if (roaming->state != ROAMING_WAIT)
                        speed = flock->free_roaming->speed;
                    else
                        speed = 0.0f;
                    RS_pathSetSpeedTarget(flock->path, speed, 0.0f, 0);
                }
            }
            roaming->turn_speed *= 1.2f;
            roaming->acceleration *= 3.0f;
            if (roaming->state != ROAMING_WAIT)
                transform.speed = flock->free_roaming->speed;
            else
                transform.speed = 0.0f;
            transform.velocity.RS_setScaled(transform.rotation[2], transform.speed);
            RS_aiMoveFindRoom(move);
            if (roaming->flags & ROAMING_ON_GROUND) {
                transform.position.u.values[1] = RS_groundGetHeight(transform.position.u.values[0], transform.position.u.values[1],
                    transform.position.u.values[2], 0, roaming->bloke_plane, roaming->move->room, NO_HANDLE, 0, 1, 0);
            }
            object->RS_applyTransform();

            AIMOVEcharacter *character = move->RS_getCharacterMove();
            if (character)
                character->RS_setPlace(transform.position);
            if (flock->formation == 5 && flock->state == FLOCK_AREA)
                move->free_roaming->state_data.area.time_left = 0.0f;
            if (is_leader != 1) {
                AIMOVEfreeRoaming *leader = flock->members[0]->free_roaming;
                if (leader->state == ROAMING_ROUTE ||
                    (leader->state >= ROAMING_FIRST_SHORT && leader->state <= ROAMING_LAST_SHORT && leader->saved_state->state == ROAMING_ROUTE))
                    move->free_roaming->RS_routeToTarget();
            }
        } else {
            failed++;
            if (i == 0) {
                flock->living_count = 0;
                flock->stays_when_empty = 0;
                return 0;
            }
            continue;
        }
        if (i == 0 && flock->places && is_leader == 1)
            break;
    }

    flock->living_count -= failed;
    if (!flock->living_count) {
        flock->stays_when_empty = 0;
        return 0;
    }
    RS_flockSetLeaderSpeeds(flock);
    if (flock->members[0]->object)
        flock->affiliation = flock->members[0]->object->affiliation;
    return 1;
}

// Which other member of a flock a member flies behind, by the formation; 0: the leader.
int RS_flockGetFrontMember(const OBJflock *flock, int member, int formation)
{
    int front = 0;

    switch (formation) {
    case 0:
    case 2:
        if (member == flock->row_size + 1)
            break;
        // falls through
    case 1:
        front = member - 1;
        if (front < 0)
            front = 0;
        break;
    case 3:
        if (member >= flock->row_size)
            front = member - flock->row_size;
        break;
    case 4: {
        int place = member - 4;
        if (place < 0)
            place = 0;
        front = place;
        break;
    }
    case 7: {
        int row = RS_triangleGetRow(member);
        front = member - triangle_rows[row].step;
        if (front < triangle_rows[row - 1].first)
            front = triangle_rows[row - 1].first;
        else if (front > triangle_rows[row - 1].last)
            front = triangle_rows[row - 1].last;
        break;
    }
    case 8:
        if (member > 1 && member != flock->row_size)
            front = member - 1;
        break;
    case 5:
        front = 0;
        break;
    case 6:
        break;
    }
    return front;
}

// A random place in the area that a flock is in.
inline void RS_flockRandomPlace(OBJflock *flock, Vec3 *result)
{
    RS_areaRandomPlace(flock->free_roaming, flock->free_roaming->area, result);
}

// Puts a member of a flock at its place in the formation, seen from the member in front of it. With places the result goes there, else to
// the object of the member.
void RS_flockPlaceMember(OBJflock *flock, int member, R3Object *object)
{
    if (!member) {
        if (flock->formation == 5 && flock->free_roaming->area) {
            R3Object *leader = flock->members[0]->object;
            if (leader) {
                Transform &transform = leader->RS_changeTransform();
                RS_areaRandomPlace(flock->free_roaming, flock->free_roaming->area, &transform.position);
                leader->RS_applyTransform();
            }
        }
        return;
    }

    Vec3 place;
    switch (flock->formation) {
    case 0:
        if (member <= flock->row_size)
            place.u.values[0] = -flock->spacing;
        else
            place.u.values[0] = flock->spacing;
        place.u.values[2] = -flock->spacing;
        place.u.values[1] = 0.0f;
        break;
    case 1:
        place.u.values[0] = 0.0f;
        place.u.values[1] = 0.0f;
        place.u.values[2] = -flock->spacing;
        break;
    case 2:
        if (member <= flock->row_size)
            place.u.values[0] = -flock->spacing;
        else
            place.u.values[0] = flock->spacing;
        place.u.values[2] = -flock->spacing;
        if (member)
            place.u.values[1] = 5.0f;
        else
            place.u.values[1] = 0.0f;
        break;
    case 3:
        if (member < flock->row_size) {
            if (member & 1)
                place.u.values[0] = ((member + 1) >> 1) % flock->row_size * flock->spacing;
            else
                place.u.values[0] = -(((member + 1) >> 1) % flock->row_size) * flock->spacing;
            place.u.values[2] = 0.0f;
        } else {
            place.u.values[2] = -flock->spacing;
            place.u.values[0] = 0.0f;
        }
        place.u.values[1] = 0.0f;
        break;
    case 4:
        if (member & 1)
            place.u.values[0] = flock->spacing;
        else
            place.u.values[0] = -flock->spacing;
        if (member & 2)
            place.u.values[1] = -flock->spacing;
        else
            place.u.values[1] = flock->spacing;
        place.u.values[2] = -flock->spacing;
        break;
    case 5:
        if (flock->free_roaming->area) {
            RS_flockRandomPlace(flock, &place);
        } else {
            float size = flock->spacing * RS_sqrt(flock->member_count) * 0.5f;
            place.u.values[0] = RS_randRange(-size, size);
            if (flock->members[0]->free_roaming->flags & ROAMING_ON_GROUND)
                place.u.values[1] = 0.0f;
            else
                place.u.values[1] = RS_randRange(-size, size);
            place.u.values[2] = RS_randRange(-size, size);
        }
        break;
    case 6:
        if ((member & 1) == 0) {
            place.u.values[0] = 0.0f;
            place.u.values[2] = 0.0f;
            place.u.values[1] = flock->spacing * 2.0f;
        } else {
            if (member == 1)
                place.u.values[0] = flock->spacing;
            else
                place.u.values[0] = -flock->spacing;
            place.u.values[1] = flock->spacing;
            place.u.values[2] = flock->spacing * -0.5f;
        }
        break;
    case 7: {
        int row = RS_triangleGetRow(member);
        int first = triangle_rows[row].first;
        int last = triangle_rows[row].last;
        if (member == first)
            place.u.values[0] = -flock->spacing;
        else if (member == last)
            place.u.values[0] = flock->spacing;
        else
            place.u.values[0] = 0.0f;
        place.u.values[1] = 0.0f;
        place.u.values[2] = -flock->spacing;
        break;
    }
    case 8:
        if (member == 1) {
            place.u.values[0] = flock->spacing;
            place.u.values[1] = flock->spacing;
            place.u.values[2] = -flock->spacing * 2.0f;
        } else if (member == flock->row_size) {
            place.u.values[0] = -flock->spacing;
            place.u.values[1] = -flock->spacing;
            place.u.values[2] = -flock->spacing * 3.0f;
        } else {
            place.u.values[0] = 0.0f;
            place.u.values[1] = 0.0f;
            place.u.values[2] = -flock->spacing * 3.0f;
        }
        break;
    }

    if (!flock->places || !flock->members_state) {
        if (flock->formation != 5 || !flock->free_roaming->area) {
            Matrix34 matrix;
            AIMOVE *front = flock->members[RS_flockGetFrontMember(flock, member, flock->formation)];
            Mtx43ToMtxScaled(front ? RS_getTransformOf(front->object) : 0, matrix);
            PSMTXMultVec(&place, matrix, &place);
        }
        object->RS_changeTransform().position = place;
        object->RS_applyTransform();
    } else {
        int front = RS_flockGetFrontMember(flock, member, flock->formation);
        if (flock->formation != 5 || !flock->free_roaming->area) {
            place.RS_add(flock->places[front].position);
        } else {
            R3Object *leader = flock->members[0]->object;
            if (leader)
                place.RS_subtract(leader->transform.position);
        }
        flock->places[member].position = place;
    }
}

// The same as RS_flockGetFrontTransform.
inline Transform *RS_getFrontTransform(const OBJflock *flock, int member, int formation, int *result)
{
    int front = RS_flockGetFrontMember(flock, member, formation);
    AIMOVE *move = flock->members[front];
    Transform *transform = move ? RS_getTransformOf(move->object) : 0;

    if (result)
        *result = front;
    return transform;
}

// The place in its area that a roaming object goes to.
inline Vec3 RS_getAreaPlace(const AIMOVEfreeRoaming *roaming) { return roaming->state_data.area.place; }

// How far ahead of its place a member goes: from 0 to 0.9 of the spacing. share: of its highest speed.
inline float RS_getShareAhead(float share)
{
    share -= 0.1f;
    if (share > 1.0f)
        share = 1.0f;
    else if (share < 0.0f)
        share = 0.0f;
    return share * 0.9f;
}

// Finds the place where a member of a flock should be: as RS_flockPlaceMember, but for members that already fly. If the member in front of it has no
// object, the place of that one is found first in the same way.
void RS_flockGetMemberPlace(OBJflock *flock, float *x, float *y, float *z, int member, AIMOVE *move, int formation, MatrixValue *result_matrix,
    Transform *front_transform)
{
    Transform found;
    MatrixValue matrix;
    Vec3 place;
    int front;
    Transform *transform = RS_getFrontTransform(flock, member, formation, &front);

    if (!transform) {
        float found_x;
        float found_y;
        float found_z;
        RS_flockGetMemberPlace(flock, &found_x, &found_y, &found_z, front, 0, formation, &matrix, &found);
        transform = &found;
        matrix.matrix[0][3] = found_x;
        matrix.matrix[1][3] = found_y;
        matrix.matrix[2][3] = found_z;
        found.position.u.values[0] = found_x;
        found.position.u.values[1] = found_y;
        found.position.u.values[2] = found_z;
    } else {
        int is_done = 0;
        AIMOVE *front_move = flock->members[front];
        if (front_move && (front_move->free_roaming->state == ROAMING_WEAVE || front_move->free_roaming->state == ROAMING_TURN)) {
            found = *transform;
            RS_mtxRotateLocalAxisDeg(&found, 2, RS_transformGetRoll(&found) * 57.29578f);
            Mtx43ToMtxScaled(&found, matrix.matrix);
            is_done = 1;
        }
        if (!is_done)
            Mtx43ToMtxScaled(transform, matrix.matrix);
    }

    if (move && move->free_roaming->sway_strength != 0.0f) {
        AIMOVE *front_move = flock->members[front];
        if (front_move) {
            matrix.matrix[0][3] -= front_move->free_roaming->sway.u.values[0];
            matrix.matrix[1][3] -= front_move->free_roaming->sway.u.values[1];
            matrix.matrix[2][3] -= front_move->free_roaming->sway.u.values[2];
        }
    }

    switch (formation) {
    case 0:
        if (member <= flock->row_size)
            place.u.values[0] = -flock->spacing;
        else
            place.u.values[0] = flock->spacing;
        place.u.values[2] = flock->spacing * 0.9f - flock->spacing;
        place.u.values[1] = 0.0f;
        break;
    case 1:
        place.u.values[0] = 0.0f;
        place.u.values[1] = 0.0f;
        place.u.values[2] = flock->spacing * (0.9f - 1.0f);
        break;
    case 2:
        if (member <= flock->row_size)
            place.u.values[0] = -flock->spacing;
        else
            place.u.values[0] = flock->spacing;
        place.u.values[2] = flock->spacing * 0.9f - flock->spacing;
        if (member)
            place.u.values[1] = 5.0f;
        else
            place.u.values[1] = 0.0f;
        break;
    case 3:
        if (member < flock->row_size) {
            if (member & 1)
                place.u.values[0] = ((member + 1) >> 1) % flock->row_size * flock->spacing;
            else
                place.u.values[0] = -(((member + 1) >> 1) % flock->row_size) * flock->spacing;
            place.u.values[2] = flock->spacing * 0.9f;
        } else {
            place.u.values[2] = flock->spacing * (0.9f - 1.0f);
            place.u.values[0] = 0.0f;
        }
        place.u.values[1] = 0.0f;
        break;
    case 4:
        if (member & 1)
            place.u.values[0] = flock->spacing;
        else
            place.u.values[0] = -flock->spacing;
        if (member & 2)
            place.u.values[1] = -flock->spacing;
        else
            place.u.values[1] = flock->spacing;
        place.u.values[2] = flock->spacing * 0.9f - flock->spacing;
        break;
    case 5: {
        AIMOVEfreeRoaming *roaming = move->free_roaming;
        if (roaming->area && flock->state == FLOCK_AREA) {
            if (!roaming->l3d_part || !roaming->l3d_part->is_staying)
                RS_roamChangeAreaPlace(roaming, roaming->area);
            place = RS_getAreaPlace(move->free_roaming);
        } else {
            Vec3 way;
            way.RS_setDifference(move->object->transform.position, transform->position);
            float distance = RS_vec3Length(&way);
            if (distance < flock->spacing * RS_sqrt(flock->member_count) * 0.5f) {
                if (transform->speed != 0.0f) {
                    place.RS_setAlong(move->object->transform.position, transform->rotation[2], flock->spacing * 0.9f);
                } else {
                    place.RS_setAlong(move->object->transform.position, transform->rotation[2],
                                      flock->spacing * RS_getShareAhead(move->object->transform.speed / move->free_roaming->high_speed));
                }
            } else {
                place = transform->position;
            }
        }
        break;
    }
    case 6:
        if ((member & 1) == 0) {
            place.u.values[0] = 0.0f;
            place.u.values[1] = flock->spacing * 2.0f;
            place.u.values[2] = flock->spacing * 0.9f;
        } else {
            if (member == 1)
                place.u.values[0] = flock->spacing;
            else
                place.u.values[0] = -flock->spacing;
            place.u.values[1] = flock->spacing;
            place.u.values[2] = flock->spacing * (0.9f - 1.0f);
        }
        break;
    case 7: {
        int row = RS_triangleGetRow(member);
        int first = triangle_rows[row].first;
        int last = triangle_rows[row].last;
        if (member == first)
            place.u.values[0] = -flock->spacing;
        else if (member == last)
            place.u.values[0] = flock->spacing;
        else
            place.u.values[0] = 0.0f;
        place.u.values[1] = 0.0f;
        place.u.values[2] = flock->spacing * (0.9f - 1.0f);
        break;
    }
    case 8:
        if (member == 1) {
            place.u.values[0] = flock->spacing;
            place.u.values[1] = flock->spacing;
            place.u.values[2] = -flock->spacing;
        } else if (member == flock->row_size) {
            place.u.values[0] = -flock->spacing;
            place.u.values[1] = -flock->spacing;
            place.u.values[2] = -flock->spacing * 2.0f;
        } else {
            place.u.values[0] = 0.0f;
            place.u.values[1] = 0.0f;
            place.u.values[2] = -flock->spacing * 2.0f;
        }
        break;
    }

    if (formation != 5)
        PSMTXMultVec(&place, matrix.matrix, &place);
    *x = place.u.values[0];
    *y = place.u.values[1];
    *z = place.u.values[2];
    if (result_matrix)
        *result_matrix = matrix;
    if (front_transform)
        *front_transform = *transform;
}

extern "C" {

// Looks for other members near one of a flock, seen from above: whether one is ahead of it and not farther to its left than side_spacing, where the
// nearest one is, and how strongly that counts. If the flock keeps its members sorted, only the neighbours on both sides in that order are looked at.
void RS_flockCheckNeighbours(OBJflock *flock, R3Object *object, int member, unsigned char *is_blocked, float *heading, float *strength)
{
    *is_blocked = 0;
    *heading = 0.0f;
    *strength = 0.0f;
    if (flock->members_state == FLOCK_MEMBERS_PLACES)
        return;

    const Transform &transform = object->transform;
    float range = (flock->side_spacing + flock->spacing) * 0.5f;
    float nearest = range * range;
    float range_squared = nearest;

    float distance;
    float x;
    float y;
    float z;

    if (flock->sorted_members) {
        for (int is_up = 0; is_up <= 1; is_up++) {
            int place = flock->sorted_places[member];
            for (;;) {
                if (is_up) {
                    place++;
                    if (place == flock->member_count)
                        break;
                } else {
                    place--;
                    if (place < 0)
                        break;
                }
                AIMOVE *other = flock->members[flock->sorted_members[place]];
                if (!other || !other->object)
                    continue;
                const Transform &other_transform = other->object->transform;
                x = transform.position.u.values[0] - other_transform.position.u.values[0];
                if (flock->is_wide && RS_abs(x) >= range)
                    break;
                z = transform.position.u.values[2] - other_transform.position.u.values[2];
                if (!flock->is_wide && RS_abs(z) >= range)
                    break;
                y = transform.position.u.values[1] - other_transform.position.u.values[1];
                distance = z * z + (x * x + y * y);
                if (distance >= range_squared)
                    continue;
                Vec3 seen;
                seen.u.values[2] = z * transform.rotation[2].u.values[2] + x * transform.rotation[2].u.values[0];
                if (seen.u.values[2] < 0.0f) {
                    seen.u.values[0] = -x * transform.rotation[2].u.values[2] + z * transform.rotation[2].u.values[0];
                    if (RS_abs(seen.u.values[0] < flock->side_spacing ? 1.0f : 0.0f) != 0.0f)
                        *is_blocked = 1;
                }
                if (distance < nearest) {
                    *heading = RS_directionGetHeading(x, z);
                    *strength = 1.0f;
                    nearest = distance;
                }
            }
        }
    } else {
        for (int i = 0; i < flock->member_count; i++) {
            AIMOVE *other = flock->members[i];
            if (!other || !other->object || object == other->object)
                continue;
            const Transform &other_transform = other->object->transform;
            y = transform.position.u.values[1] - other_transform.position.u.values[1];
            x = transform.position.u.values[0] - other_transform.position.u.values[0];
            z = transform.position.u.values[2] - other_transform.position.u.values[2];
            distance = z * z + (x * x + y * y);
            if (distance >= range_squared)
                continue;
            float length = RS_sqrt(distance);
            Vec3 seen;
            seen.u.values[0] = -x * transform.rotation[2].u.values[2] + z * transform.rotation[2].u.values[0];
            seen.u.values[2] = z * transform.rotation[2].u.values[2] + x * transform.rotation[2].u.values[0];
            if (seen.u.values[2] < 0.0f) {
                if (RS_abs(seen.u.values[0] < flock->side_spacing ? 1.0f : 0.0f) != 0.0f)
                    *is_blocked = 1;
            }
            // BUG: nearest is a square at first, but the length is not.
            if (length < nearest) {
                *heading = RS_directionGetHeading(x, z);
                *strength = 1.0f;
                nearest = length;
            }
        }
    }
}

}

// Sorts the members of a flock by x or by z, whichever they are spread out along more. In every frame just a few change their place.
void RS_flockSortMembers(OBJflock *flock)
{
    const Transform *transforms[256];
    int i;
    for (i = 0; i < flock->member_count; i++) {
        AIMOVE *member = flock->members[i];
        if (member)
            transforms[i] = &member->object->transform;
        else
            transforms[i] = 0;
    }

    float end_x = transforms[0]->position.u.values[0];
    float end_z = transforms[0]->position.u.values[2];
    float start_x = end_x;
    float start_z = end_z;
    float x;
    float z;
    if (flock->is_wide) {
        for (i = 1; i < flock->member_count; i++) {
            int place = i;
            const Transform *transform = transforms[flock->sorted_members[i]];
            if (transform) {
                x = transform->position.u.values[0];
                z = transform->position.u.values[2];
                if (x < start_x)
                    start_x = x;
                else if (x > end_x)
                    end_x = x;
                if (z < start_z)
                    start_z = z;
                else if (z > end_z)
                    end_z = z;
            } else {
                x = 100000000.0f;
            }

            while (place > 0 && transforms[flock->sorted_members[place - 1]] &&
                x < transforms[flock->sorted_members[place - 1]]->position.u.values[0]) {
                unsigned char member = flock->sorted_members[place];
                flock->sorted_members[place] = flock->sorted_members[place - 1];
                flock->sorted_members[place - 1] = member;
                flock->sorted_places[flock->sorted_members[place]] = place;
                flock->sorted_places[flock->sorted_members[place - 1]] = place - 1;
                place--;
            }
        }
    } else {
        for (i = 1; i < flock->member_count; i++) {
            int place = i;
            const Transform *transform = transforms[flock->sorted_members[i]];
            if (transform) {
                x = transform->position.u.values[0];
                z = transform->position.u.values[2];
                if (x < start_x)
                    start_x = x;
                else if (x > end_x)
                    end_x = x;
                if (z < start_z)
                    start_z = z;
                else if (z > end_z)
                    end_z = z;
            } else {
                z = 100000000.0f;
            }

            while (place > 0 && transforms[flock->sorted_members[place - 1]] &&
                z < transforms[flock->sorted_members[place - 1]]->position.u.values[2]) {
                unsigned char member = flock->sorted_members[place];
                flock->sorted_members[place] = flock->sorted_members[place - 1];
                flock->sorted_members[place - 1] = member;
                flock->sorted_places[flock->sorted_members[place]] = place;
                flock->sorted_places[flock->sorted_members[place - 1]] = place - 1;
                place--;
            }
        }
    }
    if (end_x - start_x > end_z - start_z)
        flock->is_wide = 1;
    else
        flock->is_wide = 0;
}

// Finds the box around all members of a flock. Members without an object that are on the ground get their height first.
void RS_flockUpdateBox(OBJflock *flock)
{
    if (!flock->members[0])
        return;

    const Transform *leader = &flock->members[0]->object->transform;
    AIMOVEfreeRoaming *roaming = flock->members[0]->free_roaming;
    if (!flock->members_state) {
        flock->box_start = leader->position;
        flock->box_end = flock->box_start;
    } else {
        flock->box_start.u.values[0] = 0.0f;
        flock->box_start.u.values[1] = 0.0f;
        flock->box_start.u.values[2] = 0.0f;
        flock->box_end.u.values[0] = 0.0f;
        flock->box_end.u.values[1] = 0.0f;
        flock->box_end.u.values[2] = 0.0f;
    }

    for (int i = 1; i < flock->member_count; i++) {
        if (flock->members_state == FLOCK_MEMBERS_PLACES && roaming->flags & ROAMING_ON_GROUND) {
            flock->places[i].position.u.values[1] = RS_groundGetHeight(flock->places[i].position.u.values[0] + leader->position.u.values[0],
                leader->position.u.values[1], flock->places[i].position.u.values[2] + leader->position.u.values[2], 0,
                roaming->bloke_plane, roaming->move->room, NO_HANDLE, 0, 1, 0) - leader->position.u.values[1];
        }

        const Vec3 *place;
        if (flock->members_state == FLOCK_MEMBERS_PLACES) {
            place = &flock->places[i].position;
        } else {
            if (!flock->members[i])
                continue;
            place = &flock->members[i]->object->transform.position;
        }
        if (place->u.values[0] < flock->box_start.u.values[0])
            flock->box_start.u.values[0] = place->u.values[0];
        else if (place->u.values[0] > flock->box_end.u.values[0])
            flock->box_end.u.values[0] = place->u.values[0];
        if (place->u.values[1] < flock->box_start.u.values[1])
            flock->box_start.u.values[1] = place->u.values[1];
        else if (place->u.values[1] > flock->box_end.u.values[1])
            flock->box_end.u.values[1] = place->u.values[1];
        if (place->u.values[2] < flock->box_start.u.values[2])
            flock->box_start.u.values[2] = place->u.values[2];
        else if (place->u.values[2] > flock->box_end.u.values[2])
            flock->box_end.u.values[2] = place->u.values[2];
    }

    if (flock->members_state == FLOCK_MEMBERS_PLACES) {
        flock->box_start.RS_add(leader->position);
        flock->box_end.RS_add(leader->position);
    }
}

// Updates a flock: makes the objects of its members when a player comes near, or takes them away again when they are far off, lets it keep its distance to the
// player on its path, and moves each member to its place in the formation.
void OBJflock::RS_update()
{
    if (!living_count) {
        if (!stays_when_empty)
            RS_objectRemove(this);
        return;
    }

    const Transform &leader_transform = members[0]->object->transform;
    if (places && members[0]->object) {
        float distance = RS_camerasGetNearestDistance(&members[0]->free_roaming->move->object->transform.position);
        Vec3 size;
        Sphere sphere;
        sphere.center.RS_setSum(box_start, box_end);
        sphere.center.RS_scale(0.5f);
        size.RS_setDifference(box_end, box_start);
        sphere.radius = size.u.values[0];
        if (sphere.radius < size.u.values[1])
            sphere.radius = size.u.values[1];
        if (sphere.radius < size.u.values[2])
            sphere.radius = size.u.values[2];
        sphere.radius *= 0.7f;
        distance -= sphere.radius;
        if (members_state == FLOCK_MEMBERS_OBJECTS) {
            if ((distance > 550.0f && current_game->has_no_landscape) || (distance > 150.0f && !current_game->has_no_landscape))
                RS_flockRemoveMemberObjects(this);
        } else {
            if ((distance < 500.0f && current_game->has_no_landscape) || (distance < 120.0f && !current_game->has_no_landscape)) {
                members_state = FLOCK_MEMBERS_OBJECTS;
                RS_flockCreateMembers(this, 0);
            }
        }
    }
    if (!RS_flockCanGo(this))
        return;
    if (members_state == FLOCK_MEMBERS_OBJECTS)
        RS_flockHideMembers(this);

    float player_distance = 0.0f;
    R3Object *player_object = 0;
    const Transform *player_transform = 0;
    signed char player_index = 0;
    int i;
    if (this->player_distance != 0.0f && flock_target != NO_HANDLE && !control) {
        float nearest = -1.0f;
        PLAYER *player = 0;
        for (i = 0; i < (int)player_manager->RS_getCount(); i++) {
            const PLAYERinfo &info = player_manager->entries[i];
            R3Object *object = info.object;
            if (object) {
                float distance = RS_vec3Distance(&this->transform.position, &object->transform.position);
                if (nearest == -1.0f || distance < nearest) {
                    nearest = distance;
                    player_object = object;
                    player_index = i;
                    player = player_manager->entries[i].player;
                }
            }
        }
        if (player && RS_playerStateGet(&player->player_state) == PLAYER_FALLS && state != FLOCK_FLIES_OFF) {
            state = FLOCK_FLIES_OFF;
            state_time = 0.0f;
        }

        if (player_object) {
            Vec3 way;
            way.RS_setDifference(this->transform.position, player_object->transform.position);
            way.u.values[1] = 0.0f;
            player_transform = &player_object->transform;
            player_distance = RS_vec3Length(&way);
            if (player_distance < 0.0f)
                player_distance = 0.0f;
            switch (state) {
            case FLOCK_ON_PATH:
            case FLOCK_GOES_AWAY: {
                float near_distance = this->player_distance - 30.0f;
                if (near_distance < 0.0f)
                    near_distance = 0.0f;
                float far_distance = this->player_distance + 50.0f;
                float low_speed = members[0]->free_roaming->low_speed;
                float high_speed = members[0]->free_roaming->high_speed;
                float player_speed = player_transform->speed;
                if (player_speed < low_speed)
                    player_speed = low_speed;
                else if (player_speed > high_speed)
                    player_speed = high_speed;
                float speed;
                if (state == FLOCK_ON_PATH) {
                    if (player_distance < near_distance)
                        speed = low_speed;
                    else if (player_distance < this->player_distance)
                        speed = low_speed + (player_distance - near_distance) * (player_speed - low_speed) / (this->player_distance - near_distance);
                    else if (player_distance < far_distance)
                        speed = player_speed + (player_distance - this->player_distance) * (high_speed - player_speed) / (far_distance
                            - this->player_distance);
                    else
                        speed = high_speed;
                    if (player_distance - this->player_distance < 10.0f && members[0]->object) {
                        Vec3 leader_way;
                        leader_way.RS_setDifference(this->transform.position, members[0]->object->transform.position);
                        if (RS_vec3Length(&leader_way) < 30.0f && ai_shared.players[player_index]->has_pressed)
                            state = FLOCK_COMES_CLOSE;
                    }
                } else {
                    if (player_distance < near_distance)
                        speed = high_speed;
                    else if (player_distance < this->player_distance)
                        speed = high_speed + (player_distance - near_distance) * (player_speed - high_speed) / (this->player_distance
                            - near_distance);
                    else if (player_distance < far_distance)
                        speed = player_speed + (player_distance - this->player_distance) * (low_speed - player_speed) / (far_distance
                            - this->player_distance);
                    else
                        speed = low_speed;
                    if (flock_flags & FLOCK_FLAG_TURNS_BACK) {
                        state_time -= frame_seconds;
                        if (state_time <= 0.0f) {
                            state_time = 0.0f;
                            state = FLOCK_TURNS_BACK;
                        }
                    }
                }
                RS_pathSetSpeedTarget(path, speed, 0.0f, 0);
                break;
            }
            case FLOCK_COMES_CLOSE:
            case FLOCK_OVER_PLAYER:
                RS_pathSetSpeedTarget(path, player_transform->speed + 80.0f, 0.0f, 0);
                break;
            case FLOCK_TURNS_BACK:
                RS_pathSetSpeedTarget(path, player_transform->speed + 10.0f, 0.0f, 0);
                break;
            }
            if (members[0]->object) {
                way.RS_setDifference(members[0]->object->transform.position, player_object->transform.position);
                player_distance = RS_vec3Length(&way);
            }
        } else {
            flock_target = NO_HANDLE;
            state = FLOCK_ON_PATH;
            flock_flags &= ~FLOCK_FLAG_LOSS_IGNORED;
        }
    }

    switch (state) {
    case FLOCK_FLIES_OFF:
        RS_aiUpdate(frame_seconds);
        break;
    case FLOCK_TURNS_BACK:
        if (this->transform.position.u.values[0] - leader_transform.position.u.values[0] >= 80.0f)
            break;
    case FLOCK_ON_PATH:
    case FLOCK_COMES_CLOSE:
    case FLOCK_OVER_PLAYER:
    case FLOCK_GOES_AWAY:
        RS_aiUpdate(frame_seconds);
        break;
    default: {
        AIMOVE &move = *this;
        if (move.l3d_obj)
            RS_aiMoveRunAreaTriggers(&move, move.l3d_obj, &members[0]->object->transform.position);
        break;
    }
    }

    if (sorted_members && members_state == FLOCK_MEMBERS_OBJECTS)
        RS_flockSortMembers(this);

    float spacing_squared = spacing * spacing;
    int unk_40 = 0;
    float leader_heading = 0.0f;
    for (i = 0; i < member_count; i++) {
        if (members_state && i)
            continue;
        AIMOVE *move = members[i];
        if (!move)
            continue;
        R3Object *object = move->object;
        if (object->object_flags & OBJECT_ION_DISABLED)
            continue;
        Transform &transform = object->transform;
        AIMOVEfreeRoaming *roaming = move->free_roaming;
        if ((formation == 1 && i) || (formation == 3 && i >= row_size)) {
            AIfire *fire = move->RS_getMainWeapon();
            if (fire)
                fire->wait_time = fire->burst_gap;
        }
        if (roaming->flags & ROAMING_CAN_RISE)
            continue;
        if (roaming->flags & ROAMING_KEEP_SAVED_STATE) {
            RS_roamUpdateRise(roaming);
            object->RS_applyTransform();
            continue;
        }

        Vec3 place;
        if (i) {
            if (next_formation == 9) {
                RS_flockGetMemberPlace(this, &place.u.values[0], &place.u.values[1], &place.u.values[2], i, move, formation, 0, 0);
            } else {
                Vec3 old_place;
                RS_flockGetMemberPlace(this, &old_place.u.values[0], &old_place.u.values[1], &old_place.u.values[2], i, move, formation, 0, 0);
                RS_flockGetMemberPlace(this, &place.u.values[0], &place.u.values[1], &place.u.values[2], i, move, next_formation, 0, 0);
                float share = formation_time * (1.0f / 9.0f);
                old_place.RS_subtract(place);
                place.RS_addScaled(old_place, share);
                formation_time -= frame_seconds;
                if (formation_time <= 0.0f) {
                    formation = next_formation;
                    next_formation = 9;
                }
            }
            if (roaming->flags & ROAMING_FLOCK_HEIGHT)
                place.u.values[1] = members[0]->RS_getFlockMemberHeight();
        } else if (state == FLOCK_ON_PATH || state == FLOCK_GOES_AWAY) {
            place = this->transform.position;
            if (roaming->flags & ROAMING_FLOCK_HEIGHT)
                place.u.values[1] = move->RS_getFlockLeaderHeight();
            if (player_object) {
                if (state == FLOCK_GOES_AWAY) {
                    float height = members[0]->object->transform.position.u.values[1] - members[0]->free_roaming->sway.u.values[1];
                    if (place.u.values[1] < height - 2.0f)
                        place.u.values[1] = height - 2.0f;
                    else if (place.u.values[1] > height + 2.0f)
                        place.u.values[1] = height + 2.0f;
                } else {
                    float share = (player_distance - 50.0f) * 0.02f;
                    if (share < 0.0f)
                        share = 0.0f;
                    else if (share > 1.0f)
                        share = 1.0f;
                    place.u.values[1] = (place.u.values[1] - player_transform->position.u.values[1]) * share + player_transform->position.u.values[1];
                }
            }
        } else if (state == FLOCK_COMES_CLOSE) {
            if (player_distance < 40.0f)
                state = FLOCK_OVER_PLAYER;
            place = this->transform.position;
            float share = (40.0f - player_distance + 10.0f) * 0.025f;
            if (share < 0.0f)
                share = 0.0f;
            else if (share > 1.0f)
                share = 1.0f;
            const Transform &old_transform = this->transform;
            float height = share * 10.0f + player_transform->position.u.values[1];
            if (height > old_transform.position.u.values[1])
                place.u.values[1] = height;
        } else if (state == FLOCK_OVER_PLAYER) {
            place = this->transform.position;
            float share = (40.0f - player_distance + 10.0f) * 0.025f;
            if (share < 0.0f)
                share = 0.0f;
            else if (share > 1.0f)
                share = 1.0f;
            const Transform &old_transform = this->transform;
            float height = share * 10.0f + player_transform->position.u.values[1] - members[0]->free_roaming->sway.u.values[1];
            if (height > old_transform.position.u.values[1])
                place.u.values[1] = height;
            if (player_distance >= 45.0f) {
                state_time = RS_randRange(2.0f, 4.0f);
                state = FLOCK_GOES_AWAY;
            }
        } else if (state == FLOCK_TURNS_BACK) {
            const Transform &leader = members[0]->object->transform;
            place.u.values[0] = leader.position.u.values[0] + 50.0f;
            if (leader.speed < 0.0f)
                place.u.values[1] = leader.position.u.values[1] - state_time * 40.0f;
            else
                place.u.values[1] = leader.position.u.values[1] + state_time * 40.0f;
            place.u.values[2] = 0.0f;
            if (place.u.values[1] < 20.0f)
                state_time += frame_seconds;
            else
                state_time = 0.0f;
            const Transform &old_transform = this->transform;
            if (player_transform->position.u.values[0] > old_transform.position.u.values[0] + 100.0f)
                state = FLOCK_ON_PATH;
        } else if (state == FLOCK_FLIES_OFF) {
            const Transform &leader = members[0]->object->transform;
            place.u.values[0] = leader.position.u.values[0] + 100.0f;
            place.u.values[1] = leader.position.u.values[1] + state_time * 40.0f;
            place.u.values[2] = 0.0f;
            state_time += frame_seconds;
            if (leader.position.u.values[1] > 500.0f) {
                RS_objectRemove(this);
                return;
            }
        } else {
            Transform &flock_transform = RS_changeTransform();
            if (places) {
                flock_transform.position.RS_setSum(box_start, box_end);
                flock_transform.position.RS_scale(0.5f);
            } else if (members[0]->object) {
                flock_transform.position = members[0]->object->transform.position;
            }
            place.RS_clear();
        }

        Vec3 way;
        way.RS_setDifference(place, transform.position);
        float distance_squared = way.RS_lengthSquared();
        int is_ahead = 1;
        if (current_game->unk_5fd) {
            View *view = RS_viewGet(0);
            Vec3 seen;
            seen.RS_setDifference(transform.position, view->camera->position);
            float distance = RS_vec3Normalize(&seen);
            if (distance > 0.9f) {
                float cosine = seen.RS_dot(view->camera->forward[1]);
                is_ahead = !(cosine < 0.2f);
                if (cosine > 0.0f || distance < 50.0f) {
                    R3Object *player = player_manager->entries[0].object;
                    roaming->high_speed = player ? player->transform.speed + 20.0f : 150.0f;
                    roaming->speed = 100.0f;
                    roaming->low_speed = 20.0f;
                    roaming->turn_speed = 1.0f / game_frame_rate * 0.5235988f;
                    roaming->acceleration = 1.0f / game_frame_rate * 40.0f;
                    float share = player ? transform.rotation[2].RS_dot(player->transform.rotation[2]) + 1.0f : 1.0f;
                    roaming->high_speed = (roaming->high_speed - 100.0f) * share * 0.5f + 100.0f;
                } else {
                    roaming->high_speed = 600.0f;
                    roaming->speed = 120.0f;
                    roaming->low_speed = 20.0f;
                    roaming->acceleration = 1.0f / game_frame_rate * 2400.0f;
                    roaming->turn_speed = 1.0f / game_frame_rate * 2.0943952f;
                }
                if (transform.speed > roaming->high_speed) {
                    object->flags |= TRANSFORM_CHANGED;
                    object->transform.speed = roaming->high_speed;
                    object->RS_applyTransform();
                }
            }
        }
        if (is_ahead) {
            if (!(roaming->flags & ROAMING_KEEPS_AXES) && (flock_flags & FLOCK_FLAG_ATTACKS) == 0 && distance_squared < 1600.0f)
                roaming->flags |= ROAMING_SKIP_AXES;
        }
        if (i == 0)
            leader_heading = RS_transformGetHeading(&transform);
        if (roaming->state)
            continue;
        if (i == 0) {
            if (state == FLOCK_ATTACKS) {
                roaming->flags |= ROAMING_AVOIDS_OBSTACLES | ROAMING_NOTICES_CIRCLES;
                RS_roamLeadFlockAttack(roaming, width);
                continue;
            }
            if (state == FLOCK_AREA)
                continue;
        }

        float high_speed;
        const L3DroamingPart *part = roaming->l3d_part;
        if (part && part->far_distance > 0.0f && part->far_distance != -1.0f && distance_squared >= part->far_distance * part->far_distance)
            high_speed = part->far_speed;
        else
            high_speed = roaming->high_speed;
        float heading = RS_transformGetHeading(&transform);
        float low_speed;
        float acceleration;
        if (i == 0) {
            if (state == FLOCK_ON_PATH || (state >= FLOCK_COMES_CLOSE && state <= FLOCK_TURNS_BACK)) {
                low_speed = 0.0f;
                if (low_speed < roaming->low_speed)
                    low_speed = roaming->low_speed;
            } else {
                low_speed = roaming->speed;
            }
            acceleration = roaming->acceleration;
        } else if (distance_squared < spacing_squared && RS_abs(RS_angleDifference(heading, leader_heading)) < 1.3962634f) {
            if (roaming->low_speed < 10.0f)
                low_speed = roaming->low_speed;
            else
                low_speed = 10.0f;
            acceleration = 10.0f;
        } else {
            low_speed = roaming->low_speed;
            if (transform.speed < low_speed)
                acceleration = 10.0f;
            else
                acceleration = roaming->acceleration;
        }
        if (state == FLOCK_TURNS_BACK && leader_transform.position.u.values[1] >= 16.0f) {
            object->RS_changeTransform().position.RS_addScaled(minus_x_vector, frame_seconds * 200.0f);
            low_speed = 0.0f;
            acceleration = 1000.0f;
            high_speed = 0.0f;
            object->RS_applyTransform();
        }

        float turn_speed = roaming->turn_speed;
        int flags = 0;
        if (distance_squared > (spacing + 40.0f) * (spacing + 40.0f) || flock_flags & FLOCK_FLAG_AVOIDS_ALL)
            flags = FLOCK_MOVE_AVOIDS_ALL;
        if (flock_flags & FLOCK_FLAG_ATTACKS_ON_PATH)
            flags |= FLOCK_MOVE_AVOIDS_NOTHING;
        if (!(roaming->flags & ROAMING_ON_GROUND))
            RS_roamMoveInFlockFlying(roaming, flags, i, place.u.values[0], place.u.values[1], place.u.values[2], frame_seconds, high_speed, low_speed,
                                     turn_speed, acceleration, heading);
        else
            RS_roamMoveInFlockOnGround(roaming, flags, i, &unk_40, place.u.values[0], place.u.values[2], frame_seconds, high_speed, low_speed,
                                       turn_speed, acceleration, heading);
    }

    if (places)
        RS_flockUpdateBox(this);
    if (members_state == FLOCK_MEMBERS_OBJECTS)
        RS_flockShowMembers(this);
}

// A flock is far away from the players now: its members but the leader lose their objects, and just the places where they are stay.
void RS_flockRemoveMemberObjects(OBJflock *flock)
{
    const Transform *leader = &flock->members[0]->object->transform;

    flock->members_state = FLOCK_MEMBERS_CHANGE;
    for (int i = 1; i < flock->member_count; i++) {
        if (flock->members[i]) {
            flock->places[i].position.RS_setDifference(flock->members[i]->object->transform.position, leader->position);
            RS_objectRemove(flock->members[i]->object);
            flock->members[i] = 0;
        }
    }
    flock->members_state = FLOCK_MEMBERS_PLACES;
}

// Draws a flock whose members have no objects because they are far away: a flat picture for each of them.
void OBJflock::RS_draw(int mode)
{
    if (!living_count || mode != 1 || !places || members_state != FLOCK_MEMBERS_PLACES)
        return;
    const R3Object *leader = members[0]->object;
    if (!leader)
        return;

    const Vec3 &leader_place = leader->transform.position;
    for (int i = 1; i < member_count; i++) {
        if (!places[i].health)
            continue;
        Vec3 place;
        place.RS_setSum(places[i].position, leader_place);
        int room = rooms.count ? rooms.rooms[0] : 0xffff;
        RS_figurePicturesAdd(place, z_vector, places[i].figure_kind * 2, 0, 0.0625f, 0.0f, 255, 1, places[i].figure_kind,
            room, picture, radar_color);
    }
}

// Hits a flock. Only what destroys it matters: all members get the message, its script runs and it goes away.
int OBJflock::RS_handleMessage(Message *message)
{
    if (message->type > 6) {
        members_state = FLOCK_MEMBERS_CHANGE;
        for (int i = 0; i < member_count; i++) {
            if (members[i]) {
                members[i]->object->RS_handleMessage(message);
                members[i] = 0;
            }
        }

        if (l3d_obj) {
            L3DpickupPart *part = l3d_obj->RS_getPickupPart();
            if (part && part->pickup_script)
                RS_scriptRun(l3d_obj->RS_getAddress(part->pickup_script), 1, l3d_obj, l3d_obj);
        }
        RS_objectRemove(this);
        return 0;
    }
    return -1;
}

// Moves all members of a flock to another one, behind its own members, and removes the empty flock.
void RS_flockMergeInto(OBJflock *flock, OBJflock *other)
{
    AIMOVE **members = (AIMOVE **)RS_memAlloc((flock->member_count + other->member_count) * sizeof(AIMOVE *), 0);
    int i;
    for (i = 0; i < other->member_count; i++)
        members[i] = other->members[i];
    for (i = 0; i < flock->member_count; i++) {
        members[i + other->member_count] = flock->members[i];
        if (flock->members[i])
            flock->members[i]->free_roaming->flock = other;
        flock->members[0] = 0; // BUG: clears the first one each time, not the one that was moved
    }
    RS_memFree(other->members);
    other->members = members;
    other->member_count += flock->member_count;
    other->living_count += flock->living_count;
    if (other->formation == 0 || other->formation == 2)
        other->row_size = other->member_count / 2;
    flock->living_count = 0;
    RS_objectRemove(flock);
}

extern "C" {

// Lets a flock attack an object. Its leader turns faster from now on, as the level says for attacks; the others stay with him, but if the
// flock goes to its targets by waypoints each of them does so himself. A flock with a player_distance attacks from its path.
// is_added: the target comes to those that the members have already.
void RS_flockAttackObject(OBJflock *flock, int is_added, int target)
{
    if (!flock->living_count || !flock->members[0])
        return;
    AIMOVEfreeRoaming *roaming = flock->members[0]->free_roaming;
    if (flock->player_distance != 0.0f) {
        flock->state = FLOCK_ON_PATH;
        flock->flock_flags |= FLOCK_FLAG_ATTACKS_ON_PATH;
        flock->flock_target = target;
    } else {
        flock->state = FLOCK_ATTACKS;
        if (roaming->attack_way != ATTACK_ROUTE)
            RS_roamChangeState(roaming, 0);
        flock->flock_flags |= FLOCK_FLAG_ATTACKS;
        AIMOVE *leader = flock->members[0];
        if (leader) {
            leader->free_roaming->turn_speed = flock->free_roaming->attack_turn_speed;
            leader->free_roaming->high_speed = flock->free_roaming->high_speed;
            leader->free_roaming->acceleration = flock->free_roaming->acceleration;
        }
        roaming->state_data.attack.target.object_handle = NO_HANDLE;
    }

    AIMOVE *member;
    if (!flock->members_state) {
        for (int i = 0; i < flock->member_count; i++) {
            member = flock->members[i];
            if (member)
                member->RS_setTargetObject(is_added, target);
        }
    } else {
        AIMOVE *leader = flock->members[0];
        if (leader)
            leader->RS_setTargetObject(is_added, target);
    }

    if (roaming->attack_way == ATTACK_ROUTE) {
        for (int i = 1; i < flock->member_count; i++) {
            member = flock->members[i];
            if (member)
                member->free_roaming->RS_routeToTarget();
        }
    }
}

// Lets a flock attack all objects of a type: like RS_flockAttackObject with a single target, but never from its path.
void RS_flockAttackType(OBJflock *flock, int is_added, int object_type)
{
    flock->state = FLOCK_ATTACKS;
    if (!flock->living_count || !flock->members[0])
        return;
    AIMOVEfreeRoaming *roaming = flock->members[0]->free_roaming;
    if (roaming->attack_way != ATTACK_ROUTE)
        RS_roamChangeState(roaming, 0);
    flock->flock_flags |= FLOCK_FLAG_ATTACKS;
    AIMOVE *leader = flock->members[0];
    if (leader) {
        leader->free_roaming->turn_speed = flock->free_roaming->attack_turn_speed;
        leader->free_roaming->high_speed = flock->free_roaming->high_speed;
        leader->free_roaming->acceleration = flock->free_roaming->acceleration;
    }
    roaming->state_data.attack.target.object_handle = NO_HANDLE;

    if (!flock->members_state) {
        for (int i = 0; i < flock->member_count; i++) {
            AIMOVE *member = flock->members[i];
            if (member)
                member->RS_setTargetType(is_added, object_type);
        }
    } else {
        AIMOVE *member = flock->members[0];
        if (member)
            member->RS_setTargetType(is_added, object_type);
    }
}

}

// Takes a member out of a flock, because it is destroyed. If it is the leader another one takes his place first. The last one takes the
// flock with it.
void RS_flockLoseMember(OBJflock *flock, int member)
{
    int i;

    if (member == 0 && flock->living_count > 1) {
        if (!flock->places || !flock->members_state) {
            AIMOVE *old_leader = flock->members[0];
            if (!old_leader)
                return;
            const AIMOVEfreeRoaming *old_roaming = old_leader->free_roaming;
            for (i = 1; i < flock->member_count; i++) {
                if (flock->members[i])
                    break;
            }
            if (i == flock->member_count)
                return;
            int next = i;

            flock->members[0] = flock->members[next];
            flock->members[next] = old_leader;
            AIMOVEfreeRoaming *roaming = flock->members[0]->free_roaming;
            RS_roamTakeOverFrom(roaming, old_roaming);
            if (!roaming->state)
                roaming->state_data.attack.target.object_handle = NO_HANDLE;
            if (flock->state == FLOCK_ATTACKS) {
                AIMOVE *leader = flock->members[0];
                if (leader) {
                    leader->free_roaming->turn_speed = flock->free_roaming->attack_turn_speed;
                    leader->free_roaming->high_speed = flock->free_roaming->high_speed;
                    leader->free_roaming->acceleration = flock->free_roaming->acceleration;
                }
            } else {
                AIMOVE *leader = flock->members[0];
                if (leader) {
                    leader->free_roaming->turn_speed = flock->free_roaming->turn_speed;
                    leader->free_roaming->high_speed = flock->free_roaming->high_speed;
                    leader->free_roaming->acceleration = flock->free_roaming->acceleration;
                }
            }

            if (flock->places) {
                flock->places[0].health = flock->places[next].health;
                flock->places[next].health = 0;
                R3Object *object = flock->members[0]->object;
                if (object) {
                    for (i = 1; i < flock->member_count; i++) {
                        const R3Object *old_object = old_leader->object;
                        flock->places[i].position.RS_add(old_object->transform.position);
                        flock->places[i].position.RS_subtract(object->transform.position);
                    }
                }
            }

            if (!(roaming->flags & ROAMING_LOSS_IGNORED) && !(flock->flock_flags & FLOCK_FLAG_LOSS_IGNORED) && !(roaming->flags & ROAMING_ON_GROUND)) {
                if (!roaming->RS_isInState(ROAMING_WAIT) && !roaming->RS_isInState(ROAMING_RISE) && !roaming->RS_isInState(ROAMING_LINE_2)) {
                    for (member = 0; member < flock->member_count; member++) {
                        AIMOVE *other = flock->members[member];
                        if (other && member != next)
                            RS_roamEvade(other->free_roaming);
                    }
                }
            }
            member = next;
        } else {
            AIMOVE *leader = flock->members[0];
            const Transform &current = leader->object->transform;
            const AIMOVEfreeRoaming *old_roaming = leader->free_roaming;
            Transform transform = current;
            for (i = 1; i < flock->member_count; i++)
                flock->places[i].position.RS_add(current.position);

            member = 1;
            while (member < flock->member_count && !flock->places[member].health)
                member++;
            flock->places[0].health = flock->places[member].health;
            flock->places[member].health = 0;

            transform.position = flock->places[member].position;
            for (i = 1; i < flock->member_count; i++)
                flock->places[i].position.RS_subtract(transform.position);
            if (!RS_flockCreateMembers(flock, 1))
                return;
            RS_roamTakeOverFrom(flock->members[0]->free_roaming, old_roaming);
            R3Object *object = flock->members[0]->object;
            object->RS_changeTransform() = transform;
            object->RS_applyTransform();
        }
    }

    flock->members[member] = 0;
    if (flock->places)
        flock->places[member].health = 0;
    flock->living_count--;
    if (!flock->living_count) {
        if (!flock->stays_when_empty) {
            if (flock->l3d_obj) {
                L3DpickupPart *part = flock->l3d_obj->RS_getPickupPart();
                if (part && part->pickup_script)
                    RS_scriptRun(flock->l3d_obj->RS_getAddress(part->pickup_script), 1, flock->l3d_obj, flock->l3d_obj);
            }
            RS_objectRemove(flock);
        }
    } else {
        if (flock->members[0]->l3d_obj) {
            L3DroamingPart *part = flock->members[0]->l3d_obj->RS_getRoamingPart();
            if (part && flock->living_count * 100 / flock->member_count < part->flock_leave_members && flock->free_roaming)
                flock->free_roaming->RS_startLeaving();
        }
    }
}

// Something has hit a place near flocks: takes the damage from all members in range, also from those that have no object yet, and removes
// the ones that it destroys. is_less_far_away: the damage gets less with the distance. The box in which it looks for flocks has the size
// range along x and z and height along y. Always returns 0.
int RS_flocksTakeAreaDamage(const Message *message, float range, float height, signed char is_less_far_away, int is_deadly)
{
    float range_squared = range * range;
    Vec3 low;
    Vec3 high;
    Vec3 position;
    Vec3 way;
    Vec3 lost_place; // only written
    ObjectIterator iterator;

    low.u.values[0] = message->hit->position.u.values[0] - range;
    low.u.values[1] = message->hit->position.u.values[1] - height;
    low.u.values[2] = message->hit->position.u.values[2] - range;
    high.u.values[0] = message->hit->position.u.values[0] + range;
    high.u.values[1] = message->hit->position.u.values[1] + height;
    high.u.values[2] = message->hit->position.u.values[2] + range;
    R3Object *sender = RS_handleToObject(message->sender_handle);

    for (int handle = RS_objectIterFirst(GRP_AI_FLOCK_BLOKE, &iterator); handle != NO_HANDLE; handle = RS_objectIterNext(&iterator)) {
        R3Object *object = RS_handleGetObject(handle);
        if (!object)
            continue;
        OBJflock *flock = dynamic_cast<OBJflock *>(object);
        if (low.u.values[0] > flock->box_end.u.values[0] || low.u.values[1] > flock->box_end.u.values[1] ||
            low.u.values[2] > flock->box_end.u.values[2] || high.u.values[0] < flock->box_start.u.values[0] ||
            high.u.values[1] < flock->box_start.u.values[1] || high.u.values[2] < flock->box_start.u.values[2])
            continue;
        if (sender && flock->affiliation == sender->affiliation)
            break;

        int living_count = flock->living_count;
        if (!living_count)
            continue;
        for (int i = flock->member_count - 1; i >= 0; i--) {
            const Vec3 *place;
            const R3Object *member_object;
            if (i == 0 || !flock->members_state) {
                if (!flock->members[i])
                    continue;
                member_object = flock->members[i]->object;
                if (!member_object)
                    continue;
                place = &member_object->transform.position;
            } else {
                if (!flock->places[i].health)
                    continue;
                place = &position;
                member_object = flock->members[0]->object;
                if (!member_object)
                    continue;
                position.RS_setSum(flock->places[i].position, member_object->transform.position);
            }

            way.RS_setDifference(*place, message->hit->position);
            float distance_squared = way.RS_lengthSquared();
            if (distance_squared > range_squared)
                continue;
            int health = flock->places[i].health;
            if (!is_less_far_away)
                health -= message->damage;
            else
                health -= (int)(message->damage * (range_squared - distance_squared));
            if (is_deadly)
                health = 0;
            if (health < 0)
                health = 0;
            flock->places[i].health = health;
            if (health)
                continue;

            AIMOVE *leader = flock->members[0];
            if (leader && leader->l3d_obj) {
                L3Dobject *l3d_obj = leader->l3d_obj;
                L3DpickupPart *part = l3d_obj->RS_getPickupPart();
                if (part && part->pickup_script)
                    RS_scriptRun(l3d_obj->RS_getAddress(part->pickup_script), 1, l3d_obj, l3d_obj);
            }

            if (!flock->members_state || (i == 0 && flock->living_count == 1)) {
                R3Object *member = flock->members[i]->object;
                if (!member)
                    continue;
                lost_place = member->transform.position;
                RS_objectRemove(member);
            } else {
                R3Object *leader_object = flock->members[0]->object;
                if (i == 0 && flock->living_count != 1) {
                    if (!leader_object)
                        continue;
                    int next;
                    for (next = 1; next < flock->member_count; next++) {
                        if (flock->places[next].health)
                            break;
                    }

                    int j;
                    lost_place = leader_object->transform.position;
                    Transform &transform = leader_object->RS_changeTransform();
                    for (j = 1; j < flock->member_count; j++)
                        flock->places[j].position.RS_add(transform.position);
                    transform.position = flock->places[next].position;
                    flock->places[0] = flock->places[next];
                    flock->places[next].health = 0;
                    for (j = 1; j < flock->member_count; j++)
                        flock->places[j].position.RS_subtract(transform.position);
                    RS_flockLoseMember(flock, next);
                    leader_object->RS_applyTransform();
                } else {
                    lost_place.RS_setSum(flock->places[i].position, leader_object->transform.position);
                    RS_flockLoseMember(flock, i);
                }
            }
            if (!--living_count)
                break;
        }
    }
    return 0;
}

// Lets a flock attack one object.
void AIMOVEflock::RS_setTargetObject(int is_added, int target)
{
    RS_flockAttackObject((OBJflock *)object, is_added, target);
}

// Lets a flock attack all objects of a type.
void AIMOVEflock::RS_setTargetType(int is_added, int target)
{
    RS_flockAttackType((OBJflock *)object, is_added, target);
}

// The same as RS_setTargetObject.
void AIMOVEflock::RS_setTargetKind(int is_added, int target)
{
    RS_flockAttackObject((OBJflock *)object, is_added, target);
}

extern "C" {

// Deletes what controls a flock that roams.
void RS_flockRoamEnd(AIMOVEfreeRoamingFlock *roaming)
{
    roaming->flock = 0;
    RS_roamEnd(roaming);
}

// Lets a flock go to a waypoint: its leader goes there, the others stay with him.
void RS_flockStartGoToWaypoint(AIMOVEfreeRoamingFlock *roaming, int waypoint)
{
    AIMOVE *leader = roaming->flock->members[0];
    if (leader)
        leader->free_roaming->RS_startGoToWaypoint(waypoint);
    roaming->flock->state = FLOCK_WAYPOINT;
}

// Lets a flock go along a path of waypoints: its leader does it, the others stay with him.
void RS_flockStartWaypointPath(AIMOVEfreeRoamingFlock *roaming, int path, int mode)
{
    AIMOVE *leader = roaming->flock->members[0];
    if (leader)
        leader->free_roaming->RS_startWaypointPath(path, mode);
    roaming->flock->state = FLOCK_WAYPOINT;
}

// Lets a flock go to an area: all members get it, and the leader goes there.
void RS_flockStartStayInArea(AIMOVEfreeRoamingFlock *roaming, L3Dobject *area)
{
    roaming->area = area;
    AIMOVE *member;
    for (int i = 0; i < RS_flockSize(roaming); i++) {
        member = roaming->flock->members[i];
        if (member)
            member->free_roaming->RS_setArea(area);
    }
    member = roaming->flock->members[0];
    if (member)
        member->free_roaming->RS_startStayInArea(0);
    roaming->flock->state = FLOCK_AREA;
}

// Lets all members of a flock rise, each of them up to a second later than the time that is given. If the flock is on a path, it gets
// the speed of its leader.
void RS_flockStartRise(AIMOVEfreeRoamingFlock *roaming, float delay)
{
    AIMOVE *member;
    for (int i = 0; i < RS_flockSize(roaming); i++) {
        member = roaming->flock->members[i];
        if (member) {
            float member_delay = delay + RS_randFloatMax(1.0f);
            member->free_roaming->RS_startRise(member_delay);
        }
    }
    if (roaming->move->path) {
        member = roaming->flock->members[0];
        if (member)
            RS_pathSetSpeedTarget(roaming->move->path, member->free_roaming->speed, 0.0f, 0);
    }
}

// Launches all members of a flock.
void RS_flockLaunch(AIMOVEfreeRoamingFlock *roaming)
{
    for (int i = 0; i < RS_flockSize(roaming); i++) {
        AIMOVE *member = roaming->flock->members[i];
        if (member)
            member->free_roaming->RS_launch();
    }
}

// Lets some members of a flock rise, each of them up to a second later than the time that is given: the first ones that can. If the
// flock is on a path, it gets the speed of its leader.
void RS_flockStartRiseSome(AIMOVEfreeRoamingFlock *roaming, int count, float delay)
{
    AIMOVE *member;
    if (count) {
        for (int i = 0; i < RS_flockSize(roaming); i++) {
            member = roaming->flock->members[i];
            if (member && member->free_roaming->flags & ROAMING_CAN_RISE) {
                float member_delay = delay + RS_randFloatMax(1.0f);
                member->free_roaming->RS_startRise(member_delay);
                if (--count == 0)
                    break;
            }
        }
    }
    if (roaming->move->path) {
        member = roaming->flock->members[0];
        if (member)
            RS_pathSetSpeedTarget(roaming->move->path, member->free_roaming->speed, 0.0f, 0);
    }
}

// Lets a flock attack. The leader decides how: all members go to their targets by waypoints, or only he does it (ATTACK_FOLLOW).
void RS_flockStartAttack(AIMOVEfreeRoamingFlock *roaming)
{
    AIMOVE *leader = roaming->flock->members[0];
    if (!leader)
        return;
    if (leader->free_roaming->attack_way == ATTACK_ROUTE) {
        for (int i = 0; i < RS_flockSize(roaming); i++) {
            leader = roaming->flock->members[i];
            if (leader)
                leader->free_roaming->RS_routeToTarget();
        }
    } else if (leader->free_roaming->attack_way == ATTACK_FOLLOW) {
        leader->free_roaming->RS_startFollowTarget();
    }
}

// Lets all members of a flock turn to their targets from where they stand and attack them.
void RS_flockStartAttackTurning(AIMOVEfreeRoamingFlock *roaming)
{
    for (int i = 0; i < RS_flockSize(roaming); i++) {
        AIMOVE *member = roaming->flock->members[i];
        if (member)
            member->free_roaming->RS_startAttackTurning();
    }
}

// Lets the leader of a flock go to a waypoint to attack.
void RS_flockPickOffenseWaypoint(AIMOVEfreeRoamingFlock *roaming)
{
    AIMOVE *leader = roaming->flock->members[0];
    if (leader)
        leader->free_roaming->RS_pickOffenseWaypoint();
}

// Lets all members of a flock stop what they do. The leader calls this when the target is gone or too far away.
void RS_flockStopAttack(AIMOVEfreeRoamingFlock *roaming)
{
    for (int i = 0; i < RS_flockSize(roaming); i++) {
        AIMOVE *member = roaming->flock->members[i];
        if (member)
            RS_roamChangeState(member->free_roaming, 0);
    }
}

// Lets a flock escort an object: its leader stays next to it, the others stay with him.
void RS_flockStartEscort(AIMOVEfreeRoamingFlock *roaming, int object_handle, int side, float distance)
{
    AIMOVE *leader = roaming->flock->members[0];
    if (leader)
        leader->free_roaming->RS_startEscort(object_handle, side, distance);
}

// Lets a flock that roams go back to its path.
void RS_flockStartFollowLine(AIMOVEfreeRoamingFlock *roaming)
{
    RS_flockReturnToPath(roaming->flock);
}

// Lets the leader of a flock go along a line and stay near the first player.
void RS_flockStartFollowLineNearPlayer(AIMOVEfreeRoamingFlock *roaming, L3Dline *l3d_line, float distance)
{
    AIMOVE *leader = roaming->flock->members[0];
    if (leader)
        leader->free_roaming->RS_roamStartFollowLineNearPlayer(l3d_line, distance, 0);
}

// How far away a waypoint is from the leader of a flock, or from the flock itself if it has none.
float RS_flockWaypointDistance(AIMOVEfreeRoamingFlock *roaming, int waypoint)
{
    AIMOVE *leader = roaming->flock->members[0];
    float distance;
    if (!leader)
        distance = RS_roamWaypointDistance(roaming, waypoint);
    else
        distance = leader->free_roaming->RS_waypointDistance(waypoint);
    return distance;
}

// Whether a flock is doing something of this kind, such as attacking: its leader decides. 0 if it has none.
int RS_flockIsDoing(AIMOVEfreeRoamingFlock *roaming, int kind)
{
    AIMOVE *leader = roaming->flock->members[0];
    return leader ? leader->free_roaming->RS_isDoing(kind) : 0;
}

// Sets how the leader of a flock attacks.
void RS_flockSetAttackWay(AIMOVEfreeRoamingFlock *roaming, int value)
{
    AIMOVE *leader = roaming->flock->members[0];
    if (leader)
        leader->free_roaming->RS_setAttackWay(value);
}

// Sets player_choice of the leader of a flock.
void RS_flockSetPlayerChoice(AIMOVEfreeRoamingFlock *roaming, int value)
{
    AIMOVE *leader = roaming->flock->members[0];
    if (leader)
        leader->free_roaming->RS_setPlayerChoice(value);
}

// Before the objects of a flock are made: the object that its members are copies of is not made by itself. Returns 0.
int RS_flockPrepareLevelData(L3Dflock *flock)
{
    L3DcommonObject *member = (L3DcommonObject *)RS_l3dObjectFromHandle(flock->member);

    if (member)
        member->common.flags |= L3D_COMMON_NEVER_FAR | L3D_COMMON_NOT_MARKED;
    return 0;
}

}

OBJflock *OBJflock::RS_alloc(int type)
{
    return new OBJflock(type);
}

// Deletes a flock: all of its members go too.
void OBJflock::RS_delete()
{
    members_state = FLOCK_MEMBERS_CHANGE;
    if (members) {
        for (int i = 0; i < member_count; i++) {
            AIMOVE *member = members[i];
            if (member)
                RS_objectRemove(member->object);
        }
        RS_memFree(members);
        members = 0;
    }
    living_count = 0;

    AI &ai = *this;
    RS_aiOnDestroyed(&ai);
    if (sorted_members)
        RS_memFree(sorted_members);
    if (places)
        RS_memFree(places);
    delete this;
}

// Where the member of a flock is that flies in front of another one, or 0 if it is gone. result: gets the number of that member; may be 0.
Transform *RS_flockGetFrontTransform(const OBJflock *flock, int member, int formation, int *result)
{
    int front = RS_flockGetFrontMember(flock, member, formation);
    AIMOVE *move = flock->members[front];
    Transform *transform = move ? RS_getTransformOf(move->object) : 0;

    if (result)
        *result = front;
    return transform;
}

// In which row of a triangle a place is, for flocks and squads: the leader is row 0, two follow him in row 1, and so on.
int RS_triangleGetRow(int place)
{
    int row;

    for (row = 0; row < 6; row++) {
        if (place >= triangle_rows[row].first && place <= triangle_rows[row].last)
            break;
    }
    return row;
}

// Gives the leader of a flock the turn speed, the highest speed and the acceleration of the flock.
void RS_flockSetLeaderSpeeds(OBJflock *flock)
{
    AIMOVE *leader = flock->members[0];
    if (!leader)
        return;
    leader->free_roaming->turn_speed = flock->free_roaming->turn_speed;
    leader->free_roaming->high_speed = flock->free_roaming->high_speed;
    leader->free_roaming->acceleration = flock->free_roaming->acceleration;
}

// Hides the objects of all members of a flock: whoever goes through the objects of a type skips them then.
void RS_flockHideMembers(OBJflock *flock)
{
    for (int i = 0; i < flock->member_count; i++) {
        AIMOVE *member = flock->members[i];
        if (member && member->object)
            member->object->RS_hide(1);
    }
}

// Shows the objects of all members of a flock again (see RS_flockHideMembers).
void RS_flockShowMembers(OBJflock *flock)
{
    for (int i = 0; i < flock->member_count; i++) {
        AIMOVE *member = flock->members[i];
        if (member && member->object) {
            if (member->object->RS_isHidden())
                member->object->RS_hide(0);
        }
    }
}

// A condition of the scripts asks for this about a flock. It is always 0.
int fn_7F288DC8(OBJflock *flock)
{
    return 0;
}

// Whether a flock may go: it waits until the flag of the level that it has is set, and does not need it after that.
int RS_flockCanGo(OBJflock *flock)
{
    int flag = flock->wait_flag;
    if (!flag)
        return 1;

    int is_set = RS_isLevelFlagNumberSet(flag);
    if (is_set)
        flock->wait_flag = 0;
    return is_set;
}

// Lets a flock change to another formation, within 9 seconds.
void RS_flockSetFormation(OBJflock *flock, unsigned char formation)
{
    flock->next_formation = formation;
    flock->formation_time = 9.0f;
}

// Lets all members of a flock open or close their wings, if they have any.
void RS_flockOpenOrCloseWings(OBJflock *flock, int is_closing)
{
    for (int i = 0; i < flock->member_count; i++) {
        AIMOVE *member = flock->members[i];
        if (member) {
            WINGbase *wings = dynamic_cast<WINGbase *>(member);
            if (wings) {
                if (!is_closing)
                    wings->RS_openWings();
                else
                    wings->RS_closeWings();
            }
        }
    }
}

// Lets a flock go to an area.
void RS_flockGoToArea(OBJflock *flock, L3Dobject *area)
{
    flock->free_roaming->RS_startStayInArea(area);
}

// Changes the speed of a flock on its path, if it follows one.
void RS_flockSetPathSpeed(OBJflock *flock, float speed, float time)
{
    if (flock->path)
        RS_pathSetSpeedTarget(flock->path, speed, time, 0);
}

// Sets the usual speed of a flock and all its members.
void RS_flockSetSpeed(OBJflock *flock, float speed)
{
    flock->free_roaming->speed = speed;
    for (int i = 0; i < flock->member_count; i++) {
        AIMOVE *member = flock->members[i];
        if (member)
            member->free_roaming->speed = speed;
    }
}

// Sets the lowest speed of a flock and all its members.
void RS_flockSetLowSpeed(OBJflock *flock, float speed)
{
    flock->free_roaming->low_speed = speed;
    for (int i = 0; i < flock->member_count; i++) {
        AIMOVE *member = flock->members[i];
        if (member)
            member->free_roaming->low_speed = speed;
    }
}

// Sets the highest speed of a flock and all its members.
void RS_flockSetHighSpeed(OBJflock *flock, float speed)
{
    flock->free_roaming->high_speed = speed;
    for (int i = 0; i < flock->member_count; i++) {
        AIMOVE *member = flock->members[i];
        if (member)
            member->free_roaming->high_speed = speed;
    }
}

// A script lets a flock wait until a flag of the level is set; 0: it does not wait.
void RS_flockSetWaitFlag(OBJflock *flock, int flag)
{
    flock->wait_flag = flag;
}

// Lets a flock go back to its path, if it has one: its leader stops what it does and gets the flock's usual speeds.
void RS_flockReturnToPath(OBJflock *flock)
{
    if (!flock->path)
        return;
    flock->state = FLOCK_ON_PATH;
    flock->flock_target = NO_HANDLE;
    flock->flock_flags &= ~FLOCK_FLAG_LOSS_IGNORED;
    flock->control = 0;
    if (!flock->living_count || !flock->members[0])
        return;
    RS_roamChangeState(flock->members[0]->free_roaming, 0);
    AIMOVE *leader = flock->members[0];
    if (!leader)
        return;
    leader->free_roaming->turn_speed = flock->free_roaming->turn_speed;
    leader->free_roaming->high_speed = flock->free_roaming->high_speed;
    leader->free_roaming->acceleration = flock->free_roaming->acceleration;
}

extern "C" {

// Lets all members of a flock fire their first weapon of one kind: lasers, or missiles if is_laser is 0.
void RS_flockFireLaserOrMissile(OBJflock *flock, int is_laser)
{
    for (int i = 0; i < flock->member_count; i++) {
        AIMOVE *member = flock->members[i];
        if (member)
            member->RS_fireLaserOrMissile(is_laser);
    }
}

}

// Writes down how much health a member of a flock has left.
void RS_flockSetMemberHealth(OBJflock *flock, const AIMOVE *member, int health)
{
    for (int i = 0; i < flock->member_count; i++) {
        if (flock->members[i] == member) {
            flock->places[i].health = health;
            return;
        }
    }
}

// Takes an object out of its flock.
void RS_flockRemoveMember(OBJflock *flock, AIMOVE *member)
{
    if (flock->members_state == 2)
        return;
    for (int i = 0; i < flock->member_count; i++) {
        if (flock->members[i] == member) {
            RS_flockLoseMember(flock, i);
            return;
        }
    }
}

// Takes the last member out of a flock and returns it, or 0 if there is none. It stops and stands where it is.
AIMOVE *RS_flockTakeLast(OBJflock *flock)
{
    if (flock->living_count) {
        for (int i = flock->member_count - 1; i >= 0; i--) {
            AIMOVE *member = flock->members[i];
            if (member) {
                AIMOVEfreeRoaming *roaming = member->free_roaming;
                roaming->flock = 0;
                roaming->RS_stand();
                RS_flockLoseMember(flock, i);
                return member;
            }
        }
    }
    return 0;
}

// Something has hit the landscape: that damages the flocks near it too, in a bigger box for an explosion. Only while has_no_landscape of the
// level is set. Always returns 0.
int RS_flocksTakeLandscapeHit(const Message *message)
{
    float range;

    if (current_game->has_no_landscape) {
        if (message->type == MESSAGE_EXPLOSION)
            range = 20.0f;
        else
            range = 10.0f;
    } else {
        return 0;
    }
    return RS_flocksTakeAreaDamage(message, range, range, 0, 0);
}
