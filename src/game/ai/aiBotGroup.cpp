#include "characters/character.h"
#include "globals.h"
#include "hud/pause.h"
#include "level_data/level_data.h"
#include "math/vector.h"
#include "models/model.h"

inline AIbot *RS_getBot(R3Object *object) { return dynamic_cast<AIMOVE *>(object)->bot; }

// Makes the members of a squad where its leader stands, each one at its place in the formation. If the level data says so, the leader is another object,
// and the bot itself is only the second one. squad_making_step tells the constructor of AIbot what it makes meanwhile: 2: the leader, 1: another member.
void RS_botCreateSquad(AIbot *bot)
{
    const Transform *place = &bot->move->object->transform;
    L3Dobject *l3d_obj;
    if (bot->info->leader_l3d_handle) {
        squad_making_step = 2;
        l3d_obj = RS_l3dFromHandle(bot->info->leader_l3d_handle);
        R3Object *leader = RS_handleToObject(RS_objectCreateFromRecord(l3d_obj));
        if (leader) {
            Transform &transform = leader->RS_changeTransform();
            transform = *place;
            AIMOVE *move = dynamic_cast<AIMOVE *>(leader);
            bot->squad->members[0] = move->bot;
            move->bot->squad = bot->squad;
            move->bot->last_place = transform.position;
            leader->RS_applyTransform();
        } else {
            squad_making_step = 0;
            return;
        }
    } else
        bot->squad->members[0] = bot;
    squad_making_step = 1;
    l3d_obj = bot->move->l3d_obj;
    for (int i = 1; i < bot->info->squad_size; i++) {
        R3Object *object;
        if (i == 1 && bot->info->leader_l3d_handle) {
            bot->squad->members[1] = bot;
            object = bot->squad->members[1]->move->object;
        } else {
            bot->squad->members[i] = 0;
            object = RS_handleToObject(RS_objectCreateFromRecord(l3d_obj));
        }
        if (object) {
            AIbot *member;
            if (i == 1 && bot->info->leader_l3d_handle)
                member = bot;
            else
                member = RS_getBot(object);
            if (member) {
                member->squad = bot->squad;
                member->squad_place = i;
                bot->squad->members[i] = member;
                R3Object *member_object = member->move->object;
                Transform &transform = member_object->RS_changeTransform();
                transform = *place;
                RS_squadGetStandingPlace(bot->squad, &transform.position, i, bot->info->formation, 0, 0);
                member->last_place = transform.position;
                member_object->RS_applyTransform();
            }
        }
    }
    if (bot->info->leader_l3d_handle) {
        RS_botClearCommands(bot);
        RS_botAddKeepFormationCommand(bot, BOT_COMMAND_LAST, 0);
    }
    squad_making_step = 0;
}

extern "C" {

// What a bot does in BOT_KEEP_FORMATION: it keeps its place in its squad. While the member before it walks, it goes towards a place that is one spacing
// ahead of its own (RS_squadGetWalkingPlace): slower when it is nearer to that than the spacing, and up to sprint_speed when it is far behind. When that
// one starts to walk, it waits for up to 0.6 seconds first. If that one stands, it walks to its place, stands there and looks at the target of the
// leader, or the way that the one before it looks. It gets out of the way when its own target comes too near, and as long as its attack wave has no room it
// only looks at its target, or at the one before it.
int RS_botUpdateKeepFormation(AIbot *bot, Transform *transform)
{
    Transform *target_transform;
    R3Object *target = RS_handleToObject(bot->targets.target);
    if (target) {
        float target_distance;
        target_transform = &target->transform;
        if (RS_botRetreatFrom(bot, transform, target_transform, &target_distance, bot->retreat_distance))
            return 1;
        if (target_distance < bot->retreat_distance) {
            RS_botWalkTo(bot, transform, &target->transform.position, 0.0f, -1.0f, 0);
            RS_transformStraightenAround(transform, 1);
            return 1;
        }
    } else
        target_transform = 0;
    if (bot->wave) {
        BotCommand *command = &bot->commands[bot->command];
        if (!command->formation.has_joined) {
            if (RS_attackWaveTryJoin(bot->wave)) {
                command->formation.has_joined = 1;
                bot->flags |= BOT_IN_WAVE;
            } else {
                if (!target_transform)
                    target_transform = RS_squadGetAhead(bot->squad, bot->squad_place, bot->info->formation, 0);
                RS_botWalkTo(bot, transform, &target_transform->position, 0.0f, -1.0f, 0);
                RS_transformStraightenAround(transform, 1);
                return 1;
            }
        }
    }
    Transform *front = RS_squadGetAhead(bot->squad, bot->squad_place, bot->info->formation, 0);
    if (!front)
        front = &bot->squad->members[0]->move->object->transform;
    Vec3 place;
    if (front->speed != 0.0f || bot->info->formation == BOT_FORMATION_CROWD)
        RS_squadGetWalkingPlace(bot->squad, &place, bot->squad_place, bot->info->formation, 0, 0);
    else
        RS_squadGetStandingPlace(bot->squad, &place, bot->squad_place, bot->info->formation, 0, 0);
    Vec3 way;
    way.RS_setDifference(place, transform->position);
    float distance = RS_vec3Length(&way);
    float speed;
    int is_there;
    if (front->speed != 0.0f) {
        if (distance < bot->squad->spacing * 0.9f) {
            speed = distance * front->speed / (bot->squad->spacing * 0.9f);
            is_there = 0;
        } else if (distance < bot->squad->spacing * 1.1f) {
            speed = front->speed;
            is_there = 1;
        } else if (distance < bot->squad->spacing * 2.0f) {
            speed = (bot->sprint_speed - front->speed) * ((distance - bot->squad->spacing * 1.1f) / (bot->squad->spacing * 2.0f
                - bot->squad->spacing * 1.1f))
                + front->speed;
            is_there = 0;
        } else {
            speed = bot->sprint_speed;
            is_there = 0;
        }
    } else {
        if (distance < bot->squad->spacing * 0.3f) {
            speed = 0.0f;
            is_there = 1;
        } else {
            speed = bot->walk_speed;
            is_there = 0;
        }
    }
    if (front->speed != 0.0f && transform->speed == 0.0f) {
        bot->state_data.delay -= frame_seconds;
        if (bot->state_data.delay > 0.0f)
            speed = 0.0f;
        else
            bot->state_data.delay = RS_randRange(0.0f, 0.6f);
    }
    if (!is_there || front->speed != 0.0f) {
        RS_botWalkTo(bot, transform, &place, speed, -1.0f, 0);
        RS_transformStraightenAround(transform, 1);
    } else {
        R3Object *leader_target = RS_handleToObject(bot->squad->members[0]->targets.target);
        if (leader_target) {
            RS_botWalkTo(bot, transform, &leader_target->transform.position, speed, -1.0f, 0);
            RS_transformStraighten(transform);
        } else {
            Vec3 ahead;
            ahead.RS_setSum(transform->position, front->rotation[2]);
            RS_botWalkTo(bot, transform, &ahead, speed, -1.0f, 0);
            RS_transformStraighten(transform);
        }
    }
    return 1;
}

}

// Frees the list of a squad's members.
BotSquad::~BotSquad()
{
    if (members)
        RS_memFree(members);
}

inline void RS_setSquadPlace(AIbot *bot, int place) { bot->squad_place = place; }

// A member of a squad is gone. If it was the leader, the next one takes over, and all bots that have followed him follow that one. When nobody is
// left, a script of the level may run (AIbotInfo::squad_gone_script), and the squad is removed.
void RS_squadRemoveMember(BotSquad *squad, int place)
{
    int old_leader = squad->members[place]->move->object->handle;
    if (place != 0 || squad->member_count == 1)
        squad->members[place] = 0;
    else {
        int i;
        for (i = 1; i < squad->size; i++) {
            if (squad->members[i])
                break;
        }
        RS_botTakeOver(squad->members[i], squad->members[0]);
        RS_setSquadPlace(squad->members[i], 0);
        squad->members[0] = squad->members[i];
        squad->members[i] = 0;
    }
    squad->member_count--;
    if (squad->member_count == 0) {
        const AIbotInfo *info = squad->l3d_obj->RS_getBotInfo();
        if (info && info->squad_gone_script && !RS_gamehubWasEndRequested())
            RS_scriptRun(squad->l3d_obj->RS_getAddress(info->squad_gone_script), 1, squad->l3d_obj, squad->l3d_obj);
        delete squad;
    } else if (place == 0) {
        int leader = squad->members[0]->move->object->handle;
        for (AIMOVE *move = first_ai_move; move; move = move->next) {
            if (move->bot)
                RS_botReplaceFollowedObject(move->bot, old_leader, leader);
        }
    }
}

// Whom a member of a squad goes after: the place of that one in members. It depends on the formation, see AIbotInfo::formation.
int RS_squadGetPlaceAhead(BotSquad *squad, int place, int formation)
{
    int result = 0;
    switch (formation) {
    case BOT_FORMATION_WEDGE: // a wedge: two lines from the leader, to each side and back
        if (place != squad->formation_size + 1) {
            result = place - 1;
            if (result < 0)
                result = 0;
        }
        break;
    case BOT_FORMATION_FILE: // one file
        result = place - 1;
        if (result < 0)
            result = 0;
        break;
    case BOT_FORMATION_FILES: // several files, the first row with the leader
        if (place >= squad->formation_size)
            result = place - squad->formation_size;
        break;
    case BOT_FORMATION_FILES_BEHIND: // several files behind the leader
        if (place > squad->formation_size)
            result = place - squad->formation_size;
        break;
    case BOT_FORMATION_TRIANGLE: { // a triangle: each one goes after the one in the row before
        int row = RS_triangleGetRow(place);
        result = place - triangle_rows[row].step;
        if (result < triangle_rows[row - 1].first)
            result = triangle_rows[row - 1].first;
        else if (result > triangle_rows[row - 1].last)
            result = triangle_rows[row - 1].last;
        break;
    }
    case BOT_FORMATION_SLANTED_FILES: // several files; in the first row each one stands a little farther back than the one before
        if (place != 0) {
            if (place < squad->formation_size)
                result = place - 1;
            else
                result = place - squad->formation_size;
        }
        break;
    case BOT_FORMATION_ROW_AND_FILE: // a row with the leader, and one file behind him
        if (place >= squad->formation_size) {
            result = place - 1;
            if (place == squad->formation_size)
                result = 0;
        }
        break;
    case BOT_FORMATION_TWO_ROWS: // two rows: in the middle of the first one the leader, behind him the member formation_size
        if (place > squad->formation_size)
            result = squad->formation_size;
        break;
    case BOT_FORMATION_TWO_ROWS_AHEAD: // two rows in front of the leader: in the middle of the first one member 1, behind that the member formation_size + 1
        if (place != 1) {
            if (place > squad->formation_size + 1)
                result = squad->formation_size + 1;
            else
                result = 1;
        }
        break;
    case BOT_FORMATION_BLUNT_WEDGE: // a wedge with two at its tip: the leader and the member formation_size
        if (place != squad->formation_size) {
            result = place - 1;
            if (result < 0)
                result = 0;
        }
        break;
    case BOT_FORMATION_CROWD:
    case BOT_FORMATION_CIRCLE: // all go after the leader
        break;
    }
    return result;
}

// The same as RS_squadGetAhead.
inline Transform *RS_getAhead(BotSquad *squad, int place, int formation, int *result_place)
{
    int i = RS_squadGetPlaceAhead(squad, place, formation);
    AIbot *bot = squad->members[i];
    Transform *transform;
    if (!bot || bot->state == BOT_RUN_AWAY)
        transform = 0;
    else {
        R3Object *object = bot->move->object;
        if (!object)
            transform = 0;
        else
            transform = &object->transform;
    }
    if (result_place)
        *result_place = i;
    return transform;
}

// Where a member of a squad has its place while the others stand, in the formation of the squad: next to or behind the one that it goes after. If that one is
// gone, the place where it would be counts. matrix, result_transform: may be 0, get where that one is.
void RS_squadGetStandingPlace(BotSquad *squad, Vec3 *result, int place, int formation, Matrix34 matrix, Transform *result_transform)
{
    Transform place_ahead;
    Matrix34 scaled;
    Vec3 offset;
    int front;
    Transform *transform = RS_getAhead(squad, place, formation, &front);
    if (!transform) {
        RS_squadGetWalkingPlace(squad, &offset, front, formation, scaled, &place_ahead);
        scaled[0][3] = offset.u.values[0];
        scaled[1][3] = offset.u.values[1];
        scaled[2][3] = offset.u.values[2];
        place_ahead.position.u.values[0] = offset.u.values[0];
        place_ahead.position.u.values[1] = offset.u.values[1];
        place_ahead.position.u.values[2] = offset.u.values[2];
        transform = &place_ahead;
    } else
        Mtx43ToMtxScaled(transform, scaled);
    switch (formation) {
    case BOT_FORMATION_WEDGE: // a wedge: two lines from the leader, to each side and back
        if (place <= squad->formation_size)
            offset.u.values[0] = -squad->spacing;
        else
            offset.u.values[0] = squad->spacing;
        offset.u.values[2] = -squad->spacing;
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_FILE: // one file
        offset.u.values[0] = 0.0f;
        offset.u.values[1] = 0.0f;
        offset.u.values[2] = -squad->spacing;
        break;
    case BOT_FORMATION_FILES: // several files, the first row with the leader
        if (place < squad->formation_size) {
            if (place & 1)
                offset.u.values[0] = ((place + 1) >> 1) % squad->formation_size * squad->spacing;
            else
                offset.u.values[0] = -(((place + 1) >> 1) % squad->formation_size) * squad->spacing;
            offset.u.values[2] = 0.0f;
        } else {
            offset.u.values[2] = -squad->spacing;
            offset.u.values[0] = 0.0f;
        }
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_FILES_BEHIND: // several files behind the leader
        if (place <= squad->formation_size) {
            float middle;
            if (squad->formation_size & 1)
                middle = 0.0f;
            else
                middle = squad->spacing * 0.5f;
            if (place & 1)
                offset.u.values[0] = (place >> 1) % squad->formation_size * squad->spacing + middle;
            else
                offset.u.values[0] = -((place >> 1) % squad->formation_size) * squad->spacing + middle;
            offset.u.values[2] = -squad->spacing;
        } else {
            offset.u.values[2] = -squad->spacing;
            offset.u.values[0] = 0.0f;
        }
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_CROWD: { // anywhere around the leader
        float radius = squad->spacing * RS_sqrt(squad->size) * 0.5f;
        result->u.values[0] = transform->position.u.values[0] + RS_randRange(-radius, radius);
        result->u.values[1] = transform->position.u.values[1];
        result->u.values[2] = transform->position.u.values[2] + RS_randRange(-radius, radius);
        break;
    }
    case BOT_FORMATION_TRIANGLE: { // a triangle
        int row = RS_triangleGetRow(place);
        int first = triangle_rows[row].first;
        int last = triangle_rows[row].last;
        if (place == first)
            offset.u.values[0] = -squad->spacing;
        else if (place == last)
            offset.u.values[0] = squad->spacing;
        else
            offset.u.values[0] = 0.0f;
        offset.u.values[1] = 0.0f;
        offset.u.values[2] = -squad->spacing;
        break;
    }
    case BOT_FORMATION_SLANTED_FILES: // several files; in the first row each one stands a little farther back than the one before
        if (place < squad->formation_size) {
            offset.u.values[0] = -squad->spacing;
            offset.u.values[2] = squad->spacing * -0.5f;
        } else {
            offset.u.values[2] = -squad->spacing;
            offset.u.values[0] = 0.0f;
        }
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_ROW_AND_FILE: // a row with the leader, and one file behind him
        if (place < squad->formation_size) {
            if (place & 1)
                offset.u.values[0] = ((place + 1) >> 1) % squad->formation_size * squad->spacing;
            else
                offset.u.values[0] = -(((place + 1) >> 1) % squad->formation_size) * squad->spacing;
            offset.u.values[2] = 0.0f;
        } else {
            offset.u.values[0] = 0.0f;
            offset.u.values[2] = -squad->spacing;
        }
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_CIRCLE: { // a circle around the leader; formation_size is its radius
        float cosine;
        float sine = RS_sinCos(&cosine, place * (6.2831855f / (squad->size - 1)));
        offset.u.values[0] = squad->formation_size * sine;
        offset.u.values[2] = squad->formation_size * cosine;
        offset.u.values[1] = 0.0f;
        break;
    }
    case BOT_FORMATION_TWO_ROWS: // two rows: in the middle of the first one the leader, behind him the member formation_size
        if (place == squad->formation_size) {
            offset.u.values[0] = 0.0f;
            offset.u.values[2] = -squad->spacing;
        } else if (place < squad->formation_size) {
            if (place & 1)
                offset.u.values[0] = ((place + 1) >> 1) * squad->spacing;
            else
                offset.u.values[0] = -((place + 1) >> 1) * squad->spacing;
            offset.u.values[2] = 0.0f;
        } else {
            int rest = place - squad->formation_size;
            if (rest & 1)
                offset.u.values[0] = ((rest + 1) >> 1) * squad->spacing;
            else
                offset.u.values[0] = -((rest + 1) >> 1) * squad->spacing;
            offset.u.values[2] = 0.0f;
        }
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_TWO_ROWS_AHEAD: // two rows in front of the leader: in the middle of the first one member 1, behind that the member formation_size + 1
        if (place == 1) {
            offset.u.values[0] = 0.0f;
            offset.u.values[2] = squad->spacing * 2.0f;
        } else if (place == squad->formation_size + 1) {
            offset.u.values[0] = 0.0f;
            offset.u.values[2] = -squad->spacing;
        } else if (place < squad->formation_size + 1) {
            if (place & 1)
                offset.u.values[0] = (place >> 1) * squad->spacing;
            else
                offset.u.values[0] = -(place >> 1) * squad->spacing;
            offset.u.values[2] = 0.0f;
        } else {
            int rest = place - squad->formation_size;
            if (rest % 2 == 0)
                offset.u.values[0] = (rest >> 1) * squad->spacing;
            else
                offset.u.values[0] = -(rest >> 1) * squad->spacing;
            offset.u.values[2] = 0.0f;
        }
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_BLUNT_WEDGE: // a wedge with two at its tip: the leader and the member formation_size
        if (place == squad->formation_size) {
            offset.u.values[0] = -squad->spacing;
            offset.u.values[2] = 0.0f;
        } else {
            if (place < squad->formation_size)
                offset.u.values[0] = squad->spacing;
            else
                offset.u.values[0] = -squad->spacing;
            offset.u.values[2] = -squad->spacing;
        }
        offset.u.values[1] = 0.0f;
        break;
    }
    if (formation != BOT_FORMATION_CROWD)
        PSMTXMultVec(result, scaled, &offset);
    if (matrix)
        __builtin_memcpy(matrix, scaled, sizeof(Matrix34));
    if (result_transform)
        *result_transform = *transform;
}

// Where a member of a squad goes to while the others walk: one spacing ahead of its place in the formation (RS_squadGetStandingPlace), so that it always
// has somewhere to go; RS_botUpdateKeepFormation lets it stay that far behind. If the one that it goes after is gone, the place where that would be
// counts. matrix, result_transform: may be 0, get where that one is. With a matrix the result is the place in the formation itself: that is how it works
// out the place of one that is gone.
void RS_squadGetWalkingPlace(BotSquad *squad, Vec3 *result, int place, int formation, Matrix34 matrix, Transform *result_transform)
{
    Transform place_ahead;
    Matrix34 scaled;
    Vec3 offset;
    int front;
    Transform *transform = RS_getAhead(squad, place, formation, &front);
    if (!transform) {
        RS_squadGetWalkingPlace(squad, &offset, front, formation, scaled, &place_ahead);
        scaled[0][3] = offset.u.values[0];
        scaled[1][3] = offset.u.values[1];
        scaled[2][3] = offset.u.values[2];
        place_ahead.position.u.values[0] = offset.u.values[0];
        place_ahead.position.u.values[1] = offset.u.values[1];
        place_ahead.position.u.values[2] = offset.u.values[2];
        transform = &place_ahead;
    } else
        Mtx43ToMtxScaled(transform, scaled);
    switch (formation) {
    case BOT_FORMATION_WEDGE: // a wedge: two lines from the leader, to each side and back
        if (place <= squad->formation_size)
            offset.u.values[0] = -squad->spacing;
        else
            offset.u.values[0] = squad->spacing;
        offset.u.values[2] = 0.0f;
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_FILE: // one file
        offset.u.values[0] = 0.0f;
        offset.u.values[1] = 0.0f;
        offset.u.values[2] = 0.0f;
        break;
    case BOT_FORMATION_FILES: // several files, the first row with the leader
        if (place < squad->formation_size) {
            if (place & 1)
                offset.u.values[0] = ((place + 1) >> 1) % squad->formation_size * squad->spacing;
            else
                offset.u.values[0] = -(((place + 1) >> 1) % squad->formation_size) * squad->spacing;
            offset.u.values[2] = squad->spacing;
        } else {
            offset.u.values[2] = 0.0f;
            offset.u.values[0] = 0.0f;
        }
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_FILES_BEHIND: // several files behind the leader
        if (place <= squad->formation_size) {
            float middle;
            if (squad->formation_size & 1)
                middle = 0.0f;
            else
                middle = squad->spacing * 0.5f;
            if (place & 1)
                offset.u.values[0] = (place >> 1) % squad->formation_size * squad->spacing + middle;
            else
                offset.u.values[0] = -((place >> 1) % squad->formation_size) * squad->spacing + middle;
            offset.u.values[2] = 0.0f;
        } else {
            offset.u.values[2] = 0.0f;
            offset.u.values[0] = 0.0f;
        }
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_CROWD: { // anywhere around the leader: the way that he looks, or back to him when it is too far away
        R3Object *object = squad->members[place]->move->object;
        const Transform *member = &object->transform;
        Vec3 way;
        way.RS_setDifference(object->transform.position, transform->position);
        float distance = RS_vec3Length(&way);
        float size = RS_sqrt(squad->size);
        float spacing = squad->spacing;
        if (distance < spacing * size * 0.5f) {
            if (transform->speed != 0.0f)
                offset.RS_setAlong(object->transform.position, transform->rotation[2], spacing);
            else {
                float part = member->speed * (1.0f / 6.0f) - 0.1f;
                if (part > 1.0f)
                    part = 1.0f;
                else if (part < 0.0f)
                    part = 0.0f;
                offset.RS_setAlong(object->transform.position, transform->rotation[2], squad->spacing * part);
            }
        } else
            offset = transform->position;
        break;
    }
    case BOT_FORMATION_TRIANGLE: { // a triangle
        int row = RS_triangleGetRow(place);
        int first = triangle_rows[row].first;
        int last = triangle_rows[row].last;
        if (place == first)
            offset.u.values[0] = -squad->spacing;
        else if (place == last)
            offset.u.values[0] = squad->spacing;
        else
            offset.u.values[0] = 0.0f;
        offset.u.values[1] = 0.0f;
        offset.u.values[2] = 0.0f;
        break;
    }
    case BOT_FORMATION_SLANTED_FILES: // several files; in the first row each one stands a little farther back than the one before
        if (place < squad->formation_size) {
            offset.u.values[0] = -squad->spacing;
            offset.u.values[2] = squad->spacing * 0.5f;
        } else {
            offset.u.values[2] = 0.0f;
            offset.u.values[0] = 0.0f;
        }
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_ROW_AND_FILE: // a row with the leader, and one file behind him
        if (place < squad->formation_size) {
            if (place & 1)
                offset.u.values[0] = ((place + 1) >> 1) % squad->formation_size * squad->spacing;
            else
                offset.u.values[0] = -(((place + 1) >> 1) % squad->formation_size) * squad->spacing;
            offset.u.values[2] = squad->spacing;
        } else {
            offset.u.values[0] = 0.0f;
            offset.u.values[2] = 0.0f;
        }
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_CIRCLE: { // a circle around the leader; formation_size is its radius
        float cosine;
        float sine = RS_sinCos(&cosine, place * (6.2831855f / (squad->size - 1)));
        offset.u.values[0] = squad->formation_size * sine;
        offset.u.values[2] = squad->formation_size * cosine + squad->spacing;
        offset.u.values[1] = 0.0f;
        break;
    }
    case BOT_FORMATION_TWO_ROWS: // two rows: in the middle of the first one the leader, behind him the member formation_size
        if (place == squad->formation_size) {
            offset.u.values[0] = 0.0f;
            offset.u.values[2] = 0.0f;
        } else if (place < squad->formation_size) {
            if (place & 1)
                offset.u.values[0] = ((place + 1) >> 1) * squad->spacing;
            else
                offset.u.values[0] = -((place + 1) >> 1) * squad->spacing;
            offset.u.values[2] = squad->spacing;
        } else {
            int rest = place - squad->formation_size;
            if (rest & 1)
                offset.u.values[0] = ((rest + 1) >> 1) * squad->spacing;
            else
                offset.u.values[0] = -((rest + 1) >> 1) * squad->spacing;
            offset.u.values[2] = squad->spacing;
        }
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_TWO_ROWS_AHEAD: // two rows in front of the leader: in the middle of the first one member 1, behind that the member formation_size + 1
        if (place == 1) {
            offset.u.values[0] = 0.0f;
            offset.u.values[2] = squad->spacing * 3.0f;
        } else if (place == squad->formation_size + 1) {
            offset.u.values[0] = 0.0f;
            offset.u.values[2] = 0.0f;
        } else if (place < squad->formation_size + 1) {
            if (place & 1)
                offset.u.values[0] = (place >> 1) * squad->spacing;
            else
                offset.u.values[0] = -(place >> 1) * squad->spacing;
            offset.u.values[2] = squad->spacing;
        } else {
            int rest = place - squad->formation_size;
            if (rest % 2 == 0)
                offset.u.values[0] = (rest >> 1) * squad->spacing;
            else
                offset.u.values[0] = -(rest >> 1) * squad->spacing;
            offset.u.values[2] = squad->spacing;
        }
        offset.u.values[1] = 0.0f;
        break;
    case BOT_FORMATION_BLUNT_WEDGE: // a wedge with two at its tip: the leader and the member formation_size
        if (place == squad->formation_size) {
            offset.u.values[0] = -squad->spacing;
            offset.u.values[2] = squad->spacing;
        } else {
            if (place < squad->formation_size)
                offset.u.values[0] = squad->spacing;
            else
                offset.u.values[0] = -squad->spacing;
            offset.u.values[2] = 0.0f;
        }
        offset.u.values[1] = 0.0f;
        break;
    }
    if (matrix)
        offset.u.values[2] -= squad->spacing;
    if (formation != BOT_FORMATION_CROWD)
        PSMTXMultVec(&offset, scaled, &offset);
    *result = offset;
    if (matrix)
        __builtin_memcpy(matrix, scaled, sizeof(Matrix34));
    if (result_transform)
        *result_transform = *transform;
}

// Gives a bot a BOT_COMMAND_KEEP_FORMATION. It has its place in the attack wave already, or needs none. place and is_once: see RS_addBotCommand.
void RS_botAddKeepFormationCommand(AIbot *bot, int place, int is_once)
{
    BotCommand *command = &bot->commands[RS_botAddCommand(bot, place, is_once, BOT_COMMAND_KEEP_FORMATION)];
    if (bot->wave) {
        command->formation.has_joined = 1;
        command->formation.has_no_wave = 0;
    } else {
        command->formation.has_joined = 1;
        command->formation.has_no_wave = 1;
    }
}

extern "C" {

// Starts BOT_COMMAND_KEEP_FORMATION: the bot keeps its place in its squad. If it has a waypoint to attack from, it may start to attack meanwhile.
int RS_botStartKeepFormation(AIbot *bot)
{
    RS_botChangeState(bot, BOT_KEEP_FORMATION);
    if (bot->attack_waypoint == NO_WAYPOINT)
        bot->state_flags |= BOT_STATE_IGNORES_TARGETS;
    bot->state_data.delay = RS_randRange(0.0f, 0.6f);
    return 1;
}

}

// Makes a squad for its leader. l3d_obj: what he was made from. The other members come later (RS_botCreateSquad).
BotSquad::BotSquad(L3Dobject *l3d_obj, const AIbotInfo *info, AIbot *leader)
{
    this->l3d_obj = l3d_obj;
    size = info->squad_size;
    member_count = size;
    if (info->formation == BOT_FORMATION_WEDGE || info->formation == BOT_FORMATION_BLUNT_WEDGE)
        formation_size = size / 2;
    else
        formation_size = info->squad_formation_size;
    members = (AIbot **)RS_memAlloc(size * sizeof(AIbot *), 0);
    spacing = info->spacing * leader->move->RS_getSquadSpacing();
    unk_8 = 0;
}

// The place and direction of the member of a squad that another one goes after, or 0 if that is gone or runs away. result_place: may be 0, gets where
// that one is in members.
Transform *RS_squadGetAhead(BotSquad *squad, int place, int formation, int *result_place)
{
    return RS_getAhead(squad, place, formation, result_place);
}
