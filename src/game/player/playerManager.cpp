#include "characters/character.h"
#include "level_data/level_data.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "weapons/weapon.h"

// Gives a player the object that he controls, or none. The level data of the place where he starts counts as the data of that object, so
// that scripts find it.
void PLAYERinfo::RS_setObject(R3Object *new_object)
{
    next_type = PLAYER::PLAYER_TYPE_COUNT;
    object = new_object;
    if (new_object) {
        player = dynamic_cast<PLAYER *>(new_object);
        player_craft = dynamic_cast<PLAYERcraft *>(new_object);
        player_actor = dynamic_cast<PLAYERactor *>(new_object);
        object_handle = new_object->handle;

        L3DplayerStart *first_start = RS_findPlayerStartPosition();
        if (first_start)
            RS_l3dAddObject(first_start, object_handle);
        if (start && start != first_start)
            RS_l3dAddObject(start, object_handle);
        player->RS_setOtherL3dObject(first_start);
        player->RS_setL3dObject(first_start == start ? 0 : start);
        current_type = player->type;
    } else {
        player = 0;
        player_craft = 0;
        player_actor = 0;
        object_handle = -1;
    }
}

// Sets where a player starts again after he was shot down.
void PLAYERinfo::RS_setRestart(L3Dobject *l3d_obj)
{
    restart_l3d_obj = l3d_obj;
    if (l3d_obj) {
        Transform place;
        RS_transformReset(&place);
        RS_l3dGetTransform(&place, l3d_obj);
        RS_setRestartPlace(place);
        if (l3d_obj->object_class == L3D_CLASS_RESTART) {
            int carrier = static_cast<L3Drestart *>(l3d_obj)->carrier;
            if (carrier)
                restart_carrier = RS_l3dFromHandle(carrier);
        }
    }
}

// Keeps what a player has and where he is, so that he can get it back later. He has to be alive for it, if is_always is 0.
int PLAYERinfo::RS_saveState(PlayerSavedState *state, int is_always, int with_weapons)
{
    state->RS_reset(with_weapons);
    if (!is_always && (RS_playerStateGet(&player->player_state) == PLAYER_FALLS || RS_playerStateGet(&player->player_state) == PLAYER_IS_DESTROYED))
        return 0;

    state->place = *player->RS_getTransform();
    if (player_craft)
        state->has_droid = player_craft->RS_hasDroid();
    state->health = player->RS_getHealth();
    if (player_craft)
        state->can_repair = player_craft->RS_canRepair();
    if (player_actor && with_weapons) {
        for (unsigned int type = 0; type < ACTOR_WEAPON_COUNT; type++) {
            state->amounts[type] = player_actor->RS_playerGetAmmo(type);
            state->has_weapon[type] = player_actor->RS_hasWeapon(type);
        }
    }
    if (player_craft || (player_actor && with_weapons)) {
        unsigned int slot;

        for (slot = 0; slot < PLAYER_WEAPON_SLOTS; slot++)
            state->shots[slot] = -1;
        for (slot = 0; slot < PLAYER_WEAPON_SLOTS; slot++) {
            WPNPlayerBase *weapon = player->RS_getWeapon(slot);
            if (weapon) {
                WPNplayerSecondary *secondary = dynamic_cast<WPNplayerSecondary *>(weapon);
                if (secondary)
                    state->shots[slot] = secondary->ammo;
            }
        }
    }
    state->is_saved = 1;
    return 1;
}

// Gives a player back what RS_saveState has kept. parts says what of it, see PLAYER_STATE_POSITION.
void PLAYERinfo::RS_restoreState(PlayerSavedState *state, int parts)
{
    if (parts & PLAYER_STATE_POSITION)
        player->RS_setPosition(state->place.position);
    if (parts & PLAYER_STATE_PLACE) {
        Matrix34 matrix;
        Mtx43ToMtxScaled(&state->place, matrix);
        player->RS_setRotationFromMatrix(matrix);
    }
    if (parts & PLAYER_STATE_VELOCITY)
        player->RS_setVelocityAndSpeed(state->place.velocity, state->place.speed);
    if (parts & PLAYER_STATE_WEAPONS) {
        player->RS_setHealth(state->health);
        if (player_craft) {
            player_craft->RS_setHasDroid(state->has_droid);
            player_craft->RS_setCanRepair(state->can_repair);
        }
        for (unsigned int slot = 0; slot < PLAYER_WEAPON_SLOTS; slot++) {
            if (state->shots[slot] != -1) {
                WPNPlayerBase *weapon = player->RS_getWeapon(slot);
                if (weapon) {
                    WPNplayerSecondary *secondary = dynamic_cast<WPNplayerSecondary *>(weapon);
                    if (secondary)
                        secondary->ammo = state->shots[slot];
                }
            }
        }
        if (player_actor) {
            for (unsigned int type = 0; type < ACTOR_WEAPON_COUNT; type++) {
                player_actor->RS_playerSetAmmo(type, state->amounts[type]);
                if (state->has_weapon[type])
                    player_actor->RS_addWeaponType((OBJcharacterWeapon::WEAPON_TYPE)type, state->amounts[type]);
            }
        }
    }
    state->is_saved = 0;
}

// Takes the object that a player controls out of the level. What he had is kept for when he gets such a craft again.
void PLAYERinfo::RS_removeObject()
{
    if (player) {
        if (start && object_handle != -1)
            RS_l3dRemoveObject(start, object_handle);
        if (RS_handleResolve(object_handle)) {
            RS_saveState(&states[RS_getStateType(player->type)], 0, player->type != PLAYER::PLAYER_TYPE_TAUNTAUN);
            RS_objectRemoveByHandle(object_handle);
        }
    }
    RS_setObject(0);
}

// Gives the place where a player starts again: it can be on something that moves.
inline void RS_getRestartPlace(const PLAYERinfo *info, Transform *result)
{
    *result = info->restart;
    if (info->restart_carrier) {
        int handle = RS_recordObjectIterFirst(info->restart_carrier, 0);
        if (handle != -1) {
            WObject *carrier = RS_handleResolve(handle);
            if (carrier)
                result->position = carrier->transform.position;
        }
    }
}

// Puts a player somewhere, or if place is 0 to where he starts again. If on_ground is set, what walks is put upright and onto the ground, and so is a
// craft whose config has keeps_to_ground but not hovers.
void PLAYERinfo::RS_setPlace(const Transform *new_place, int resets_player, int resets_cameras, int on_ground)
{
    Transform place;

    if (new_place) {
        place = *new_place;
    } else {
        RS_getRestartPlace(this, &place);
    }

    if (on_ground
        && (player->RS_getConfig()->walks || (player->RS_getCraftConfig() && player->RS_getCraftConfig()->keeps_to_ground
                                              && !player->RS_getCraftConfig()->hovers))) {
        place.rotation[1] = player->RS_getUpTransform()->rotation[1];
        RS_transformStraightenAround(&place, 1);
        place.position.u.values[1] = RS_playerGetGroundHeight(&place.position, 0, player->RS_getConfig()->walks) + 0.05;
    }
    player->RS_setPositionFromTransform(place);
    player->RS_setRotationFromTransform(&place);
    if (resets_player)
        player->RS_resetValues(PLAYER_RESET_SPEED, PLAYER_RESET_KEEPS_REST);
    if (resets_cameras)
        player->RS_getCameraManager()->RS_restart(0);

    if (player_actor) {
        player_actor->RS_getCharacter()->RS_resetLegs();
    } else {
        LegIK *legs = dynamic_cast<LegIK *>(object);
        if (legs) {
            legs->last_height = object->transform.position.u.values[1];
            legs->height_offset = 0.0f;
        }
    }
}

// Prepares a player for his start, in the levels that ask for it: he may start without some of his controls.
void PLAYERinfo::RS_setUpStart()
{
    int start_kind = player_lock_settings[player->player];

    if (start_kind != -1) {
        switch (start_kind) {
        case 0:
            player->RS_getInput()->RS_setMask(BUTTON_TARGETING, 0);
            RS_playerSetTargetLocking(player, 0);
            break;
        case 1:
            RS_playerSetTargetLocking(player, 0);
            break;
        case 2:
            RS_playerSetTargetLocking(player, 1);
            break;
        }
    }
}
