// The class PLAYER.

class type_info;
#pragma implementation "PLAYER"

#include "ai/homing.h"
#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "collision/clsn.h"
#include "collision/model_ray.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "hud/target_computer.h"
#include "level_data/level_data.h"
#include "main/saved_game.h"
#include "math_asm.h"
#include "models/model.h"
#include "models/model_queue.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/mml_misc.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player/player_models.h"
#include "player/stats.h"
#include "player_craft/player_gun.h"
#include "system/array.h"
#include "system/array_code.h"
#include "tiles/tile_map.h"

PLAYER::PLAYER(R3Object *object) : object(object), player_state(0, 9), points(0)
{
    RS_reset();
    type = PLAYER_TYPE_COUNT;
    carrier = 0;
    passenger = 0;
    rumble = 0;
    input = 0;
    config = 0;
    craft_config = 0;
    actor_config = 0;
    camera_manager = 0;
    clsn_handler = 0;
    animation = 0;
    is_ion_on = 0;
    targeting_button_toggles = 0;
    for (unsigned int i = 0; i < PLAYER_SPARKS_COUNT; i++)
        spark_handles[i] = -1;
    ion_off_time_left = 0.0f;
    RS_objectSetHealth(object, 100, 1);
    l3d_obj = 0;
    RS_memClear(inside, sizeof(inside));
    other_l3d_obj = 0;
    RS_memClear(other_inside, sizeof(other_inside));
    invulnerable_time = 0.0f;
    play_time = 0.0f;
    RS_clearRotation(current_rotation);
}

void PLAYER::RS_reset()
{
    carrier = 0;
    passenger = 0;
    l3d_obj = 0;
    other_l3d_obj = 0;
    for (unsigned int i = 0; i < AREA_WORD_COUNT; i++) {
        inside[i] = 0;
        other_inside[i] = 0;
    }
    player = 0;
    player_flags = 0;
    RS_clearRotation(current_rotation);
    RS_clearRotation(next_rotation);
    velocity.RS_clear();
    own_velocity.RS_clear();
    last_own_velocity.RS_clear();
    RS_transformReset(&last_transform);
    RS_transformReset(&relative_transform);
    RS_transformReset(&up_transform);
    align_target = 0;
    align_radius = 0.0f;
    rotation_angles.RS_clear();
    turn.RS_clear();
    wanted_turn.RS_clear();
    move_direction.RS_clear();
    wanted_speed = 0.0f;
    speed_factor = 0.0f;
    agility = 0.0f;
    roll_agility = 0.0f;
    ground.RS_reset();
    for (unsigned int i = 0; i < PLAYER_HEALTH_STEP_COUNT; i++)
        health_steps[i] = 0.0f;
    camera_manager = 0;
    rumble = 0;
    input = 0;
    forces = 0;
    clsn_handler = 0;
    force_count = 0;
    craft_switch.RS_init();
    config = 0;
    craft_config = 0;
    actor_config = 0;
    camera_offset.RS_clear();
    last_way.RS_clear();
    field_5d8.RS_clear();
    play_time = 0.0f;
    invulnerable_time = 0.0f;
    health = 0.0f;
    death_time_left = 0.0f;
    death_time = 0.0f;
    damage_state = 5;
    is_view_on = 0;
    was_inside_view = 0;
    targeting_button_toggles = 0;
    targeting_kind = 0;
    is_ion_on = 0;
    for (unsigned int i = 0; i < PLAYER_SPARKS_COUNT; i++)
        spark_handles[i] = -1;
    ion_off_time_left = 0.0f;
    shot_state = PLAYER_SHOT_NONE;
    camera_shot_time_left = 0.0f;
    shot_camera_id = 0;
    RS_transformReset(&shot_end);
    has_shot_end = 0;
    body_turn_wait = 0.0f;
}

// The player with this number starts: his settings, his object, his controls, his weapons and everything else are made.
int PLAYER::RS_setUpPlayer(int new_player)
{
    RS_setConfig(player_configs.entries[type]);
    RS_setPlayerNumber(new_player);
    RS_getObject()->affiliation = player_manager->RS_getSide(new_player);
    RS_objectSetOwnerPlayer(RS_getObject(), new_player);
    RS_initPlace();
    RS_giveObjectTypes();
    RS_createRumble();
    RS_loadModel();
    RS_initAnimation();
    RS_initClsnHandler();
    RS_initPoints();
    RS_createParts();
    RS_createCameraManager();
    RS_createForces();
    RS_setAlignTarget(0, 0.0f);
    RS_resetValues(0xff, PLAYER_RESET_FIRST);
    fn_7F2FE520(this);
    return 1;
}

// Deletes all parts of a player.
void PLAYER::RS_free()
{
    PLAYERWeaponManager::RS_removeAllWeapons();
    RS_detachCarrierAndPassenger();
    RS_takeObjectTypes(0);
    RS_freeForces();
    RS_freeCameraManager();
    RS_freeParts();
    RS_freePoints();
    RS_freeClsnHandler();
    RS_freeAnimation();
    RS_freeRumble();
    RS_freeControls();
}

// Sets a player up who sits on nobody's object, and nobody on his. His object is at the origin and not turned, and the point that RS_getPassengerPoint gives is on it.
void PLAYER::RS_initPlace()
{
    RS_setCarrier(0);
    RS_setPassenger(0);
    RS_transformReset(&RS_getObject()->RS_changeTransform());
    if (!(RS_getObject()->flags & OBJECT_UPDATING))
        RS_getObject()->RS_applyTransform();

    TAGpoint &point = RS_getPassengerPoint();

    point.RS_setTarget(RS_getObject()->handle, -1, zero_vector);
}

// The player and the one whose object he sits on let go of each other, and so do he and the one who sits on his.
void PLAYER::RS_detachCarrierAndPassenger()
{
    if (RS_getCarrier()) {
        RS_getCarrier()->RS_setPassenger(0);
        RS_setCarrier(0);
    }
    if (RS_getPassenger()) {
        RS_getPassenger()->RS_setCarrier(0);
        RS_setPassenger(0);
    }
}

// Gives the object of the player the model of his craft or character, and hides him in the levels in which he is not seen.
void PLAYER::RS_loadModel()
{
    RS_getObject()->model_handle = 0;

    int model = player_manager->tables.RS_makeModel(player, RS_getConfig()->track_count, (ModelNameEntry *)RS_getObject()->node_names);

    RS_gameObjSetModel(RS_getObject(), model);
    RS_objectAddDrawFlags(RS_getObject(), SHADOW_NEARER, DRAW_REFLECTION | DRAW_LATE_FOR_PLAYER);
    if (current_game->flags & 0x80)
        RS_objectAddDrawFlags(RS_getObject(), 0, DRAW_FADES);
    if (is_on_foot == 1)
        RS_objectClearDrawFlags(RS_getObject(), SHADOW_ON | SHADOW_NEARER, 0);
    RS_modelInstanceUpdatePose(RS_getObject()->model_handle);
}

// Gives a player's object the types that fit its side: who aims at it, who is helped to aim at it, and whether it can be destroyed. The radar and the
// targeting computer show it as the manager of the players says. In a game of two teams every other team is helped to aim at it.
void PLAYER::RS_giveObjectTypes()
{
    RS_giveType(GRP_PLAYER);
    switch (RS_getObject()->affiliation) {
    case SIDE_REBEL:
        RS_giveType(GRP_AI_REBEL_CRAFTS);
        break;
    case SIDE_TEAM_1:
        RS_giveType(GRP_AIMING_AID_TEAM_2);
        RS_giveType(GRP_AIMING_AID_TEAM_3);
        RS_giveType(GRP_AIMING_AID_TEAM_4);
        RS_giveType(GRP_AI_REBEL_CRAFTS);
        RS_giveType(GRP_CHASE_CAM);
        break;
    case SIDE_TEAM_2:
        RS_giveType(GRP_AIMING_AID_TEAM_1);
        RS_giveType(GRP_AIMING_AID_TEAM_3);
        RS_giveType(GRP_AIMING_AID_TEAM_4);
        RS_giveType(GRP_AI_REBEL_CRAFTS);
        RS_giveType(GRP_CHASE_CAM);
        break;
    case SIDE_TEAM_3:
        RS_giveType(GRP_AIMING_AID_TEAM_1);
        RS_giveType(GRP_AIMING_AID_TEAM_2);
        RS_giveType(GRP_AIMING_AID_TEAM_4);
        RS_giveType(GRP_AI_REBEL_CRAFTS);
        RS_giveType(GRP_CHASE_CAM);
        break;
    case SIDE_TEAM_4:
        RS_giveType(GRP_AIMING_AID_TEAM_1);
        RS_giveType(GRP_AIMING_AID_TEAM_2);
        RS_giveType(GRP_AIMING_AID_TEAM_3);
        RS_giveType(GRP_AI_REBEL_CRAFTS);
        RS_giveType(GRP_CHASE_CAM);
        break;
    default:
        RS_giveType(GRP_AI_IMPERIAL_CRAFTS);
        break;
    }

    if (RS_getObject()->affiliation == SIDE_REBEL)
        RS_giveType(GRP_AI_REBEL_CRAFTS);
    else
        RS_giveType(GRP_AI_IMPERIAL_CRAFTS);

    if (!RS_getCarrier() || RS_getType() == RS_getCarrier()->RS_getType())
        RS_giveType(GRP_DESTRUCTIBLE);

    int ai_mode = player_manager->RS_getAiMode(player);

    if (ai_mode)
        RS_objectSetAiMode(RS_getObject(), ai_mode);

    int radar_type = player_manager->RS_getRadarType(player);

    if (radar_type != -1)
        RS_giveType(radar_type);
}

// Takes the types away that RS_giveObjectTypes has given to a player's object, except for the one of the radar. keeps_player_type: it stays a GRP_PLAYER.
// BUG: in a game of teams it keeps GRP_AI_REBEL_CRAFTS, too. RS_giveObjectTypes gives both that and GRP_AI_IMPERIAL_CRAFTS to SIDE_TEAM_1 to
// SIDE_TEAM_4, but only the second one is taken away here. So a player of a team still counts as a rebel craft after he was shot down.
void PLAYER::RS_takeObjectTypes(int keeps_player_type)
{
    if (!keeps_player_type)
        RS_takeType(GRP_PLAYER);
    if (RS_getObject()->affiliation == SIDE_REBEL)
        RS_takeType(GRP_AI_REBEL_CRAFTS);
    else
        RS_takeType(GRP_AI_IMPERIAL_CRAFTS);
    RS_takeType(GRP_AIMING_AID_TEAM_1);
    RS_takeType(GRP_AIMING_AID_TEAM_2);
    RS_takeType(GRP_AIMING_AID_TEAM_3);
    RS_takeType(GRP_AIMING_AID_TEAM_4);
    RS_takeType(GRP_CHASE_CAM);
    RS_takeType(GRP_DESTRUCTIBLE);
}

// Turns a player's object, and keeps how it is turned: as a quaternion of the length 1, and seen from up_transform as three angles from -180 to 180
// degrees.
int PLAYER::RS_setRotation(const Quaternion &rotation)
{
    if (RS_isNear(rotation.vector, current_rotation.vector) && fn_8003E6EC(rotation.w, current_rotation.w, 0.000001f))
        return 0;

    current_rotation = rotation;

    float scale = 1.0f / RS_sqrt(current_rotation.w * current_rotation.w + current_rotation.vector.RS_lengthSquared());

    current_rotation.vector.RS_scale(scale);
    current_rotation.w *= scale;

    Matrix34 matrix;

    PSMTXQuat(matrix, &current_rotation);

    Transform &transform = RS_getObject()->RS_changeTransform();

    RS_transformSetAxes(&transform, matrix);
    RS_transformStraightenClean(&transform);
    RS_updateUpTransform();
    Mtx43ToMtxScaled(RS_getRelativeTransform(), matrix);
    RS_mtxGetPitchAndRoll(matrix, &rotation_angles);
    rotation_angles.u.values[0] = RS_wrapDegrees(rotation_angles.u.values[0]);
    rotation_angles.u.values[1] = RS_wrapDegrees(rotation_angles.u.values[1]);
    rotation_angles.u.values[2] = RS_wrapDegrees(rotation_angles.u.values[2]);
    if (!(RS_getObject()->flags & OBJECT_UPDATING))
        RS_getObject()->RS_applyTransform();
    return 1;
}

// Moves a player's object to a place, at once unless it is being updated right now, and finds out which areas of the level data it is in now.
void PLAYER::RS_setPosition(const Vec3 &place)
{
    RS_getObject()->RS_changeTransform().position = place;
    if (!(RS_getObject()->flags & OBJECT_UPDATING))
        RS_getObject()->RS_applyTransform();
    if (RS_getL3dObject())
        RS_areasRunTriggers(RS_getL3dObject(), &place, inside, AREA_WORD_COUNT);
    if (RS_getOtherL3dObject())
        RS_areasRunTriggers(RS_getOtherL3dObject(), &place, other_inside, AREA_WORD_COUNT);
}

// The player starts to play with all of his health. There are no ion sparks on his object, and no special camera shot is on.
void PLAYER::RS_resetState(int kind)
{
    RS_playerStateSet(&player_state, PLAYER_PLAYS);
    RS_setDamageState(DAMAGE_NONE);
    RS_setHealth(RS_playerGetMaxHealth());

    R3Object *object = RS_getObject();
    int full_health = (int)RS_playerGetMaxHealth();

    object->ion_health = object->max_ion_health = 32767;
    object->health = object->max_health = full_health;
    player_flags = 0;
    RS_giveObjectTypes();
    RS_resetGround(kind);
    RS_removeIonSparks(ALL_SPARKS);
    shot_state = PLAYER_SHOT_NONE;
    camera_shot_time_left = 0.0f;
    shot_camera_id = -1;
    RS_playerSetShotEnd(this, 0);
    body_turn_wait = 0.0f;
    look_pitch_offset = 0.0f;
}

// The player flies straight ahead with the speed of his settings, does not turn, and no forces act on him.
void PLAYER::RS_resetSpeed(int kind)
{
    RS_setSpeedFactor(1.0f);
    RS_setWantedSpeed(RS_getConfig()->idle_speed);

    Vec3 velocity = RS_getTransform()->rotation[2];

    velocity.RS_setScaled(RS_getTransform()->rotation[2], RS_getWantedSpeed());
    RS_setVelocityAndSpeed(velocity, RS_getWantedSpeed());
    RS_setAgility(RS_getConfig()->agility);
    RS_setRollAgility(RS_getConfig()->roll_agility);
    RS_removeAllForces();
    own_velocity.RS_clear();
    last_own_velocity.RS_clear();
    *RS_getMoveDirection() = RS_getTransform()->rotation[2];
}

// The player and all of his points stand on nothing. kind PLAYER_RESET_AGAIN: he looks for the ground at once.
void PLAYER::RS_resetGround(int kind)
{
    RS_getGround()->is_found = 0;
    for (unsigned int i = 0; i < points.RS_getCount(); i++) {
        points[i].ground.is_found = 0;
        points[i].ground.object_handle = -1;
        points[i].ground.last_object_handle = -1;
        RS_tagPointUpdate(&points[i].point, 0.0f, 0);
    }
    RS_getGround()->object_handle = -1;
    RS_getGround()->last_object_handle = -1;
    if (kind == PLAYER_RESET_AGAIN)
        RS_updateGround(0.0f);
}

// The player has not moved in the last frame, and neither has his camera.
void PLAYER::RS_resetMovement(int kind)
{
    camera_offset.RS_clear();
    last_way.RS_clear();
    if (RS_getCameraManager())
        current_camera_manager->viewports[RS_getCameraManager()->viewport_index]->movement.RS_clear();
}

// Gives craft_switch of a player its first values: no object, and nothing has moved or turned yet.
void PLAYER::RS_resetCraftSwitch(int)
{
    PlayerCraftSwitch &state = craft_switch;

    state.object_handle = -1;
    RS_transformReset(&state.transform);
    state.start_speed = 0.0f;
    state.start_position.RS_clear();
    state.start_rotation.vector.RS_clear();
    state.start_rotation.w = 1.0f;
    state.time = 0.0f;
    state.rotation.vector.RS_clear();
    state.rotation.w = 1.0f;
    state.turn_speed = 0.0f;
}

// Gives the parts of a player that flags (PLAYER_RESET_...) says their first values. reason: see PLAYER_RESET_FIRST.
void PLAYER::RS_resetValues(int flags, int reason)
{
    if (reason == PLAYER_RESET_FIRST) {
        Matrix34 matrix;
        Quaternion rotation;

        RS_transformReset(RS_getLastTransform());
        RS_transformReset(RS_getRelativeTransform());
        RS_transformReset(RS_getUpTransform());
        RS_mtxIdentity(matrix);
        RS_quatFromMtx(&rotation, matrix);
        RS_setRotation(rotation);
        RS_resetCraftSwitch(1);
    }
    if (flags & PLAYER_RESET_STATE) {
        RS_resetState(reason);
        RS_resetGround(reason);
        RS_resetDeath(reason);
        RS_resetActorState(reason);
        RS_resetTargetingComputer(reason);
    }
    if (flags & PLAYER_RESET_PLACE) {
        RS_transformReset(&RS_getObject()->RS_changeTransform());
        RS_setPosition(zero_vector);
        RS_transformReset(RS_getLastTransform());
        RS_resetMovement(reason);
        RS_resetGround(reason);
        RS_resetActorState(reason);
    }
    if (flags & PLAYER_RESET_ROTATION) {
        Matrix34 matrix;
        Quaternion rotation;

        RS_transformReset(RS_getLastTransform());
        RS_transformReset(RS_getRelativeTransform());
        RS_transformReset(RS_getUpTransform());
        RS_getAngles()->RS_clear();
        RS_stopTurning();
        RS_mtxIdentity(matrix);
        RS_quatFromMtx(&rotation, matrix);
        RS_setRotation(rotation);
        RS_resetGround(reason);
        RS_resetActorState(reason);
    }
    if (flags & PLAYER_RESET_SPEED)
        RS_resetSpeed(reason);
    if ((flags & PLAYER_RESET_RUMBLE) && rumble)
        RS_rumbleReset(rumble);
    if (reason == PLAYER_RESET_AGAIN) {
        if (RS_getConfig()->walks)
            RS_resetGround(PLAYER_RESET_AGAIN);
        RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_RESET, 0);
        RS_resetCraftSwitch(PLAYER_RESET_AGAIN);
        if (current_saved_game.RS_getUpgrade(7) && !targeting_button_toggles)
            RS_playerSetTargetLocking(this, 1);
    }
}

// If he sits on the object of another player, the most health that he can have (PLAYERconfigEntry::health) becomes that of the other one. Otherwise he takes
// over the health that his own object has now, if it differs from his by 1 or more.
void PLAYER::RS_syncHealth()
{
    if (RS_getCarrier())
        RS_getConfig()->health = RS_getCarrier()->RS_getConfig()->health;
    else if (RS_abs(health - RS_getObject()->health) >= 1.0f)
        health = RS_getObject()->health;
}

// The same as RS_playerFindGroundHeight.
static inline int RS_findGround(const Vec3 *place, float *height, GroundHit *hit, int ignores_water)
{
    if (player_manager->flags & PLAYERS_WITHOUT_GROUND)
        return 0;

    Vec3 start = *place;

    start.u.values[1] += 0.4f;
    return RS_groundFindHeight(&start, height, hit, ignores_water);
}

// The height of the ground below a place. If there is none, the lowest height at which players may fly counts as the ground.
float RS_playerGetGroundHeight(const Vec3 *place, GroundHit *hit, bool walks)
{
    Vec3 up = y_vector;
    float height;

    if (!RS_findGround(place, &height, hit, walks)) {
        height = up.u.values[1] > 0.0f ? player_manager->areas.area.minimum.u.values[1] : player_manager->areas.area.maximum.u.values[1];
        if (hit) {
            Vec3 position;

            position.RS_set(place->u.values[0], height, place->u.values[2]);
            hit->RS_setGround(position, y_vector);
            hit->RS_setPlace(position, up, 1.0f);
        }
    }
    return height;
}

// The height of the ground at a place, also if it is only near it (see RS_groundFindHeightNear). In levels without ground it is the lowest height at
// which players may fly.
float RS_playerGetGroundHeightNear(const Vec3 *place, GroundHit *hit, bool walks)
{
    if (player_manager->flags & PLAYERS_WITHOUT_GROUND) {
        Vec3 up = y_vector;
        float height = up.u.values[1] > 0.0f ? player_manager->areas.area.minimum.u.values[1] : player_manager->areas.area.maximum.u.values[1];

        if (hit) {
            Vec3 position;

            position.RS_set(place->u.values[0], height, place->u.values[2]);
            hit->RS_setGround(position, y_vector);
            hit->RS_setPlace(position, up, 1.0f);
        }
        return height;
    }

    Vec3 start = *place;

    start.u.values[1] += 0.4f;
    return RS_groundFindHeightNear(&start, hit, walks);
}

// How high the player is above the ground: his object, or that part of his CLSNhandler that is nearest to it. hit: gets where the ground is.
float PLAYER::RS_getHeightAboveGround(GroundHit *hit)
{
    RS_getClsnHandler()->RS_placeShapesAt(&RS_getTransform()->position, RS_getRotation());

    Vec3 place = RS_getObject()->RS_getSphere()->center;
    float height = place.u.values[1] - RS_playerGetGroundHeight(&place, hit, RS_getConfig()->walks);

    for (unsigned int i = 0; i < RS_getClsnHandler()->shapes.RS_getCount(); i++) {
        place = RS_getClsnHandler()->shapes[i].world_center;

        float ground = RS_playerGetGroundHeight(&place, hit, RS_getConfig()->walks);
        float shape_height = place.u.values[1] - RS_getClsnHandler()->shapes[i].radius - ground;

        height = shape_height > height ? height : shape_height;
    }
    return height;
}

// Looks for the ground below the player and below each of his points, for one frame.
void PLAYER::RS_updateGround(float seconds)
{
    for (unsigned int i = 0; i < points.RS_getCount(); i++) {
        RS_tagPointUpdate(&points[i].point, seconds, 0);
        RS_findGround(seconds, &points[i].point.RS_getTransform(), &points[i].ground);
    }
    RS_findGround(seconds, RS_getTransform(), RS_getGround());
}

// Puts the player to height above the ground, as far as nothing is in his way. only_if_below: not if he is above it already. Returns how far that is.
float PLAYER::RS_putOnGround(int only_if_below, float height)
{
    RS_updateGround(frame_seconds);
    if (!RS_getGround()->is_found)
        return 0.0f;

    float ground_height = RS_getGround()->height;
    Vec3 place = RS_getTransform()->position;

    if (!(place.u.values[1] < ground_height - 0.000001f) && only_if_below)
        return 0.0f;
    place.u.values[1] = ground_height + height;

    float way = place.u.values[1] - RS_getTransform()->position.u.values[1];
    Vec3 direction = y_vector;

    if (way < 0.0f)
        direction.RS_setNegative(direction);

    Matrix34 matrix;

    Mtx43ToMtxScaled(RS_getTransform(), matrix);
    RS_getClsnHandler()->RS_moveInDirection(matrix, &direction, RS_abs(way), &place, is_on_foot == 1);
    RS_setPosition(place);
    return way;
}

// Says which way is up for the player. is_at_once: this was so in the last frame, too.
void PLAYER::RS_setUpTransform(const Transform *transform, int is_at_once)
{
    *RS_getUpTransform() = *transform;
    if (is_at_once)
        *RS_getCurrentUpTransform() = *RS_getUpTransform();
}

// Says which way is up for the player. The other two axes are any that fit.
void PLAYER::RS_setUpDirection(const Vec3 *up)
{
    Vec3 forward;
    Vec3 side;
    Transform transform;

    if (RS_abs(up->u.values[2]) < RS_abs(up->u.values[0]) || RS_abs(up->u.values[2]) < RS_abs(up->u.values[1]))
        forward.RS_set(0.0f, 0.0f, 1.0f);
    else
        forward.RS_set(0.0f, 1.0f, 0.0f);
    RS_vec3Cross(&side, up, &forward);
    RS_vec3Cross(&forward, &side, up);
    RS_transformReset(&transform);
    transform.rotation[1] = *up;
    transform.rotation[2] = forward;
    RS_transformStraighten(&transform);
    RS_setUpTransform(&transform, 0);
}

// Sets the position of a matrix.
static inline void RS_moveTo(float (*row)[4], const Vec3 &position)
{
    (*row++)[3] = position.u.values[0];
    (*row++)[3] = position.u.values[1];
    (*row)[3] = position.u.values[2];
}

// Puts up_transform where the player is and works out how he is turned as seen from it.
void PLAYER::RS_updateUpTransform()
{
    Matrix34 matrix;
    Quaternion rotation;

    up_transform.position = RS_getTransform()->position;
    Mtx43ToMtxScaled(RS_getUpTransform(), matrix);

    RS_moveTo(matrix, RS_getTransform()->position);
    RS_mtxInverse(matrix, matrix);
    RS_quatFromMtx(&rotation, matrix);
    *RS_getRelativeTransform() = *RS_getTransform();
    RS_transformRotate(RS_getRelativeTransform(), &rotation);
}

// Switches a force that acts on the player on, in the first free place. Returns 0 if there is none.
int PLAYER::RS_addForce(const PLAYERforce *force)
{
    if (RS_getForceCount() < PLAYER_FORCE_COUNT) {
        for (unsigned int i = 0; i < PLAYER_FORCE_COUNT; i++) {
            if (!(forces[i].flags & FORCE_IS_ON)) {
                forces[i] = *force;
                forces[i].flags |= FORCE_IS_ON;
                force_count++;
                return 1;
            }
        }
    }
    return 0;
}

// What the forces that act on the player do to him in this frame: they are added to way, and turn rotation. Those whose time is over end.
// Returns whether any of them does something; none does while the craft of the player is changed.
int PLAYER::RS_applyForces(float seconds, Vec3 *way, Quaternion *rotation)
{
    if (!RS_getForceCount() || RS_playerStateGet(&player_state) == PLAYER_CHANGES_CRAFT || RS_playerStateGet(&player_state) == PLAYER_TAKES_OFF)
        return 0;

    int is_any = 0;

    for (unsigned int i = 0; i < PLAYER_FORCE_COUNT; i++) {
        if (forces[i].flags & FORCE_IS_ON) {
            Vec3 force_way;

            force_way.RS_clear();
            if (forces[i].RS_update(seconds, this, RS_getConfig()->unk_70, &force_way, rotation))
                is_any = 1;
            way->RS_add(force_way);
            if (forces[i].RS_isOver())
                RS_removeForce(i);
        }
    }
    return is_any;
}

// Each of the three angles by which the player turns becomes 0 if it is very small.
void PLAYER::RS_limitTurn(float)
{
    if (RS_abs(RS_getTurn()->u.values[0]) < 0.01f)
        RS_getTurn()->u.values[0] = 0.0f;
    if (RS_abs(RS_getTurn()->u.values[1]) < 0.01f)
        RS_getTurn()->u.values[1] = 0.0f;
    if (RS_abs(RS_getTurn()->u.values[2]) < 0.01f)
        RS_getTurn()->u.values[2] = 0.0f;
}

// Moves the player with his velocity for so many seconds, as far as nothing is in his way; what is left of the velocity is his new one.
// Returns whether something is. One on foot who gets into water splashes: his way is searched for its surface.
int PLAYER::RS_moveWithCollision(float seconds)
{
    int is_blocked = 0;
    Vec3 last_position = RS_getTransform()->position;

    if (RS_getClsnHandler()) {
        Vec3 new_position;
        Vec3 new_velocity;

        is_blocked = RS_getClsnHandler()->RS_moveFromPlace(&RS_getTransform()->position, RS_getRotation(), RS_getVelocity(), seconds, &new_position,
                                                           &new_velocity);
        *RS_getVelocity() = new_velocity;
        RS_setPosition(new_position);
    }
    if (is_on_foot == 1) {
        Vec3 way;

        way.RS_setDifference(RS_getTransform()->position, last_position);
        if (!RS_isNear(way, zero_vector)) {
            GroundHit hit;
            Vec3 direction = way;
            float distance = RS_vec3Normalize(&direction);

            if (!RS_isNearZero(distance)) {
                if (RS_collideRay(&last_position, &direction, distance, 0x10, &hit, 0, 0, 0, 0)) {
                    Message message;

                    message.RS_setHit(-1, 0, -1, 0, 0, 0, &hit);
                    RS_eventPlayFromHitAtObject(RS_getObject(), &message, "VFX_playerFellInWater");
                    RS_eventPlayAtPlace(RS_getTransform(), "water_splash_objects_small");
                }
            }
        }
    }
    return is_blocked;
}

// Turns the player as far as nothing is in his way. Returns whether there is something.
int PLAYER::RS_turnWithCollision()
{
    int is_blocked = 0;

    if (RS_getClsnHandler()) {
        Quaternion rotation = *RS_getNextRotation();

        is_blocked = RS_getClsnHandler()->RS_turn(&RS_getTransform()->position, RS_getRotation(), RS_getNextRotation(), &rotation);
        if (is_blocked)
            *RS_getNextRotation() = rotation;
    }
    return is_blocked;
}

// Whether the player holds the special button (17), which moves the wings or starts a speed-up.
int PLAYER::RS_isSpecialButtonPressed()
{
    return RS_getInputConst()->RS_getButton(BUTTON_SPECIAL) != 0.0f;
}

// The player sits on the object of another one from now on, or on nothing (0). As long as he does, his own object can't be destroyed.
void PLAYER::RS_attachToCarrier(PLAYER *other)
{
    if (other) {
        RS_takeType(GRP_DESTRUCTIBLE);
        PLAYERWeaponManager::RS_ignoreObject(other->RS_getObject()->handle);
        other->RS_setPassenger(this);
    } else {
        RS_giveType(GRP_DESTRUCTIBLE);
        if (RS_getCarrier())
            RS_getCarrier()->RS_setPassenger(0);
        PLAYERWeaponManager::RS_ignoreObject(-1);
    }
    RS_setCarrier(other);
}

// Keeps where the player is as seen from his camera, for its shots.
void PLAYER::RS_updateCameraOffset()
{
    if (!RS_getCameraManager())
        return;

    CAMERA *camera = current_camera_manager->viewports[RS_getCameraManager()->viewport_index]->active_camera;

    if (!camera)
        return;

    Vec3 offset;
    Vec3 change;
    const Vec3 &way = last_way;
    Vec3 camera_position = camera->transform.position;
    Vec3 unused;

    offset.RS_setDifference(RS_getTransform()->position, camera_position);

    // How the offset has changed. UNUSED: the result is replaced at once.
    const Vec3 *camera_way;

    if (!RS_getCameraManagerConst())
        camera_way = &zero_vector;
    else
        camera_way = &current_camera_manager->viewports[RS_getCameraManagerConst()->viewport_index]->movement;

    change.RS_setDifference(way, *camera_way);
    Vec3 &sum = camera_offset;

    sum.RS_add(change);
    sum = offset;
}

// Whether the view that is drawn now may show the player's object: not while he is destroyed unless he is on foot, nor from his own camera when that
// is inside.
int PLAYER::RS_isVisible()
{
    if ((RS_playerStateGet(&player_state) == PLAYER_IS_DESTROYED && !is_on_foot) || (player_flags & PLAYER_FLAG_IS_HIDDEN)
        || (RS_playerStateGet(&player_state) == PLAYER_IN_SHOT && shot_state != 1 && shot_state != 2))
        return 0;

    int view = current_view_number;

    if (RS_getCameraManagerConst()->RS_isInCockpitView() && view == player)
        return 0;
    return 1;
}

// Puts ion sparks on his whole object. He can have three of them: PLAYER_SPARKS_ION, when an ion weapon has switched his ship off for a while, and
// two more that script commands start. ALL_SPARKS starts all of them. Those that are there already stay as they are. The first two are of the kind 2,
// like those of a player's shield (WPNPlayerShield), and so are all of them with ALL_SPARKS. PLAYER_SPARKS_ION alone is of the kind 0, like those of
// everything else that an ion weapon hits.
void PLAYER::RS_startIonSparks(int index)
{
    if (index == ALL_SPARKS) {
        for (unsigned int i = 0; i < PLAYER_SPARKS_COUNT; i++) {
            if (spark_handles[i] == -1 || !RS_handleResolve(spark_handles[i]))
                spark_handles[i] = RS_ionSparksAdd(RS_getObject()->handle, 2, 0);
        }
    } else if (spark_handles[index] == -1 || !RS_handleResolve(spark_handles[index])) {
        int kind = 2;

        if (index == PLAYER_SPARKS_ION)
            kind = 0;

        spark_handles[index] = RS_ionSparksAdd(RS_getObject()->handle, kind, 0);
    }
}

// He goes into the view from the cockpit, or comes out again. If the active camera is the one for his bombs when he goes inside, it gives way to the
// others, and the targeting computer starts in its place if he may use it. That view ends when he comes out.
void PLAYER::RS_setInsideView(int is_inside)
{
    if (is_inside) {
        if (RS_getCameraManager()->RS_isBombActive()) {
            RS_getCameraManager()->RS_endBombCamera();
            if (RS_canUseCockpit())
                RS_startTargetingComputer(2);
        }
    } else if (targeting_kind == 2) {
        RS_endBombView();
    }
    RS_setWeaponsInside(is_inside);
}

R3Object *PLAYER::RS_getObjectConst()
{
    return object;
}

R3Object *PLAYER::RS_getObject()
{
    return object;
}

PLAYER *PLAYER::RS_getCarrierConst()
{
    return carrier;
}

PLAYER *PLAYER::RS_getCarrier()
{
    return carrier;
}

void PLAYER::RS_setCarrier(PLAYER *value)
{
    carrier = value;
}

PLAYER *PLAYER::RS_getPassengerConst()
{
    return passenger;
}

PLAYER *PLAYER::RS_getPassenger()
{
    return passenger;
}

void PLAYER::RS_setPassenger(PLAYER *value)
{
    passenger = value;
}

TAGpoint *PLAYER::RS_getPassengerPointConst()
{
    return &passenger_point;
}

TAGpoint &PLAYER::RS_getPassengerPoint()
{
    return passenger_point;
}

L3Dobject *PLAYER::RS_getL3dObjectConst()
{
    return l3d_obj;
}

L3Dobject *PLAYER::RS_getL3dObject()
{
    return l3d_obj;
}

// Sets the level data that the player's object was made from. He is in none of its areas yet.
void PLAYER::RS_setL3dObject(L3Dobject *new_l3d_obj)
{
    l3d_obj = new_l3d_obj;
    RS_memClear(inside, sizeof(inside));
}

L3Dobject *PLAYER::RS_getOtherL3dObjectConst()
{
    return other_l3d_obj;
}

L3Dobject *PLAYER::RS_getOtherL3dObject()
{
    return other_l3d_obj;
}

// Sets the level data that stands in for that of the player's object. He is in none of its areas yet.
void PLAYER::RS_setOtherL3dObject(L3Dobject *l3d_obj)
{
    other_l3d_obj = l3d_obj;
    RS_memClear(other_inside, sizeof(other_inside));
}

Input *PLAYER::RS_getInputConst()
{
    return input;
}

Input *PLAYER::RS_getInput()
{
    return input;
}

PLAYERconfigEntry *PLAYER::RS_getConfigConst()
{
    return config;
}

PLAYERconfigEntry *PLAYER::RS_getConfig()
{
    return config;
}

PLAYERconfigEntryCraft *PLAYER::RS_getCraftConfigConst()
{
    return craft_config;
}

PLAYERconfigEntryCraft *PLAYER::RS_getCraftConfig()
{
    return craft_config;
}

PLAYERconfigEntryActor *PLAYER::RS_getActorConfigConst()
{
    return actor_config;
}

PLAYERconfigEntryActor *PLAYER::RS_getActorConfig()
{
    return actor_config;
}

PLAYERforce *PLAYER::RS_getForcesConst()
{
    return forces;
}

PLAYERforce *PLAYER::RS_getForces()
{
    return forces;
}

void PLAYER::RS_setForces(PLAYERforce *item)
{
    forces = item;
}

unsigned int PLAYER::RS_getForceCount()
{
    return force_count;
}

PLAYERcameraManager *PLAYER::RS_getCameraManagerConst()
{
    return camera_manager;
}

PLAYERcameraManager *PLAYER::RS_getCameraManager()
{
    return camera_manager;
}

PLAYERclsnHandler *PLAYER::RS_getClsnHandlerConst()
{
    return clsn_handler;
}

PLAYERclsnHandler *PLAYER::RS_getClsnHandler()
{
    return clsn_handler;
}

void PLAYER::RS_setClsnHandler(PLAYERclsnHandler *item)
{
    clsn_handler = item;
}

AstHandler *PLAYER::RS_playerGetAnimationConst()
{
    return animation;
}

AstHandler *PLAYER::RS_playerGetAnimation()
{
    return animation;
}

// What a player on foot does. One in a craft does nothing of the kind.
ActorState PLAYER::RS_getActorState()
{
    return ACTOR_STANDS;
}

// Changes what a player does, and may start the animation for it: nothing here. Those who walk have their own.
void PLAYER::RS_changeActorState(ActorState, const Transform *, int)
{
}

void PLAYER::RS_setActorState(ActorState )
{
}

Transform *PLAYER::RS_getTransform()
{
    return &RS_getObjectConst()->transform;
}

// Where he was in the last frame.
Transform *PLAYER::RS_getLastTransform()
{
    return &last_transform;
}

Transform *PLAYER::RS_getLastTransformConst()
{
    return &last_transform;
}

Transform *PLAYER::RS_getRelativeTransform()
{
    return &relative_transform;
}

Transform *PLAYER::RS_getRelativeTransformConst()
{
    return &relative_transform;
}

Transform *PLAYER::RS_getUpTransform()
{
    return &up_transform;
}

Transform *PLAYER::RS_getUpTransformConst()
{
    return &up_transform;
}

Transform *PLAYER::RS_getCurrentUpTransform()
{
    return &up_transform;
}

Transform *PLAYER::RS_getCurrentUpTransformConst()
{
    return &up_transform;
}

L3Dobject *PLAYER::RS_getAlignTarget()
{
    return align_target;
}

L3Dobject *PLAYER::RS_getAlignTargetConst()
{
    return align_target;
}

float PLAYER::RS_getAlignRadius()
{
    return align_radius;
}

Quaternion *PLAYER::RS_getRotation()
{
    return &current_rotation;
}

Quaternion *PLAYER::RS_getRotationConst()
{
    return &current_rotation;
}

Quaternion *PLAYER::RS_getNextRotation()
{
    return &next_rotation;
}

Quaternion *PLAYER::RS_getNextRotationConst()
{
    return &next_rotation;
}

Vec3 *PLAYER::RS_getAngles()
{
    return &rotation_angles;
}

Vec3 *PLAYER::RS_getAnglesConst()
{
    return &rotation_angles;
}

Vec3 *PLAYER::RS_getVelocity()
{
    return &velocity;
}

Vec3 *PLAYER::RS_getVelocityConst()
{
    return &velocity;
}

Vec3 *PLAYER::RS_getOwnVelocity()
{
    return &own_velocity;
}

Vec3 *PLAYER::RS_getOwnVelocityConst()
{
    return &own_velocity;
}

Vec3 *PLAYER::RS_getLastOwnVelocity()
{
    return &last_own_velocity;
}

Vec3 *PLAYER::RS_getLastOwnVelocityConst()
{
    return &last_own_velocity;
}

Vec3 *PLAYER::RS_getTurn()
{
    return &turn;
}

Vec3 *PLAYER::RS_getTurnConst()
{
    return &turn;
}

Vec3 *PLAYER::RS_getWantedTurn()
{
    return &wanted_turn;
}

const Vec3 *PLAYER::RS_getWantedTurnConst()
{
    return &wanted_turn;
}

Vec3 *PLAYER::RS_getMoveDirectionConst()
{
    return &move_direction;
}

Vec3 *PLAYER::RS_getMoveDirection()
{
    return &move_direction;
}

PlayerGround *PLAYER::RS_getGround()
{
    return &ground;
}

PlayerGround *PLAYER::RS_getGroundConst()
{
    return &ground;
}

float PLAYER::RS_getCameraDistance()
{
    return RS_getConfigConst()->cam_dist;
}

extern "C" {

float fn_7F4315A4(PLAYERcraft *object)
{
    return object->RS_getSpeedFactor();
}

}

float PLAYER::RS_getSpeedFactor()
{
    return speed_factor;
}

void PLAYER::RS_setSpeedFactor(float value)
{
    speed_factor = value;
}

float PLAYER::RS_getWantedSpeed()
{
    return wanted_speed;
}

void PLAYER::RS_setWantedSpeed(float value)
{
    wanted_speed = value;
}

float PLAYER::RS_getAgility()
{
    return agility;
}

void PLAYER::RS_setAgility(float value)
{
    agility = value;
}

float PLAYER::RS_getRollAgility()
{
    return roll_agility;
}

void PLAYER::RS_setRollAgility(float value)
{
    roll_agility = value;
}

// His lowest speed: that of his settings times speed_factor.
float PLAYER::RS_getMinSpeed()
{
    float speed = RS_getConfigConst()->min_speed;

    return speed * RS_getSpeedFactor();
}

// His highest speed: that of his settings times speed_factor.
float PLAYER::RS_getMaxSpeed()
{
    float speed = RS_getConfigConst()->max_speed;

    return speed * RS_getSpeedFactor();
}

// The speed that he comes back to when nobody changes it: that of his settings times speed_factor.
float PLAYER::RS_getIdleSpeed()
{
    float speed = RS_getConfigConst()->idle_speed;

    return speed * RS_getSpeedFactor();
}

// Where his speed is between the lowest and the highest one, from 0 to 1.
float PLAYER::RS_getSpeedPart()
{
    return RS_clamp((RS_getTransform()->speed - RS_getMinSpeed()) / (RS_getMaxSpeed() - RS_getMinSpeed()), 0.0f, 1.0f);
}

float PLAYER::RS_getYawScale()
{
    return RS_getConfigConst()->yaw_scale;
}

float PLAYER::RS_getPitchScale()
{
    return RS_getConfigConst()->pitch_scale;
}

float PLAYER::RS_getHealth()
{
    return health;
}

// The share of his health that is left: 1 for all of it.
float PLAYER::RS_getHealthPart()
{
    return RS_getHealth() / RS_getConfigConst()->health;
}

float PLAYER::RS_getPlayTime()
{
    return play_time;
}

void PLAYER::RS_setPlayTime(float value)
{
    play_time = value;
}

float PLAYER::RS_getInvulnerableTime()
{
    return invulnerable_time;
}

void PLAYER::RS_setInvulnerableTime(float value)
{
    invulnerable_time = value;
}

float PLAYER::RS_getDeathTimeLeft()
{
    return death_time_left;
}

void PLAYER::RS_setDeathTimeLeft(float value)
{
    death_time_left = value;
}

float PLAYER::RS_getDeathTime()
{
    return death_time;
}

void PLAYER::RS_setDeathTime(float value)
{
    death_time = value;
}

// How long a player waits after he was destroyed, in seconds.
float PLAYER::RS_getDefaultDeathTime()
{
    return 3.0f;
}

// What RS_getDeathKind answers if nothing else decides it.
int PLAYER::RS_getDefaultDeathKind()
{
    return 1;
}

int PLAYER::RS_getDamageState()
{
    return damage_state;
}

void PLAYER::RS_setDamageState(int value)
{
    damage_state = value;
}

int PLAYER::RS_canUseCockpit()
{
    return 1;
}

float PLAYER::RS_getCollisionDamageScale(const GroundHit *)
{
    return 1.0f;
}

float PLAYER::RS_getCollisionDamage(const Vec3 &, const GroundHit *)
{
    return 0.0f;
}

int PLAYER::RS_canSpinWhenFalling()
{
    return 1;
}

int PLAYER::RS_canBounceWhenFalling()
{
    return 1;
}

void PLAYER::RS_updateWantedSpeed(float)
{
}

// Gives the direction in which he wants to go: the one that he looks in.
void PLAYER::RS_getWantedDirection(Vec3 *direction)
{
    *direction = RS_getTransform()->rotation[2];
}

void PLAYER::RS_setWeaponsInside(int)
{
}

TAGpoint &PLAYER::RS_playerGetAimPoint()
{
    TAGpoint *none = 0;
    return *none;
}

TAGpoint *PLAYER::RS_getAimPointConst()
{
    return 0;
}

void PLAYER::RS_setAimPoint(const TAGpoint *)
{
}

int PLAYER::RS_isAimPointUsed()
{
    return 0;
}

void PLAYER::RS_setAimPointUsed(int)
{
}

TAGpoint &PLAYER::RS_getLookPoint()
{
    TAGpoint *none = 0;
    return *none;
}

TAGpoint *PLAYER::RS_getLookPointConst()
{
    return 0;
}

void PLAYER::RS_setLookPoint(const TAGpoint *)
{
}

int PLAYER::RS_isLookPointUsed()
{
    return 0;
}

void PLAYER::RS_setLookPointUsed(int)
{
}

// Only for guns: another player is in the craft that the gun is on. Does nothing in this class.
void PLAYER::RS_joinPlayer(int)
{
}

void PLAYER::RS_updateSpecialControls(float)
{
}

void PLAYER::RS_updateSpeedFactors(float)
{
}

// Whether he gets another craft now: he is in one of the three states for that.
int PLAYER::RS_isSwitchingCraft()
{
    if (RS_playerStateGet(&player_state) == PLAYER_CHANGES_CRAFT || RS_playerStateGet(&player_state) == PLAYER_WAITS
        || RS_playerStateGet(&player_state) == PLAYER_TAKES_OFF)
        return 1;
    return 0;
}

PLAYER::~PLAYER()
{
}

// He is removed: frees his models if nobody else uses them.
void PLAYER::RS_freeModel()
{
    RS_playerModelsFree(this->player);
}

// Gives him the controls that belong to the number of the player.
void PLAYER::RS_initControls()
{
    input = RS_playerInputGet(player);
    RS_getInput()->controller = player;
}

// Gives his controls back: they work as at first.
void PLAYER::RS_freeControls()
{
    if (RS_getInput())
        RS_getInput()->RS_init();
}

// Makes what finds out where he ends up when he hits something. The players on foot and in walkers and on speeders have kinds of their own.
PLAYERclsnHandler *PLAYER::RS_createClsnHandler()
{
    return new PLAYERclsnHandler(0);
}

// Makes the CLSNhandler of a player: he does not collide with objects of the type GRP_WINGMEN.
void PLAYER::RS_initClsnHandler()
{
    RS_initHealthSteps();

    PLAYERclsnHandler *handler = RS_createClsnHandler();

    handler->RS_initForPlayer(this);
    handler->RS_hideObjectsOf(GRP_WINGMEN);
    if (RS_getConfig()->walks)
        handler->flags = RAY_OBJECTS | RAY_TREES;
    clsn_handler = handler;
}

void PLAYER::RS_freeClsnHandler()
{
    if (RS_getClsnHandler())
        delete clsn_handler;
    clsn_handler = 0;
}

void PLAYER::RS_createCameraManager()
{
}

void PLAYER::RS_freeCameraManager()
{
    if (RS_getCameraManager()) {
        delete camera_manager;
        camera_manager = 0;
    }
}

void PLAYER::RS_createRumble()
{
    rumble = new PLAYERrumble(this);
    rumble->player = player;
}

void PLAYER::RS_freeRumble()
{
    if (rumble) {
        delete rumble;
        rumble = 0;
    }
}

// Works out how much health he has at each step: none, 5, 15, 30, 50 and 75 percent of the most that he can have, and 1.5 times as much.
void PLAYER::RS_initHealthSteps()
{
    float full = RS_getConfig()->health;

    health_steps[0] = 0.0f;
    health_steps[1] = full * 0.05f;
    health_steps[2] = full * 0.15f;
    health_steps[3] = full * 0.3f;
    health_steps[4] = full * 0.5f;
    health_steps[5] = full * 0.75f;
    health_steps[6] = full * 1.5;
}

// He has no forces at first. Every kind of player that can have some makes its own after this.
void PLAYER::RS_createForces()
{
    forces = 0;
    force_count = 0;
}

// Deletes the forces that act on him. BUG: the pointer to them stays, so RS_getForces still gives it afterwards.
void PLAYER::RS_freeForces()
{
    delete[] forces;
    force_count = 0;
}

void PLAYER::RS_createParts()
{
}

// Takes all ion sparks away from his object.
void PLAYER::RS_freeParts()
{
    RS_removeIonSparks(ALL_SPARKS);
}

// Finds the part of his object that has its animations. An object without them gives 0.
void PLAYER::RS_initAnimation()
{
    animation = dynamic_cast<AstHandler *>(RS_getObject());
}

void PLAYER::RS_freeAnimation()
{
}

void PLAYER::RS_initPoints()
{
    points.RS_clear();
}

void PLAYER::RS_freePoints()
{
    points.RS_clear();
}

// Makes him the player with this number: he gets the controls of that one.
void PLAYER::RS_setPlayerNumber(int new_player)
{
    player = new_player;
    RS_initControls();
    RS_playerSetTargetLocking(this, targeting_button_toggles);
    if (rumble)
        rumble->player = new_player;
}

// Gives him the settings that say how he handles, also as those of a craft or of a player on foot if they are.
void PLAYER::RS_setConfig(PLAYERconfigEntry *new_config)
{
    config = new_config;
    craft_config = dynamic_cast<PLAYERconfigEntryCraft *>(new_config);
    actor_config = dynamic_cast<PLAYERconfigEntryActor *>(new_config);
}

// A new frame begins, and nothing is new in it yet.
void PLAYER::RS_startFrame()
{
    player_flags &= ~PLAYER_FLAG_NEW_MASK;
}

// Turns his object as a matrix says.
void PLAYER::RS_setRotationFromMatrix(Matrix34 matrix)
{
    Quaternion rotation;

    RS_quatFromMtx(&rotation, matrix);
    RS_setRotation(rotation);
}

// Turns his object as a transform says.
void PLAYER::RS_setRotationFromTransform(const Transform *transform)
{
    Matrix34 matrix;

    Mtx43ToMtxScaled(transform, matrix);
    RS_setRotationFromMatrix(matrix);
}

// Moves his object to the place of a transform.
void PLAYER::RS_setPositionFromTransform(const Transform &transform)
{
    RS_setPosition(transform.position);
}

// Moves his object to the place of a matrix.
void PLAYER::RS_setPositionFromMatrix(Matrix34 matrix)
{
    Vec3 place;

    RS_mtxGetPosition(&place, matrix);
    RS_setPosition(place);
}

// Sets his velocity: which way and how fast. BUG: without one it goes on after the first call and sets it a second time, as 0 as well.
void PLAYER::RS_setVelocity(const Vec3 &velocity)
{
    if (RS_isNear(velocity, zero_vector))
        RS_setVelocityAndSpeed(zero_vector, 0.0f);
    RS_setVelocityAndSpeed(velocity, RS_vec3Length(&velocity));
}

// Sets the velocity of his object. It moves at once, unless it is being updated right now.
void PLAYER::RS_setVelocityAndSpeed(const Vec3 &velocity, float speed)
{
    Transform &transform = RS_getObject()->RS_changeTransform();

    transform.velocity = velocity;
    transform.speed = speed;
    if (!(RS_getObject()->flags & OBJECT_UPDATING))
        RS_getObject()->RS_applyTransform();
}

// He does not turn any more, and does not want to.
void PLAYER::RS_stopTurning()
{
    RS_getTurn()->RS_set(0.0f, 0.0f, 0.0f);
    RS_getWantedTurn()->RS_set(0.0f, 0.0f, 0.0f);
}

// Whether the player looks out of his cockpit; the manager of his cameras knows it. Without one he does not.
int PLAYER::RS_isInCockpitView()
{
    int answer;

    if (RS_getCameraManagerConst())
        answer = RS_getCameraManagerConst()->RS_isInCockpitView();
    else
        answer = 0;
    return answer;
}

// Whether explosions of his own side don't hurt him.
int PLAYER::RS_ignoresOwnSideBlasts()
{
    if (player_manager->flags & PLAYERS_NO_OWN_BLASTS)
        return 1;
    return 0;
}

void PLAYER::RS_resetActorState(int)
{
}

// Gives his targeting computer its first values: it is off.
void PLAYER::RS_resetTargetingComputer(int)
{
    is_view_on = 0;
    was_inside_view = 0;
    targeting_kind = 0;
}

// The most health that a player's ship can have: 10 % more with the upgrade for the shields, and in a multiplayer level what its settings say.
float PLAYER::RS_playerGetMaxHealth()
{
    float factor = 1.0f;

    if (!RS_saveGetVersusRules(&current_saved_game, -1) && current_saved_game.RS_getUpgrade(UPGRADE_SHIELDS))
        factor = 1.1f;
    factor *= player_health_shares[this->player];
    return RS_getConfigConst()->health * factor;
}

// To the nearest whole number.
static inline float RS_round(float value)
{
    if (value >= 0.0f)
        return (int)(value + 0.5);
    return -(int)(0.5 - value);
}

// Sets his health, and that of his object to the nearest whole number.
void PLAYER::RS_setHealth(float new_health)
{
    health = new_health;
    RS_objectSetHealth(RS_getObject(), (int)RS_round(new_health), 0);
}

// The height of the ground below a place. It starts a little higher, so that it finds the ground that the place is on. In levels without ground there is none.
int RS_playerFindGroundHeight(const Vec3 *place, float *height, GroundHit *hit, int ignores_water)
{
    if (player_manager->flags & PLAYERS_WITHOUT_GROUND)
        return 0;

    Vec3 start = *place;

    start.u.values[1] += 0.4f;
    return RS_groundFindHeight(&start, height, hit, ignores_water);
}

// The height of the ground below the middle of his object. hit: gets where that is; may be 0.
float PLAYER::RS_getGroundHeight(int, GroundHit *hit)
{
    Vec3 center = RS_getObject()->RS_getSphere()->center;

    return RS_playerGetGroundHeight(&center, hit, RS_getConfig()->walks);
}

void PLAYER::RS_pushOutOfGround(float)
{
}

// Gives the velocity of the object that he stands on. It is 0 if he stands on none, or if that has gone.
void PLAYER::RS_getGroundVelocity(Vec3 *velocity)
{
    velocity->RS_clear();
    if (RS_getGroundConst()->is_found) {
        const Transform *transform = RS_objectGetTransform(RS_getGroundConst()->object_handle);
        if (transform)
            *velocity = transform->velocity;
    }
}

void PLAYER::RS_findGround(float, const Transform *, PlayerGround *)
{
}

// Whether the players may only fly between the floor and the ceiling of the level.
int PLAYER::RS_hasHeightLimits()
{
    return player_manager->areas.are_set;
}

float PLAYER::RS_getCeilingHeight()
{
    return player_manager->areas.area.maximum.u.values[1];
}

// How far from the ceiling something begins to push the players back.
float PLAYER::RS_getCeilingMargin()
{
    return player_manager->areas.ceiling_margin;
}

float PLAYER::RS_getFloorHeight()
{
    return player_manager->areas.area.minimum.u.values[1];
}

// How far from the floor something begins to push the players back.
float PLAYER::RS_getFloorMargin()
{
    return player_manager->areas.floor_margin;
}

// Puts up_transform at the place where he starts. BUG: its axes are the usual ones, however that place is turned: the matrix that is made from it is
// never used.
void PLAYER::RS_resetUpTransform()
{
    Matrix34 matrix; // UNUSED: never read
    Transform transform;

    RS_mtxFromRotX(matrix, align_target->rotation[0]);
    RS_mtxRotY(matrix, align_target->rotation[1]);
    RS_mtxRotZ(matrix, align_target->rotation[2]);
    RS_mtxTranslate(matrix, &align_target->position);
    RS_transformReset(&transform);
    transform.position = align_target->position;
    RS_setUpTransform(&transform, 1);
}

// Sets the place where he starts, and puts up_transform there, or at the origin without one. Its axes are the usual ones either way, see PLAYER::RS_resetUpTransform.
void PLAYER::RS_setAlignTarget(L3Dobject *l3d_obj, float radius)
{
    align_radius = radius;
    align_target = l3d_obj;
    if (l3d_obj) {
        RS_resetUpTransform();
    } else {
        Transform transform;

        RS_transformReset(&transform);
        RS_setUpTransform(&transform, 1);
    }
}

void PLAYER::RS_applyGameSettings()
{
}

// How much health a player has at least at a step.
float RS_playerGetHealthStep(PLAYER *player, int step)
{
    return player->health_steps[step];
}

// The highest step of a player's health that this much reaches, 0 for none.
int RS_playerFindHealthStep(PLAYER *player, float health)
{
    for (int i = PLAYER_HEALTH_STEP_COUNT - 1; i > 0; i--) {
        if (player->health_steps[i] <= health)
            return i;
    }
    return 0;
}

// Switches one of the forces that act on him off.
void PLAYER::RS_removeForce(int index)
{
    if (forces[index].flags & FORCE_IS_ON)
        force_count--;
    forces[index].RS_reset();
}

// Switches all forces that act on him off.
void PLAYER::RS_removeAllForces()
{
    for (unsigned int i = 0; i < PLAYER_FORCE_COUNT; i++)
        RS_removeForce(i);
    force_count = 0;
}

// How many forces of one kind act on him. BUG: it only looks at as many of the five as there are switched on, not at all of them.
int PLAYER::RS_countForces(int kind)
{
    if (!RS_getForceCount())
        return 0;

    int count = 0;

    for (unsigned int i = 0; i < RS_getForceCount(); i++) {
        if (forces[i].flags & FORCE_IS_ON && forces[i].kind == kind)
            count++;
    }
    return count;
}

extern "C" {

void fn_7F432C7C(PLAYER *)
{
}

}

// How soon he hits something if he goes on like that, from 0 for now to 1: his CLSNhandler finds it out.
float PLAYER::RS_getTimeToHit(const Vec3 *acceleration, float drag, float seconds, GroundHit *hit, float step)
{
    return RS_getClsnHandler()->RS_getTimeToHit(RS_getTransform(), acceleration, drag, seconds, hit, step);
}

int PLAYER::RS_addTurnForce(PLAYERforce *, const Vec3 *, float)
{
    return 0;
}

void PLAYER::RS_turnToFlight(float, const Quaternion *)
{
}

// He has run into something: tells it, and gets the damage.
int PLAYER::RS_handleCollision(const Vec3 &, const GroundHit *, int)
{
    return 1;
}

float PLAYER::RS_getRammingDamage(const Vec3 &, const GroundHit *)
{
    return 0.0f;
}

void PLAYER::RS_updateRotation(float)
{
}

void PLAYER::RS_move(float, const Vec3 *)
{
}

void PLAYER::RS_updateMovement(float)
{
}

// Moves him by his velocity for one frame. is_moved: 0: it only works out how far that is.
void PLAYER::RS_moveByVelocity(int is_moved, float seconds)
{
    Vec3 way;

    way.RS_setScaled(RS_getTransform()->velocity, seconds);
    last_way = way;
    if (is_moved) {
        Vec3 place;

        place.RS_setSum(RS_getTransform()->position, way);
        RS_setPosition(place);
    }
}

void PLAYER::RS_updateActorState(const Transform *)
{
}

int PLAYER::RS_keepInBounds(float)
{
    return 0;
}

void PLAYER::RS_updateControls(float)
{
}

void PLAYER::RS_updatePlayer(float)
{
}

// Picks an object near the line of his shots that he is helped to aim at: one of the type GRP_AIMING_AID_TEAM_1. Returns its handle, or -1.
int PLAYER::RS_findAimTarget(int unk_r4, const Vec3 *place, const Vec3 *direction, float min_range, float range, float angle, int is_flat)
{
    const int types[2] = {GRP_AIMING_AID_TEAM_1, OBJECT_TYPE_COUNT};

    return RS_objectFindNearestInCone(RS_getObject()->handle, unk_r4, place, direction, min_range, range, angle, types, is_flat);
}

// Whether he neither falls nor is destroyed.
int PLAYER::RS_isAlive()
{
    return RS_playerStateGet(&player_state) != PLAYER_FALLS && RS_playerStateGet(&player_state) != PLAYER_IS_DESTROYED;
}

// He leaves the game to get another craft: his HUD goes away at once, his weapons do not fire, and his controller stops shaking.
void PLAYER::RS_prepareCraftSwitch()
{
    RS_hudHide(&game_hud, 1, player);
    RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_11, 0);
    RS_resetValues(PLAYER_RESET_RUMBLE, 0);
}

// He is back in the game, and stands still.
void PLAYER::RS_startFromCraftSwitch(int, const Transform *)
{
    RS_finishCraftSwitch();
    RS_setVelocityAndSpeed(zero_vector, 0.0f);
}

// He waits for another craft, if he is not doing something else.
void PLAYER::RS_startCraftSwitch(int, const Transform *)
{
    if (RS_playerStateGet(&player_state) == PLAYER_PLAYS)
        RS_waitForCraftSwitch();
}

void PLAYER::RS_setCraftSwitchPlace(const Transform *)
{
}

void PLAYER::RS_updateCraftSwitch(float)
{
}

// He stands still and waits until he gets another craft.
void PLAYER::RS_waitForCraftSwitch()
{
    RS_playerStateSet(&player_state, PLAYER_WAITS);
    craft_switch.RS_stop();
    RS_setVelocityAndSpeed(zero_vector, 0.0f);
}

// He is back in the game: with the HUD, his camera and his weapons.
void PLAYER::RS_finishCraftSwitch()
{
    RS_hudShow(&game_hud, 1, player);
    RS_getCameraManager()->RS_endCraftSwitchCamera();
    RS_ownerBroadcastWeaponEvent(this, WEAPON_EVENT_12, 0);
    if (RS_isSwitchingCraft())
        RS_playerStateSet(&player_state, PLAYER_PLAYS);
}

// An ion weapon has hit the player: the effect of that goes on from now on.
void PLAYER::RS_startIonCharge()
{
    is_ion_on = 1;
}

int PLAYER::RS_isIonOn()
{
    return is_ion_on;
}

// The effect of an ion weapon that has hit the player is over.
void PLAYER::RS_endIonCharge()
{
    is_ion_on = 0;
}

float PLAYER::RS_getIonChargeDelay()
{
    return 0.33f;
}

extern "C" {

void fn_7F4331D4(PLAYER *)
{
}

}

// Takes ion sparks away from his object: those with this number, or all of them (ALL_SPARKS).
void PLAYER::RS_removeIonSparks(int index)
{
    if (index == ALL_SPARKS) {
        for (unsigned int i = 0; i < PLAYER_SPARKS_COUNT; i++) {
            if (spark_handles[i] != -1) {
                RS_objectRemoveByHandle(spark_handles[i]);
                spark_handles[i] = -1;
            }
        }
    } else if (spark_handles[index] != -1) {
        RS_objectRemoveByHandle(spark_handles[index]);
        spark_handles[index] = -1;
    }
}

PlayerStates::PlayerStates(int unk_r4, int unk_r5)
{
    state = unk_r4;
    last_state = unk_r4;
    unk_4 = unk_r5;
}

// A player goes back to what he did before, which counts as the last thing that he did from then on.
void RS_playerStateGoBack(PlayerStates *states)
{
    int new_state = states->last_state;

    if (new_state != states->state)
        states->last_state = states->state;
    states->state = new_state;
}

PlayerStates::~PlayerStates()
{
}
