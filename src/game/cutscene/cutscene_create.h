#ifndef CUTSCENE_CREATE_H
#define CUTSCENE_CREATE_H

#include "objects/object.h"

struct AnimClip;

// What an object of a cutscene is made from: a CSActorInfo with its offsets as texts.
struct CSObjectInfo {
    const char *model_name;
    const char *animation_name; // or 0
    const char *type_name; // "xwing", see RS_csObjectInit
    const char *actor_type; // "player" for the craft of a player
    int loop_count; // how often the animation is played
    float speed; // of the animation
    float start; // where the animation starts, in seconds
    int has_parts; // the cutscene moves parts of its model
    const char *l3d_name; // not empty: an object of the level plays it, the one that was made from this record
};

// The file of an animation for an object of a cutscene that has a name of its own.
struct CSAnimationFile {
    int clip_offset; // from the start of the file

    AnimClip *RS_getClip()
    {
        int address = (int)this + clip_offset;
        return (AnimClip *)address;
    }
};

extern "C" {

OBJcsGeneric *RS_csObjectCreate(int type);
void RS_csObjectInit(OBJcsGeneric *object, const CSObjectInfo *info, float *first_frame, float *last_frame); // sets it up; gives its animation's length
void RS_csObjectUpdate(OBJcsGeneric *object);
void RS_csObjectDelete(OBJcsGeneric *object);
void RS_csObjectUseLevelObject(OBJcsGeneric *object, L3Dobject *l3d_object); // it stands for the object that was made from this record
void RS_csObjectRestoreEngines(OBJcsGeneric *object, R3Object *other); // these two are about the engines of the object that it stands for: as before,
void RS_csObjectStopEngines(OBJcsGeneric *object, R3Object *other); // and off

// One for each type_name. All but the ones for the doors are made here; each gets the CSObjectInfo and none uses it.
R3Object *RS_createAtat(const CSObjectInfo *info);
R3Object *RS_createAtpt(const CSObjectInfo *info);
R3Object *RS_createAtst(const CSObjectInfo *info);
R3Object *RS_createAwing(const CSObjectInfo *info);
R3Object *RS_createBakuraMissileTower(const CSObjectInfo *info);
R3Object *RS_createBwing(const CSObjectInfo *info);
R3Object *RS_createCloudCar(const CSObjectInfo *info);
R3Object *RS_createDarthVader(const CSObjectInfo *info);
R3Object *RS_createFalcon(const CSObjectInfo *info);
R3Object *RS_createGfxRebelAssault(const CSObjectInfo *info);
R3Object *RS_createGroundRebelCommando(const CSObjectInfo *info);
R3Object *RS_createGroundRebelHoth(const CSObjectInfo *info);
R3Object *RS_createHanIk(const CSObjectInfo *info);
R3Object *RS_createHothGenerator(const CSObjectInfo *info);
R3Object *RS_createHothIonCannon(const CSObjectInfo *info);
R3Object *RS_createHothObservation(const CSObjectInfo *info);
R3Object *RS_createImpApc(const CSObjectInfo *info);
R3Object *RS_createImpLandingShip(const CSObjectInfo *info);
R3Object *RS_createImpLoader(const CSObjectInfo *info);
R3Object *RS_createImpLoaderAtst(const CSObjectInfo *info);
R3Object *RS_createImpLoaderAtstBox(const CSObjectInfo *info);
R3Object *RS_createImpShuttle(const CSObjectInfo *info);
R3Object *RS_createImpSubmarine(const CSObjectInfo *info);
R3Object *RS_createImpTanker(const CSObjectInfo *info);
R3Object *RS_createJsf(const CSObjectInfo *info);
R3Object *RS_createLandSpeeder(const CSObjectInfo *info);
R3Object *RS_createLukeIk(const CSObjectInfo *info);
R3Object *RS_createNsf(const CSObjectInfo *info);
R3Object *RS_createRebBlockadeRunner(const CSObjectInfo *info);
R3Object *RS_createRebCalamCruiser(const CSObjectInfo *info);
R3Object *RS_createRebCalamHq(const CSObjectInfo *info);
R3Object *RS_createRebCruiser(const CSObjectInfo *info);
R3Object *RS_createRebTransport(const CSObjectInfo *info);
R3Object *RS_createRepublicGunship(const CSObjectInfo *info);
R3Object *RS_createSarkliIk(const CSObjectInfo *info);
R3Object *RS_createSlave1(const CSObjectInfo *info);
R3Object *RS_createSlaveLeia(const CSObjectInfo *info);
R3Object *RS_createSpeeder(const CSObjectInfo *info);
R3Object *RS_createSpeederBike(const CSObjectInfo *info);
R3Object *RS_createStarDestroyer(const CSObjectInfo *info);
R3Object *RS_createStormCommando(const CSObjectInfo *info);
R3Object *RS_createStormtrooper(const CSObjectInfo *info);
R3Object *RS_createSwoopBike(const CSObjectInfo *info);
R3Object *RS_createT16(const CSObjectInfo *info);
R3Object *RS_createTauntaun(const CSObjectInfo *info);
R3Object *RS_createTieBomber(const CSObjectInfo *info);
R3Object *RS_createTieHunter(const CSObjectInfo *info);
R3Object *RS_createTieInterceptor(const CSObjectInfo *info);
R3Object *RS_createTieStandard(const CSObjectInfo *info);
R3Object *RS_createTieVader(const CSObjectInfo *info);
R3Object *RS_createXwing(const CSObjectInfo *info);
R3Object *RS_createXwingHangar(const CSObjectInfo *info);
R3Object *RS_createYwing(const CSObjectInfo *info);
R3Object *RS_createYwingHangar(const CSObjectInfo *info);
R3Object *RS_csCreateImperialEscortCarrier(const CSObjectInfo *info);

}

#endif
