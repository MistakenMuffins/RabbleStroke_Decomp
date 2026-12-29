// The classes OBJtrooperCharacterAI, OBJimperialScientistCharacterAI, OBJniktoCharacterAI, OBJtuskenRaiderCharacterAI, OBJtychoCharacterAI and more.

class type_info;
#pragma implementation "OBJtrooperCharacterAI"
#pragma implementation "OBJimperialScientistCharacterAI"
#pragma implementation "OBJtrooperCharacter"
#pragma implementation "OBJniktoCharacterAI"
#pragma implementation "OBJtuskenRaiderCharacterAI"
#pragma implementation "OBJtuskenRaiderCharacter"
#pragma implementation "OBJtychoCharacterAI"
#pragma implementation "OBJdodonnaCharacterAI"
#pragma implementation "OBJbobaFettCharacterAI"
#pragma implementation "OBJrebelHothTrooperCharacter"
#pragma implementation "OBJqueequayCharacterAI"
#pragma implementation "OBJscoutTrooperCharacterAI"
#pragma implementation "OBJrebelHothTrooperCharacterAI"
#pragma implementation "OBJrebelAssaultTrooperCharacterAI"
#pragma implementation "OBJstormTrooperCharacterAI"
#pragma implementation "R3instCallback"
#pragma implementation "OBJqueequayCharacter"
#pragma implementation "OBJniktoCharacter"
#pragma implementation "OBJtychoCharacter"
#pragma implementation "OBJdodonnaCharacter"
#pragma implementation "OBJbobaFettCharacter"
#pragma implementation "OBJimperialScientistCharacter"
#pragma implementation "OBJstormTrooperCharacter"
#pragma implementation "OBJrebelAssaultTrooperCharacter"
#pragma implementation "OBJscoutTrooperCharacter"

#include "characters/character.h"
#include "characters/trooper_bot.h"
#include "globals.h"

template <> void TrooperCharacter::RS_init();
template <> const char *NiktoCharacterAI::RS_getModelName();
template <> const char *QueequayCharacterAI::RS_getModelName();
template <> const char *StormCommandoCharacterAI::RS_getModelName();
template <> const char *TuskenRaiderCharacterAI::RS_getModelName();
template <> const char *ImperialScientistCharacterAI::RS_getModelName();
template <> const char *TychoCharacterAI::RS_getModelName();
template <> const char *StormTrooperCharacterAI::RS_getModelName();
template <> const char *StormTrooperPadCharacterAI::RS_getModelName();
template <> const char *RebelAssaultTrooperCharacterAI::RS_getModelName();
template <> const char *RebelHothTrooperCharacterAI::RS_getModelName();
template <> const char *DodonnaCharacterAI::RS_getModelName();
template <> const char *BobaFettCharacterAI::RS_getModelName();
template <> const char *ScoutTrooperCharacterAI::RS_getModelName();

// Sets up a trooper from the level data: his state, his AI, his model and, if he has no bot, his weapon for the AI. gets_rifle: he also gets a rifle to hold,
// unless his bot says that he has no weapon.
template <class TROOPER>
static inline void RS_trooperInitFromLevel(TROOPER *trooper, void *record, int gets_rifle)
{
    trooper->RS_init();
    trooper->weapon_grip = trooper->RS_getGrip();
    trooper->RS_aiInit(record, AI_SETS_SIDE, 4);
    RS_objectSetModelByName(trooper, trooper->RS_getModelName(), 4, 0);

    if (trooper->affiliation == SIDE_REBEL) {
        RS_objectAddType(trooper, GRP_TARGET_CLASS_REBEL_TROOPER);
        RS_objectAddType(trooper, GRP_TARGET_CLASS_REBEL_GROUND_UNIT);
    } else if (trooper->affiliation == SIDE_IMPERIAL) {
        RS_objectAddType(trooper, GRP_TARGET_CLASS_IMPERIAL_TROOPER);
        RS_objectAddType(trooper, GRP_TARGET_CLASS_IMPERIAL_GROUND_UNIT);
    }

    trooper->RS_initHighAnimation();
    RS_characterLoadModel(trooper);

    if (!trooper->bot) {
        AIfire *weapon = trooper->RS_getMainWeapon();
        if (weapon) {
            weapon->RS_set(trooper, -1, record, 0);
            trooper->RS_addWeapon(weapon);
        }
    }

    RS_modelInstanceUpdatePose(trooper->model_handle);
    RS_objectAddType(trooper, GRP_DESTRUCTIBLE);
    trooper->tree_item = RS_collideAddObject(trooper);
    RS_objectFindRooms(trooper);

    if (gets_rifle && (!trooper->bot || trooper->bot->info->has_weapon != 0))
        RS_characterSetWeaponType(trooper, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, 0);

    RS_aiCollisionAddFlags(trooper->nearby, NEARBY_CHARACTER | NEARBY_ENEMY);
    RS_characterLoadPictures(trooper);
}

template <class WEAPONS, class CHARACTER>
OBJtrooperCharacter<WEAPONS, CHARACTER>::OBJtrooperCharacter(int type) : CHARACTER(type)
{
}

template <> NiktoCharacterAI *NiktoCharacterAI::RS_create(int type)
{
    return new NiktoCharacterAI(type);
}

template <> void NiktoCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 1);
}

template <class BOT, class CHARACTER>
OBJqueequayCharacterAI<BOT, CHARACTER>::OBJqueequayCharacterAI(int type)
    : OBJtrooperCharacterAI<OBJqueequayCharacterAI<BOT, CHARACTER>, BOT, CHARACTER, OBJcharacterWeapon::WEAPON_TYPE_RIFLE,
                            WPNgenericTrooper, AIMOVEcharacterType1>(type)
{
}

template <> void QueequayCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 1);
}

template <> StormCommandoCharacterAI *StormCommandoCharacterAI::RS_create(int type)
{
    return new StormCommandoCharacterAI(type);
}

template <> void StormCommandoCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 1);
}

template <> TuskenRaiderCharacterAI *TuskenRaiderCharacterAI::RS_create(int type)
{
    return new TuskenRaiderCharacterAI(type);
}

template <> void TuskenRaiderCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 1);
}

template <> ImperialScientistCharacterAI *ImperialScientistCharacterAI::RS_create(int type)
{
    return new ImperialScientistCharacterAI(type);
}

template <> void ImperialScientistCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 1);
}

template <> TychoCharacterAI *TychoCharacterAI::RS_create(int type)
{
    return new TychoCharacterAI(type);
}

template <> void TychoCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 1);
}

template <> StormTrooperCharacterAI *StormTrooperCharacterAI::RS_create(int type)
{
    return new StormTrooperCharacterAI(type);
}

template <> void StormTrooperCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 1);
}

template <> StormTrooperPadCharacterAI *StormTrooperPadCharacterAI::RS_create(int type)
{
    return new StormTrooperPadCharacterAI(type);
}

// He gets no rifle here: StormTrooperPadCharacterAI::RS_init has given him his stun rifle, if he fights with one.
template <> void StormTrooperPadCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 0);
}

template <> RebelAssaultTrooperCharacterAI *RebelAssaultTrooperCharacterAI::RS_create(int type)
{
    return new RebelAssaultTrooperCharacterAI(type);
}

template <> void RebelAssaultTrooperCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 1);
}

template <> RebelHothTrooperCharacterAI *RebelHothTrooperCharacterAI::RS_create(int type)
{
    return new RebelHothTrooperCharacterAI(type);
}

template <> void RebelHothTrooperCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 1);
}

template <> DodonnaCharacterAI *DodonnaCharacterAI::RS_create(int type)
{
    return new DodonnaCharacterAI(type);
}

template <> void DodonnaCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 1);
}

template <> BobaFettCharacterAI *BobaFettCharacterAI::RS_create(int type)
{
    return new BobaFettCharacterAI(type);
}

template <> void BobaFettCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 1);
}

template <> ScoutTrooperCharacterAI *ScoutTrooperCharacterAI::RS_create(int type)
{
    return new ScoutTrooperCharacterAI(type);
}

template <> void ScoutTrooperCharacterAI::RS_initFromLevel(void *record)
{
    RS_trooperInitFromLevel(this, record, 1);
}

// Sets up what all troopers share, with their weapons.
template <> void TrooperCharacter::RS_init()
{
    OBJcharacterType1::RS_init();
    RS_initWeapon(this);
}

template <> void TrooperCharacter::RS_free()
{
    RS_weaponsRelease(*this);
    OBJcharacter::RS_free();
}

// Updates a trooper for one frame: what all characters of his kind share, then his weapons.
template <> void TrooperCharacter::RS_update()
{
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

template <> void TrooperCharacter::RS_playWeaponSound(int, void *, int)
{
}

template <> void NiktoCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *NiktoCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

template <> void NiktoCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

template <> int NiktoCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *NiktoCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *NiktoCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *NiktoCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}

template <> QueequayCharacterAI *QueequayCharacterAI::RS_create(int type)
{
    return new QueequayCharacterAI(type);
}

template <> void QueequayCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *QueequayCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

// Updates a computer-controlled Queequay for one frame.
template <> void QueequayCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJqueequayCharacter__RS_update(this);
}

template <> int QueequayCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *QueequayCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *QueequayCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *QueequayCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}

template <> void StormCommandoCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *StormCommandoCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

template <> void StormCommandoCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

template <> int StormCommandoCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *StormCommandoCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *StormCommandoCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *StormCommandoCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}

template <> void TuskenRaiderCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *TuskenRaiderCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

template <> void TuskenRaiderCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

template <> int OBJtrooperCharacterAI<TuskenRaiderCharacterAI, L3D_ai_TuskenRaiderBot, OBJtuskenRaiderCharacter<TrooperCharacter>, OBJcharacterWeapon::WEAPON_TYPE_RIFLE, WPNgenericTrooper, AIMOVEcharacterType1>::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *TuskenRaiderCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *TuskenRaiderCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *TuskenRaiderCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}

template <> void ImperialScientistCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *ImperialScientistCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

// Updates a computer-controlled scientist of the Empire for one frame. He has no WPNgenericTrooper to update.
template <> void ImperialScientistCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJcharacterType1::RS_update();
}

template <> int ImperialScientistCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *ImperialScientistCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *ImperialScientistCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *ImperialScientistCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}

template <> void TychoCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *TychoCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

template <> void TychoCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

template <> int TychoCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *TychoCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *TychoCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *TychoCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}

template <> void StormTrooperCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *StormTrooperCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

template <> void StormTrooperCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

template <> int StormTrooperCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *StormTrooperCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *StormTrooperCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *StormTrooperCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}

template <> void StormTrooperPadCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *StormTrooperPadCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

template <> void StormTrooperPadCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

template <> int StormTrooperPadCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *StormTrooperPadCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *StormTrooperPadCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *StormTrooperPadCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}

template <> void RebelAssaultTrooperCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *RebelAssaultTrooperCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

template <> void RebelAssaultTrooperCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

template <> int RebelAssaultTrooperCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *RebelAssaultTrooperCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *RebelAssaultTrooperCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *RebelAssaultTrooperCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}

template <> void RebelHothTrooperCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *RebelHothTrooperCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

template <> void RebelHothTrooperCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

template <> int RebelHothTrooperCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *RebelHothTrooperCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *RebelHothTrooperCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *RebelHothTrooperCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}

template <> void DodonnaCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *DodonnaCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

template <> void DodonnaCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

template <> int DodonnaCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *DodonnaCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *DodonnaCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *DodonnaCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}

template <> void BobaFettCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *BobaFettCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

template <> void BobaFettCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

template <> int BobaFettCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *BobaFettCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *BobaFettCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *BobaFettCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}

template <> void ScoutTrooperCharacterAI::RS_delete()
{
    RS_free();
    delete this;
}

template <> const char *ScoutTrooperCharacterAI::RS_getModelName()
{
    return RS_l3dGetCommonModelName(l3d_obj);
}

template <> void ScoutTrooperCharacterAI::RS_update()
{
    RS_updateDetail();
    RS_aiUpdate(frame_seconds);
    OBJcharacterType1::RS_update();
    RS_weaponsUpdate(*this);
}

template <> int ScoutTrooperCharacterAI::RS_getBotKind()
{
    return BOT_TYPE_TROOPER;
}

template <> AstHandler *ScoutTrooperCharacterAI::RS_aiGetAnimation()
{
    AstHandler &animation = *this;
    return &animation;
}

template <> AI *ScoutTrooperCharacterAI::RS_getAi()
{
    AI &ai = *this;
    return &ai;
}

template <> const char *ScoutTrooperCharacterAI::RS_getLevelModelName()
{
    return static_cast<L3DtrooperBot *>(l3d_obj)->RS_getModelName();
}
