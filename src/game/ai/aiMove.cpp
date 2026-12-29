// The class AIMOVE.

class type_info;
#pragma implementation "AIMOVE"

#include "characters/character.h"
#include "globals.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "portals/portals.h"

// Sets up an object that moves, from its level data. AIMOVE::RS_aiInit does this: what all computer-controlled objects need, the line that it follows, its
// leader if it is a wingman, the ship that brings it, its room, its bot, and its free roaming if it starts with that.
void RS_aiMoveInit(AIMOVE *move, L3Dobject *l3d_obj, int flags, int track_count)
{
    RS_objectInitHealth(move, l3d_obj, flags, track_count);
    move->room = 0;
    move->area_triggers = 0;
    if (RS_l3dObjectHasLine(l3d_obj)) {
        move->path = new Path(move);
        move->control = 0;
        RS_pathInit(move->path);
    }

    L3DwingmanPart *wingman = l3d_obj->RS_getWingmanPart();
    if (wingman) {
        L3DplayerStart *leader = static_cast<L3DplayerStart *>(RS_l3dObjectFromHandle(wingman->leader));
        RS_playerInitWingman(&ai_shared, move, leader ? leader->player : 0);
        OBJcraft *craft = dynamic_cast<OBJcraft *>(move->object);
        if (craft)
            craft->craft_flags |= 1;
    }

    L3Dcommon *common = l3d_obj->RS_getCommon();
    if (common && common->flags & L3D_COMMON_HAS_CARRIER)
        move->ground_handle = RS_landingShipFindForCargo(l3d_obj);
    RS_aiMoveFindRoom(move);
    if (l3d_obj->RS_getBotInfo())
        RS_aiMoveCreateBot(move);
    L3DroamingPart *roaming = l3d_obj->RS_getRoamingPart();
    if (roaming && roaming->is_roaming && roaming->attack_wave)
        RS_aiMoveWake(move, 1);
}

// Updates a computer-controlled object that moves, for one frame: what each such object does, then its path, its roaming or its bot. It also keeps track of
// the areas that it is in, and of its room.
void AIMOVE::RS_aiUpdate(float seconds)
{
    if (is_object_destroyed)
        return;
    AI::RS_aiUpdate(seconds);
    switch (control) {
    case 0:
        RS_followPath(seconds);
        break;
    case 1:
        RS_roamUpdate(free_roaming, seconds);
        break;
    case 2:
        RS_botUpdate(bot, seconds);
        break;
    // Nothing happens for these. 7 is what control is at first.
    case 3:
        break;
    case 7:
        break;
    }
    if (object->object_flags & OBJECT_ION_DISABLED)
        RS_updateIonDisabled(seconds);
    const R3Object *own_object = object;
    const Transform &transform = own_object->transform;
    if (l3d_obj)
        RS_aiMoveRunAreaTriggers(this, l3d_obj, &own_object->transform.position);
    Portals *portals = current_portals;
    if (portals) {
        Vec3 place;
        place.u.values[0] = transform.position.u.values[0];
        place.u.values[1] = transform.position.u.values[1] + 1.0f;
        place.u.values[2] = transform.position.u.values[2];
        if (!room || !RS_roomContainsPoint(room, &place, 0.05f))
            room = RS_portalsFindRoom(portals, &own_object->transform.position);
    }
}

// Something has hit an object that moves by itself. The bots near it hear about it, it loses health, and then it reacts: it spins or evades, or
// if it has no health left it stops what it does. Returns the health that it has left; see AI::RS_takeHit.
int RS_aiMoveTakeHit(AIMOVE *move, Message *message, int *is_removed)
{
    HitNews news;
    news.position = move->object->transform.position;
    news.flags = 0;
    if (message->direction) {
        news.direction = *message->direction;
        news.flags = HIT_HAS_DIRECTION;
    }
    RS_botsHearHit(&news);
    int unused;
    if (is_removed)
        *is_removed = 0;
    else
        is_removed = &unused;
    if (move->object->health) {
        int health = RS_aiTakeHit(move, message, is_removed);
        if (health) {
            if (move->free_roaming)
                RS_roamTellFlockHealth(move->free_roaming, health);
            move->RS_reactToHit(message, health);
        } else if (!*is_removed) {
            if (move->bot)
                RS_botStartDestroyed(move->bot);
            else if (move->free_roaming)
                move->free_roaming->RS_onDestroyed();
        }
        return health;
    }
    return 0;
}

// Constructor of the AI that moves an object. It puts itself at the head of the list of all of them, and counts it.
AIMOVE::AIMOVE(R3Object *object) : AI(object)
{
    next = first_ai_move;
    first_ai_move = this;
    ai_move_count++;
    free_roaming = 0;
    path = 0;
    bot = 0;
    control = 7;
    ground_handle = NO_HANDLE;
}

// Destructor of what moves an object: ends its roaming, deletes its bot and its path, and takes it out of the list of all of them.
AIMOVE::~AIMOVE()
{
    RS_aiSharedRemoveMove(&ai_shared, this);
    if (free_roaming)
        free_roaming->RS_end();
    delete bot;
    if (path)
        delete path;

    if (this == first_ai_move) {
        first_ai_move = next;
    } else {
        AIMOVE *previous = first_ai_move;

        while (previous->next != this)
            previous = previous->next;
        previous->next = next;
    }
    ai_move_count--;
}

// What an object that moves by itself does not do in every frame: the objects take turns (AIshared::next_update). Returns whether it did
// something.
int RS_aiMoveUpdateInTurn(AIMOVE *move, float seconds)
{
    if (move->bot)
        return RS_botThink(move->bot, seconds);
    if (move->free_roaming)
        return RS_roamUpdateInTurn(move->free_roaming);
    return 0;
}

// Lets an object that follows its path slow down until it stands, within three seconds. AIMOVE::RS_slowToStop does this.
void RS_aiMoveSlowToStop(AIMOVE *move)
{
    if (move->control == 0)
        RS_pathSetSpeedTarget(move->path, 0.0f, 3.0f, 0);
}

extern "C" {

// For each frame in which an ion weapon has switched its object off: nothing.
void RS_aiMoveUpdateIonDisabled(AIMOVE *move, float seconds)
{
}

}

// Moves an object along its path for one frame. While it is inside another object that carries it, for example a landing ship, it waits until the door of that
// is open; it is carried no longer when it has come out.
void AIMOVE::RS_followPath(float seconds)
{
    OBJcraft *carrier = ground_handle != NO_HANDLE ? (OBJcraft *)RS_handleToObject(ground_handle) : 0;
    if (!carrier || carrier->RS_isDoorOpen())
        RS_pathFollowerUpdate(path, seconds);
    if (carrier) {
        const Transform &transform = object->transform;
        if (!carrier->RS_isInside(transform.position.u.values[0], transform.position.u.values[2]))
            ground_handle = NO_HANDLE;
    }
}

extern "C" {

// The same as RS_aiSetTargetObject for an object that moves. If it roams, it also looks which of the players it may attack now.
void RS_aiMoveSetTargetObject(AIMOVE *move, int is_added, int target)
{
    RS_aiSetTargetObject(move, is_added, target);
    if (move->free_roaming)
        RS_roamFindTargetPlayers(move->free_roaming);
}

// The same as RS_aiSetTargetType for an object that moves. If it roams, it also looks which of the players it may attack now.
void RS_aiMoveSetTargetType(AIMOVE *move, int is_added, int target)
{
    RS_aiSetTargetType(move, is_added, target);
    if (move->free_roaming)
        RS_roamFindTargetPlayers(move->free_roaming);
}

// The same as RS_aiSetTargetKind for an object that moves. If it roams, it also looks which of the players it may attack now.
void RS_aiMoveSetTargetKind(AIMOVE *move, int is_added, int kind)
{
    RS_aiSetTargetKind(move, is_added, kind);
    if (move->free_roaming)
        RS_roamFindTargetPlayers(move->free_roaming);
}

// Makes what an object needs to roam. is_roaming: it starts at once.
void RS_aiMoveWake(AIMOVE *move, int is_roaming)
{
    RS_wake(move, is_roaming);
}

// Makes the bot for an object that moves, if it has none, and lets that control it.
void RS_aiMoveCreateBot(AIMOVE *move)
{
    if (!move->bot) {
        move->bot = new AIbot(move, move->RS_getBotKind());
        move->control = 2;
    }
}

// How high the ground is at a place, for an object that moves; see RS_groundGetHeight. The object itself does not count as ground.
float RS_aiMoveGetGroundHeight(AIMOVE *move, float x, float y, float z, Vec3 *normal, StandOnBase **stand_on, int ignores_water, int uses_boxes)
{
    int ground_handle = NO_HANDLE;
    if (move->control < 3 || move->control > 6) // with 4 and 5 another object carries it, and ground_handle is that one
        ground_handle = move->ground_handle;
    move->object->RS_hide(1);
    float height = RS_groundGetHeight(x, y, z, normal, move->RS_getBlokePlane(), move->room, ground_handle, stand_on, ignores_water, uses_boxes);
    move->object->RS_hide(0);
    return height;
}

// Runs the triggers of an area for an object that moves: those that it has come into or has left since the last time.
void RS_aiMoveRunAreaTriggers(AIMOVE *move, L3Dobject *l3d_obj, const Vec3 *place)
{
    RS_areasRunTriggers(l3d_obj, place, &move->area_triggers, 1);
}

// Looks which room an object that moves is in, if the level has rooms. If it has left its old one this goes through all of them.
void RS_aiMoveFindRoom(AIMOVE *move)
{
    Portals *portals = current_portals;
    if (portals) {
        const Transform *transform = &move->object->transform;
        Vec3 place;
        place.u.values[0] = transform->position.u.values[0];
        place.u.values[1] = transform->position.u.values[1] + 1.0f;
        place.u.values[2] = transform->position.u.values[2];
        if (!move->room || !RS_roomContainsPoint(move->room, &place, 0.05f))
            move->room = RS_portalsFindRoomWithoutGrid(portals, &place);
    }
}

// All bots forget an object, because it is gone.
void RS_botsForgetObject(int handle)
{
    for (AIMOVE *move = first_ai_move; move; move = move->next) {
        if (move->bot)
            RS_botForgetObject(move->bot, handle);
    }
}

// How far an object leans to the side while it follows its path: 1 is as far as it can, below 0 is the other side. In all other states 0.
float RS_aiMoveGetPathLean(AIMOVE *move)
{
    switch (move->control) {
    case 0: {
        LinePlace *line = &move->path->line;
        float max_lean = line->max_lean;
        float lean = line->lean;
        if (max_lean != 0.0f)
            return lean / max_lean;
        return 0.0f;
    }
    case 1:
        return 0.0f;
    default:
        return 0.0f;
    }
}

// An object that moves gets the spawner that it came from. If it has a bot, that joins the attack wave of the spawner. Returns the spawner.
L3Dspawner *RS_aiMoveSetSpawner(AIMOVE *move, L3Dspawner *new_spawner)
{
    L3Dspawner *result = RS_aiSetSpawner(move, new_spawner);
    if (move->bot)
        RS_botJoinAttackWave(move->bot, new_spawner);
    return result;
}

// A command of the level's scripts: an object that is carried by another one is let go. If nothing carries it, it starts to move by itself.
void RS_aiMoveLeaveCarrier(AIMOVE *move)
{
    WObject *carrier = RS_handleResolve(move->ground_handle);
    if (carrier)
        dynamic_cast<AI *>(carrier)->RS_releaseCargo(move);
    else
        RS_roamStart(move);
}

// An object that only followed its path, or that another object carried, starts to roam. If its path has a line it goes on along that one
// (RS_startFollowLine). If it has neither such a line nor free_roaming, nothing moves it from now on.
void RS_roamStart(AIMOVE *move)
{
    if (!move->free_roaming && move->path && move->path->l3d_line) {
        RS_wake(move, 1);
        if (move->free_roaming)
            move->free_roaming->RS_startFollowLine(move->path->l3d_line);
    } else if (move->free_roaming)
        move->control = 1;
    else
        move->control = 7;
}

// A jump to a place. Only a tauntaun can do that (AIMOVEtaunTaunLukeCharacter::RS_jumpToPlace); for all others it does nothing.
void RS_aiMoveJumpToPlace(AIMOVE *move, const Vec3 *place, float gravity)
{
}

// Puts the object of an AIMOVE at a waypoint, turned towards another one.
void RS_aiMovePutAtWaypoint(AIMOVE *move, int waypoint, int target)
{
    Vec3 place;
    Transform &transform = move->object->RS_changeTransform();
    transform.position = RS_waypointGetPosition(waypoint);
    if (waypoint != target) {
        place = RS_waypointGetPosition(target);
        RS_transformTurnTowards(&transform, &place, 6.2831855f);
        RS_transformStraighten(&transform);
    }
    move->object->RS_applyTransform();
}

// What only some classes can do or know. These are the answers of all others: nothing happens, there is no such object, or the usual value.

void RS_aiMoveDropCargo(AIMOVE *move)
{
}

int RS_aiMoveGetCargo(AIMOVE *)
{
    return NO_HANDLE;
}

// Its path has reached an event that is an L3D_CLASS_LINE_38. Does nothing here.
void RS_aiMoveOnLineEvent(AIMOVE *move, L3DlineEvent *event)
{
}

void RS_aiMoveSetUsualSpeed(AIMOVE *move)
{
}

OBJcharacter *RS_aiMoveGetCharacter(AIMOVE *)
{
    return 0;
}

OBJcharacter *RS_aiMoveGetType1Character(AIMOVE *)
{
    return 0;
}

AIMOVEcharacter *RS_aiMoveGetCharacterMove(AIMOVE *)
{
    return 0;
}

// Gives itself, because it can move.
AIMOVE *RS_aiMoveGetMove(AIMOVE *move)
{
    return move;
}

// How near its target has to be before a roaming object stops to attack it. The level data can say so; if it does not, there are two
// usual distances.
float RS_roamGetAttackDistance(AIMOVE *move)
{
    if (move->free_roaming && move->free_roaming->l3d_part && move->free_roaming->l3d_part->target_range != -1.0f)
        return move->free_roaming->l3d_part->target_range;
    if (current_game->has_no_landscape)
        return 70.0f;
    return 10.0f;
}

// How much damage an object takes when it flies into something: only a little if it is on the side of the rebels.
int RS_aiMoveGetCrashDamage(AIMOVE *move)
{
    if (move->object->affiliation == SIDE_REBEL)
        return 2;
    return 40;
}

// Something has hit an object that moves: when it roams, that sees to it. AIMOVE::RS_reactToHit does this.
void RS_aiMoveReactToHit(AIMOVE *move, Message *message, int health)
{
    if (move->free_roaming)
        RS_roamReactToHit(move->free_roaming, message, health);
}

float RS_aiMoveGetHitSpin(AIMOVE *)
{
    return 3.0f;
}

// The bloke plane (see BlokePlane) that an object is on, or -1. Only a roaming object can be on one.
int RS_aiMoveGetBlokePlane(AIMOVE *move)
{
    return move->free_roaming ? move->free_roaming->bloke_plane : -1;
}

// Whether an object stands still. AIMOVE::RS_isStanding does this.
int RS_aiMoveIsStanding(AIMOVE *move)
{
    return move->object->transform.speed == 0.0f;
}

// Looks whether an object flies into something. Only a roaming object needs that.
void RS_aiMoveCheckCrash(AIMOVE *move, Transform *transform)
{
    if (move->free_roaming)
        RS_roamCheckCrash(move->free_roaming, transform, 0, 0);
}

float RS_aiMoveGetObstacleHeight(AIMOVE *)
{
    return 0.0f;
}

float RS_aiMoveGetLineLookAhead(AIMOVE *)
{
    return 1.0f;
}

float RS_aiMoveGetLeanSpeed(AIMOVE *)
{
    return 0.02f;
}

float RS_aiMoveGetFlockLeaderHeight(AIMOVE *)
{
    return 0.0f;
}

float RS_aiMoveGetFlockMemberHeight(AIMOVE *)
{
    return 0.0f;
}

int RS_aiMoveGetBotFlags(AIMOVE *)
{
    return 0;
}

int RS_aiMoveGetBotKind(AIMOVE *)
{
    return BOT_TYPE_TROOPER;
}

float RS_aiMoveGetSquadSpacing(AIMOVE *)
{
    return 1.0f;
}

float RS_aiMoveGetBotHeight(AIMOVE *)
{
    return 0.0f;
}

NearbyEntry *RS_aiMoveGetNearby(AIMOVE *)
{
    return 0;
}

int RS_aiMoveGetCloseDamage(AIMOVE *)
{
    return 0;
}

}
