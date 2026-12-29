// The classes WPNseekerBall and OBJseekerBall.

class type_info;
#pragma implementation "WPNseekerBall"
#pragma implementation "OBJseekerBall"

#include "audio/events.h"
#include "characters/character.h"
#include "objects/object.h"

extern const NodeNames seeker_ball_node_names;
extern const LaserParams seeker_ball_laser_params;
extern const LaserShotParams seeker_ball_shot_params;
extern const float seeker_ball_aim_limit;

WPNCtrlBase *WPNseekerBall::RS_getWeapon(int index)
{
    return &laser;
}

void OBJseekerBall::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the training ball: the craft itself and its laser.
void OBJseekerBall::RS_init()
{
    WPNCtrlLaser &laser = this->laser;
    const float start_speed = 0.0f;

    object_flags |= OBJECT_NO_LOCK_ON;
    node_names = &seeker_ball_node_names;
    OBJcraft::RS_init();

    RS_setOwner(this);
    RS_laserSetSettings(&laser, &seeker_ball_laser_params, &seeker_ball_shot_params, &seeker_ball_aim_limit);
    laser.weapon_type = WEAPON_ID_SMALL_LASER;
    RS_laserSetMuzzle(&laser, 0);

    RS_setSoundOn(1);
    last_speed = start_speed;
    sound_speed = 1.0f;
}

// Switches off its sound, frees its weapons and runs the shared version.
void OBJseekerBall::RS_free()
{
    RS_setSoundOn(0);
    RS_weaponsRelease(*this);
    OBJcraft::RS_free();
}

// Updates the training ball for one frame: its laser as long as it has health left, and its sound when it begins to move fast.
void OBJseekerBall::RS_update()
{
    if (health > 0)
        RS_weaponsUpdate(*this);

    float speed = transform.speed;
    if (speed > sound_speed && last_speed < sound_speed)
        RS_eventPlayAtObject(*this, "seaker_ball_move");
    last_speed = speed;
}

extern "C" {

void RS_seekerBallSetEngineEffect(OBJseekerBall *object, int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*object, "seaker_ball_engine");
    else
        RS_eventTurnOffAtObject(*object, "seaker_ball_engine");
}

}

void OBJseekerBall::RS_playWeaponSound(int weapon, void *sound_object, int)
{
    if (weapon == 0)
        RS_eventPlayAtPlace(sound_object, "seaker_ball_laser");
}

int OBJseekerBall::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "seaker_ball_xplo");
    return 1;
}

// Sets up the AI of the training ball: as for all ships, and it hovers near its place from the start.
void OBJseekerBallAI::RS_initFromLevel(void *record)
{
    OBJseekerBallAI::RS_initCraftAI(record);

    AIMOVE &ai = *this;
    RS_aiMoveWake(&ai, 1);
    if (free_roaming)
        free_roaming->RS_startHoverNear();
}
