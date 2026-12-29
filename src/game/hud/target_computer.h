#ifndef TARGET_COMPUTER_H
#define TARGET_COMPUTER_H

// The targeting computers: each player's aims at objects and locks rockets on them.

#include "hud/hud_switches.h"
#include "hud/hud.h"
#include "models/model.h"
#include "objects/object_table.h"
#include "weapons/weapon.h"

enum { MAX_TARGET_LOCKS = 32, MAX_TARGET_PICKS = 8 };

// Its pictures.
enum {
    TARGET_IMAGE_ARROW_TOP, // hud_lckarw_t
    TARGET_IMAGE_ARROW_RIGHT, // hud_lckarw_r
    TARGET_IMAGE_ARROW_BOTTOM, // hud_lckarw_b
    TARGET_IMAGE_ARROW_LEFT, // hud_lckarw_l
    TARGET_IMAGE_LOCK_S, // hud_lock_s
    TARGET_IMAGE_LOCK_SS, // hud_lock_ss
    TARGET_IMAGE_CROSS_L, // hud_cross_l
    TARGET_IMAGE_CROSS_S, // hud_cross_s
    TARGET_IMAGE_LOCK_L, // hud_lock_l
    TARGET_IMAGE_LOCK_S_2, // hud_lock_s again
    TARGET_IMAGE_CROSS_LL, // hud_cross_ll
    TARGET_IMAGE_CROSS_RL, // hud_cross_rl
    TARGET_IMAGE_COUNT
};

// The kinds of locks.
enum {
    TARGET_LOCK_NORMAL = 0,
    TARGET_LOCK_CHOSEN = 1, // the one that the player aims at now
    TARGET_LOCK_WAITING = 2 // the others, while there is a chosen one
};

// A rocket will go to this target. One object can have several of them.
struct TargetLock {
    WeaponTarget target;
    unsigned char unk_8[0x10 - 0x8];
    float marker_time; // 1 to 0: while the marker around the target gets smaller
    unsigned char unk_14;
    unsigned char index;
    unsigned char kind;
    unsigned char unk_17;
};

struct TargetComputer {
    int is_on;
    int mode; // TARGET_COMPUTER_... (hud_switches.h)
    int target_type; // type of the objects that it aims at, see WObject::types
    int skips_frame; // not drawn in the next frame
    int has_aim; // the next three were set in this frame
    Vec3 aim_start;
    Vec3 aim_direction;
    float aim_distance;
    int has_far_place;
    Vec3 far_place; // what the crosshair is on; RS_targetCompDraw sets it as well, for a player on foot
    int has_transform;
    Transform transform; // used instead of the player's
    int has_target;
    WeaponTarget target;
    float lock_delay; // until the next lock
    int picks[MAX_TARGET_PICKS]; // handles of the objects next to the aim, the nearest first
    int pick_count;
    int unk_bc; // UNUSED: always 0
    // Each of the fades goes to 1 or 0, as the flag next to it says.
    float charged_fade; // 1: the crosshair has the color for a charged weapon
    int is_charged; // the ion cannon or the stun gun is charged, or nearly
    float bomb_cross_fade; // of the cross on the place where a bomb would fall; the crosshair fades out meanwhile
    int shows_bomb_cross;
    int hides_bomb_cross; // there is no such place now
    Vec3 bomb_cross_place; // that place
    float lock_mode_fade; // of the sight that is shown instead of the crosshair in lock_mode
    int is_hidden; // the crosshair, the cross for bombs and the markers of the locks are hidden
    float shown_fade; // 1 when these can be seen
    int has_tap; // a single shot is waiting: then the crosshair is hidden
    float tap_fade; // 1 when the crosshair can be seen
    int hides_f4; // either of the two hides the crosshair of a player on foot. UNUSED: this one is always 0
    int hides_on_foot; // there are locks, or he aims towards the camera
    float on_foot_fade; // 1 when the crosshair of a player on foot can be seen
    int shows_players; // where the other players are
    float player_fades[2]; // for each: 0 while it is in the picture, then an arrow points to it
    TargetLock locks[MAX_TARGET_LOCKS];
    unsigned char lock_count;
    unsigned char max_lock_count;
    unsigned char lock_mode; // it only makes locks in this mode, or while its view is on
    PlaceList *lock_order; // of locks, the oldest first
    WeaponTarget lock_targets[MAX_TARGET_LOCKS]; // of the locks, the oldest first; filled by RS_targetCompGetLockTargets
    int damage_per_lock;
    float view_x; // where it aims in the picture below, with the C stick
    float view_y;
    int is_view_on; // the picture that Luke's targeting computer shows
    int draws_in_box; // nothing is drawn outside of the box below
    float view_fade;
    Vec2 box_low; // left and below; -1 to 1
    Vec2 box_high; // right and above
};

// All of them, with their pictures.
struct TargetComputers {
    TargetComputer *computers[2]; // one for each player
    IMGextended images[TARGET_IMAGE_COUNT];
};

extern "C" {

extern TargetComputers target_computers;
extern const char *const target_image_names[TARGET_IMAGE_COUNT]; // the names of their textures
extern unsigned short game_settings[]; // the first one has the flags GAME_SETTING_...
inline int RS_hasSetting(int setting) { return game_settings[0] & setting; } // GAME_SETTING_...
extern HudOffset no_hud_offset; // none: for a picture whose middle is at its place

// Colors for RS_targetCompDraw.
extern Color crosshair_walker_color; // the crosshair for TARGET_COMPUTER_WALKER, green
extern Color target_lock_color; // the markers of the locks: TARGET_LOCK_CHOSEN and _NORMAL
extern Color crosshair_color; // the crosshair for the crafts, the guns and the speeder bike, green
extern Color crosshair_charged_color; // the crosshair when a weapon is charged, blue
extern Color target_sight_color; // the sight that is shown while it makes locks, and the marks of the other players
extern Color target_view_sight_color; // the sight in the targeting computer's view, white
extern Color bomb_cross_color; // the cross on the place where a bomb would fall, magenta
extern Color bomb_cross_panel_color; // the same cross in the picture of the targeting display (RS_targetCompDrawBombCross)
extern Color target_view_lock_color; // TARGET_LOCK_NORMAL while the targeting computer's view is on, white
extern Color target_waiting_lock_color; // TARGET_LOCK_WAITING
extern Color crosshair_on_foot_color; // the crosshair of a player on foot, green

int RS_placeListFirst(const PlaceList *list); // the first place in use, or NO_INDEX
int RS_placeListNext(const PlaceList *list, int place); // the one after it, or NO_INDEX

// Finds the nearest thing on a line. types: the types of the objects that count; hidden_handles: objects that it goes through, may be 0. direction has
// the length 1.
int RS_collideRay(const Vec3 *start, const Vec3 *direction, float length, int flags, GroundHit *hit, const int *types, int type_count,
    const int *hidden_handles, int hidden_count);

// Finds out whether a line hits an object.
int RS_rayHitObject(int object_handle, const Vec3 *start, const Vec3 *direction, float length, float radius, int flags,
    GroundHit *hit);

// The first parameter of these is target_computer_switch, which tells whether there are targeting computers.
void RS_targetCompUpdate(TargetComputerSwitch *target_comp, float seconds);
void RS_targetCompUpdateView(int player);
void RS_targetCompDraw(TargetComputerSwitch *target_comp, int player);
int RS_targetCompPickAlongAim(int *handles, const Vec3 *start, const Vec3 *direction, float range, int type); // returns how many
void RS_targetCompTryLock(TargetComputerSwitch *target_comp, int player, int object_handle, int point);
void RS_targetCompSetMaxLocks(TargetComputerSwitch *target_comp, int player, unsigned int count);
void RS_targetCompSetTapFlag(TargetComputerSwitch *target_comp, int player, int has_tap, int is_at_once); // is_at_once: without a fade
void RS_targetCompSetLockMode(TargetComputerSwitch *target_comp, int player, int lock_mode);
int RS_targetCompGetAimPlace(TargetComputerSwitch *target_comp, int player, Vec3 *place); // the place that he aims at; returns 0 if there is none
void RS_targetCompSetDamagePerLock(TargetComputerSwitch *target_comp, int player, int damage);
void RS_targetCompClearLocks(TargetComputerSwitch *target_comp, int player);
int RS_targetCompTakeLocks(TargetComputerSwitch *target_comp, int player, WeaponTarget *targets, int room); // returns how many
void RS_targetCompRemoveLock(TargetComputerSwitch *target_comp, int player, int lock);

int RS_targetCompLocksOn(TargetComputerSwitch *target_comp, int player, int object_handle); // how many there are on it
void RS_targetCompAddLock(TargetComputerSwitch *target_comp, int player, int object_handle, int point, int kind);
void RS_targetCompTurnOff(TargetComputerSwitch *target_comp, int player);
int RS_targetCompIsOn(TargetComputerSwitch *target_comp, int player); // whether it is on
void RS_targetCompInit(TargetComputerSwitch *target_comp); // makes one for each player
void RS_targetCompFree(TargetComputerSwitch *target_comp);
void RS_targetCompRemoveLocksOn(TargetComputerSwitch *target_comp, int player, int object_handle); // removes all locks on an object
void RS_targetCompAddWaitingLock(TargetComputerSwitch *target_comp, int player, const WeaponTarget *target); // adds a lock that is not the chosen one
void RS_targetCompSetLockKind(TargetComputerSwitch *target_comp, int player, int object_handle, int kind); // changes the kind of the locks on an object
const WeaponTarget *RS_targetCompGetChosenTarget(TargetComputerSwitch *target_comp, int player); // the target of the chosen lock, or 0
const WeaponTarget *RS_targetCompGetLockTargets(TargetComputerSwitch *target_comp, int player, int *count); // the targets of all locks
int RS_targetCompHasViewLocks(TargetComputerSwitch *target_comp, int player); // whether there are locks that were made in the view
void RS_targetCompSetCrosshairPlace(TargetComputerSwitch *target_comp, int player, const Vec3 *place); // the crosshair is on this place; 0: no longer
void RS_targetCompSetAimTransform(TargetComputerSwitch *target_comp, int player, const Transform *transform); // it aims from here; 0: from the player
void RS_targetCompMoveBombCross(TargetComputerSwitch *target_comp, int player, const Vec3 *place); // where the cross is; 0: hides it
void RS_targetCompShowBombCross(TargetComputerSwitch *target_comp, int player, int is_on); // whether that cross is there at all
void RS_targetCompDrawBombCross(TargetComputerSwitch *target_comp, int player); // draws that cross
void RS_targetCompSetCharged(TargetComputerSwitch *target_comp, int player, int is_on); // the crosshair shows by its color that the ion cannon or the stun gun is charged
void RS_targetCompSetHidden(TargetComputerSwitch *target_comp, int player, int is_hidden, int is_at_once); // hides the crosshair and the markers of the locks
void RS_targetCompDrawInBox(TargetComputerSwitch *target_comp, int player); // draws it in its box
void RS_targetCompShowPlayers(TargetComputerSwitch *target_comp, int player); // shows where the other players are; -1: to all players

// The targeting displays of the cockpits; the first parameter is target_display_switch.
const Vec2 *RS_targetDisplayGetCorners(TargetDisplaySwitch *displays, int player); // the display's four corners on the screen, or 0 if it isn't shown
int RS_targetDisplayIsMoving(TargetDisplaySwitch *displays, int player); // whether it is still coming up or going away
int RS_targetDisplayIsLocking(TargetDisplaySwitch *displays, int player); // whether locks are made in it
}

// Draws a picture on a place of the screen.
inline void RS_drawTargetImage(int image, float x, float y, float scale, const Color *color, float opacity, const Matrix34 *matrix)
{
    if (opacity > 0.0f) {
        HudPlace place;

        place.x = x;
        place.y = y;
        place.scale_y = place.scale_x = scale;
        RS_hudSetRelativePlace(&place);
        RS_hudElementDraw(&target_computers.images[image], &no_hud_offset, color, opacity, matrix);
    }
}

// Removes a lock and numbers the others on its target again.
inline void RS_removeLock(int player, int lock)
{
    TargetComputer *computer = target_computers.computers[player];
    u16 index = 0;
    WeaponTarget target = computer->locks[lock].target;

    RS_placeListGiveBack(computer->lock_order, lock);
    computer->lock_count--;

    for (lock = RS_placeListFirst(computer->lock_order); lock != NO_INDEX; lock = RS_placeListNext(computer->lock_order, lock)) {
        if (target.object_handle == computer->locks[lock].target.object_handle && target.RS_getPoint() == computer->locks[lock].target.point)
            computer->locks[lock].index = index++;
    }
}

#endif
