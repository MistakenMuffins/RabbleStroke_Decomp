// The classes OBJlukeRiderBase and PLAYERrider.

class type_info;
#pragma implementation "OBJlukeRiderBase"
#pragma implementation "PLAYERrider"
#pragma implementation "OBJlukeCharacterIK"
#pragma implementation "OBJlukeEndorJediRiderCharacterIK"
#pragma implementation "OBJlukeFarmboyRiderCharacterIK"

#include "characters/character.h"
#include "globals.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object_search.h"
#include "physics/physics.h"
#include "player/input.h"
#include "player/mml_misc.h"
#include "player/player_config.h"
#include "player/player_rider.h"
#include "player_craft/player_gun.h"

// A rider sits down on a node of the player's object: gives him his model, his cloth and the settings of the players on foot.
void PLAYERrider::RS_sitDown(int node)
{
    config = dynamic_cast<PLAYERconfigEntryActor *>(player_configs.entries[PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER]);
    RS_objectAddType(RS_getObject(), GRP_HARMLESS);
    RS_objectAddType(RS_getObject(), GRP_DRAW_IN_TGT_COMP);
    RS_initModel();
    RS_getSeat().RS_setTarget(RS_getPlayer()->RS_getObject()->handle, node, zero_vector);
    RS_tagPointUpdate(&RS_getSeat(), 0.0f, 0);
    RS_getObject()->RS_changeTransform() = RS_getSeat().RS_getTransform();
    RS_getObject()->RS_applyTransform();
    RS_astPlay(*RS_playerGetAnimation(), 33, 1.0f, 0);
    RS_characterSetWeaponType(RS_getCharacter(), NO_WEAPON, 0);
    RS_getCharacter()->RS_stopAiming();
    if (RS_characterGetWeapon(RS_getCharacter()))
        RS_characterGetWeapon(RS_getCharacter())->affiliation = RS_getPlayer()->RS_getObject()->affiliation;
    RS_getControllerInfo().RS_init(1);
    cloth = CLOTHmanager::RS_create(RS_getCharacter());
    if (cloth) {
        cloth->RS_setDrag(0.8f);
        cloth->RS_setWindStrength(5.0f);
        cloth->RS_setFollowsObject(0);
        cloth->RS_setGroundEnabled(0);
    }
    RS_reset(1);
    RS_getObject()->affiliation = RS_getPlayer()->RS_getObject()->affiliation;
}

// Gives a rider his model: that of the pilot for the kind of craft that his player has.
void PLAYERrider::RS_initModel()
{
    RS_getObject()->model_handle = 0;
    int model = player_manager->tables.RS_makePilot(RS_getPlayer()->player, 4, (ModelNameEntry *)RS_getObject()->node_names);
    RS_gameObjSetModel(RS_getObject(), model);
    RS_objectAddDrawFlags(RS_getObject(), SHADOW_FAR_DETAIL | SHADOW_ONLY_ON_GROUND | SHADOW_NEARER, 0);
    RS_modelInstanceUpdatePose(RS_getObject()->model_handle);
}

// A rider looks ahead again and no longer aims. is_first: he has just sat down.
void PLAYERrider::RS_reset(int is_first)
{
    RS_directionTurnerStart(&turner, RS_getTurnSpeed(), &z_vector, &z_vector);
    aiming_time = 0.0f;
    aiming_time_left = 0.0f;
    RS_setYaw(0.0f);
    RS_setPitch(0.0f);
    if (is_first == 1) {
        is_aiming = 0;
        if (cloth)
            cloth->RS_reset();
    } else {
        RS_setAiming(0);
        RS_updatePlace(0.0f);
        if (cloth)
            cloth->RS_reset();
    }
    *RS_getLookDirection() = z_vector;
    RS_getControllerInfo().RS_init(1);
    RS_astPlay(*RS_playerGetAnimation(), 33, 1.0f, 0);
}

// Puts the object of a rider where he sits. If a node of his model belongs there (RS_getSeatNode), he is moved by the way from it to his origin.
void PLAYERrider::RS_updatePlace(float seconds)
{
    RS_tagPointUpdate(&RS_getSeat(), seconds, 0);

    Transform &place = RS_getObject()->RS_changeTransform();

    place = RS_getSeat().RS_getTransform();
    if (RS_getSeatNode() == -1) {
        RS_getObject()->RS_applyTransform();
    } else {
        Transform seat = place;
        Transform copy = seat;
        Matrix34 seat_matrix;
        Transform node;
        Matrix34 node_matrix;
        Matrix34 from_node;
        Matrix34 change;

        Mtx43ToMtxScaled(&copy, seat_matrix);
        RS_modelGetNodeTransform(&node, RS_getObject()->model_handle, &seat, RS_getSeatNode());
        Mtx43ToMtxScaled(&node, node_matrix);
        RS_mtxInverse(from_node, node_matrix);
        PSMTXConcat(change, seat_matrix, from_node);

        Transform result = seat;

        RS_transformApplyMtx(&result, change, 1);
        place = result;
        place.velocity = seat.velocity;
        place.speed = seat.speed;
        RS_getObject()->RS_applyTransform();
    }
}

// Where a rider wants to look: where his stick points, or ahead while it is in the middle.
void PLAYERrider::RS_getWantedDirection(Vec3 *direction, PLAYERcontrollerInfo **info)
{
    if (!RS_isNearZero(RS_getControllerInfo().stick_direction))
        *direction = RS_getControllerInfo().stick_direction;
    else
        *direction = RS_getTransform()->rotation[2];
    *info = &RS_getControllerInfo();
}

// The controls of a rider and where he looks, for one frame: he looks where the stick points as seen from the camera.
void PLAYERrider::RS_updateControls(float seconds)
{
    RS_getInput();
    RS_getControllerInfo().RS_update(seconds);
    RS_getControllerInfo().RS_updateStickDirection(&RS_getPlayer()->RS_getUpTransform()->position, &RS_getPlayer()->RS_getUpTransform()->rotation[1]);
    RS_getControllerInfo().RS_updateSteps(RS_getTransform(), 0);

    PLAYERcontrollerInfo *info = 0;

    RS_getWantedDirection(RS_getLookDirection(), &info);
    RS_updateAiming(seconds);
    RS_turnTowards(seconds, RS_getLookDirection());
}

// A rider looks in a direction in his own axes, but not farther to a side, up or down than he can.
void PLAYERrider::RS_aimInLocalDirection(const Vec3 *direction)
{
    if (!RS_isNearZero(*direction)) {
        float new_pitch;
        float new_yaw;
        float limit;

        RS_vec3GetPitchAndHeading(direction, &new_pitch, &new_yaw);
        if (direction->u.values[0] < 0.0f)
            limit = RS_getConfig()->minus_x_yaw;
        else
            limit = RS_getConfig()->x_yaw;
        if (RS_abs(new_yaw) > limit) {
            if (new_yaw < 0.0f)
                limit = -limit;
            new_yaw = limit;
        }
        if (direction->u.values[1] > 0.0f)
            limit = RS_getConfig()->up_pitch;
        else
            limit = RS_getConfig()->down_pitch;
        if (RS_abs(new_pitch) > limit) {
            if (new_pitch < 0.0f)
                limit = -limit;
            new_pitch = limit;
        }
        RS_setYaw(new_yaw);
        RS_setPitch(new_pitch);
        RS_aimByAngles(new_yaw, new_pitch);
    }
}

// A rider turns for one frame to a direction that he wants to look in, while he aims. Near that line he is helped to aim at a target.
void PLAYERrider::RS_turnTowards(float seconds, const Vec3 *direction)
{
    if (!RS_isAiming()) {
        RS_directionTurnerStart(&turner, RS_getTurnSpeed(), &z_vector, &z_vector);
        *RS_getLookDirection() = z_vector;
    } else {
        Vec3 way = *direction;
        Vec3 aim_point;
        Transform place;
        Vec3 local;
        Vec3 look;
        float distance = 1.0f;
        int has_target = 0;

        RS_getAimNodeTransform(&place);
        place.position.u.values[0] = RS_getTransform()->position.u.values[0];
        place.position.u.values[2] = RS_getTransform()->position.u.values[2];
        if (RS_canFire()) {
            int target = RS_findAimTarget(-1, &place.position, direction, 2.0f, 80.0f, 10.0f, 1);

            if (target != NO_HANDLE && RS_handleToObject(target)) {
                RS_objectGetAimPoint(target, &place.position, direction, &local);
                way.RS_setDifference(local, RS_getTransform()->position);
                way.u.values[1] = -way.u.values[1];
                if (!RS_isNearZero(way))
                    distance = RS_vec3Normalize(&way);
                else
                    way = *direction;
                aim_point = local;
                has_target = 1;
            }
        }
        local = way;
        RS_directionToLocal(&local, 0);
        if (local.u.values[2] < 0.0f)
            local.u.values[2] = -local.u.values[2];
        if (local.u.values[2] >= 0.0f) {
            if (RS_getAimingTime() == 0.0f)
                RS_directionTurnerStart(&turner, RS_getTurnSpeed(), &local, &local);
            else
                RS_directionTurnerSetTarget(&turner, &local);
        }
        RS_directionTurnerUpdate(&turner, seconds);
        look = turner.direction;
        if (look.u.values[2] < 0.0f)
            look.u.values[2] = -look.u.values[2];
        *RS_getLookDirection() = look;
        if (!RS_isNearZero(look)) {
            if (!has_target) {
                RS_vec3Normalize(&look);
                RS_aimInLocalDirection(&look);
            } else {
                look.u.values[1] = -look.u.values[1];
                RS_directionToWorld(&look, 0);
                aim_point.RS_setAlong(RS_getTransform()->position, look, distance);
                RS_aimAtPoint(aim_point);
            }
        }
    }
}

// A rider aims while his stick is moved, and for a second after that.
void PLAYERrider::RS_updateAiming(float seconds)
{
    RS_setAimingTime(RS_getAimingTime() + seconds);
    if (RS_getControllerInfo().stick_length > 0.0f) {
        if (!RS_isAiming())
            RS_setAiming(1);
        if (RS_isAiming())
            RS_setAimingTimeLeft(1.0f);
    } else {
        RS_setAimingTimeLeft(RS_getAimingTimeLeft() - seconds);
        if (RS_getAimingTimeLeft() < 0.0f)
            RS_setAimingTimeLeft(0.0f);
        if (RS_getAimingTimeLeft() <= 0.0f && RS_isAiming())
            RS_setAiming(0);
    }
    if (RS_isAiming())
        RS_getCharacter()->RS_startAiming();
    else
        RS_getCharacter()->RS_stopAiming();
}

PLAYERrider::~PLAYERrider()
{
}

template struct OBJlukeRiderBase<PLAYERrider, OBJlukeEndorJediRiderCharacterIK<LukeCharacter> >;

// Luke gets off what he rides on, for good: his object loses the types GRP_HARMLESS and GRP_DRAW_IN_TGT_COMP, and his cloth is deleted.
template <> void LukeEndorJediRider::RS_delete()
{
    RS_free();
    RS_playerDraw();
    RS_objectRemoveType(RS_getObject(), GRP_HARMLESS);
    RS_objectRemoveType(RS_getObject(), GRP_DRAW_IN_TGT_COMP);

    if (cloth) {
        delete cloth;
        cloth = 0;
    }

    delete this;
}

template <> void LukeEndorJediRider::RS_update()
{
    RS_playerUpdate(frame_seconds);
    RS_lukeUpdate(*this);

    if (cloth) {
        const Transform &transform = this->transform;
        Vec3 velocity = transform.velocity;
        float speed = transform.speed;

        RS_changeTransform().velocity.RS_clear();
        RS_changeTransform().speed = 0.0f;
        cloth->RS_update(frame_seconds);
        RS_changeTransform().velocity = velocity;
        RS_changeTransform().speed = speed;
    }
}

template <> void LukeEndorJediRider::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(RS_getPlayer(), &static_cast<OBJcharacter &>(*this), 1);

        WPNbasic *weapons = dynamic_cast<WPNbasic *>(RS_characterGetWeapon(RS_getCharacter()));
        if (weapons) {
            WPNCtrlBase *weapon = weapons->RS_getWeapon(0);
            if (weapon) {
                WPNCtrlLaser *laser = dynamic_cast<WPNCtrlLaser *>(weapon);
                if (laser)
                    laser->ignores_owner_speed = 1;
            }
        }
    }
}

// Luke gets off what he rides on, for good: his object loses the types GRP_HARMLESS and GRP_DRAW_IN_TGT_COMP, and his cloth is deleted.
template <> void LukeDantooineRider::RS_delete()
{
    RS_free();
    RS_playerDraw();
    RS_objectRemoveType(RS_getObject(), GRP_HARMLESS);
    RS_objectRemoveType(RS_getObject(), GRP_DRAW_IN_TGT_COMP);

    if (cloth) {
        delete cloth;
        cloth = 0;
    }

    delete this;
}

template <> void LukeDantooineRider::RS_update()
{
    RS_playerUpdate(frame_seconds);
    RS_lukeUpdate(*this);

    if (cloth) {
        const Transform &transform = this->transform;
        Vec3 velocity = transform.velocity;
        float speed = transform.speed;

        RS_changeTransform().velocity.RS_clear();
        RS_changeTransform().speed = 0.0f;
        cloth->RS_update(frame_seconds);
        RS_changeTransform().velocity = velocity;
        RS_changeTransform().speed = speed;
    }
}

template <> void LukeDantooineRider::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(RS_getPlayer(), &static_cast<OBJcharacter &>(*this), 1);

        WPNbasic *weapons = dynamic_cast<WPNbasic *>(RS_characterGetWeapon(RS_getCharacter()));
        if (weapons) {
            WPNCtrlBase *weapon = weapons->RS_getWeapon(0);
            if (weapon) {
                WPNCtrlLaser *laser = dynamic_cast<WPNCtrlLaser *>(weapon);
                if (laser)
                    laser->ignores_owner_speed = 1;
            }
        }
    }
}

template struct OBJlukeRiderBase<PLAYERrider, OBJlukeFarmboyRiderCharacterIK<LukeCharacter> >;

// Luke gets off what he rides on, for good: his object loses the types GRP_HARMLESS and GRP_DRAW_IN_TGT_COMP, and his cloth is deleted.
template <> void LukeFarmboyRider::RS_delete()
{
    RS_free();
    RS_playerDraw();
    RS_objectRemoveType(RS_getObject(), GRP_HARMLESS);
    RS_objectRemoveType(RS_getObject(), GRP_DRAW_IN_TGT_COMP);

    if (cloth) {
        delete cloth;
        cloth = 0;
    }

    delete this;
}

template <> void LukeFarmboyRider::RS_update()
{
    RS_playerUpdate(frame_seconds);
    RS_lukeUpdate(*this);

    if (cloth) {
        const Transform &transform = this->transform;
        Vec3 velocity = transform.velocity;
        float speed = transform.speed;

        RS_changeTransform().velocity.RS_clear();
        RS_changeTransform().speed = 0.0f;
        cloth->RS_update(frame_seconds);
        RS_changeTransform().velocity = velocity;
        RS_changeTransform().speed = speed;
    }
}

template <> void LukeFarmboyRider::RS_onWeaponChanged()
{
    if (RS_characterGetWeapon(RS_getCharacter())) {
        RS_characterGetWeapon(RS_getCharacter())->RS_giveToPlayer(RS_getPlayer(), &static_cast<OBJcharacter &>(*this), 1);

        WPNbasic *weapons = dynamic_cast<WPNbasic *>(RS_characterGetWeapon(RS_getCharacter()));
        if (weapons) {
            WPNCtrlBase *weapon = weapons->RS_getWeapon(0);
            if (weapon) {
                WPNCtrlLaser *laser = dynamic_cast<WPNCtrlLaser *>(weapon);
                if (laser)
                    laser->ignores_owner_speed = 1;
            }
        }
    }
}

PLAYER *PLAYERrider::RS_getPlayerConst()
{
    return player;
}

PLAYER *PLAYERrider::RS_getPlayer()
{
    return player;
}

R3Object *PLAYERrider::RS_getObjectConst()
{
    return object;
}

R3Object *PLAYERrider::RS_getObject()
{
    return object;
}

OBJcharacter *PLAYERrider::RS_getCharacterConst()
{
    return character;
}

OBJcharacter *PLAYERrider::RS_getCharacter()
{
    return character;
}

AstHandler *PLAYERrider::RS_getAnimationConst()
{
    return animation;
}

AstHandler *PLAYERrider::RS_playerGetAnimation()
{
    return animation;
}

TAGpoint &PLAYERrider::RS_getSeatConst()
{
    return tag_point;
}

TAGpoint &PLAYERrider::RS_getSeat()
{
    return tag_point;
}

// The node of his model that is put where a rider sits: none, his origin. Luke has another, see OBJlukeRiderBase::RS_getSeatNode.
int PLAYERrider::RS_getSeatNode()
{
    return -1;
}

PLAYERconfigEntryActor *PLAYERrider::RS_getConfigConst()
{
    return config;
}

PLAYERconfigEntryActor *PLAYERrider::RS_getConfig()
{
    return config;
}

PLAYERcontrollerInfo &PLAYERrider::RS_getControllerInfo()
{
    return controller_info;
}

PLAYERcontrollerInfo &PLAYERrider::RS_getControllerInfoConst()
{
    return controller_info;
}

const Vec3 *PLAYERrider::RS_getTurnedDirection()
{
    return &turner.direction;
}

Vec3 *PLAYERrider::RS_getLookDirection()
{
    return &look_direction;
}

// For how long a rider has aimed, or not aimed, in seconds.
float PLAYERrider::RS_getAimingTime()
{
    return aiming_time;
}

void PLAYERrider::RS_setAimingTime(float seconds)
{
    aiming_time = seconds;
}

// For how long a rider still aims after the stick was let go, in seconds.
float PLAYERrider::RS_getAimingTimeLeft()
{
    return aiming_time_left;
}

void PLAYERrider::RS_setAimingTimeLeft(float seconds)
{
    aiming_time_left = seconds;
}

int PLAYERrider::RS_isAiming()
{
    return is_aiming;
}

// How fast a rider turns his head to where he looks, in degrees per second.
float PLAYERrider::RS_getTurnSpeed()
{
    return 300.0f;
}

// Where a rider aims with his head, to the side, in degrees.
float PLAYERrider::RS_getYaw()
{
    return yaw;
}

void PLAYERrider::RS_setYaw(float new_yaw)
{
    yaw = new_yaw;
}

// Where a rider aims with his head, up or down, in degrees.
float PLAYERrider::RS_getPitch()
{
    return pitch;
}

void PLAYERrider::RS_setPitch(float new_pitch)
{
    pitch = new_pitch;
}

// The node of his model that RS_getAimNodeTransform gives. Luke has the same number of his own, see OBJlukeRiderBase::RS_getAimNode.
int PLAYERrider::RS_getAimNode()
{
    return 0;
}

Input *PLAYERrider::RS_getInputConst()
{
    return RS_getPlayerConst()->RS_getInputConst();
}

Input *PLAYERrider::RS_getInput()
{
    return RS_getPlayer()->RS_getInput();
}

const Transform *PLAYERrider::RS_getTransform()
{
    return &RS_getObjectConst()->transform;
}

// A rider gets off: his object is no longer drawn, and his cloth is freed.
void PLAYERrider::RS_getOff()
{
    RS_playerDraw();
    RS_objectRemoveType(RS_getObject(), GRP_HARMLESS);
    RS_objectRemoveType(RS_getObject(), GRP_DRAW_IN_TGT_COMP);
    if (cloth) {
        delete cloth;
        cloth = 0;
    }
}

void PLAYERrider::RS_playerDraw()
{
}

// What a rider does for one frame: he is put where he sits.
void PLAYERrider::RS_playerUpdate(float seconds)
{
    RS_updatePlace(seconds);
}

// A rider: a direction in the axes of the world in those of a transform, or in his own. Without a direction it is ahead.
void PLAYERrider::RS_directionToLocal(Vec3 *direction, const Transform *transform)
{
    if (RS_isNearZero(*direction)) {
        *direction = z_vector;
    } else {
        Matrix34 matrix;

        Mtx43ToMtxScaled(RS_getAxes(transform), matrix);
        RS_mtxInverse(matrix, matrix);
        fn_8003E8E0(direction, matrix, direction);
        RS_vec3Normalize(direction);
    }
}

// A rider: a direction in the axes of a transform, or in his own, in those of the world. Without a direction it is ahead.
void PLAYERrider::RS_directionToWorld(Vec3 *direction, const Transform *transform)
{
    const Transform *from = RS_getAxes(transform);

    if (RS_isNearZero(*direction)) {
        *direction = from->rotation[2];
    } else {
        Matrix34 matrix;

        Mtx43ToMtxScaled(from, matrix);
        fn_8003E8E0(direction, matrix, direction);
        RS_vec3Normalize(direction);
    }
}

// A rider looks in a direction in the axes of the world, or in those of a transform (see PLAYERrider::RS_directionToLocal). Without a direction he looks ahead.
void PLAYERrider::RS_aimInDirection(const Vec3 *direction, const Transform *transform)
{
    if (RS_isNearZero(*direction)) {
        RS_aimByAngles(0.0f, 0.0f);
    } else {
        Vec3 local = *direction;

        RS_directionToLocal(&local, transform);
        RS_aimInLocalDirection(&local);
    }
}

// A rider looks to a side and up or down, in degrees.
void PLAYERrider::RS_aimByAngles(float yaw, float pitch)
{
    RS_getCharacter()->RS_aimInDirection(yaw * 0.017453292f, pitch * 0.017453292f);
}

// A rider looks at a point.
void PLAYERrider::RS_aimAtPoint(const Vec3 &point)
{
    RS_getCharacter()->RS_aimAt(point);
}

// Where a node of a rider's model is in the world.
void PLAYERrider::RS_getAimNodeTransform(Transform *result)
{
    RS_modelGetNodeTransform(result, RS_getObjectConst()->model_handle, RS_getTransform(), RS_getAimNode());
}

// Whether the weapon of a rider can fire.
int PLAYERrider::RS_canFire()
{
    return RS_getCharacter()->RS_canFire();
}

// Picks an object near the line of a rider's shots that he is helped to aim at: one of the type GRP_AIMING_AID_TEAM_1. Returns its handle, or -1.
int PLAYERrider::RS_findAimTarget(int unk_r4, const Vec3 *place, const Vec3 *direction, float min_range, float range, float angle, int is_flat)
{
    const int types[2] = {GRP_AIMING_AID_TEAM_1, OBJECT_TYPE_COUNT};

    return RS_objectFindNearestInCone(RS_getObject()->handle, unk_r4, place, direction, min_range, range, angle, types, is_flat);
}

// Sets whether a rider aims. When that changes, the time since then starts at 0.
void PLAYERrider::RS_setAiming(int new_is_aiming)
{
    int is_changed = 0;

    if (new_is_aiming != RS_isAiming())
        is_changed = 1;
    is_aiming = new_is_aiming;
    if (is_changed)
        RS_setAimingTime(0.0f);
}

template struct OBJlukeCharacterIK<OBJcharacterType2, OBJLukeWeapons>;
template struct OBJlukeEndorJediRiderCharacterIK<LukeCharacter>;
template struct OBJlukeFarmboyRiderCharacterIK<LukeCharacter>;

template <class RIDER, class CHARACTER>
OBJlukeRiderBase<RIDER, CHARACTER>::OBJlukeRiderBase(PLAYER *player, int type) : RIDER(player, this), CHARACTER(type)
{
    character = this;
    animation = this;
}

template LukeEndorJediRider::OBJlukeRiderBase(PLAYER *player, int type);

template <class RIDER, class CHARACTER>
void OBJlukeRiderBase<RIDER, CHARACTER>::RS_sitDown(int node)
{
    RS_init();
    RIDER::RS_sitDown(node);
    RS_astStartPlaying(*this);
    R3Object *body = this; // both of his base classes have a tree_item
    body->tree_item = RS_collideAddObject(body);
    RS_objectFindRooms(body);
}

template void LukeEndorJediRider::RS_sitDown(int node);

template <class RIDER, class CHARACTER>
int OBJlukeRiderBase<RIDER, CHARACTER>::RS_getSeatNode()
{
    return 40;
}

template int LukeEndorJediRider::RS_getSeatNode();

template <class RIDER, class CHARACTER>
int OBJlukeRiderBase<RIDER, CHARACTER>::RS_getAimNode()
{
    return 0;
}

// The node of the model of Luke as a rider that RS_getAimNodeTransform gives.
template int LukeEndorJediRider::RS_getAimNode();

template <class RIDER, class CHARACTER>
int OBJlukeRiderBase<RIDER, CHARACTER>::RS_handleMessage(Message *message)
{
    return RS_getPlayer()->RS_getObject()->RS_handleMessage(message);
}

template int LukeEndorJediRider::RS_handleMessage(Message *message);

template <class RIDER, class CHARACTER>
void OBJlukeRiderBase<RIDER, CHARACTER>::RS_draw(int mode)
{
    if (RS_getPlayer()->RS_isVisible())
        CHARACTER::RS_draw(mode);
}

template void LukeEndorJediRider::RS_draw(int mode);

template LukeDantooineRider::OBJlukeRiderBase(PLAYER *player, int type);

template struct OBJlukeRiderBase<PLAYERrider, OBJlukeDantooineRiderCharacterIK<OBJlukeEndorJediRiderCharacterIK<LukeCharacter> > >;

template void LukeDantooineRider::RS_sitDown(int node);

template int LukeDantooineRider::RS_getSeatNode();

// The node of the model of Luke as a rider that RS_getAimNodeTransform gives.
template int LukeDantooineRider::RS_getAimNode();

template int LukeDantooineRider::RS_handleMessage(Message *message);

template void LukeDantooineRider::RS_draw(int mode);

template LukeFarmboyRider::OBJlukeRiderBase(PLAYER *player, int type);

template void LukeFarmboyRider::RS_sitDown(int node);

template int LukeFarmboyRider::RS_getSeatNode();

// The node of the model of Luke as a rider that RS_getAimNodeTransform gives.
template int LukeFarmboyRider::RS_getAimNode();

template int LukeFarmboyRider::RS_handleMessage(Message *message);

template void LukeFarmboyRider::RS_draw(int mode);
