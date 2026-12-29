// The classes OBJsdIonCannon, OBJturret, OBJTurretLaser, OBJTurretWeapons, SDTurretWeapons and more.

class type_info;
#pragma implementation "OBJsdIonCannon"
#pragma implementation "OBJTurretWeapons"
#pragma implementation "SDTurretWeapons"
#pragma implementation "OBJturret"
#pragma implementation "OBJTurretLaser"
#pragma implementation "OBJsdIonCannonAI"

#include "audio/events.h"
#include "characters/character.h"
#include "cutscene/cutscene.h"
#include "effects/effect.h"
#include "effects/laser_blast.h"
#include "globals.h"
#include "math_asm.h"
#include "models/model.h"
#include "movie/video.h"
#include "objects/object.h"
#include "vehicles/sd_ion_cannon.h"

extern const NodeNames sd_ion_cannon_node_names;
extern const LaserParams star_destroyer_turret_laser_params;
extern const SalvoShotParams star_destroyer_turret_shot_params;
extern const float star_destroyer_turret_aim_limit;

// RS_update of the laser of a turret: fires the shots of its salvo that are due, draws the flash of a shot and moves the parts of the model that recoil.
void OBJTurretLaser::RS_update()
{
    unsigned char muzzle = next_muzzle;

    RS_laserSalvoUpdate(this);
    if (is_stopped)
        return;

    unsigned char has_fired = this->has_fired ? 1 : 0;
    Transform place;
    if (has_fired && has_blast && RS_laserGetMuzzleTransform(this, &place)) {
        int color = RS_laserBlastGetColor(shot.color);
        if (color != LASER_BLAST_COLOR_COUNT) {
            if (current_game->has_no_landscape)
                RS_laserBlastAdd(color, &place.position, 200, 8.0f, 3000.0f);
            else
                RS_laserBlastAdd(color, &place.position, 200, 2.0f, 400.0f);
        }
    }

    if (handler && recoils) {
        if (has_fired)
            RS_muzzleStartRecoil(&recoils[muzzle]);
        for (unsigned char i = 0; i < muzzle_count; i++)
            RS_muzzleUpdateRecoil(&recoils[i], *handler, recoil_parts[i], frame_seconds, 2.0f);
    }
}

// Turns the two moving parts of a turret's model to where it points now. Changes below half a degree are left out, unless is_forced.
void OBJturret::RS_updateModel(int is_forced)
{
    if (is_destroyed)
        return;

    float turn = this->turn;
    if (is_forced || RS_abs(turn - shown_turn) > 0.0087266463f || RS_abs(pitch - shown_pitch) > 0.0087266463f) {
        shown_pitch = pitch;
        shown_turn = turn;
        RS_simaSetPart(*this, turn_part,
            has_turn_from_zero ? RS_remainder(turn + 6.2831855f, 6.2831855f) : turn);
        RS_simaSetPart(*this, pitch_part,
            has_pitch_from_zero ? RS_remainder(pitch * pitch_factor + 6.2831855f, 6.2831855f)
                                        : pitch * pitch_factor);
    }
    RS_simaUpdateModel(*this);
}

inline void RS_turretSetUp(OBJturret *turret, int turn_part, int pitch_part, int is_destroyed)
{
    turret->has_turn_from_zero = 1;
    turret->turn_part = turn_part;
    turret->has_pitch_from_zero = 0;
    turret->pitch_part = pitch_part;
    turret->turn = turret->shown_turn = 0.0f;
    turret->pitch = turret->shown_pitch = 0.0f;
    turret->min_turn = -3.1415927f;
    turret->max_turn = 3.1415927f;
    turret->turn_speed = 1.5707964f;
    turret->min_pitch = -3.1415927f;
    turret->max_pitch = 3.1415927f;
    turret->pitch_speed = 1.5707964f;
    turret->pitch_factor = 1.0f;
    turret->is_destroyed = is_destroyed;
    RS_objectAddType(turret, GRP_AI_AVOID);
    turret->object_flags |= OBJECT_HAS_DESTROYED_MODEL;
}

// Sets up an ion cannon of a star destroyer. It can turn 90 degrees to each side, and its motor is heard until it is destroyed.
void OBJsdIonCannon::RS_init()
{
    node_names = &sd_ion_cannon_node_names;
    RS_initWeapons(this);
    RS_getWeapon(0)->RS_setDamage(10);
    RS_turretSetUp(this, 8, 9, 0); // the parts of its model that turn it and move it up and down
    min_turn = -1.5707964f;
    max_turn = 1.5707964f;
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_eventTurnOnAtObject(*this, "stardestroyer_ion_gun_motor");
}

OBJsdIonCannonAI::OBJsdIonCannonAI(int type) : OBJsdIonCannon(type), AIturret(this)
{
}

int OBJsdIonCannonAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// The laser of a turret gets its owner. With recoil it also needs the parts of the turret's model.
void OBJTurretLaser::RS_setOwner(R3Object *owner)
{
    WPNCtrlSalvoLaser::RS_setOwner(owner);
    if (recoil_parts)
        handler = dynamic_cast<SIMAhandler *>(this->owner);
    else
        handler = 0;
}

// Constructor of the laser of all turrets.
OBJTurretLaser::OBJTurretLaser(WPNbasic *weapons, int index, int muzzle_count, const int *muzzles, const int *new_recoil_parts,
                               int new_has_blast)
    : WPNCtrlSalvoLaser(weapons, index, muzzle_count, muzzles)
{
    recoil_parts = new_recoil_parts;
    if (recoil_parts)
        recoils = new LaserMuzzle[this->muzzle_count];
    else
        recoils = 0;
    handler = 0;
    has_blast = new_has_blast;
}

// Destructor of the laser of all turrets.
OBJTurretLaser::~OBJTurretLaser()
{
    delete[] recoils;
}

WPNCtrlBase *OBJTurretWeapons::RS_getWeapon(int index)
{
    return &laser;
}

// Turns a turret to the side to this angle at once, as far as it can turn.
void OBJturret::RS_setTurn(float angle)
{
    turn = RS_remainder(angle, 6.2831855f);
    if (turn > 3.1415927f)
        turn -= 6.2831855f;
    if (turn < -3.1415927f)
        turn += 6.2831855f;

    if (turn < min_turn)
        turn = min_turn;
    else if (turn > max_turn)
        turn = max_turn;
}

// Points a turret up or down at this angle at once, as far as it can.
void OBJturret::RS_setPitch(float angle)
{
    pitch = RS_remainder(angle, 6.2831855f);
    if (pitch > 3.1415927f)
        pitch -= 6.2831855f;
    if (pitch < -3.1415927f)
        pitch += 6.2831855f;

    if (pitch < min_pitch)
        pitch = min_pitch;
    else if (pitch > max_pitch)
        pitch = max_pitch;
}

// Gives a turret the values that all of them begin with: it can turn all the way round, and 90 degrees in a second. turn_part and
// pitch_part are the parts of its model that show how it stands.
void OBJturret::RS_init(int turn_part, int pitch_part, int is_destroyed)
{
    has_turn_from_zero = 1;
    this->turn_part = turn_part;
    has_pitch_from_zero = 0;
    this->pitch_part = pitch_part;
    turn = shown_turn = 0.0f;
    pitch = shown_pitch = 0.0f;
    min_turn = -3.1415927f;
    max_turn = 3.1415927f;
    turn_speed = 1.5707964f;
    min_pitch = -3.1415927f;
    max_pitch = 3.1415927f;
    pitch_speed = 1.5707964f;
    pitch_factor = 1.0f;
    this->is_destroyed = is_destroyed;
    RS_objectAddType(this, GRP_AI_AVOID);
    object_flags |= OBJECT_HAS_DESTROYED_MODEL;
}

// Releases the model of a turret that is removed from the level.
void OBJturret::RS_delete()
{
    if (model_handle)
        RS_modelInstanceRemove(model_handle);
}

// Turns a turret to the side towards an angle for one frame, no faster than it can.
void OBJturret::RS_turnTowards(float angle)
{
    if (is_destroyed)
        return;

    angle = RS_remainder(angle, 6.2831855f);
    if (angle > 3.1415927f)
        angle -= 6.2831855f;
    if (angle < -3.1415927f)
        angle += 6.2831855f;

    if (angle < min_turn)
        angle = min_turn;
    else if (angle > max_turn)
        angle = max_turn;

    float change = angle - turn;
    if (RS_abs(change) > turn_speed * frame_seconds)
        change = change < 0.0f ? -turn_speed * frame_seconds : turn_speed * frame_seconds;
    RS_setTurn(turn + change);
}

// Moves a turret up or down towards an angle for one frame, no faster than it can.
void OBJturret::RS_pitchTowards(float angle)
{
    if (is_destroyed)
        return;

    angle = RS_remainder(angle, 6.2831855f);
    if (angle > 3.1415927f)
        angle -= 6.2831855f;
    if (angle < -3.1415927f)
        angle += 6.2831855f;

    if (angle < min_pitch)
        angle = min_pitch;
    else if (angle > max_pitch)
        angle = max_pitch;

    float change = angle - pitch;
    if (RS_abs(change) > pitch_speed * frame_seconds)
        change = change < 0.0f ? -pitch_speed * frame_seconds : pitch_speed * frame_seconds;
    RS_setPitch(pitch + change);
}

// A turret gets a message: it only takes the damage of a hit. Returns the health that it has left.
int OBJturret::RS_handleMessage(Message *message)
{
    RS_showHit(message);
    return health;
}

int OBJturret::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_turretXplo");
    return 1;
}

// A turret is destroyed: it gets the model of a destroyed one, by default the one whose name is that of its own with "destroyed"
// behind it. Returns whether there is such a model.
int OBJturret::RS_setDestroyedModel(const char *model_name)
{
    char name[256];

    is_destroyed = 1;
    if (!model_name) {
        if (!model_handle)
            return 0;
        RS_gsysStrcpy(name, RS_modelInstanceGetName(model_handle));
        RS_gsysStrcat(name, "destroyed");
        model_name = name;
    }
    if (!RS_modelIsLoaded(model_name))
        return 0;
    RS_objectSetModelByName(this, model_name, 0, 0);
    return 1;
}

// Sets up the laser of a turret. Its class only differs in name. The Mon Calamari cruiser has the same for its one weapon.
void SDTurretWeapons::RS_initWeapons(R3Object *owner)
{
    RS_weaponsSetOwner(this, owner);

    WPNCtrlLaser &laser = this->laser;
    RS_laserSalvoSetSettings(&laser, &star_destroyer_turret_laser_params, &star_destroyer_turret_shot_params, &star_destroyer_turret_aim_limit);
    laser.weapon_type = WEAPON_ID_TURRET;
}

// An ion cannon of a star destroyer is removed from the level: its sounds stop, and its weapons and its model are released.
void OBJsdIonCannon::RS_delete()
{
    RS_sdIonCannonRelease(this);
}

void OBJsdIonCannon::RS_update()
{
    RS_weaponsUpdate(*this);
}

void OBJsdIonCannon::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_sdioncannonHit");
    RS_hitPlaySound(message);
}

// An ion cannon of a star destroyer is destroyed: it explodes, which moves along with the ship, and burns from then on. Returns 1.
int OBJsdIonCannon::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_sdioncannonXplo");
    if (last_effect_handle != NO_HANDLE) {
        PDLSystem *effect = PDLManager::RS_getPtrById(last_effect_handle);
        if (effect)
            effect->RS_attachToObject(ship_handle);
    }
    RS_eventPlayFromHitAtObject(this, message, "stardestroyer_ion_gun_xplo");
    RS_eventTurnOffAtObject(*this, "stardestroyer_ion_gun_motor");
    RS_eventTurnOnAtObject(*this, "stardestroyer_ion_gun_burning");
    return 1;
}

// The ion cannon of a star destroyer has fired: starts the sound of the shot.
void OBJsdIonCannon::RS_playWeaponSound(int, void *, int)
{
    RS_eventPlayAtObject(*this, "stardestroyer_ion_gun_shot");
}

OBJsdIonCannonAI *OBJsdIonCannonAI::RS_create(int type)
{
    return new OBJsdIonCannonAI(type);
}

// An ion cannon of a star destroyer with an AI is removed from the level: as OBJsdIonCannon::RS_delete, and then it is deleted.
void OBJsdIonCannonAI::RS_delete()
{
    RS_sdIonCannonRelease(this);
    delete this;
}

// Sets up an ion cannon of a star destroyer that has an AI, for its level data.
void OBJsdIonCannonAI::RS_initFromLevel(void *record)
{
    OBJsdIonCannon::RS_init();
    RS_aiInit(record, AI_SETS_ALL, 0);
    RS_turretSetNodes(*this, 0, 7);
    RS_objectAddType(this, GRP_DESTRUCTIBLE);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
}

// Updates an ion cannon of a star destroyer that has an AI for one frame: its weapons, then its AI.
void OBJsdIonCannonAI::RS_update()
{
    RS_weaponsUpdate(*this);
    RS_aiUpdate(frame_seconds);
}
