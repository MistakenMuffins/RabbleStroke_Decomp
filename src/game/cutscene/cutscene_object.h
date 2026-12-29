#ifndef CUTSCENE_OBJECT_H
#define CUTSCENE_OBJECT_H

// Objects and characters in cutscenes; the ships with a pilot are in cutscene_craft.h.

#include "characters/character.h"
#include "objects/object.h"
#include "player_craft/player_walker.h"

template <> OBJleiaSlaveCharacterIK<LeiaCharacter>::OBJleiaSlaveCharacterIK(int type);

namespace csObjGeneric {

struct CS_OBJimperialEscortCarrier : OBJimperialEscortCarrier {
    int has_guns; // else the level has no record for them

    CS_OBJimperialEscortCarrier(int type) : OBJimperialEscortCarrier(type) {}
    virtual ~CS_OBJimperialEscortCarrier();
    virtual void RS_delete();
};

struct CS_OBJaPC : OBJaPC {
    int has_guns; // else the level has no record for them

    CS_OBJaPC(int type) : OBJaPC(type) {}
    virtual ~CS_OBJaPC();
    virtual void RS_delete();
};

struct CS_OBJstarDestroyer : OBJstarDestroyer {
    int is_complete; // all parts of its model were found

    CS_OBJstarDestroyer(int type) : OBJstarDestroyer(type) {}
    virtual ~CS_OBJstarDestroyer();
    virtual void RS_delete();
};

struct CS_OBJaTAT : OBJaTAT {
    CS_OBJaTAT(int type) : OBJaTAT(type) {}
    virtual ~CS_OBJaTAT();
    virtual int RS_csSendEvent(const CSEventMessage *event, int *is_done) NAMED(csObjGeneric__RS_atatMessage);
};

struct CS_OBJhothGenerator : R3Object {
    CS_OBJhothGenerator(int type) : R3Object(type) {}
    virtual ~CS_OBJhothGenerator();
    virtual void RS_delete();
};

template <class CHARACTER>
struct CS_OBJcharacterType : CHARACTER {
    CS_OBJcharacterType(int type) : CHARACTER(type) {}
};

template <>
struct CS_OBJcharacterType<HanCharacter> : HanCharacter {
    CS_OBJcharacterType(int type);
};

template <class CHARACTER>
struct CS_OBJcharacterType1 : CS_OBJcharacterType<CHARACTER> {
    CS_OBJcharacterType1(int type) : CS_OBJcharacterType<CHARACTER>(type) {}
    virtual void RS_delete();
};

template <class CHARACTER>
struct CS_OBJcharacterType2 : CS_OBJcharacterType<CHARACTER> {
    CS_OBJcharacterType2(int type) : CS_OBJcharacterType<CHARACTER>(type) {}
    virtual void RS_delete();
};

typedef CS_OBJcharacterType1<OBJstormTrooperCharacter<TrooperCharacter> > CS_StormTrooper;
typedef CS_OBJcharacterType1<OBJstormCommandoCharacter<TrooperCharacter> > CS_StormCommando;
typedef CS_OBJcharacterType1<OBJrebelAssaultTrooperCharacter<TrooperCharacter> > CS_RebelCommando;
typedef CS_OBJcharacterType2<LukeCharacter> CS_Luke;
typedef CS_OBJcharacterType2<OBJsarkliCharacterIK<LukeCharacter> > CS_Sarkli;
typedef CS_OBJcharacterType2<HanCharacter> CS_Han;

// Which model a soldier of a cutscene gets: a number for cutscene_soldier_model_names.
enum objBlokeCutsceneMixinBundleId { BUNDLE_REBEL_SNOW_TROOPER, BUNDLE_REBEL_ASSAULT_TROOPER };

// A soldier that is otherwise only seen in a group. BLOKE is his class in the level.
template <class BLOKE, objBlokeCutsceneMixinBundleId BUNDLE_ID>
struct OBJBlokeCutsceneMixin : BLOKE {
    int bundle_id;
    char *unk_244; // deleted with him; 0 at first

    OBJBlokeCutsceneMixin(int type) : BLOKE(type), bundle_id(BUNDLE_ID), unk_244(0) {}
    virtual ~OBJBlokeCutsceneMixin();
    virtual void RS_init();
    virtual const char *RS_getModelName();
};

struct CS_OBJleiaSlaveCharacterIK : OBJleiaSlaveCharacterIK<LeiaCharacter> {
    CS_OBJleiaSlaveCharacterIK(int type) : OBJleiaSlaveCharacterIK<LeiaCharacter>(type) {}
    virtual ~CS_OBJleiaSlaveCharacterIK();
    virtual void RS_delete();
};

struct CS_OBJdarthVadarCharacter : OBJdarthVadarCharacter {
    CS_OBJdarthVadarCharacter(int type) : OBJdarthVadarCharacter(type) {}
    virtual ~CS_OBJdarthVadarCharacter();
    virtual void RS_delete();
};

}

#endif
