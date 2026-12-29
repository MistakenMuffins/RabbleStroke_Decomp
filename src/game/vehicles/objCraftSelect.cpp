// The classes OBJcraftSelectCraft, OBJcraftSelectCraftAWing, OBJcraftSelectCraftBWing, OBJcraftSelectCraftJSF, OBJcraftSelectCraftNSF and more.

class type_info;
#pragma implementation "OBJcraftSelectCraft"
#pragma implementation "OBJcraftSelectCraftAWing"
#pragma implementation "OBJcraftSelectCraftBWing"
#pragma implementation "OBJcraftSelectCraftJSF"
#pragma implementation "OBJcraftSelectCraftNSF"
#pragma implementation "OBJcraftSelectCraftXWing"
#pragma implementation "OBJcraftSelectCraftYWing"
#pragma implementation "OBJcraftSelectCraftSnowspeeder"
#pragma implementation "OBJcraftSelectCraftCloudcar"
#pragma implementation "OBJcraftSelectCraftShuttle"
#pragma implementation "OBJcraftSelectCraftTieFighter"
#pragma implementation "OBJcraftSelectCraftTieHunter"
#pragma implementation "OBJcraftSelectCraftTaunTaun"
#pragma implementation "OBJcraftSelectCraftATPT"
#pragma implementation "OBJcraftSelectCraftATST"
#pragma implementation "OBJcraftSelectCraftTripod"
#pragma implementation "OBJcraftSelectCraftCharacter"
#pragma implementation "OBJcraftSelect"
#pragma implementation "OBJcraftSelectAI"

#include "audio/level_audio.h"
#include "characters/character.h"
#include "data/data_manager.h"
#include "globals.h"
#include "graphics/view.h"
#include "hud/hud.h"
#include "level_data/level_data.h"
#include "math/vector.h"
#include "math_asm.h"
#include "models/model.h"
#include "objects/multiplayer.h"
#include "objects/object.h"
#include "objects/scroller.h"
#include "player/player.h"
#include "player_craft/player_walker.h"
#include "vehicles/craft_loading.h"
#include "vehicles/craft_models.h"
#include "vehicles/select_craft.h"

OBJcraftSelectCraft::~OBJcraftSelectCraft()
{
}

// Draws the symbol of a craft selection or of a base for one player: it turns, and its color changes with that. Far away it is larger and
// higher up. The model is drawn as lines, twice: thick ones, and thin ones in the third color on top of them.
void OBJcraftSelect::RS_draw(int mode)
{
    int view = current_view_number;

    if (mode != 2)
        return;
    unsigned char alpha = (unsigned char)(opacity[view] * 255.0f);
    if (!alpha)
        return;
    const Sphere *sphere = RS_getSphere();
    ViewCamera *camera = current_view->camera;
    if (!RS_sphereInView(&sphere->center, sphere->radius, &camera->planes))
        return;

    Matrix34 matrix;
    Matrix34 rotation;
    Vec3 position;

    __builtin_memcpy(matrix, camera->facing_matrix, sizeof(Matrix34));
    float distance = RS_vec3Distance(&transform.position, &camera->draw_position) * camera->distance_factor;
    float size = symbol_size;
    float share; // first of the way to far_distance, then of the first of the two colors

    position = transform.position;
    if (distance > near_distance && near_distance < far_distance) {
        share = (distance - near_distance) / (far_distance - near_distance);
        if (share > 1.0f)
            share = 1.0f;
        position.RS_addScaled(transform.rotation[1], far_height * share);
        size *= share * far_growth + 1.0f;
    }

    fn_8003ED14(matrix, size);
    RS_setPositionByRows(matrix, position);
    RS_mtxFromRotY(rotation, symbol_angle[view] * 5.0f);
    RS_mtxScaleAxes(rotation, 1.0f, RS_smoothStep(opacity[view]), 1.0f);
    PSMTXConcat(matrix, matrix, rotation);

    share = sinf(RS_remainder(RS_abs(symbol_angle[view] * 2.5f), 180.0f) * 0.0174532924f);
    RS_modelInstanceSetColor(model_handle,
        (unsigned char)(craft_select_symbol_colors[symbol_colors][0].r * share + craft_select_symbol_colors[symbol_colors][1].r * (1.0f - share)),
        (unsigned char)(craft_select_symbol_colors[symbol_colors][0].g * share + craft_select_symbol_colors[symbol_colors][1].g * (1.0f - share)),
        (unsigned char)(craft_select_symbol_colors[symbol_colors][0].b * share + craft_select_symbol_colors[symbol_colors][1].b * (1.0f - share)),
        (unsigned char)((craft_select_symbol_colors[symbol_colors][0].a * share + craft_select_symbol_colors[symbol_colors][1].a * (1.0f - share)) * alpha / 255.0f));
    RS_modelInstanceDrawWireframe(model_handle, matrix, (unsigned char)(opacity[view] * (share * 15.0f + 30.0f)), 0, 1);

    RS_modelInstanceSetColor(model_handle, craft_select_symbol_colors[symbol_colors][2].r, craft_select_symbol_colors[symbol_colors][2].g,
        craft_select_symbol_colors[symbol_colors][2].b, (unsigned int)craft_select_symbol_colors[symbol_colors][2].a * alpha / 255);
    RS_modelInstanceDrawWireframe(model_handle, matrix, (unsigned char)(opacity[view] * (share * 3.0f + 9.0f)), 0, 1);
}

// Sets up a craft selection from the level data.
void OBJcraftSelectAI::RS_initFromLevel(L3Dobject *l3d_obj)
{
    RS_craftSelectInit(this);
    has_landscape = current_game->has_no_landscape == 0;
    l3d_select = static_cast<L3DcraftSelect *>(l3d_obj);
    RS_l3dGetTransform(&RS_changeTransform(), l3d_obj);
    RS_applyTransform();
    symbol_size = l3d_select->size.u.values[0];
    show_distance = l3d_select->show_distance;
    take_distance = l3d_select->take_distance;
    has_unk_b0 = l3d_select->unk_b0 ? 1 : 0;
    far_distance = l3d_select->far_distance;
    near_distance = l3d_select->near_distance;
    far_growth = l3d_select->far_growth;
    far_height = l3d_select->far_height;

    L3Dcommon *common = l3d_obj->RS_getCommon();
    if (common && common->vrml)
        RS_craftSelectSetModel(this, common->vrml, 0, 0);
    RS_objectAddType(this, GRP_CRAFT_SWITCH);
    RS_objectAddType(this, GRP_RADAR_BLUE);
    RS_objectAddType(this, GRP_FX_PLAYER_POST_RENDER);

    carrier = RS_l3dFromHandle(l3d_select->carrier);
    if (carrier) {
        RS_craftSelectGetPlaceOnCarrier(this, own_matrix, l3d_obj->number, carrier);
        RS_craftSelectGetPlaceOnCarrier(this, craft_matrix, l3d_select->craft, carrier);
        RS_craftSelectGetPlaceOnCarrier(this, place_matrices[0], l3d_select->places[0], carrier);
        RS_craftSelectGetPlaceOnCarrier(this, place_matrices[1], l3d_select->places[1], carrier);
        RS_craftSelectGetPlaceOnCarrier(this, place_matrices[2], l3d_select->places[2], carrier);
        RS_craftSelectGetPlaceOnCarrier(this, place_matrices[3], l3d_select->places[3], carrier);
        RS_craftSelectGetPlaceOnCarrier(this, place_matrices[4], l3d_select->places[4], carrier);
    }

    object_flags |= OBJECT_FLAT_ON_RADAR;
    slot_count = 1;
    is_off = 0;
    is_done = 0;
    is_for_two = 0;
    radar_time = 0.0f;
    for (unsigned int i = 0; i < 2; i++) {
        symbol_state[i] = SYMBOL_HIDDEN;
        opacity[i] = 0.0f;
        symbol_angle[i] = 0.0f;
    }
    for (slot = 0; slot < CRAFT_SLOT_COUNT; slot++) {
        slots[slot].state = CRAFT_SLOT_WAITS;
        slots[slot].player = -1;
        slots[slot].place = 0;
    }
    slot = -1;

    RS_modelInstanceUpdatePose(model_handle);
    tree_item = RS_collideAddObject(this);
    RS_objectFindRooms(this);
    if (!RS_l3dFromHandle(l3d_select->craft))
        is_change = 0;
    if (l3d_obj->number >> 15)
        RS_craftSelectSetState(this, CRAFT_SLOT_IS_NEW);
    if (l3d_select->is_for_two == 1) {
        is_for_two = 1;
        slot_count = 2;
    }
}

// Updates a craft selection for one frame: its slots, the symbol for each player, and its mark on the radar, which blinks while a player is near.
void OBJcraftSelectAI::RS_update()
{
    PLAYER *player;
    float nearest;
    float distance;
    Vec3 way;
    int i;

    RS_craftSelectMoveWithCarrier(this);

    for (slot = 0; slot < slot_count && RS_getState() != CRAFT_SLOT_OFF; slot++) {
        switch (RS_getState()) {
        case CRAFT_SLOT_WAITS:
            RS_craftSelectUpdateWaiting(this);
            break;
        case CRAFT_SLOT_COMES:
            RS_craftSelectUpdateComing(this);
            break;
        case CRAFT_SLOT_CHANGES:
            RS_craftSelectUpdateChanging(this);
            break;
        case CRAFT_SLOT_LEAVES:
            RS_craftSelectUpdateLeaving(this);
            break;
        case CRAFT_SLOT_LEAVES_SCRIPT:
            player = RS_craftSelectGetPlayer(this);
            way.RS_setDifference(transform.position, player->RS_getTransform()->position);
            if (RS_vec3Normalize(&way) > take_distance * 2.0f)
                RS_craftSelectSetState(this, CRAFT_SLOT_WAITS);
            break;
        case CRAFT_SLOT_IS_NEW:
            nearest = 10000.0f;
            i = 0;
            player = player_manager->RS_getPlayer(0);
            while (player) {
                if (RS_playerStateGet(&player->player_state) == PLAYER_PLAYS) {
                    way.RS_setDifference(transform.position, player->RS_getTransform()->position);
                    distance = RS_vec3Normalize(&way);
                    if (i == 0 || distance < nearest)
                        nearest = distance;
                }
                if (++i > 1)
                    break;
                player = player_manager->RS_getPlayer(i);
            }
            for (i = 0; i < (int)player_manager->RS_getCount(); i++) {
                symbol_state[i] = SYMBOL_HIDDEN;
                this->opacity[i] = 0.0f;
            }
            if (nearest > take_distance * 1.15f)
                RS_craftSelectSetState(this, CRAFT_SLOT_WAITS);
            break;
        }
    }
    slot = -1;

    // The loops over the players end at the first one who isn't there.
    nearest = 10000.0f;
    i = 0;
    player = player_manager->RS_getPlayer(0);
    while (player) {
        way.RS_setDifference(transform.position, player->RS_getTransform()->position);
        distance = RS_vec3Normalize(&way);
        if (i == 0 || distance < nearest)
            nearest = distance;

        switch (symbol_state[i]) {
        case SYMBOL_HIDDEN:
            if (distance < show_distance && RS_craftSelectCountWaiting(this) && !RS_craftSelectHasPlayer(this, i)) {
                symbol_state[i] = SYMBOL_APPEARS;
                this->opacity[i] = 0.0f;
            }
            if (is_done) {
                L3Dcommon *common = l3d_select->RS_getCommon();

                if (common)
                    common->flags |= L3D_COMMON_IS_GONE;
                RS_objectRemove(this);
                return;
            }
            break;
        case SYMBOL_SHOWN:
            if (distance > show_distance * craft_symbol_hide_factors[has_landscape] || !RS_craftSelectCountWaiting(this))
                symbol_state[i] = SYMBOL_GOES;
            if (RS_craftSelectHasPlayer(this, i)) {
                symbol_state[i] = SYMBOL_HIDDEN;
                this->opacity[i] = 0.0f;
            }
            break;
        case SYMBOL_APPEARS:
            this->opacity[i] += frame_seconds * 0.75f;
            if (this->opacity[i] >= 1.0f) {
                symbol_state[i] = SYMBOL_SHOWN;
                this->opacity[i] = 1.0f;
            }
            break;
        case SYMBOL_GOES:
            this->opacity[i] -= frame_seconds * 0.75f;
            if (this->opacity[i] <= 0.0f) {
                symbol_state[i] = SYMBOL_HIDDEN;
                this->opacity[i] = 0.0f;
            }
            break;
        }
        float opacity = this->opacity[i];
        if (opacity > 0.0f)
            symbol_angle[i] = RS_remainder(symbol_angle[i] - opacity * frame_seconds * 35.0f, 360.0f);
        if (++i > 1)
            break;
        player = player_manager->RS_getPlayer(i);
    }

    if (RS_getState() == CRAFT_SLOT_OFF) {
        if (RS_objectHasType(this, GRP_RADAR_BLUE))
            RS_objectRemoveType(this, GRP_RADAR_BLUE);
        return;
    }
    if (!RS_objectHasType(this, GRP_RADAR_BLUE))
        RS_objectAddType(this, GRP_RADAR_BLUE);
    if (nearest < 1000.0f) {
        radar_time += frame_seconds * 2.0f;
        if (radar_time > 1.0f) {
            radar_time -= 1.0f;
            object_flags ^= OBJECT_WHITE_ON_RADAR;
        }
    } else
        object_flags &= ~OBJECT_WHITE_ON_RADAR;
}

// Looks for a player who is near enough.
inline void RS_craftSelectFindPlayer(OBJcraftSelectAI *select)
{
    Transform place;
    Vec3 way;

    for (int i = 0; i < 2; i++) {
        if (RS_craftSelectHasPlayer(select, i))
            continue;
        PLAYER *player = player_manager->RS_getPlayer(i);
        if (!player)
            break;
        if (RS_playerStateGet(&player->player_state) != PLAYER_PLAYS)
            continue;

        way.RS_setDifference(select->transform.position, player->RS_getTransform()->position);
        float distance = RS_vec3Normalize(&way);
        player->RS_getTransform(); // the result is not used
        if (distance > select->take_distance)
            continue;

        select->slots[select->slot].player = i;
        if (!select->is_change) {
            if (select->l3d_select->script)
                RS_scriptRun(select->l3d_select->RS_getAddress(select->l3d_select->script), 1, select->l3d_select, select->l3d_select);
            RS_craftSelectSetState(select, CRAFT_SLOT_LEAVES_SCRIPT);
        } else {
            RS_craftSelectChoosePlace(select);
            RS_transformReset(&place);
            RS_craftSelectGetOldCraftPlace(select, &place);
            player->RS_startCraftSwitch(select->handle, &place);
            RS_craftSelectSetState(select, CRAFT_SLOT_COMES);
            RS_playerSetCraftSelect(&ai_shared, select, i);
        }
        break;
    }
}

// A slot of a craft selection that waits for a player: takes the first one who comes near enough. He is brought to the place where his
// old craft goes, or if this selection has no craft, its script runs.
void RS_craftSelectUpdateWaiting(OBJcraftSelectAI *select)
{
    if (select->is_off)
        RS_craftSelectSetState(select, CRAFT_SLOT_OFF);
    else if (!select->is_done && RS_craftSelectCountWaiting(select))
        RS_craftSelectFindPlayer(select);
}

// A slot of a craft selection whose player comes to it: he changes when he is there. With two players the first one waits for the other.
void RS_craftSelectUpdateComing(OBJcraftSelectAI *select)
{
    PLAYER *player = RS_craftSelectGetPlayer(select);

    if (player) {
        if (RS_playerStateGet(&player->player_state) == PLAYER_WAITS) {
            if (select->slot_count > 1) {
                int i;

                for (i = 0; i < select->slot_count; i++) {
                    if (select->slots[i].state != CRAFT_SLOT_CHANGES && select->slots[i].state != CRAFT_SLOT_LEAVES)
                        break;
                }
                if (i < select->slot_count)
                    RS_hudTimersShowText(&hud_timers, "Multi/Waiting", 0.0f, 1, player->player ? 1 : 0);
            }
            RS_craftSelectSetState(select, CRAFT_SLOT_CHANGES);
        } else if (RS_playerStateGet(&player->player_state) != PLAYER_CHANGES_CRAFT) {
            RS_craftSelectSetState(select, CRAFT_SLOT_WAITS);
            return;
        }

        Transform place;
        RS_craftSelectGetOldCraftPlace(select, &place);
        player->RS_setCraftSwitchPlace(&place);
    } else
        RS_craftSelectSetState(select, CRAFT_SLOT_WAITS);
}

// A slot of a craft selection whose player gets the craft now. If two players change at once, both have to be there. The player's old craft
// takes the place of the new one, and keeps its health and its weapons for the next one who takes it.
void RS_craftSelectUpdateChanging(OBJcraftSelectAI *select)
{
    PLAYER *player = RS_craftSelectGetPlayer(select);

    if (select->slot_count > 1) {
        int i;

        for (i = 0; i < select->slot_count; i++) {
            if (select->slots[i].state != CRAFT_SLOT_CHANGES && select->slots[i].state != CRAFT_SLOT_LEAVES)
                break;
        }
        if (i < select->slot_count)
            return;
        for (i = 0; i < select->slot_count; i++)
            RS_hudTimersShowText(&hud_timers, "Multi/Waiting", 0.0f, 0, player->player ? 1 : 0);
    }

    OBJcraftSelectCraft *craft = RS_craftSelectGetCraft(select);
    int type = craft->RS_getType();
    int old_type = player->type;
    PlayerSavedState state;

    state.RS_reset();
    player_manager->RS_getInfo(player->player)->RS_saveState(&state, 1, 1);
    int leaves_craft = 1;
    float health_share = player->RS_getHealthPart();

    if (select->is_for_two == 1 && select->slot == 1) {
        RS_playerManagerSwapCraft(player_manager, player->player, type = PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE_GUN, &craft->object->transform, player->is_on_foot == 0);
        leaves_craft = 0;
    } else
        RS_playerManagerSwapCraft(player_manager, player->player, type, &craft->object->transform, player->is_on_foot == 0);

    player = RS_craftSelectGetPlayer(select);
    player->RS_startFromCraftSwitch(select->handle, player->RS_getTransform());
    if (craft->state.is_saved && !player->is_on_foot)
        player_manager->RS_getInfo(player->player)->RS_restoreState(&craft->state, 2);

    if (leaves_craft) {
        if (RS_craftSelectGetClass(type) == L3D_CLASS_CRAFT_SELECT_CHARACTER)
            old_type = PLAYER::PLAYER_TYPE_COUNT;
        craft = RS_craftSelectReplaceCraft(RS_craftSelectGetCraft(select), old_type, select->slots[select->slot].place);
        if (!craft)
            select->is_done = 1;
    }
    if (craft) {
        craft->state.RS_copy(state);
        craft->health_share = health_share;
    }

    if (select->l3d_select->script)
        RS_scriptRun(select->l3d_select->RS_getAddress(select->l3d_select->script), 1, select->l3d_select, select->l3d_select);
    RS_wingmenChangeCraft(&ai_shared, player->player);
    RS_craftSelectSetState(select, CRAFT_SLOT_LEAVES);
    if (select->is_for_two == 1)
        RS_objectSetAiMode(player->RS_getObject(), 0);
}

// Moves a craft selection, its craft and the places for the old craft with the object that carries them.
void RS_craftSelectMoveWithCarrier(OBJcraftSelectAI *select)
{
    if (!select->carrier)
        return;
    int handle = RS_recordObjectIterFirst(select->carrier, 0);
    if (handle == -1)
        return;
    R3Object *object = RS_handleToObject(handle);
    if (!object)
        return;

    Matrix34 matrix;

    Mtx43ToMtxScaled(&object->transform, matrix);
    RS_craftSelectMoveObject(select, select->own_matrix, select->l3d_select->number, matrix);
    RS_craftSelectMoveObject(select, select->craft_matrix, select->l3d_select->craft, matrix);
    RS_craftSelectMoveObject(select, select->place_matrices[0], select->l3d_select->places[0], matrix);
    RS_craftSelectMoveObject(select, select->place_matrices[1], select->l3d_select->places[1], matrix);
    RS_craftSelectMoveObject(select, select->place_matrices[2], select->l3d_select->places[2], matrix);
    RS_craftSelectMoveObject(select, select->place_matrices[3], select->l3d_select->places[3], matrix);
    RS_craftSelectMoveObject(select, select->place_matrices[4], select->l3d_select->places[4], matrix);
    RS_modelInstanceUpdatePose(select->model_handle);
}

// Moves an object with the carrier of a craft selection: its level data, and the object itself if there is one.
void RS_craftSelectMoveObject(OBJcraftSelectAI *, Matrix34 place, unsigned int handle, Matrix34 carrier_matrix)
{
    L3Dobject *l3d_obj = RS_l3dFromHandle(handle);

    if (l3d_obj) {
        Transform transform;
        Matrix34 matrix;

        PSMTXConcat(matrix, carrier_matrix, place);
        RS_transformFromMtx(&transform, matrix);
        transform.velocity.RS_clear();
        transform.speed = 0.0f;
        RS_transformToAngles(&transform, &l3d_obj->angles);
        l3d_obj->position = transform.position;

        int object_handle = RS_recordObjectIterFirst(l3d_obj, 0);
        if (object_handle != -1) {
            R3Object *object = RS_handleToObject(object_handle);

            if (object) {
                object->RS_changeTransform() = transform;
                object->RS_applyTransform();
            }
        }
    }
}

// Returns the craft or the character that a craft selection gives, or 0.
OBJcraftSelectCraft *RS_craftSelectGetCraft(OBJcraftSelectAI *select)
{
    L3Dobject *l3d_obj = RS_l3dFromHandle(select->l3d_select->craft);

    if (!l3d_obj)
        return 0;
    int handle = RS_recordObjectIterFirst(l3d_obj, 0);
    if (handle == -1)
        return 0;
    R3Object *object = RS_handleToObject(handle);
    if (object) {
        OBJcraftSelectCraft *craft = dynamic_cast<OBJcraftSelectCraft *>(object);
        if (craft)
            return craft;
    }
    return 0;
}

// Chooses the place for the old craft of the current player of a craft selection: the one that fits it best. None if both players change and
// the other one has that place already.
void RS_craftSelectChoosePlace(OBJcraftSelectAI *select)
{
    int i = 0;
    L3DcraftPlace *best = 0;
    float best_fit = 0.0f;
    const int *handles = select->l3d_select->places;

    for (; i < CRAFT_PLACE_COUNT; i++) {
        L3DcraftPlace *place = (L3DcraftPlace *)RS_l3dObjectFromHandle(handles[i]);

        if (!place)
            continue;
        int player = select->slots[select->slot].player;
        float fit = RS_craftPlaceGetFit(place, player_manager->RS_getPlayer(player)->type);
        for (int j = 0; j < select->slot_count; j++) {
            if (j != select->slot && select->slots[j].player >= 0 && select->slots[j].place == place)
                fit = 0.01f;
        }
        if (fit > best_fit) {
            best_fit = fit;
            best = place;
            if (fit >= 1.0f)
                break;
        }
    }
    if (best_fit < 1.0f)
        RS_craftSelectGetCraft(select); // the result is not used
    if (best_fit <= 0.0f)
        select->slots[select->slot].place = 0;
    else
        select->slots[select->slot].place = best;
}

// The craft that a place is made for, or PLAYER_TYPE_COUNT.
inline int RS_craftPlaceGetType(unsigned int kind)
{
    switch (kind) {
    case CRAFT_PLACE_X_WING:
        return PLAYER::PLAYER_TYPE_XWING;
    case CRAFT_PLACE_B_WING:
        return PLAYER::PLAYER_TYPE_BWING;
    case CRAFT_PLACE_A_WING:
        return PLAYER::PLAYER_TYPE_AWING;
    case CRAFT_PLACE_CLOUD_CAR:
        return PLAYER::PLAYER_TYPE_CLOUD_CAR;
    case CRAFT_PLACE_SNOW_SPEEDER:
        return PLAYER::PLAYER_TYPE_SNOW_SPEEDER;
    case CRAFT_PLACE_Y_WING:
        return PLAYER::PLAYER_TYPE_YWING;
    case CRAFT_PLACE_FALCON:
        return PLAYER::PLAYER_TYPE_FALCON;
    case CRAFT_PLACE_TIE_FIGHTER:
        return PLAYER::PLAYER_TYPE_TIE_FIGHTER;
    case CRAFT_PLACE_TIE_VADER:
        return PLAYER::PLAYER_TYPE_TIE_VADER;
    case CRAFT_PLACE_SKY_HOPPER:
        return PLAYER::PLAYER_TYPE_SKY_HOPPER;
    case CRAFT_PLACE_SHUTTLE:
        return PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE;
    case CRAFT_PLACE_SLAVE:
        return PLAYER::PLAYER_TYPE_SLAVE;
    case CRAFT_PLACE_NSF:
        return PLAYER::PLAYER_TYPE_NSF;
    case CRAFT_PLACE_RUDI:
        return PLAYER::PLAYER_TYPE_RUDI;
    }
    return PLAYER::PLAYER_TYPE_COUNT;
}

// Returns how well a place for old craft fits a craft: 1 if it is made for it, 0.5 for one of the same size, 0.25 for a larger place, else 0.
float RS_craftPlaceGetFit(const L3DcraftPlace *place, int type)
{
    const CraftPlaceKind *kinds = place->kinds;
    float fit = 0.0f;

    if (place->is_taken)
        return fit;

    int i = 0;
    while (craft_sizes[i].type != PLAYER::PLAYER_TYPE_COUNT && craft_sizes[i].type != type)
        i++;
    int size = craft_sizes[i].size;

    for (int place_kind = 0; place_kind < 6; place_kind++) {
        int place_type = RS_craftPlaceGetType(kinds[place_kind]);

        if (place_type == PLAYER::PLAYER_TYPE_COUNT)
            continue;
        if (place_type == type)
            return 1.0f;

        i = 0;
        while (craft_sizes[i].type != PLAYER::PLAYER_TYPE_COUNT && craft_sizes[i].type != place_type)
            i++;
        int place_size = craft_sizes[i].size;
        if (size == place_size)
            fit = 0.5f;
        if (size < place_size && fit < 0.25f)
            fit = 0.25f;
    }
    return fit;
}

// Makes a copy of an object in the level at another place.
int RS_l3dCopyToPlace(unsigned int handle, const Transform *old_place, const Transform *new_place)
{
    L3Dobject *l3d_obj = RS_l3dFromHandle(handle);

    if (!l3d_obj)
        return 0;
    L3Dobject *copy = RS_l3dAddCopy(l3d_obj, 0);
    if (!copy)
        return 0;

    Matrix34 matrix;
    Transform place;

    Mtx43ToMtxScaled(old_place, matrix);
    RS_mtxInverse(matrix, matrix);
    RS_l3dGetTransform(&place, l3d_obj);
    RS_transformApplyMtx(&place, matrix, 0);
    Mtx43ToMtxScaled(new_place, matrix);
    RS_transformApplyMtx(&place, matrix, 0);
    RS_recordPlaceAtObject(copy, &place);
    RS_l3dLoadClass(copy);
    RS_objectCreateFromRecord(copy);
    return copy->number;
}

// Where a player goes who gets off something: only used for Luke, who gets off the tauntaun. The craft selection for it in the level (or if there is
// none, the first one) is copied with its places, so that the craft is where the player is now. The result is the place that fits the new type
// best, or if there is none at all, 20 in front of the craft.
void RS_craftSelectCopyForPlayer(int from_type, int to_type, const Transform *from, Transform *to)
{
    int object_class = RS_craftSelectGetClass(from_type);

    if (object_class == L3D_CLASS_COUNT) {
        *to = *from;
        return;
    }

    // The selection that has this craft, or the first one of all.
    L3DcraftSelect *select = 0;
    L3Dobject *l3d_obj; // first a selection, later the copy; always an L3DcraftSelect, but only a plain L3Dobject matches
    L3Dobject *craft;
    unsigned int handle = RS_l3dFindByClass(L3D_CLASS_CRAFT_SELECT, 0);
    while ((l3d_obj = RS_l3dFromHandle(handle)) != 0) {
        if (!select)
            select = (L3DcraftSelect *)l3d_obj;
        craft = RS_l3dFromHandle(((L3DcraftSelect *)l3d_obj)->craft);
        if (craft && craft->object_class == object_class) {
            select = (L3DcraftSelect *)l3d_obj;
            break;
        }
        handle = RS_l3dFindByClass(L3D_CLASS_CRAFT_SELECT, handle);
    }
    if (!select)
        return;

    Transform place;
    Transform craft_place;
    Transform old_place;
    Matrix34 matrix;

    craft = RS_l3dFromHandle(select->craft);
    RS_l3dGetTransform(&place, select);
    RS_l3dGetTransform(&craft_place, craft);
    Mtx43ToMtxScaled(&craft_place, matrix);
    if (object_class == L3D_CLASS_CRAFT_SELECT_TAUN_TAUN) {
        static Vec3 offset = VEC3(0.0f, 3.0f, 0.0f);

        PSMTXMultVec(&place.position, matrix, &offset);
    }

    old_place = place;
    RS_mtxInverse(matrix, matrix);
    RS_transformApplyMtx(&place, matrix, 0);
    Mtx43ToMtxScaled(from, matrix);
    RS_transformApplyMtx(&place, matrix, 0);

    l3d_obj = RS_l3dAddCopy(select, 0);
    RS_recordPlaceAtObject(l3d_obj, &place);
    ((L3DcraftSelect *)l3d_obj)->craft = RS_l3dCopyToPlace(((L3DcraftSelect *)l3d_obj)->craft, &old_place, &place);
    ((L3DcraftSelect *)l3d_obj)->places[0] = RS_l3dCopyToPlace(((L3DcraftSelect *)l3d_obj)->places[0], &old_place, &place);
    ((L3DcraftSelect *)l3d_obj)->places[1] = RS_l3dCopyToPlace(((L3DcraftSelect *)l3d_obj)->places[1], &old_place, &place);
    ((L3DcraftSelect *)l3d_obj)->places[2] = RS_l3dCopyToPlace(((L3DcraftSelect *)l3d_obj)->places[2], &old_place, &place);
    ((L3DcraftSelect *)l3d_obj)->places[3] = RS_l3dCopyToPlace(((L3DcraftSelect *)l3d_obj)->places[3], &old_place, &place);
    ((L3DcraftSelect *)l3d_obj)->places[4] = RS_l3dCopyToPlace(((L3DcraftSelect *)l3d_obj)->places[4], &old_place, &place);
    RS_l3dLoadClass(l3d_obj);
    RS_objectCreateFromRecord(l3d_obj);

    unsigned int best = 0;
    float best_fit = -1.0f;
    const int *places = ((L3DcraftSelect *)l3d_obj)->places;
    for (unsigned int i = 0; i < CRAFT_PLACE_COUNT; i++) {
        craft = RS_l3dFromHandle(*places++);
        if (!craft)
            continue;
        float fit = RS_craftPlaceGetFit((L3DcraftPlace *)craft, to_type);
        if (i == 0 || fit > best_fit) {
            best_fit = fit;
            best = i;
        }
    }
    if (best_fit >= 0.0f) {
        craft = RS_l3dFromHandle(*(((L3DcraftSelect *)l3d_obj)->places + best));
        RS_l3dGetTransform(to, craft);
    } else {
        craft = RS_l3dFromHandle(((L3DcraftSelect *)l3d_obj)->craft);
        RS_l3dGetTransform(to, craft);
        to->position.RS_addScaled(to->rotation[2], 20.0f);
    }
}

// Gets the level data of something for the craft selection ready for its object: if another craft was left there, that one, and the models
// are loaded.
int OBJcraftSelectCraft::RS_load(L3Dobject *l3d_obj)
{
    L3DpickupPart *pickup = l3d_obj->RS_getPickupPart();
    if (pickup)
        pickup->is_held = 0;

    if (current_level->is_first_part)
        remembered_craft_count = 0;
    else if (l3d_obj->name) {
        L3Dcommon *common = l3d_obj->RS_getCommon();

        if (common) {
            for (int i = 0; i < remembered_craft_count; i++) {
                if (RS_stringCompareNoCase(remembered_crafts[i].name, l3d_obj->name) == 0) {
                    l3d_obj->object_class = remembered_crafts[i].object_class;
                    common->vrml = RS_l3dGetClassModelName(l3d_obj->object_class);
                    break;
                }
            }
        }
    }
    if (!RS_craftSelectIsLoaded(l3d_obj->object_class))
        OBJcraftSelectCraft::RS_loadOpkg(l3d_obj->object_class, 0);
    return 1;
}

// Loads the models that something in the craft selection needs. Returns CRAFT_LOADING until they are there, CRAFT_LOADED once, and
// CRAFT_SHOWN from then on.
int OBJcraftSelectCraft::RS_updateLoading(L3Dobject *l3d_obj)
{
    if (needs_setup) {
        if (l3d_obj)
            this->l3d_obj = l3d_obj;
    } else if (!is_loading)
        return CRAFT_SHOWN;

    int object_class;
    if (l3d_obj)
        object_class = l3d_obj->object_class;
    else
        object_class = this->l3d_obj->object_class;
    if (!RS_craftModelIsLoaded(object_class)) {
        if (!is_loading) {
            is_loading = 1;
            RS_objectAddType(object, GRP_HARMLESS);
            RS_craftModelLoad(l3d_obj->object_class, 0);
        }
        return CRAFT_LOADING;
    }
    if (is_loading) {
        is_loading = 0;
        RS_objectRemoveType(object, GRP_HARMLESS);
        return CRAFT_LOADED;
    }
    return CRAFT_SHOWN;
}

// Places a craft or a character of the craft selection as its level data says, gives it its model and its first values. If the level data has
// a name, the craft is remembered.
int OBJcraftSelectCraft::RS_putAtPlace(L3Dobject *l3d_obj)
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common)
        common->flags |= L3D_COMMON_NOT_MARKED;
    RS_l3dGetTransform(&object->RS_changeTransform(), l3d_obj);
    object->RS_applyTransform();
    if (common) {
        RS_objectAddType(object, GRP_DRAW_IN_TGT_COMP);
        if (common->vrml) {
            RS_objectAddDrawFlags(object, SHADOW_FAR_DETAIL, 0);
            RS_objectSetModelByName(object, common->vrml, 0, 0);
        }
    }
    RS_objectAddType(object, GRP_DESTRUCTIBLE);
    RS_objectAddType(object, GRP_AI);

    this->l3d_obj = l3d_obj;
    unk_e0 = 0;
    unk_d9 = 0;
    unk_da = 0;
    unk_d0 = PLAYER::PLAYER_TYPE_COUNT;
    unk_d8 = 1;
    unk_4 = 3;
    health_share = 1.0f;
    state.RS_reset();
    needs_setup = 0;

    RS_craftRemember(*this);
    return 1;
}

// Takes the craft of a craft selection away, and puts the one there that the player had. If a place was chosen for that, the level data of
// the craft and of the place change their places.
OBJcraftSelectCraft *RS_craftSelectReplaceCraft(OBJcraftSelectCraft *select, int type, L3DcraftPlace *place)
{
    L3Dobject *l3d_obj = select->l3d_obj;
    OBJcraftSelectCraft *result = 0;

    RS_objectRemove(select->object);

    int object_class = RS_craftModelGetClass(type);
    if (object_class == L3D_CLASS_CRAFT_SELECT_CHARACTER)
        object_class = L3D_CLASS_COUNT;
    if (object_class == L3D_CLASS_COUNT) {
        L3Dcommon *common = l3d_obj->RS_getCommon();

        if (common)
            common->flags |= L3D_COMMON_IS_GONE;
        return 0;
    }

    if (place) {
        Vec3 position = l3d_obj->position;
        Vec3 angles = l3d_obj->angles;

        l3d_obj->position = place->position;
        l3d_obj->angles = place->angles;
        place->position = position;
        place->angles = angles;
    }

    L3Dcommon *common = level_data.table->class_defaults[object_class]->RS_getCommon();
    if (common) {
        const char *vrml = common->vrml;

        common = l3d_obj->RS_getCommon();
        common->vrml = vrml;
        l3d_obj->object_class = object_class;

        int handle = RS_objectCreateFromRecord(l3d_obj);
        if (handle != -1) {
            R3Object *object = RS_handleToObject(handle);

            if (object)
                result = dynamic_cast<OBJcraftSelectCraft *>(object);
        }
    }
    if (!result) {
        L3Dcommon *old_common = l3d_obj->RS_getCommon();

        if (old_common)
            old_common->flags |= L3D_COMMON_IS_GONE;
    }
    return result;
}

// Returns the PLAYER::PLAYER_TYPE of a character of the craft selection.
int RS_l3dSelectCharacterGetType(const L3DselectCharacter *l3d_obj)
{
    switch (l3d_obj->character) {
    case 0:
        return PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER;
    case 1:
        return PLAYER::PLAYER_TYPE_LUKE_ENDOR;
    case 2:
        return PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER;
    case 3:
        return PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI;
    case 4:
        return PLAYER::PLAYER_TYPE_LUKE_FARMBOY_REG_BELT;
    case 5:
        return PLAYER::PLAYER_TYPE_LUKE_YAVIN;
    case 6:
        return PLAYER::PLAYER_TYPE_LUKE_DANTOOINE;
    case 7:
        return PLAYER::PLAYER_TYPE_LUKE_DAGOBAH;
    case 8:
        return PLAYER::PLAYER_TYPE_LUKE_JEDI;
    case 9:
        return PLAYER::PLAYER_TYPE_LUKE_RALLTIIR;
    case 10:
        return PLAYER::PLAYER_TYPE_HAN_ENDOR;
    case 11:
        return PLAYER::PLAYER_TYPE_WEDGE;
    }
    return PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER;
}

// The model of a TIE fighter has changed: starts a number of its glow again.
void TIEglow::RS_onModelChanged()
{
    unk_4 = 10;
}

// The model of a TIE fighter has changed: starts a number of its glow again.
void TIEtrail::RS_onModelChanged()
{
    unk_4 = 20;
}

int OBJcraftSelectCraftAWing::RS_getType()
{
    return PLAYER::PLAYER_TYPE_AWING;
}

OBJcraftSelectCraftBWing::OBJcraftSelectCraftBWing(int type) : OBJbWing(type), OBJcraftSelectCraft(this)
{
}

int OBJcraftSelectCraftBWing::RS_getType()
{
    return PLAYER::PLAYER_TYPE_BWING;
}

int OBJcraftSelectCraftJSF::RS_getType()
{
    return PLAYER::PLAYER_TYPE_JSF;
}

int OBJcraftSelectCraftNSF::RS_getType()
{
    return PLAYER::PLAYER_TYPE_NSF;
}

int OBJcraftSelectCraftXWing::RS_getType()
{
    return PLAYER::PLAYER_TYPE_XWING;
}

int OBJcraftSelectCraftYWing::RS_getType()
{
    return PLAYER::PLAYER_TYPE_YWING;
}

int OBJcraftSelectCraftSnowspeeder::RS_getType()
{
    return PLAYER::PLAYER_TYPE_SNOW_SPEEDER;
}

int OBJcraftSelectCraftCloudcar::RS_getType()
{
    return PLAYER::PLAYER_TYPE_CLOUD_CAR;
}

int OBJcraftSelectCraftTieFighter::RS_getType()
{
    return PLAYER::PLAYER_TYPE_TIE_FIGHTER;
}

OBJcraftSelectCraftTieHunter::OBJcraftSelectCraftTieHunter(int type) : OBJtieHunter(type), OBJcraftSelectCraft(this)
{
}

int OBJcraftSelectCraftTieHunter::RS_getType()
{
    return PLAYER::PLAYER_TYPE_TIE_HUNTER;
}

int OBJcraftSelectCraftTaunTaun::RS_getType()
{
    return PLAYER::PLAYER_TYPE_TAUNTAUN;
}

OBJcraftSelectCraftATPT::OBJcraftSelectCraftATPT(int type) : OBJaTPT(type), OBJcraftSelectCraft(this)
{
}

int OBJcraftSelectCraftATPT::RS_getType()
{
    return PLAYER::PLAYER_TYPE_ATPT;
}

int OBJcraftSelectCraftATST::RS_getType()
{
    return PLAYER::PLAYER_TYPE_ATST;
}

int OBJcraftSelectCraftTripod::RS_getType()
{
    return PLAYER::PLAYER_TYPE_IMPERIAL_TRIPOD_GUN;
}

// Gives the symbol of a craft selection, or of a base of the versus mode, its first values.
void RS_craftSelectInitSymbol(OBJcraftSelect *select)
{
    select->is_change = 1;
    select->symbol_colors = 0;
    for (unsigned int i = 0; i < 2; i++) {
        select->opacity[i] = 1.0f;
        select->symbol_angle[i] = 0.0f;
    }
    if (current_game->has_no_landscape) {
        float symbol_size = 1.0f;
        float far_distance = 300.0f;
        float near_distance = 150.0f;
        float far_growth = 1.0f;
        float far_height = 27.5f;

        select->symbol_size = symbol_size;
        select->far_distance = far_distance;
        select->near_distance = near_distance;
        select->far_growth = far_growth;
        select->far_height = far_height;
    } else {
        float symbol_size = 0.25f;
        float far_distance = 100.0f;
        float near_distance = 50.0f;
        float far_height = 20.0f;

        // BUG: far_growth is left as it is.
        select->symbol_size = symbol_size;
        select->far_distance = far_distance;
        select->near_distance = near_distance;
        select->far_height = far_height;
    }
}

// Takes the model of a craft selection away.
int RS_craftSelectRemoveModel(OBJcraftSelect *select)
{
    return RS_craftSelectSetSymbolModel(select, 0, 0, 0);
}

void OBJcraftSelect::RS_update()
{
}

// Loads the models for what the two players start as.
int OBJcraftSelectCraft::RS_loadResources(L3Dobject *)
{
    for (unsigned int player = 0; player < 2; player++) {
        int type = RS_playerGetStartType(player);
        if (type == PLAYER::PLAYER_TYPE_COUNT)
            continue;
        int object_class = RS_craftSelectGetClass(type);
        if (object_class == L3D_CLASS_COUNT || RS_craftSelectIsLoaded(object_class))
            continue;

        int i = 0;
        while (craft_select_models[i].type != PLAYER::PLAYER_TYPE_COUNT && craft_select_models[i].type != RS_playerGetStartType(player))
            i++;
        OBJcraftSelectCraft::RS_loadOpkg(craft_select_models[i].object_class, 0);
    }
    return 1;
}

// Frees all models that were loaded for the craft selection.
int RS_craftSelectFreeModels(L3Dobject *)
{
    for (int i = 0; craft_select_models[i].type != PLAYER::PLAYER_TYPE_COUNT; i++) {
        const char *name = craft_select_models[i].name;

        if (name && RS_packageIsLoaded(name))
            RS_packageFree(name);
    }
    return 1;
}

OBJcraftSelectAI *OBJcraftSelectAI::RS_create(int type)
{
    return new OBJcraftSelectAI(type);
}

// A craft selection is removed from the level.
void OBJcraftSelectAI::RS_delete()
{
    RS_craftSelectSetSymbolModel(this, 0, 0, 0);
    RS_l3dRemoveObject(l3d_select, handle);
    if (l3d_select->number >> 15)
        RS_l3dOnObjectRemoved(l3d_select);
    delete this;
}

// Gives a craft selection the model of its symbol; returns whether it has one now.
int RS_craftSelectSetSymbolModel(OBJcraftSelect *select, const char *model_name, int unk_r5, int unk_r6)
{
    RS_objectSetModelByName(select, model_name, unk_r5, unk_r6);
    if (select->model_handle)
        RS_modelInstanceUseDisplayList(select->model_handle);
    return select->model_handle ? 1 : 0;
}

// The current slot of a craft selection after a player has changed his craft: once he is away it waits for the next one.
void RS_craftSelectUpdateLeaving(OBJcraftSelectAI *select)
{
    PLAYER *player = RS_craftSelectGetPlayer(select);
    Vec3 way;

    way.RS_setDifference(select->transform.position, player->RS_getTransform()->position);
    if (RS_vec3Normalize(&way) > select->take_distance && RS_playerStateGet(&player->player_state) != PLAYER_TAKES_OFF)
        RS_craftSelectSetState(select, CRAFT_SLOT_WAITS);
}

// Turns a craft selection off, or on again.
void RS_craftSelectSetOff(OBJcraftSelectAI *select, int is_off)
{
    if (is_off)
        select->is_off = 1;
    else {
        for (int i = 0; i < select->slot_count; i++) {
            if (select->slots[i].state == CRAFT_SLOT_OFF)
                select->slots[i].state = CRAFT_SLOT_WAITS;
        }
        select->is_off = 0;
    }
}

// Returns whether a player has one of the slots of a craft selection.
int RS_craftSelectHasPlayer(OBJcraftSelectAI *select, int player)
{
    for (unsigned int i = 0; i < CRAFT_SLOT_COUNT; i++) {
        if (select->slots[i].player == player)
            return 1;
    }
    return 0;
}

// Returns how many slots of a craft selection wait for a player; none while it is off.
int RS_craftSelectCountWaiting(OBJcraftSelectAI *select)
{
    if (select->is_off)
        return 0;

    int count = 0;
    for (unsigned int i = 0; i < CRAFT_SLOT_COUNT; i++) {
        if (select->slots[i].state == CRAFT_SLOT_WAITS)
            count++;
    }
    return count;
}

// Returns the player of the current slot of a craft selection.
PLAYER *RS_craftSelectGetPlayer(OBJcraftSelectAI *select)
{
    return player_manager->RS_getPlayer(select->slots[select->slot].player);
}

// Works out where the object of a handle is as seen from the carrier of a craft selection.
void RS_craftSelectGetPlaceOnCarrier(OBJcraftSelectAI *, Matrix34 result, unsigned int handle, L3Dobject *carrier)
{
    L3Dobject *l3d_obj = RS_l3dFromHandle(handle);

    if (l3d_obj) {
        Transform place;
        Matrix34 carrier_matrix;
        Matrix34 matrix;

        RS_l3dGetTransform(&place, carrier);
        Mtx43ToMtxScaled(&place, carrier_matrix);
        RS_mtxInverse(carrier_matrix, carrier_matrix);
        RS_l3dGetTransform(&place, l3d_obj);
        Mtx43ToMtxScaled(&place, matrix);
        PSMTXConcat(result, carrier_matrix, matrix);
    }
}

// Works out where the old craft of the current player of a craft selection goes: to the place that was chosen for it, or to the selection.
void RS_craftSelectGetOldCraftPlace(OBJcraftSelectAI *select, Transform *result)
{
    L3DcraftPlace *place = select->slots[select->slot].place;

    if (!place)
        *result = select->transform;
    else
        RS_l3dGetTransform(result, place);
}

// Sets the state of the current slot of a craft selection, or of both slots if none is the current one. A selection is turned off only when
// both slots wait for a player; until then is_off is set.
void RS_craftSelectSetState(OBJcraftSelectAI *select, int state)
{
    if (select->slot < 0) {
        for (select->slot = 0; select->slot < CRAFT_SLOT_COUNT; select->slot++)
            RS_craftSelectSetState(select, state);
        select->slot = -1;
        return;
    }
    if (state == select->slots[select->slot].state)
        return;

    if (state == CRAFT_SLOT_WAITS)
        select->slots[select->slot].player = -1;
    if (state == CRAFT_SLOT_OFF) {
        for (unsigned int i = 0; i < CRAFT_SLOT_COUNT; i++) {
            if (select->slots[i].state != CRAFT_SLOT_WAITS) {
                select->is_off = 1;
                return;
            }
        }
    }
    if (state == CRAFT_SLOT_OFF) {
        for (unsigned int i = 0; i < CRAFT_SLOT_COUNT; i++) {
            select->slots[i].player = -1;
            select->slots[i].state = state;
        }
        select->is_off = 0;
        return;
    }
    select->slots[select->slot].state = state;
}

// Returns whether the models that the craft selection needs for an object class are loaded.
int RS_craftSelectIsLoaded(int object_class)
{
    int i = RS_craftModelFind(object_class);

    if (!craft_select_models[i].file)
        return 1;
    return RS_modelIsLoaded(RS_l3dGetClassModelName(object_class));
}

// Loads the models that the craft selection needs for an object class, if they are not there yet. It returns nothing, though it isn't void.
int OBJcraftSelectCraft::RS_loadOpkg(int object_class, int is_async)
{
    RS_craftModelLoad(object_class, is_async);
}

// Returns the object class that the craft selection has for a PLAYER::PLAYER_TYPE.
int RS_craftSelectGetClass(int type)
{
    return RS_craftModelGetClass(type);
}

// The type of a craft, as a PLAYER::PLAYER_TYPE, from its object class; PLAYER_TYPE_COUNT if it is none that can be chosen.
int RS_craftSelectGetTypeOfClass(unsigned short number)
{
    int i = 0;
    while (craft_select_models[i].type != PLAYER::PLAYER_TYPE_COUNT && craft_select_models[i].object_class != number)
        i++;
    return craft_select_models[i].type;
}

void OBJcraftSelectCraftAWing::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_free();
    RS_craftSelectForget(select);
    delete this;
}

void OBJcraftSelectCraftAWing::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_init();
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

void OBJcraftSelectCraftAWing::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_init();
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJaWing::RS_update();
    }
}

void OBJcraftSelectCraftBWing::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_free();
    RS_craftSelectForget(select);
    delete this;
}

void OBJcraftSelectCraftBWing::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_init();
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

void OBJcraftSelectCraftBWing::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_init();
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJbWing::RS_update();
    }
}

void OBJcraftSelectCraftJSF::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_free();
    RS_craftSelectForget(select);
    delete this;
}

void OBJcraftSelectCraftJSF::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_init();
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

void OBJcraftSelectCraftJSF::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_init();
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJjSF::RS_update();
    }
}

void OBJcraftSelectCraftNSF::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_free();
    RS_craftSelectForget(select);
    delete this;
}

void OBJcraftSelectCraftNSF::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_init();
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

void OBJcraftSelectCraftNSF::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_init();
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJnSF::RS_update();
    }
}

void OBJcraftSelectCraftSnowspeeder::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_free();
    RS_craftSelectForget(select);
    delete this;
}

void OBJcraftSelectCraftSnowspeeder::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_init();
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

void OBJcraftSelectCraftSnowspeeder::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_init();
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJsnowSpeeder::RS_update();
    }
}

void OBJcraftSelectCraftCloudcar::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_free();
    RS_craftSelectForget(select);
    delete this;
}

void OBJcraftSelectCraftCloudcar::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_init();
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

void OBJcraftSelectCraftCloudcar::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_init();
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJcloudCar::RS_update();
    }
}

void OBJcraftSelectCraftShuttle::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_free();
    RS_craftSelectForget(select);
    delete this;
}

// The Imperial shuttle of the craft selection is made, or gets other level data. If its model is loaded it is shown at once, with
// its wings closed.
void OBJcraftSelectCraftShuttle::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_init();
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
        RS_setWingsClosed();
    }
}

// Updates the Imperial shuttle of the craft selection for one frame. When another craft was chosen and its model has finished
// loading, the object changes to it first.
void OBJcraftSelectCraftShuttle::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_init();
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
            RS_setWingsClosed();
        }
    }
    case CRAFT_SHOWN:
        OBJimperialShuttle::RS_update();
    }
}

int OBJcraftSelectCraftShuttle::RS_getType()
{
    return PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE;
}

void OBJcraftSelectCraftTieFighter::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_free();
    RS_craftSelectForget(select);
    delete this;
}

void OBJcraftSelectCraftTieFighter::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_init();
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

void OBJcraftSelectCraftTieFighter::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_init();
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJtieFighter::RS_update();
    }
}

void OBJcraftSelectCraftTieHunter::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_free();
    RS_craftSelectForget(select);
    delete this;
}

void OBJcraftSelectCraftTieHunter::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_init();
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

void OBJcraftSelectCraftTieHunter::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_init();
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJtieHunter::RS_update();
    }
}

void OBJcraftSelectCraftXWing::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_free();
    RS_craftSelectForget(select);
    delete this;
}

void OBJcraftSelectCraftXWing::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_init();
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

void OBJcraftSelectCraftXWing::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_init();
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJxWing::RS_update();
    }
}

// The Y-wing of the craft selection is removed from the level. It releases the ship only if its model is loaded.
void OBJcraftSelectCraftYWing::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(0) == CRAFT_SHOWN)
        RS_free();
    RS_craftSelectForget(select);
    delete this;
}

void OBJcraftSelectCraftYWing::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_init();
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

void OBJcraftSelectCraftYWing::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_init();
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJyWing::RS_update();
    }
}

void OBJcraftSelectCraftTaunTaun::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_free();
    RS_craftSelectForget(select);
    delete this;
}

// The tauntaun of the craft selection is made, or gets other level data. If its model is loaded it is shown at once.
void OBJcraftSelectCraftTaunTaun::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_init();
        select.RS_putAtPlace(l3d_obj);
        RS_astStartPlaying(*this);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

// Updates the tauntaun of the craft selection for one frame. When another craft was chosen and its model has finished loading, the
// object changes to it first.
void OBJcraftSelectCraftTaunTaun::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_init();
            select.RS_putAtPlace(l3d_obj);
            RS_astStartPlaying(*this);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJtaunTaunCharacter::RS_update();
    }
}

// The AT-PT or the AT-ST of the craft selection is removed from the level.
void OBJcraftSelectCraftATPT::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    OBJaTPT::RS_free();
    RS_craftSelectForget(select);
    delete this;
}

// The AT-PT of the craft selection is made, or gets other level data. If its model is loaded it is shown at once.
void OBJcraftSelectCraftATPT::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_atptInitForSelection(this);
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

// Updates the AT-PT of the craft selection for one frame. When another craft was chosen and its model has finished loading, the
// object changes to it first.
void OBJcraftSelectCraftATPT::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_atptInitForSelection(this);
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJaTPT::RS_update();
    }
}

// The AT-PT or the AT-ST of the craft selection is removed from the level.
void OBJcraftSelectCraftATST::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    OBJaTST::RS_free();
    RS_craftSelectForget(select);
    delete this;
}

// The AT-ST of the craft selection is made, or gets other level data. If its model is loaded it is shown at once.
void OBJcraftSelectCraftATST::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        RS_atstInitAnimated(this, atst_animation_names, 8, "ATSTAI");
        select.RS_putAtPlace(l3d_obj);
        RS_modelInstanceUpdatePose(model_handle);
        tree_item = RS_collideAddObject(this);
        RS_objectFindRooms(this);
    }
}

// Updates the AT-ST of the craft selection for one frame. When another craft was chosen and its model has finished loading, the
// object changes to it first.
void OBJcraftSelectCraftATST::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            RS_atstInitAnimated(this, atst_animation_names, 8, "ATSTAI");
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        OBJaTST::RS_update();
    }
}

// The tripod or the character of the craft selection is removed from the level.
void OBJcraftSelectCraftTripod::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_craftSelectForget(select);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// Updates the tripod of the craft selection. All it does is change to another craft when that was chosen and its model has finished
// loading.
void OBJcraftSelectCraftTripod::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            select.RS_putAtPlace(l3d_obj);
            RS_modelInstanceUpdatePose(model_handle);
            tree_item = RS_collideAddObject(this);
            RS_objectFindRooms(this);
        }
    }
    case CRAFT_SHOWN:
        break;
    }
}

// The tripod or the character of the craft selection is removed from the level.
void OBJcraftSelectCraftCharacter::RS_delete()
{
    OBJcraftSelectCraft &select = *this;

    RS_craftSelectForget(select);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
    delete this;
}

// A character of the craft selection is made, or gets other level data. Once it is loaded the level data gives up the model's name,
// so that OBJcraftSelectCraft::RS_putAtPlace does not load it again.
void OBJcraftSelectCraftCharacter::RS_initFromLevel(L3Dobject *l3d_obj)
{
    OBJcraftSelectCraft &select = *this;

    if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
        L3Dcommon *common = l3d_obj->RS_getCommon();

        if (common)
            common->vrml = 0;
        select.RS_putAtPlace(l3d_obj);
    }
}

// Updates a character of the craft selection. All it does is change to another one when that was chosen and has finished loading.
void OBJcraftSelectCraftCharacter::RS_update()
{
    OBJcraftSelectCraft &select = *this;

    switch (select.RS_updateLoading(0)) {
    case CRAFT_LOADED: {
        L3Dobject *l3d_obj = select.l3d_obj;
        if (select.RS_updateLoading(l3d_obj) == CRAFT_SHOWN) {
            L3Dcommon *common = l3d_obj->RS_getCommon();

            if (common)
                common->vrml = 0;
            select.RS_putAtPlace(l3d_obj);
        }
    }
    case CRAFT_SHOWN:
        break;
    }
}

// Which character of the craft selection it is.
int OBJcraftSelectCraftCharacter::RS_getType()
{
    return RS_l3dSelectCharacterGetType(static_cast<const L3DselectCharacter *>(l3d_obj));
}
