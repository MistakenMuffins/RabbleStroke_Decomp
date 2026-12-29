#include "level_data/level_data.h"
#include "objects/multiplayer.h"
#include "objects/object_table.h"
#include "player/player.h"
#include "scripts/script.h"

// 1: its object does not come into the level.
static inline void RS_setHeld(L3Dobject *l3d_obj, int is_held)
{
    L3DpickupPart *part = l3d_obj->RS_getPickupPart();
    if (part)
        part->is_held = is_held;
}

static inline void RS_removeObjects(L3Dobject *l3d_obj)
{
    RecordObjectIterator iterator;
    int handle;
    while ((handle = RS_recordObjectIterFirst(l3d_obj, &iterator)) != -1)
        RS_objectRemoveByHandle(handle);
}

// Script command: changes one of the places where players get another craft (OBJcraftSelectAI). When its object is not in the level the level
// data are changed instead, also those of the other place that belongs to it.
int RS_scriptChangeCraftSelect(const CraftSelectCommand *command)
{
    L3Dobject *l3d_obj = RS_l3dObjectFromHandle(command->craft_select);
    if (!l3d_obj || l3d_obj->object_class != L3D_CLASS_CRAFT_SELECT)
        return 0;

    int handle = RS_recordObjectIterFirst(l3d_obj, 0);
    if (handle == -1) {
        if (command->action == CRAFT_SELECT_OFF) {
            RS_setHeld(l3d_obj, 1);
            RS_removeObjects(l3d_obj);
            l3d_obj = RS_l3dObjectFromHandle(static_cast<L3DcraftSelect *>(l3d_obj)->craft);
            if (l3d_obj) {
                RS_setHeld(l3d_obj, 1);
                RS_removeObjects(l3d_obj);
            }
        } else {
            RS_setHeld(l3d_obj, 0);
            l3d_obj = RS_l3dObjectFromHandle(static_cast<L3DcraftSelect *>(l3d_obj)->craft);
            if (l3d_obj)
                RS_setHeld(l3d_obj, 0);
        }
    } else {
        OBJcraftSelectAI *craft_select = dynamic_cast<OBJcraftSelectAI *>(RS_handleResolve(handle));
        if (!craft_select)
            return 0;
        if (command->action == CRAFT_SELECT_ON)
            RS_craftSelectSetOff(craft_select, 0);
        else if (command->action == CRAFT_SELECT_OFF)
            RS_craftSelectSetOff(craft_select, 1);
        else if (command->action == CRAFT_SELECT_COLORS_0)
            craft_select->symbol_colors = 0;
        else if (command->action == CRAFT_SELECT_COLORS_1)
            craft_select->symbol_colors = 1;
        else if (command->action == CRAFT_SELECT_COLORS_2)
            craft_select->symbol_colors = 2;
    }
    return 0;
}

// The kind of player that a script means: scripts have their own numbers for the craft and people that a player can be.
int RS_scriptGetPlayerType(int craft)
{
    switch (craft) {
    case 0:
        return PLAYER::PLAYER_TYPE_AWING;
    case 1:
        return PLAYER::PLAYER_TYPE_ATAT_GUN;
    case 2:
        return PLAYER::PLAYER_TYPE_ATPT;
    case 3:
        return PLAYER::PLAYER_TYPE_ATST;
    case 4:
        return PLAYER::PLAYER_TYPE_BWING;
    case 5:
        return PLAYER::PLAYER_TYPE_CLOUD_CAR;
    case 6:
        return PLAYER::PLAYER_TYPE_FALCON_GUN;
    case 7:
        return PLAYER::PLAYER_TYPE_FALCON_MINI_GUN;
    case 8:
        return PLAYER::PLAYER_TYPE_FALCON;
    case 9:
        return PLAYER::PLAYER_TYPE_JSF;
    case 10:
        return PLAYER::PLAYER_TYPE_LUKE_SNOW_SPEEDER;
    case 11:
        return PLAYER::PLAYER_TYPE_LUKE_DAGOBAH;
    case 12:
        return PLAYER::PLAYER_TYPE_LUKE_DANTOOINE;
    case 13:
        return PLAYER::PLAYER_TYPE_LUKE_ENDOR;
    case 14:
        return PLAYER::PLAYER_TYPE_LUKE_ENDOR_JEDI;
    case 15:
        return PLAYER::PLAYER_TYPE_LUKE_FARMBOY;
    case 16:
        return PLAYER::PLAYER_TYPE_LUKE_FARMBOY_REG_BELT;
    case 17:
        return PLAYER::PLAYER_TYPE_LUKE_JEDI;
    case 18:
        return PLAYER::PLAYER_TYPE_LUKE_RALLTIIR;
    case 19:
        return PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER;
    case 20:
        return PLAYER::PLAYER_TYPE_LUKE_STORM_TROOPER_NH;
    case 21:
        return PLAYER::PLAYER_TYPE_LUKE_YAVIN;
    case 22:
        return PLAYER::PLAYER_TYPE_NSF;
    case 23:
        return PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE;
    case 24:
        return PLAYER::PLAYER_TYPE_SKY_HOPPER;
    case 25:
        return PLAYER::PLAYER_TYPE_SLAVE;
    case 26:
        return PLAYER::PLAYER_TYPE_SNOW_SPEEDER;
    case 27:
        return PLAYER::PLAYER_TYPE_SPEEDER_BIKE;
    case 28:
        return PLAYER::PLAYER_TYPE_TAUNTAUN;
    case 29:
        return PLAYER::PLAYER_TYPE_TIE_FIGHTER;
    case 30:
        return PLAYER::PLAYER_TYPE_TIE_BOMBER;
    case 31:
        return PLAYER::PLAYER_TYPE_TIE_VADER;
    case 32:
        return PLAYER::PLAYER_TYPE_TIE_HUNTER;
    case 33:
        return PLAYER::PLAYER_TYPE_XWING;
    case 34:
        return PLAYER::PLAYER_TYPE_YWING;
    case 35:
        return PLAYER::PLAYER_TYPE_IMPERIAL_TRIPOD_GUN;
    case 36:
        return PLAYER::PLAYER_TYPE_LAND_SPEEDER;
    case 37:
        return PLAYER::PLAYER_TYPE_SWOOP_BIKE;
    case 38:
        return PLAYER::PLAYER_TYPE_HAN_ENDOR;
    case 39:
        return PLAYER::PLAYER_TYPE_HAN_EMPIRE;
    }
    return PLAYER::PLAYER_TYPE_COUNT;
}

// Script condition: whether any player has a certain craft.
int RS_scriptCondAnyPlayerHasCraft(const AnyCraftCondition *condition)
{
    for (unsigned int i = 0; i < player_manager->RS_getCount(); i++) {
        PLAYER *player = player_manager->RS_getPlayer(i);
        if (player && player->RS_getCraftType() == RS_scriptGetPlayerType(condition->craft))
            return 1;
    }
    return 0;
}
