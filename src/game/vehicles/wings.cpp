// The class WINGsimple.

class type_info;
#pragma implementation "WINGsimple"
#pragma implementation "WINGbase"

#include "graphics/view.h"
#include "objects/object.h"
#include "objects/object_table.h"
#include "weapons/bomb.h"
#include "weapons/light_saber.h"
#include "weapons/weapon_frame.h"

// The effects of wings that open and close: none, except for the ships that have their own.
void WINGsimple::RS_playOpenEffect()
{
}

// The effects of wings that open and close: none, except for the ships that have their own.
void WINGsimple::RS_playCloseEffect()
{
}

WINGsimple::WINGsimple(int is_open, float open_time, float close_time)
{
    this->open_time = open_time;
    this->close_time = close_time;
    wing_position = is_open ? 1.0f : 0.0f;
    is_wing_changed = 1;
    wing_speed = 0.0f;
}

// Starts to open the wings, unless they are open, and plays the effect for it.
void WINGsimple::RS_openWings()
{
    if (wing_position != 1.0f)
        wing_speed = 1.0f / open_time;
    RS_playOpenEffect();
}

// Starts to close the wings, unless they are closed, and plays the effect for it.
void WINGsimple::RS_closeWings()
{
    if (wing_position != 0.0f)
        wing_speed = -1.0f / close_time;
    RS_playCloseEffect();
}

// Opens the wings at once.
void WINGsimple::RS_setWingsOpen()
{
    wing_position = 1.0f;
    wing_speed = 0.0f;
    is_wing_changed = 1;
}

// Closes the wings at once.
void WINGsimple::RS_setWingsClosed()
{
    wing_position = 0.0f;
    wing_speed = 0.0f;
    is_wing_changed = 1;
}

// Whether the wings are all the way open.
int WINGsimple::RS_areWingsOpen()
{
    return wing_position == 1.0f;
}

// Whether the wings are all the way closed.
int WINGsimple::RS_areWingsClosed()
{
    return wing_position == 0.0f;
}

// Whether the wings are opening or open.
int WINGsimple::RS_areWingsOpening()
{
    return wing_speed != 0.0f ? wing_speed > 0.0f : wing_position == 1.0f;
}

// Whether the wings are closing or closed.
int WINGsimple::RS_areWingsClosing()
{
    return wing_speed != 0.0f ? wing_speed < 0.0f : wing_position == 0.0f;
}

// How far the wings are open, from 0 to 1.
float WINGsimple::RS_getWingPosition()
{
    return wing_position;
}

// Moves the wings for one frame. A change that was made at once is only passed on to the model.
void WINGsimple::RS_updateWings(float frame_time)
{
    if (wing_speed != 0.0f || is_wing_changed) {
        RS_poseWings(wing_position);
        if (!is_wing_changed) {
            wing_position += wing_speed * frame_time;
            if (wing_position < 0.0f) {
                wing_speed = 0.0f;
                wing_position = 0.0f;
            } else if (wing_position > 1.0f) {
                wing_speed = 0.0f;
                wing_position = 1.0f;
            }
        } else {
            is_wing_changed = 0;
        }
    }
}

// Loads what the weapons need, for a level.
void RS_weaponSystemInit()
{
    fn_7F313054();
    RS_lasersInit(RS_viewGetCount());
    RS_lightSabersInit();
    RS_stunShotsInit();
    RS_bombsLoadTextures();
    RS_protonTorpedoesInit();
    RS_concussionMissilesInit();
    RS_rocketsResetCount();
    RS_timedShotsInit();
}

// Frees what the weapons have loaded for a level.
void RS_weaponSystemFree()
{
    RS_timedShotsFree();
    RS_lightSabersFree();
    RS_lasersFree();
    RS_stunShotsFree();
    RS_protonTorpedoesFree();
    RS_concussionMissilesFree();
}

// Updates everything that was fired for one frame: lasers, bombs, rockets, and what belongs to the light sabers, the stun guns and the sonic mines.
void RS_weaponSystemUpdate(float seconds)
{
    RS_objectUpdateAllOfType(GRP_LASERS, seconds);
    RS_objectUpdateAllOfType(GRP_BOMBS, seconds);
    RS_objectUpdateAllOfType(GRP_ROCKETS, seconds);
    RS_objectUpdateAllOfType(GRP_LASER_OBJECTS, seconds);
    RS_lightSabersUpdateNoise(seconds);
    RS_stunTrailsUpdate(seconds);
    RS_timedShotsUpdate(seconds);
}
