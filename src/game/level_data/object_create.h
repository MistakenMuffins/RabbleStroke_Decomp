#ifndef OBJECT_CREATE_H
#define OBJECT_CREATE_H

// Making the objects of a level from its level data (RS_objectCreate).

#include "characters/character.h"
#include "objects/cloaking_device.h"
#include "objects/floaty_force_object.h"
#include "objects/fog_object.h"
#include "globals.h"
#include "vehicles/hangar_craft.h"
#include "level_data/level_data.h"
#include "menus/level_select.h"
#include "objects/multiplayer.h"
#include "objects/placed_bombs.h"
#include "objects/decompose.h"
#include "player/player.h"
#include "player_craft/player_walker.h"
#include "vehicles/select_craft.h"
#include "sky/sky.h"
#include "objects/space_station.h"
#include "vehicles/speeder_bike.h"
#include "characters/wedge_ai.h"

// What RS_objectCreate can do with an object of the level data.
enum ObjectAction {
    OBJECT_CREATE = 0, // makes the object and gives its handle
    OBJECT_LOAD = 1, // what its class needs is loaded when the level starts. Returns 0 if there is nothing to make of it
    OBJECT_UNLOAD = 2,
    OBJECT_GET_SIZE = 3
};

// How OBJECT_GET_SIZE gives the size.
enum ObjectSizeKind {
    OBJECT_SIZE_NONE = 0,
    OBJECT_SIZE_OF_MODEL = 1, // the caller has to ask its model
    OBJECT_SIZE_KNOWN = 2
};

struct ObjectResult {
    union {
        int handle; // of the new object, or -1
        int size_kind; // see ObjectSizeKind
    };
    float size; // only with OBJECT_SIZE_KNOWN
};

enum { OBJECT_CLASS_MAX = 512 };

extern "C" {

extern int last_object_priority; // the priority of the object that was made last

extern unsigned int loaded_classes[OBJECT_CLASS_MAX / 32]; // the classes that were loaded, one bit for each

int RS_objectCreate(L3Dobject *l3d_obj, int action, ObjectResult *result);
int RS_l3dGetObjectSize(L3Dobject *l3d_obj, float *size); // how large an object of it is, before there is one. Returns 0 if it has no size
int RS_modelGetSphereByName(const char *model_name, Vec3 *center, float *radius);
int RS_l3dGetModelSphere(L3Dobject *l3d_obj, Vec3 *center, float *radius); // the sphere around its model; returns 0 if it has none
void RS_loadedClassesClear(int unused); // forgets which classes were loaded
void RS_loadedClassesUnload(); // unloads all classes

// In the next functions "create" makes an object, "set up" gives it what the level data says, and "load" and "unload" are for the
// whole class. They are in the order in which RS_objectCreate needs them.
int RS_objectGetNoSize(L3Dobject *l3d_obj, float *size);
int RS_l3dDisableCreate(L3Dobject *l3d_obj);
OBJblockadeRunnerAI *RS_blockadeRunnerCtorA(int priority);
int RS_starDestroyerDisableGunCreate(L3Dobject *l3d_obj);
int RS_sdShieldGenDisableCreate(L3Dobject *l3d_obj);
int RS_sdComDeckDisableCreate(L3Dobject *l3d_obj);
int RS_imperialLanderHoldCargo(const L3DimperialLander *l3d_lander);
int RS_atstLanderHoldCargo(const L3DatstLander *l3d_lander);
int RS_landingShipPrepareLevelData(const L3DlandingShip *l3d_ship);
BakaraSpaceStationAI *RS_spaceStationCreate(int priority);
int RS_wingmanCreateXWing(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateAWing(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateBWing(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateCloudCar(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateSnowSpeeder(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateYWing(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateForFalcon(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateTieFighter(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateTieBomber(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateTieHunter(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateSkyHopper(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateImperialShuttle(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateTieInterceptor(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateNSF(L3Dobject *l3d_obj, ObjectResult *result);
int RS_wingmanCreateJSF(L3Dobject *l3d_obj, ObjectResult *result);
int RS_figurePicturesLoad(L3Dobject *l3d_obj);
int RS_figurePicturesFree(L3Dobject *l3d_obj);
StormTrooperCharacterAI *OBJstormTrooperCharacterAI__RS_create(int priority);
void OBJstormTrooperCharacterAI__RS_initFromLevel(StormTrooperCharacterAI *object, L3Dobject *l3d_obj);
int RS_characterPrepare(L3Dobject *l3d_obj);
int RS_characterFreePictures(L3Dobject *l3d_obj);
StormTrooperPadCharacterAI *OBJstormTrooperPadCharacterAI__RS_create(int priority);
void OBJstormTrooperPadCharacterAI__RS_initWithArmament(StormTrooperPadCharacterAI *object, L3Dobject *l3d_obj);
ScoutTrooperCharacterAI *OBJscoutTrooperCharacterAI__RS_create(int priority);
void OBJscoutTrooperCharacterAI__RS_initFromLevel(ScoutTrooperCharacterAI *object, L3Dobject *l3d_obj);
StormCommandoCharacterAI *OBJstormCommandoCharacterAI__RS_create(int priority);
void OBJstormCommandoCharacterAI__RS_initFromLevel(StormCommandoCharacterAI *object, L3Dobject *l3d_obj);
TuskenRaiderCharacterAI *OBJtuskenRaiderCharacterAI__RS_create(int priority);
void OBJtuskenRaiderCharacterAI__RS_initFromLevel(TuskenRaiderCharacterAI *object, L3Dobject *l3d_obj);
NiktoCharacterAI *OBJniktoCharacterAI__RS_create(int priority);
void OBJniktoCharacterAI__RS_initFromLevel(NiktoCharacterAI *object, L3Dobject *l3d_obj);
QueequayCharacterAI *OBJqueequayCharacterAI__RS_create(int priority);
void OBJqueequayCharacterAI__RS_initFromLevel(QueequayCharacterAI *object, L3Dobject *l3d_obj);
BobaFettCharacterAI *OBJbobaFettCharacterAI__RS_create(int priority);
void OBJbobaFettCharacterAI__RS_initFromLevel(BobaFettCharacterAI *object, L3Dobject *l3d_obj);
ImperialScientistCharacterAI *OBJimperialScientistCharacterAI__RS_create(int priority);
void OBJimperialScientistCharacterAI__RS_initFromLevel(ImperialScientistCharacterAI *object, L3Dobject *l3d_obj);
RebelAssaultTrooperCharacterAI *OBJrebelAssaultTrooperCharacterAI__RS_create(int priority);
void OBJrebelAssaultTrooperCharacterAI__RS_initFromLevel(RebelAssaultTrooperCharacterAI *object, L3Dobject *l3d_obj);
RebelHothTrooperCharacterAI *OBJrebelHothTrooperCharacterAI__RS_create(int priority);
void OBJrebelHothTrooperCharacterAI__RS_initFromLevel(RebelHothTrooperCharacterAI *object, L3Dobject *l3d_obj);
HanDS1CharacterAI *OBJhanDS1CharacterIKAI__RS_create(int priority);
void OBJhanDS1CharacterIKAI__RS_initFromLevel(HanDS1CharacterAI *object, L3Dobject *l3d_obj);
HanStormTrooper2CharacterAI *OBJhanStormTrooper2CharacterIKAI__RS_create(int priority);
void OBJhanStormTrooper2CharacterIKAI__RS_initFromLevel(HanStormTrooper2CharacterAI *object, L3Dobject *l3d_obj);
HanStormTrooperNHCharacterAI *OBJhanStormTrooperNHCharacterIKAI__RS_create(int priority);
void OBJhanStormTrooperNHCharacterIKAI__RS_initFromLevel(HanStormTrooperNHCharacterAI *object, L3Dobject *l3d_obj);
LeiaDS1CharacterAI *OBJleiaDS1CharacterIKAI__RS_create(int priority);
void OBJleiaDS1CharacterIKAI__RS_initFromLevel(LeiaDS1CharacterAI *object, L3Dobject *l3d_obj);
LeiaSlaveCharacterAI *OBJleiaSlaveCharacterIKAI__RS_create(int priority);
void OBJleiaSlaveCharacterIKAI__RS_initFromLevel(LeiaSlaveCharacterAI *object, L3Dobject *l3d_obj);
LeiaBespinCharacterAI *OBJleiaBespinCharacterIKAI__RS_create(int priority);
void OBJleiaBespinCharacterIKAI__RS_initFromLevel(LeiaBespinCharacterAI *object, L3Dobject *l3d_obj);
LandoCharacterAI *OBJlandoCharacterIKAI__RS_create(int priority);
void OBJlandoCharacterIKAI__RS_initFromLevel(LandoCharacterAI *object, L3Dobject *l3d_obj);
TychoCharacterAI *OBJtychoCharacterAI__RS_create(int priority);
void OBJtychoCharacterAI__RS_initFromLevel(TychoCharacterAI *object, L3Dobject *l3d_obj);
DodonnaCharacterAI *OBJdodonnaCharacterAI__RS_create(int priority);
void OBJdodonnaCharacterAI__RS_initFromLevel(DodonnaCharacterAI *object, L3Dobject *l3d_obj);
int RS_floatyPrepareLevelData(L3Dobject *l3d_obj);
int OBJstaticEndorGenerator__RS_load(L3Dobject *l3d_obj);
int OBJstaticEndorGenerator__RS_unload(L3Dobject *l3d_obj);
int OBJds2FireAI__RS_load(L3Dobject *l3d_obj);
GasCollectorAI *OBJgasCollectorAI__RS_create(int priority);
int OBJplayerVsModeSettings__RS_load(L3Dobject *l3d_obj);
int RS_pickupPrepare(L3Dobject *l3d_obj);
GenericStaticAI *OBJgenericStatic__RS_create(int priority);
GenericStaticAnimatedAI *OBJgenericStaticAnimated__RS_create(int priority);
GenericStaticMovieAI *OBJgenericStaticMovie__RS_create(int priority);
GenericStaticInvisibleAI *OBJgenericStaticInvisible__RS_create(int priority);
GenericMovingAI *OBJgenericMoving__RS_create(int priority);
void RS_waterfallCountSprayPlaces(OBJwaterfall *waterfall); // counts the places for its spray
int RS_waterfallsLoad(L3Dobject *l3d_obj);
int RS_spawnerInit(L3Dspawner *spawner);
int RS_flockPrepareLevelData(L3Dobject *l3d_obj);
R3Object *RS_hangarCraftCreate(int priority, const L3DhangarCraft *l3d_craft);
void RS_hangarCraftInit(R3Object *object, L3DhangarCraft *l3d_craft); // sets up what RS_hangarCraftCreate made
int RS_hangarCraftPrepareLevelData(L3DhangarCraft *l3d_craft); // before the objects are made: of a craft and its other one only one is needed. Returns 0

}

#endif
