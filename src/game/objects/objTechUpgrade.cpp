// The classes OBJtechUpgrade, OBJtechUpgradeAI, OBJhealthPackAI, OBJmpPowerUp, OBJmpPowerUpAI and more.

class type_info;
#pragma implementation "OBJtechUpgrade"
#pragma implementation "OBJtechUpgradeAI"
#pragma implementation "OBJhealthPackAI"
#pragma implementation "OBJmpPowerUp"
#pragma implementation "OBJmpPowerUpAI"
#pragma implementation "OBJgrapplingHookTargetAI"
#pragma implementation "OBJdetonatorChargeAI"
#pragma implementation "PLAYERWeaponManager"
#pragma implementation "OBJhealthPack"
#pragma implementation "OBJgrapplingHookTarget"
#pragma implementation "OBJdetonatorCharge"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "level_data/level_data.h"
#include "math/angle.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_search.h"
#include "objects/object_table.h"
#include "objects/placed_bombs.h"
#include "objects/scroller.h"
#include "objects/tech_upgrade.h"
#include "player/player.h"

extern const int health_pack_user_types[2]; // the object types that can pick it up

inline OBJhealthPack::~OBJhealthPack()
{
}

inline OBJgrapplingHookTarget::~OBJgrapplingHookTarget()
{
}

inline OBJdetonatorCharge::~OBJdetonatorCharge()
{
}

// Updates a tech upgrade of the level data for one frame. It is removed when the level data does not allow it any more.
void OBJtechUpgradeAI::RS_update()
{
    RS_techUpgradeUpdate(this);

    AI &ai = *this;
    if (!RS_l3dCanCreate(ai.l3d_obj))
        RS_objectRemove(this);

    if (flags & OBJECT_REMOVE_LATER) {
        L3Dcommon *common = ai.l3d_obj->RS_getCommon();
        if (common)
            common->flags |= L3D_COMMON_IS_GONE;
    } else {
        RS_aiUpdate(frame_seconds);
        RS_modelInstanceForgetSphere(model_handle);
    }
}

// Updates a health pack: a player who comes near and needs health picks it up. After that it shrinks and goes away.
void OBJhealthPackAI::RS_update()
{
    if (seconds_since_pickup == 0.0f) {
        int handle;
        if (RS_objectFindNearestOfTypes(&handle, 1, &transform, health_pack_user_types) <= 0)
            return;
        R3Object *object = RS_handleToObject(handle);
        if (!object)
            return;
        const Sphere *sphere = object->RS_getSphere();
        if (!sphere)
            return;

        PLAYER *player = player_manager->RS_getOwner(object);
        float max_health = player->RS_playerGetMaxHealth();
        if (RS_vec3Distance(&sphere->center, &transform.position) < reach + sphere->radius
            && player->RS_getHealth() < max_health - 1.0f) {
            seconds_since_pickup += frame_seconds;
            float health = player->RS_getHealth() + max_health * player_manager->health_pack_share;
            health = RS_clamp(health, player->RS_getHealth(), max_health);
            player->RS_setHealth(health);
            RS_eventPlayAtObject(*this, "player_character_collect_amo");
            RS_healthDisplayFlash(&health_display_switch, player->player);

            L3Dobject *l3d_obj = this->l3d_obj;
            L3DpickupPart *part = l3d_obj->RS_getPickupPart();
            if (part && part->pickup_script)
                RS_scriptRunByHandle(l3d_obj->RS_getAddress(part->pickup_script), 1, l3d_obj, player->RS_getObject()->handle);
        }
    } else {
        seconds_since_pickup += frame_seconds;
        if (seconds_since_pickup >= 1.0f)
            RS_objectRemove(this);
        else
            RS_changeTransform().scale = (1.0f - RS_sin(seconds_since_pickup * 1.57079633f)) * 0.5f;
    }
}

// Lets a power-up of a versus mode grow, or shrink until it becomes something else. It also turns around.
void OBJmpPowerUp::RS_animate()
{
    if (growth < 0.0f) {
        growth += frame_seconds * 2.0f;
        if (growth >= 0.0f) {
            RS_objectSetModelByName(this, power_up_model_names[next_kind], 0, 1);
            if (model_handle)
                RS_modelInstanceUseDisplayList(model_handle);
            color = power_up_color;
            other_color = power_up_other_color;
            core_color = power_up_core_color;
            kind = next_kind;
        }
    } else {
        growth += frame_seconds * 2.0f;
        if (growth >= 1.0f)
            growth = 1.0f;
    }
    angle = RS_remainder(angle + frame_seconds * 5.0f, 360.0f);
}

// Draws a power-up: its model as glowing lines that change their color, with thinner lines in the middle of them.
void OBJmpPowerUp::RS_draw(int mode)
{
    if (mode != 2 || kind == POWER_UP_NONE)
        return;

    unsigned char alpha = (unsigned char)(RS_abs(growth) * 255.0f);
    if (!alpha)
        return;

    const Sphere *sphere = RS_getSphere();
    ViewCamera *camera = current_view->camera;
    if (!RS_sphereInView(&sphere->center, sphere->radius, &camera->planes))
        return;

    Matrix34 matrix;
    Matrix34 turn;

    __builtin_memcpy(matrix, camera->facing_matrix, sizeof(Matrix34));

    RS_vec3Distance(&transform.position, &camera->draw_position); // the result
    float size = this->size;
    Vec3 position = transform.position;

    float *y_row = matrix[1];
    float *z_row = matrix[2];
    fn_8003ED14(matrix, size);
    RS_setLastColumn(matrix[0], y_row, z_row, position);
    RS_mtxFromRotY(turn, angle);
    RS_mtxScaleAxes(turn, 1.0f, RS_smoothStep(RS_abs(growth)), 1.0f);
    PSMTXConcat(matrix, matrix, turn);

    float glow = sinf(RS_toRadians(RS_remainder(RS_abs(angle * 0.5f), 180.0f)));

    RS_modelInstanceSetColor(model_handle,
        (unsigned char)(color.r * glow + other_color.r * (1.0f - glow)),
        (unsigned char)(color.g * glow + other_color.g * (1.0f - glow)),
        (unsigned char)(color.b * glow + other_color.b * (1.0f - glow)), alpha);
    RS_modelInstanceDrawWireframe(model_handle, matrix, (unsigned char)(RS_abs(growth) * (glow * 15.0f + 30.0f)), 0, 0);
    RS_modelInstanceSetColor(model_handle, core_color.r, core_color.g, core_color.b, alpha);
    RS_modelInstanceDrawWireframe(model_handle, matrix, (unsigned char)(RS_abs(growth) * (glow * 3.0f + 9.0f)), 0, 0);
}

// It shrinks and becomes something else, unless it is that already.
static inline void RS_change(OBJmpPowerUp *power_up, int kind)
{
    if ((power_up->next_kind = kind) != power_up->kind)
        power_up->growth = power_up->kind != POWER_UP_NONE ? -RS_abs(power_up->growth) : -1.0f;
}

// Updates a power-up of a versus mode: waits until the next thing appears, and gives it to a player who touches it.
void OBJmpPowerUpAI::RS_update()
{
    unsigned int i;

    OBJmpPowerUp::RS_animate();

    switch (step) {
    case POWER_UP_WAITS:
        wait_time -= frame_seconds;
        if (wait_time <= 0.0f) {
            step = POWER_UP_SHOWN;
            for (i = 0; *(record->kinds + order[index]) == POWER_UP_NONE && i < POWER_UP_PLACE_COUNT; i++)
                index = (index + 1) % POWER_UP_PLACE_COUNT;
            if (i >= POWER_UP_PLACE_COUNT) {
                RS_objectRemove(this);
                break;
            }
            RS_change(this, *(record->kinds + order[index]));
            index = (index + 1) % POWER_UP_PLACE_COUNT;
            if (++shown_count >= POWER_UP_PLACE_COUNT) {
                shown_count = 0;
                if (record->is_shuffled)
                    OBJmpPowerUp::RS_shuffle();
            }
        }
        break;
    case POWER_UP_SHOWN:
        if (model_handle) {
            const Sphere *sphere = RS_getSphere();

            for (i = 0; i < player_manager->RS_getCount(); i++) {
                PLAYER *player = player_manager->RS_getPlayer(i);
                const Sphere *player_sphere = player->RS_getObject()->RS_getSphere();

                if (RS_vec3Distance(&sphere->center, &player_sphere->center) < player_sphere->radius * 0.75f + sphere->radius) {
                    switch (kind) {
                    case POWER_UP_HEALTH:
                        RS_hudTimersShowText(&hud_timers, "Versus/Powerups/Health", 1.5f, 1, player->player ? 1 : 0);
                        player->RS_setHealth(player->RS_playerGetMaxHealth());
                        break;
                    case POWER_UP_LIFE:
                        RS_hudTimersShowText(&hud_timers, "Versus/Powerups/OneUp", 1.5f, 1, player->player ? 1 : 0);
                        RS_livesSet(&player_lives, i, RS_livesGet(&player_lives, i) + 1);
                        RS_healthDisplayShowLives(&health_display_switch, i, RS_livesGet(&player_lives, i));
                        break;
                    case POWER_UP_WEAPON: {
                        RS_hudTimersShowText(&hud_timers, "Versus/Powerups/Secondaries", 1.5f, 1, player->player ? 1 : 0);
                        PLAYERWeaponManager *weapons = dynamic_cast<PLAYERWeaponManager *>(player->RS_getObject());
                        if (weapons) {
                            RS_ownerBroadcastWeaponEvent(weapons, WEAPON_EVENT_RESET, 0);
                            break;
                        }
                        // BUG (probably): without weapons he gets a wingman.
                    }
                    case POWER_UP_WINGMAN:
                        RS_hudTimersShowText(&hud_timers, "Versus/Powerups/Wingman", 1.5f, 1, player->player ? 1 : 0);
                        RS_playerRenewWingman(&ai_shared, i);
                        break;
                    }
                    RS_change(this, POWER_UP_NONE);
                    wait_time = record->delay;
                    step = wait_time <= 0.0f ? POWER_UP_ENDS : POWER_UP_WAITS;
                    RS_eventPlay("player_craft_powerup_pickup");
                }
            }
        }
        break;
    case POWER_UP_ENDS:
        if (growth >= 0.0f)
            RS_objectRemove(this);
        break;
    }
}

// Updates a target of the grappling hook: shows the hint for it while the first player is in its area. Once it has been used it goes away.
void OBJgrapplingHookTargetAI::RS_update()
{
    if (is_used) {
        RS_objectRemove(this);
        return;
    }

    L3Dobject *area = RS_l3dFromHandle(record->area);
    PLAYER *player = player_manager->RS_getPlayer(0);
    if (!area || !player)
        return;

    if (!is_hint_shown) {
        if (RS_playerStateGet(&player->player_state) == PLAYER_PLAYS && RS_areaContainsPoint(&player->RS_getTransform()->position, area, 1.0f)
            && RS_hintsShowGrapple(&hints_switch, player->player, handle))
            is_hint_shown = 1;
    } else {
        if (RS_playerStateGet(&player->player_state) != PLAYER_PLAYS || !RS_areaContainsPoint(&player->RS_getTransform()->position, area, 1.0f)) {
            RS_hintsHideGrapple(&hints_switch, player->player, handle);
            is_hint_shown = 0;
        }
    }
}

// Updates a detonator charge: shows the hint for it while the player is near. When he places it, it is in his hand until his animation is over.
void OBJdetonatorChargeAI::RS_update()
{
    PLAYERactor *player = player_manager->entries[0].player_actor;

    if (!is_placed) {
        float distance = RS_vec3Distance(&player->RS_getTransform()->position, &transform.position);

        if (is_hint_shown) {
            if (distance > record->reach + 0.5f) {
                RS_hintsHideDetonatorCharge(&hints_switch, player->player, handle);
                is_hint_shown = 0;
            }
        } else if (distance < record->reach) {
            if (RS_hintsShowDetonatorCharge(&hints_switch, player->player, handle))
                is_hint_shown = 1;
        }
    } else if (!is_in_place) {
        if (RS_playerStateGet(&player->player_state) != PLAYER_IN_SHOT || player->shot_state != PLAYER_SHOT_ANIMATION) {
            is_in_place = 1;
            RS_changeTransform() = place;
        } else {
            RS_modelGetNodeTransform(&RS_changeTransform(), player->RS_getObject()->model_handle, player->RS_getTransform(),
                player->RS_getCharacter()->RS_getChargeNode());
        }
    }
}

// The player places a detonator charge: runs its script, and turns him to the place for his animation. The charge is in his hand first.
void OBJdetonatorChargeAI::RS_place()
{
    RS_objectSetModelByName(this, record->model_name, 0, 0);
    if (record->script)
        RS_scriptRun(record->RS_getAddress(record->script), 1, record, record);
    place = transform;

    PLAYERactor *player = player_manager->entries[0].player_actor;
    Transform stand;

    RS_transformReset(&stand);
    stand.rotation[2].RS_setNegative(transform.rotation[1]);
    stand.rotation[1] = y_vector;
    RS_transformStraightenAround(&stand, 1);
    stand.position.RS_setAlong(transform.position, stand.rotation[2], -0.5f);
    stand.position.u.values[1] = player->RS_getTransform()->position.u.values[1] + 0.2f;
    player->RS_startCameraShot(PLAYER_SHOT_ANIMATION, NO_HANDLE, 5.0f, &stand);

    is_in_place = 0;
    is_placed = 1;
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    RS_modelGetNodeTransform(&RS_changeTransform(), player->RS_getObject()->model_handle, player->RS_getTransform(),
        player->RS_getCharacter()->RS_getChargeNode());
    RS_applyTransform();
}

int OBJtechUpgradeAI::RS_handleMessage(Message *message)
{
    RS_takeHit(message, 0);
}

// Updates a tech upgrade for one frame: it gets its sparks, and when its time runs, it shrinks and grows until it goes away.
void OBJtechUpgrade::RS_update()
{
    if (sparks_handle == NO_HANDLE)
        sparks_handle = RS_ionSparksAdd(handle, 1, 0);

    if (time_left > 0.0f) {
        time_left -= frame_seconds * 2.0f;
        if (time_left <= 0.0f)
            RS_objectRemove(this);
        else
            RS_changeTransform().scale = (1.0f - RS_cos(time_left * 3.14159265f)) * 0.5f;
    }
}

int OBJtechUpgrade::RS_destroyed(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_techupgradeXplo");
    return 1;
}

void OBJtechUpgrade::RS_showHit(Message *message)
{
    RS_eventPlayFromHitAtObject(this, message, "VFX_techupgradeHit");
}

// The player has a tech upgrade: from now on it goes away (see OBJtechUpgrade::RS_update).
void OBJtechUpgrade::RS_pickUp()
{
    time_left = 1.0f;
}

OBJtechUpgradeAI *OBJtechUpgradeAI::RS_create(int type)
{
    return new OBJtechUpgradeAI(type);
}

// Deletes a tech upgrade, with its model and its sparks.
void OBJtechUpgradeAI::RS_delete()
{
    if (model_handle != 0) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    if (sparks_handle != NO_HANDLE)
        RS_objectRemoveByHandle(sparks_handle);
    delete this;
}

// Sets up a tech upgrade.
void OBJtechUpgradeAI::RS_init(L3Dobject *record)
{
    time_left = 0.0f;
    sparks_handle = NO_HANDLE;
    RS_aiInit(record, AI_SETS_ALL, 0);
    RS_objectAddDrawFlags(this, SHADOW_FAR_DETAIL, 0);
    RS_modelInstanceUpdatePose(model_handle);
}

// Sets up a health pack.
void OBJhealthPackAI::RS_init(L3Dobject *l3d_obj)
{
    RS_simpleObjectInit(this, l3d_obj);
    if (tree_item) {
        RS_collideRemoveObject(tree_item);
        tree_item = 0;
    }
    RS_objectRemoveType(this, GRP_DESTRUCTIBLE);
    RS_modelInstanceFreeImpostor(model_handle);

    const Sphere *sphere = RS_getSphere();
    if (sphere)
        reach = sphere->radius * 2.0f;
    else
        reach = 5.0f;
    seconds_since_pickup = 0.0f;
}

inline void OBJmpPowerUp::RS_clear()
{
    next_kind = POWER_UP_NONE;
    kind = POWER_UP_NONE;
    growth = 0.0f;
    angle = 0.0f;
    size = 1.0f;
}

// Sets up a power-up from the level data. Nothing is there at first.
void OBJmpPowerUpAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_clear();
    RS_objectAddDrawFlags(this, 0, DRAW_LATE);
    record = static_cast<L3DmpPowerUp *>(l3d_obj);
    RS_l3dGetTransform(&RS_changeTransform(), l3d_obj);
    RS_applyTransform();
    RS_objectAddType(this, GRP_HARMLESS);
    RS_objectAddType(this, GRP_AI_AVOID);
    RS_objectAddType(this, GRP_CRAFT_SWITCH);

    wait_time = 0.0f;
    index = 0;
    shown_count = 0;
    step = POWER_UP_WAITS;
    for (unsigned int i = 0; i < POWER_UP_PLACE_COUNT; i++)
        order[i] = i;
    if (record->is_shuffled)
        OBJmpPowerUp::RS_shuffle();
}

// Takes one kind of power-up out of the list of the level data: nothing appears in its place.
void L3DmpPowerUp::RS_removeKind(int kind)
{
    int *kinds = this->kinds;

    for (int i = 0; i < POWER_UP_PLACE_COUNT; i++) {
        if (kinds[i] == kind)
            kinds[i] = POWER_UP_NONE;
    }
}

// A power-up is removed from the level: it gives its model back.
void OBJmpPowerUpAI::RS_delete()
{
    RS_objectSetModelByName(this, 0, 0, 0);
    if (record->RS_isAdded())
        RS_l3dOnObjectRemoved(record);
    delete this;
}

// Shuffles the places in the list of a power-up: five times it swaps two of them.
void OBJmpPowerUp::RS_shuffle()
{
    for (unsigned int i = 0; i < POWER_UP_PLACE_COUNT; i++) {
        int first = RS_randIntMax(POWER_UP_PLACE_COUNT - 1);
        int second = RS_randIntMax(POWER_UP_PLACE_COUNT - 1);
        unsigned char place = order[first];

        order[first] = order[second];
        order[second] = place;
    }
}

// Sets up a target of the grappling hook from the level data.
void OBJgrapplingHookTargetAI::RS_init(L3Dobject *l3d_obj)
{
    RS_simpleObjectInit(this, l3d_obj);
    if (tree_item) {
        RS_collideRemoveObject(tree_item);
        tree_item = 0;
    }
    RS_objectRemoveType(this, GRP_DESTRUCTIBLE);
    RS_modelInstanceFreeImpostor(model_handle);
    is_hint_shown = 0;
    is_used = 0;
    record = (L3DgrapplingHookTarget *)l3d_obj;
}

// The grappling hook hits its target: runs the target's script.
void OBJgrapplingHookTargetAI::RS_onHookHit()
{
    L3DgrapplingHookTarget *record = this->record;

    if (record->script)
        RS_scriptRun(record->RS_getAddress(record->script), 1, record, record);
    is_used = 1;
}

// Sets up a detonator charge from the level data. It cannot be seen until it is placed.
void OBJdetonatorChargeAI::RS_init(L3Dobject *l3d_obj)
{
    RS_simpleObjectInit(this, l3d_obj);
    if (tree_item) {
        RS_collideRemoveObject(tree_item);
        tree_item = 0;
    }
    RS_objectRemoveType(this, GRP_DESTRUCTIBLE);
    RS_modelInstanceFreeImpostor(model_handle);
    RS_gameObjSetModel(this, 0);
    is_hint_shown = 0;
    is_placed = 0;
    unk_170 = 0.0f;
    record = (L3DdetonatorCharge *)l3d_obj;
    place = transform;
    is_in_place = 0;
}
