// The classes PLAYERconfigEntryATATGun, PLAYERcockpitATATGun, PLAYERcraftATATGun, PLAYERcamManATATGun and OBJaTATGunPlayer.

class type_info;
#pragma implementation "PLAYERconfigEntryATATGun"
#pragma implementation "PLAYERcockpitATATGun"
#pragma implementation "PLAYERcraftATATGun"
#pragma implementation "PLAYERcamManATATGun"
#pragma implementation "OBJaTATGunPlayer"

#include "audio/events.h"
#include "camera/camera.h"
#include "camera/player_camera.h"
#include "characters/character.h"
#include "globals.h"
#include "level_data/level_data.h"
#include "math/path_line.h"
#include "math/vector.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "player/mml_misc.h"
#include "player/player.h"
#include "player/player_config.h"
#include "player_craft/cockpit.h"
#include "player_craft/player_gun.h"
#include "player_craft/player_walker.h"
#include "tiles/tile_map.h"

extern const WPNPlayerLaser::LevelDamages atat_gun_player_laser_level_damages; // the same for every craft
extern const WPNPlayerLaser::PARABase *const atat_gun_player_laser_levels[4]; // all four are the settings below
extern const int atat_gun_player_target_types;
extern const int walkable_types[1];

extern "C" {

void RS_atatGunInit(PLAYERconfigEntryATATGun *gun)
{
    gun->PLAYERconfigEntryCraft::RS_setDefaults();

    RS_gsysStrncpy(gun->name, "atatgun", sizeof(gun->name));
    gun->name[sizeof(gun->name) - 1] = 0;

    gun->min_speed = gun->speed_scale * RS_units(12.0f);
    gun->idle_speed = gun->speed_scale * RS_units(16.0f);
    gun->max_speed = gun->speed_scale * RS_units(25.0f);
    gun->accel = gun->max_speed / 3.0f;
    gun->max_accel = gun->accel / 3.0f;
    gun->brake_rate = -gun->max_speed / 3.0f;
    gun->max_brake_rate = gun->brake_rate * 0.125f;
    gun->idle_accel = -gun->brake_rate;
    gun->yaw_speed = 32.0f;
    gun->pitch_speed = 30.4f;
    gun->min_pitch = -360.0f;
    gun->max_pitch = 360.0f;
    gun->roll_speed = 32.0f;
    gun->min_roll = -55.0f;
    gun->max_roll = 55.0f;
    gun->agility = 1.6f;
    gun->roll_agility = 1.8f;
    gun->has_droid = 0;
    gun->health = 1000.0f;
    gun->track_count = 1;
    gun->cam_dist = 50.0f;
    gun->look_around_pitch_min = -40.0f;
    gun->look_around_pitch_max = 15.0f;
    gun->look_around_turn_min = -30.0f;
    gun->look_around_turn_max = 30.0f;
    gun->unk_a4 = gun->unk_a0 = 100.0f;

    gun->RS_loadSettings();
}

}

// kind PLAYER_RESET_AGAIN: he sits on his own craft again. His point (RS_getTagPoint) is put where he is.
void PLAYERcraftATATGun::RS_resetValues(int flags, int mode)
{
    PLAYERcraft::RS_resetValues(flags, mode);
    if (mode == 1)
        RS_setOnOtherCraft(0);
    if (flags & 2)
        RS_tagPointSetTransform(&RS_getTagPoint(), RS_getTransform());
    if (flags & 1) {
        RS_tagPointSetTransform(&RS_getTagPoint(), RS_getTransform());
        RS_getTagPoint().base_transform = *RS_getTransform();
    }
}

// While he sits on the object of another player he is put where that one's point for passengers is, else he stands still.
void PLAYERcraftATATGun::RS_updateMovement(float seconds)
{
    if (RS_getCarrier() && RS_tagPointIsValid(&RS_getCarrier()->RS_getPassengerPoint()) && RS_isOnOtherCraft()) {
        RS_tagPointUpdate(&RS_getCarrier()->RS_getPassengerPoint(), 0.0f, 0);
        RS_getTagPoint().base_transform = RS_getCarrier()->RS_getPassengerPoint().RS_getTransform();
    } else {
        RS_setVelocity(zero_vector);
    }

    RS_getTagPoint().flags |= 0x200;
    RS_getTagPoint().flags &= ~0x40;
    RS_tagPointUpdate(&RS_getTagPoint(), seconds, 0);
    RS_getObject()->RS_changeTransform() = RS_getTagPoint().RS_getTransform();
}

// Behind the craft, looking at a place in front of it.
void PLAYERcamManATATGun::RS_initFollowCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 6.0f, -20.0f);
    static Vec3 target_offset = VEC3(0.0f, 4.0f, 30.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();

    controller.RS_setTarget(object_handle, -1, target_offset);
    camera->RS_setTarget(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 250.0f;
}

// Closer behind the craft, looking at the craft itself.
void PLAYERcamManATATGun::RS_initFollowCloseCamera(CAMERAfollow *camera)
{
    static Vec3 camera_offset = VEC3(0.0f, 2.6f, -12.0f);

    TAGpoint controller;

    controller.RS_setTarget(object_handle, -1, camera_offset);
    camera->RS_setController(controller);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 270.0f;

    controller.RS_setTarget(object_handle, -1, zero_vector);
    camera->RS_setTarget(controller);
}

void PLAYERcamManATATGun::RS_initFollowFarCamera(CAMERAfollow *camera)
{
    float back = -6.0f;
    float scale = 7.3125f;
    float ratio = 0.75f;
    Vec3 first;
    first.RS_set(0.0f, 4.0f, back * scale * ratio * 2.0f);
    float height = scale * ratio * 0.25f;
    float front = 6.0f;
    Vec3 second;
    second.RS_set(0.0f, height, front * scale * 2.0f);
    TAGpoint part;

    part.RS_setTarget(object_handle, -1, first);
    camera->RS_setController(part);
    camera->follow_distance = RS_playerGetDistance();
    camera->follow_speed = camera->full_follow_speed = 208.0f;
    part.RS_setTarget(object_handle, -1, second);
    camera->RS_setTarget(part);
}

void PLAYERcamManATATGun::RS_initCockpitCamera(CAMERAfollow *camera)
{
    Vec3 camera_offset = (Vec3)VEC3(0.0f, 0.0f, 0.0f);
    Vec3 target_offset = (Vec3)VEC3(0.0f, 0.0f, 0.0f);
    TAGpoint part;

    part.RS_setTarget(object_handle, 2, camera_offset);
    camera->RS_setController(part);
    camera->follow_distance = 0.0f;
    part.RS_setTarget(object_handle, 0, target_offset);
    camera->RS_setTarget(part);
}

// Sets up a player at the gun of an AT-AT: the gun, the player, its laser, and then the aiming. See OBJxWingPlayer::RS_initCraft for the ships.
int OBJaTATGunPlayer::RS_initCraft(int index)
{
    static const WPNPlayerLaser::PARASalvo laser_settings(&atat_gun_player_laser_level_damages, 750.0f, 6000.0f, 50.0f, 1.0f, 2000.0f, 3.62f,
                                                          0.06f, 0.25f, 2, 0.08f, 1.0f, 2.5f, 0.1f, 0.95f);
    R3Object &ship = *this;

    RS_objectAddDrawFlags(&ship, SHADOW_ONLY_ON_GROUND, 0);
    OBJaTATGun::RS_init();
    RS_setUpPlayer(index);
    ship.tree_item = RS_collideAddObject(&ship);
    RS_objectFindRooms(&ship);

    laser = new WPNPlayerLaser(ship, -1, -1, 0);
    RS_ownerSetWeaponSlot(this, 0, laser, 0);
    RS_playerLaserSetLevelSettings(laser, 0, atat_gun_player_laser_levels);
    RS_playerLaserSetTargetTypes(laser, &atat_gun_player_target_types);
    static_cast<WPNbasic *>(this)->RS_getWeapon(0)->RS_setLeadsTarget(1);
    if (index != 0 && player_manager->RS_getPlayer(index - 1))
        RS_joinPlayer(index - 1);
    RS_aimingStart(*this, TARGET_COMPUTER_GUN);
    return 1;
}

// Gives the player at the gun on an AT-AT his first values: with PLAYER_RESET_STATE the gun points forward again, and how it turns is set.
void OBJaTATGunPlayer::RS_resetValues(int flags, int kind)
{
    PLAYERcraftATATGun::RS_resetValues(flags, kind);
    if (flags & PLAYER_RESET_STATE) {
        Vec3 forward;

        forward.RS_set(0.0f, 0.0f, 1.0f);
        main_stick_shares[0] = 1.0f;
        main_stick_shares[1] = 1.0f;
        aim.angles.RS_clear();
        RS_directionTurnerStart(&aim.turner, 150.0f, &forward, &forward);
        max_heading = RS_toDegrees(2.25f);
        max_pitch = RS_toDegrees(-1.2166f);
        min_pitch = 50.5f;
        turn_speed = 2.0f;
        stick_curves[0] = 0;
        stick_curves[1] = 0;
        stick_curves[2] = 0;
        stick_curves[3] = 0;
        has_turned = 1;
    }
}

// The gun is on the craft of another player: it moves with him from now on, unless he sits on another craft already or somebody sits on him.
void OBJaTATGunPlayer::RS_joinPlayer(int index)
{
    PLAYERcraftATATGun *player = this;

    if (index != player->player && !player->RS_getPassenger() && !player->RS_getCarrier() && player_manager->entries[index].player) {
        player->RS_attachToCarrier(player_manager->entries[index].player);
        player->RS_setOnOtherCraft(player->type != player_manager->entries[index].player->type);
    }
}

// Turns the gun on an AT-AT as the player moves his sticks, for one frame.
void OBJaTATGunPlayer::RS_updateControls(float seconds)
{
    Matrix34 matrix;
    Vec3 direction;
    Vec3 last_angles;
    float x;
    float y;
    float other_x;
    float other_y;

    RS_updateTargetingComputer();
    x = RS_getAxisValue(AXIS_STICK_X);
    y = -RS_getAxisValue(AXIS_STICK_Y);
    RS_stickCircleToSquare(&x, &y);
    other_x = RS_getAxis(AXIS_LOOK_X);
    other_y = -RS_getAxis(AXIS_LOOK_Y);
    RS_stickCircleToSquare(&other_x, &other_y);
    x = RS_responseCurve(stick_curves[0], x, 0.0f, main_stick_shares[0], 1);
    y = RS_responseCurve(stick_curves[1], y, 0.0f, main_stick_shares[1], 1);
    other_x = RS_responseCurve(stick_curves[2], other_x, 0.0f, 1.0f, 1);
    other_y = RS_responseCurve(stick_curves[3], other_y, 0.0f, 1.0f, 1);

    float up = (1.0f - main_stick_shares[1]) * other_y;
    float side = (1.0f - main_stick_shares[0]) * other_x;

    up += y;
    side += x;
    side *= 0.5f;
    up *= 0.5f;

    float limit = up < 0.0f ? RS_abs(min_pitch) : RS_abs(max_pitch);
    float heading = -side * max_heading;
    float pitch = up * limit;
    float left = -pitch - aim.angles.u.values[0];
    float heading_left = heading - aim.angles.u.values[1];

    // From here on, left is the whole angle that is left to turn, and then the speed.
    left = RS_sqrt(left * left + heading_left * heading_left);
    if (left >= 0.2f) {
        left *= turn_speed;
        if (left < 2.0f)
            left = 2.0f;
        RS_directionTurnerSetMinSpeed(&aim.turner, left);
        RS_mtxFromRotX(matrix, pitch);
        RS_mtxRotY(matrix, heading);
        fn_8003E8E0(&direction, matrix, &z_vector);
        RS_directionTurnerSetTarget(&aim.turner, &direction);
        RS_directionTurnerUpdate(&aim.turner, seconds);
        last_angles = aim.angles;
        RS_directionGetAngles(&aim.turner.direction, &aim.angles.u.values[0], &aim.angles.u.values[1]);
        if (!RS_isNear(aim.angles, last_angles))
            has_turned = 1;
    }

    TAGpoint &point = RS_getTagPoint();

    point.RS_setAngles(aim.angles);
}

inline Transform *RS_getPart(Transform *result, R3Object *object, int part)
{
    RS_modelInstanceGetPartTransform(result, object->model_handle, object->matrix, part);
    return result;
}

// Aiming, the gun itself, then its place. The gun first looks for an AT-AT if it has none. It stays at one of the walker's nodes, turned around, but
// not too close to the ground.
void OBJaTATGunPlayer::RS_update()
{
    RS_aimingUpdate(*this);
    OBJaTATGun::RS_update();

    if (walker_handle == -1) {
        L3Dobject *l3d_obj = RS_l3dFromHandle(RS_l3dFindByClass(L3D_CLASS_ATAT, 0));
        if (l3d_obj) {
            int handle = RS_recordObjectIterFirst(l3d_obj, 0);
            if (handle != -1) {
                walker_l3d_obj = l3d_obj;
                RS_setWalker(handle, 25);
            }
        }
    }

    R3Object *walker = RS_getWalker();
    if (walker) {
        Transform place;
        RS_getPart(&place, walker, 2);
        if (RS_playerStateGet(&player_state) == PLAYER_FALLS) {
            Vec3 start;
            GroundHit hit;
            Vec3 *ground = &hit.position;
            start.RS_setAlong(place.position, y_vector, 10.0f);
            if (RS_collideLine(&start, &minus_y_vector, 20.0f, 30, &hit, walkable_types, 1, 0, 0)) {
                float height = ground->u.values[1] + 3.0f;
                if (height > place.position.u.values[1])
                    place.position.u.values[1] = height;
            }
        }
        RS_mtxRotateLocalAxisDeg(&place, 2, 180.0f);
        RS_tagPointSetTransform(&RS_getTagPoint(), &place);
        RS_getTagPoint().base_transform = place;
    }

    RS_updatePlayer(frame_seconds);
    PLAYERaiming::RS_setOrigin(model_handle, 2);
}

// The player at the gun on an AT-AT is destroyed: he stops, the forces that pull him down are taken away, and the AT-AT gets a message that destroys
// it as well.
void OBJaTATGunPlayer::RS_destroy(const GroundHit *, Message *)
{
    RS_setDeathTimeLeft(4.0f);
    RS_putOnGround(0, 0.0f);
    RS_setVelocity(zero_vector);
    RS_setDamageState(DAMAGE_DESTROYED);
    RS_rumbleStart(rumble, RUMBLE_DESTROYED);
    for (unsigned int i = 0; i < RS_getForceCount(); i++) {
        if (RS_getForces()[i].RS_hasFlag(FORCE_IS_ON) && RS_getForces()[i].kind == FORCE_KIND_FALL)
            RS_getForces()[i].RS_clearFlag(FORCE_IS_ON);
    }
    if (RS_getWalker()) {
        Message message;

        RS_messageInit(&message);
        message.shot_handle = -1;
        message.sender_handle = -1;
        message.side = 0;
        message.type = MESSAGE_SELF_DESTRUCT;
        message.hit = 0;
        message.direction = 0;
        RS_objectSendMessage(&message, RS_getWalker());
    }
}

PLAYERcraft *PLAYERcockpitATATGun::RS_getCraftConst()
{
    return craft;
}

PLAYERcraft *PLAYERcockpitATATGun::RS_getCraft()
{
    return craft;
}

int PLAYERcraftATATGun::RS_isOnOtherCraft()
{
    return is_on_other_craft;
}

void PLAYERcraftATATGun::RS_setOnOtherCraft(int value)
{
    is_on_other_craft = value;
}

TAGpoint &PLAYERcraftATATGun::RS_getTagPoint()
{
    return tag_point;
}

const TAGpoint &PLAYERcraftATATGun::RS_getTagPointConst()
{
    return tag_point;
}

PLAYER *PLAYERcamManATATGun::RS_getPlayerConst()
{
    return craft;
}

PLAYER *PLAYERcamManATATGun::RS_getPlayer()
{
    return craft;
}

void PLAYERcamManATATGun::RS_setPlayer(PLAYER *player)
{
    craft = dynamic_cast<PLAYERcraftATATGun *>(player);
}

int PLAYERcamManATATGun::RS_canChase()
{
    return 0;
}

int PLAYERcamManATATGun::RS_canChangeFollowCamera()
{
    return 0;
}

int PLAYERcamManATATGun::RS_canUseCockpit()
{
    return 0;
}

PLAYERconfigEntryATATGun::PLAYERconfigEntryATATGun()
{
    RS_setDefaults();
}

PLAYERconfigEntryATATGun::~PLAYERconfigEntryATATGun()
{
}

void PLAYERcockpitATATGun::RS_delete()
{
    RS_free();
    delete this;
}

int PLAYERcockpitATATGun::RS_init(PLAYERcraft *player)
{
    PLAYERcockpit::RS_init(player);
    return 1;
}

void PLAYERcockpitATATGun::RS_setCraft(PLAYERcraft *player)
{
    craft = dynamic_cast<PLAYERcraftATATGun *>(player);
}

void PLAYERcockpitATATGun::RS_reset()
{
    PLAYERcockpit::RS_reset();
}

void PLAYERcockpitATATGun::RS_update()
{
    PLAYERcockpit::RS_update();
}

PLAYERcraftATATGun::~PLAYERcraftATATGun()
{
}

void PLAYERcraftATATGun::RS_createCockpit()
{
    PLAYERcockpitATATGun *cockpit = new PLAYERcockpitATATGun;

    cockpit->RS_init(this);
    this->cockpit = cockpit;
}

void PLAYERcraftATATGun::RS_createCameraManager()
{
    camera_manager = new PLAYERcamManATATGun;
    RS_getCameraManager()->RS_init(this);
}

void PLAYERcraftATATGun::RS_initControls()
{
    PLAYERcraft::RS_initControls();
    RS_getInput()->button_masks[BUTTON_SECOND_WEAPON] = 0;
    RS_getInput()->axis_indices[AXIS_FIRE] = PAD_AXIS_TRIGGER_LEFT;
    RS_getInput()->axis_indices[AXIS_OTHER_FIRE] = PAD_AXIS_TRIGGER_RIGHT;
}

void PLAYERcraftATATGun::RS_updateSpecialControls(float)
{
}

void PLAYERcraftATATGun::RS_updateSpeedFactors(float)
{
}

void PLAYERcraftATATGun::RS_updateAutopilot(float)
{
}

void PLAYERcraftATATGun::RS_updateWantedSpeed(float)
{
}

// Whether a player at the gun of an AT-AT may switch his targeting computer on: unless the level forbids it.
int PLAYERcraftATATGun::RS_canUseTargetingComputer()
{
    return player_manager->RS_getInfo(this->player)->has_no_inside_view ^ 1;
}

PLAYERcamManATATGun::PLAYERcamManATATGun()
{
}

PLAYERcamManATATGun::~PLAYERcamManATATGun()
{
}

// The view from the gun is the only one.
void PLAYERcamManATATGun::RS_init(PLAYER *player)
{
    PLAYERcameraManager::RS_init(player);
    last_active_kind = PLAYER_CAMERA_COCKPIT;
}

void PLAYERcamManATATGun::RS_createTargetFinder()
{
    can_chase = 0;
}

float PLAYERcamManATATGun::RS_getSpeedFactor()
{
    RS_getPlayer()->RS_getSpeedFactor();
}

float PLAYERcamManATATGun::RS_playerGetDistance()
{
    return distance;
}

// A player at a gun only has the view from the gun, whatever kind is asked for.
void PLAYERcamManATATGun::RS_startCamera(int, float, int)
{
    RS_changeCamera(PLAYER_CAMERA_COCKPIT, 0.0f);
}

OBJaTATGunPlayer *OBJaTATGunPlayer::RS_create(int object_type)
{
    return new OBJaTATGunPlayer(object_type);
}

// Removes a player at the gun of an AT-AT: its sound, the player's things, the gun's things, then the laser and the player himself.
void OBJaTATGunPlayer::RS_delete()
{
    AUD::OBJservices &sounds = *this;
    PLAYERcraft *craft = this;

    sounds.RS_setSoundOn(0);
    craft->RS_free();
    OBJaTATGun::RS_free();
    craft->RS_freeModel();
    if (laser)
        delete laser;
    delete this;
}

void OBJaTATGunPlayer::RS_applyVelocity()
{
    RS_moveByVelocity(1, frame_seconds);
}

// A laser that hits the gun only shows, but does no harm to the player.
int OBJaTATGunPlayer::RS_handleMessage(Message *message)
{
    if (message->type == MESSAGE_LASER_HIT) {
        RS_getObject()->RS_showHit(message);
        return -1;
    }
    return RS_playerHandleMessage(message, 0, 0);
}

void OBJaTATGunPlayer::RS_draw(int)
{
}

// Puts a player's gun on an AT-AT that the computer controls, or on none (-1). The one that it was on gets its own gun back.
void OBJaTATGunPlayer::RS_setWalker(int walker_handle, int craft_after_gun)
{
    OBJaTATAI *old_walker = dynamic_cast<OBJaTATAI *>(RS_getWalker());
    if (old_walker)
        RS_atatSetGunner(old_walker, -1, 0);

    this->walker_handle = walker_handle;
    if (walker_handle != -1) {
        OBJaTATAI *walker = dynamic_cast<OBJaTATAI *>(RS_handleToObject(walker_handle));

        if (walker) {
            PLAYERcraft *craft = this;
            RS_atatSetGunner(walker, craft->player, craft_after_gun);
        } else {
            this->walker_handle = -1;
        }
    }
}

// Keeps where the AT-AT with a player's gun is on its path, as long as it follows it.
void OBJaTATGunPlayer::RS_keepWalkerPlace()
{
    if (RS_getWalker()) {
        AIMOVE *move = dynamic_cast<AIMOVE *>(RS_getWalker());

        if (move && move->control == 0) {
            Path *path = move->path;

            if (path) {
                walker_l3d_line = path->l3d_line;
                walker_distance = path->distance;
                walker_speed = path->speed;
            }
        }
    }
}

// The player at the gun of an AT-AT has no health left: he falls (PLAYER_FALLS), unless he is destroyed already or in a camera shot, and is destroyed
// at once. message: what has hit him, may be 0.
void OBJaTATGunPlayer::RS_die(Message *message, int)
{
    if (RS_playerStateGet(&player_state) != PLAYER_IS_DESTROYED && RS_playerStateGet(&player_state) != PLAYER_IN_SHOT) {
        RS_playerStateSet(&player_state, PLAYER_FALLS);
        RS_setDamageState(DAMAGE_DESTROYED_AT_ONCE);

        const GroundHit *hit = 0;

        if (message)
            hit = message->hit;
        RS_destroy(hit, message);
    }
}

void OBJaTATGunPlayer::RS_updateDeath(float seconds)
{
    PLAYER::RS_updateDeath(seconds);
    RS_updateMovement(seconds);
}

// Does what all crafts do, then takes the AT-AT away and makes a new one from its level data. That one goes on where the old one was on its line.
void OBJaTATGunPlayer::RS_endDeath()
{
    PLAYER::RS_endDeath();
    if (walker_l3d_obj) {
        L3DlinePart *line_part = walker_l3d_obj->RS_getLinePart();

        if (line_part && walker_l3d_line) {
            LinePlace place;

            RS_linePlaceInit(&place, static_cast<L3Dline *>(walker_l3d_line));
            line_part->line = walker_l3d_line->number;
            line_part->start = walker_distance / place.RS_getLength();
        }
    }
    RS_objectRemoveByHandle(walker_handle);
    RS_objectCreateFromRecord(walker_l3d_obj);
    walker_handle = -1;
}

void OBJaTATGunPlayer::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, "player_atat_engine_int");
    else
        RS_eventTurnOffAtObject(*this, "player_atat_engine_int");
}

void OBJaTATGunPlayer::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(sound_object, "player_atat_laser_int");
}
