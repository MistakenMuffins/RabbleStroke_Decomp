#include "animation/animation.h"
#include "characters/character.h"
#include "cutscene/cutscene.h"
#include "graphics/image.h"
#include "level_data/object_create.h"
#include "movie/video.h"
#include "objects/object_table.h"
#include "scripts/script.h"

// Makes one object and sets it up.
#define CREATE_OBJECT(CLASS, CREATION, SET_UP) \
    { \
        CLASS *object = CREATION; \
        object->RS_lock(); \
        SET_UP; \
        object->RS_unlock(); \
        result->handle = object->RS_getHandle(); \
    }

// All that a class can do. CREATION gets the priority as "priority", SET_UP the object as "object".
#define OBJECT_CLASS(PRIORITY, CLASS, CREATION, SET_UP, LOAD, UNLOAD, SIZE_KIND) \
    switch (action) { \
    case OBJECT_CREATE: { \
        const int priority = PRIORITY; \
        last_object_priority = priority; \
        CREATE_OBJECT(CLASS, CREATION, SET_UP) \
        return 1; \
    } \
    case OBJECT_GET_SIZE: \
        result->size_kind = SIZE_KIND; \
        return result->size_kind != OBJECT_SIZE_NONE; \
    case OBJECT_LOAD: \
        return LOAD; \
    case OBJECT_UNLOAD: \
        return UNLOAD; \
    } \
    break;

// The same for the people who are a simple "bloke" in some levels (the first class) and a real character in the others.
#define OBJECT_CLASS_BLOKE(PRIORITY, BLOKE, CREATION, SET_UP, LOAD, UNLOAD, CHARACTER, CREATION_2, SET_UP_2, LOAD_2, UNLOAD_2, SIZE_KIND) \
    switch (action) { \
    case OBJECT_CREATE: { \
        const int priority = PRIORITY; \
        last_object_priority = priority; \
        if (current_game->has_no_landscape) \
            CREATE_OBJECT(BLOKE, CREATION, SET_UP) \
        else \
            CREATE_OBJECT(CHARACTER, CREATION_2, SET_UP_2) \
        return 1; \
    } \
    case OBJECT_GET_SIZE: \
        if (current_game->has_no_landscape) \
            result->size_kind = SIZE_KIND; \
        else \
            result->size_kind = SIZE_KIND; \
        return result->size_kind != OBJECT_SIZE_NONE; \
    case OBJECT_LOAD: \
        if (current_game->has_no_landscape) \
            return LOAD; \
        else \
            return LOAD_2; \
    case OBJECT_UNLOAD: \
        if (current_game->has_no_landscape) \
            return UNLOAD; \
        else \
            return UNLOAD_2; \
    } \
    break;

// Makes the object that belongs to an entry of the level data. It also answers three other questions about the class of the entry: see
// ObjectAction.
int RS_objectCreate(L3Dobject *l3d_obj, int action, ObjectResult *result)
{
    switch (l3d_obj->object_class) {
    case L3D_CLASS_A_WING:
        OBJECT_CLASS(10, OBJaWingAI, OBJaWingAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_B_WING:
        OBJECT_CLASS(10, OBJbWingAI, OBJbWingAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_X_WING:
        OBJECT_CLASS(10, OBJxWingAI, OBJxWingAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_Y_WING:
        OBJECT_CLASS(10, OBJyWingAI, OBJyWingAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_MILLENIUM_FALCON:
        OBJECT_CLASS(10, OBJmilleniumFalconAI, OBJmilleniumFalconAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1,
                     1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SNOW_SPEEDER:
        OBJECT_CLASS(10, OBJsnowSpeederAI, OBJsnowSpeederAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CLOUD_CAR:
        OBJECT_CLASS(10, OBJcloudCarAI, OBJcloudCarAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_STATIC_MILLENIUM_FALCON:
        OBJECT_CLASS(10, OBJstaticMilleniumFalconAI, new OBJstaticMilleniumFalconAI(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SKY_HOPPER:
        OBJECT_CLASS(10, OBJskyHopperAI, OBJskyHopperAI::RS_create(priority), object->RS_initCraftAI(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SPEEDER_BIKE:
        OBJECT_CLASS(9, OBJspeederBikeAI, OBJspeederBikeAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TYCHO_SPEEDER_BIKE:
        OBJECT_CLASS(9, OBJtychoSpeederBikeAI, OBJtychoSpeederBikeAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TIE_FIGHTER:
        OBJECT_CLASS(9, OBJtieFighterAI, OBJtieFighterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TIE_BOMBER:
        OBJECT_CLASS(9, OBJtieBomberAI, OBJtieBomberAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TIE_INTERCEPTOR:
        OBJECT_CLASS(9, OBJtieInterceptorAI, OBJtieInterceptorAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TIE_VADER:
        OBJECT_CLASS(9, OBJtieVaderAI, OBJtieVaderAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TIE_HUNTER:
        OBJECT_CLASS(9, OBJtieHunterAI, OBJtieHunterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_IMPERIAL_SHUTTLE:
        OBJECT_CLASS(9, OBJimperialShuttleAI, OBJimperialShuttleAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1,
                     1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_IMPERIAL_DRONE:
        OBJECT_CLASS(9, OBJimperialDroneAI, OBJimperialDroneAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_REPUBLIC_GUNSHIP:
        OBJECT_CLASS(9, OBJrepublicGunshipAI, OBJrepublicGunshipAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_REPUBLIC_GUNSHIP_WING_GUN:
        OBJECT_CLASS(9, OBJrepublicGunshipWingGunAI, new OBJrepublicGunshipWingGunAI(priority), object->RS_initFromLevel(l3d_obj),
                     RS_l3dDisableCreate(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_REPUBLIC_GUNSHIP_DOOR_GUN:
        OBJECT_CLASS(9, OBJrepublicGunshipDoorGunAI, new OBJrepublicGunshipDoorGunAI(priority), object->RS_initFromLevel(l3d_obj),
                     RS_l3dDisableCreate(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SKIFF:
        OBJECT_CLASS(9, OBJskiffAI, OBJskiffAI::RS_create(priority), object->RS_initCraftAI(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SKIFF_RAIL_GUNNER:
        OBJECT_CLASS(9, OBJskiffRailGunnerAI, new OBJskiffRailGunnerAI(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SEEKER_BALL:
        OBJECT_CLASS(9, OBJseekerBallAI, OBJseekerBallAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SAIL_BARGE:
        OBJECT_CLASS(9, OBJsailBargeAI, OBJsailBargeAI::RS_create(priority), object->RS_initCraftAI(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_ATST:
        OBJECT_CLASS(13, OBJaTSTAI, OBJaTSTAI::RS_create(priority), object->RS_initFromLevel(static_cast<L3DaTST *>(l3d_obj)), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_ATST_275:
        OBJECT_CLASS(13, OBJaTSTAI, OBJaTSTAI::RS_create(priority), object->RS_initFromLevel(static_cast<L3DaTST *>(l3d_obj)), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_ATAT:
        OBJECT_CLASS(13, OBJaTATAI, OBJaTATAI::RS_create(priority), object->RS_initFromLevel(static_cast<L3DaTAT *>(l3d_obj)), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_ATPT:
        OBJECT_CLASS(13, OBJaTPTAI, OBJaTPTAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_ATPT_242:
        OBJECT_CLASS(13, OBJaTPTAI, OBJaTPTAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_REBEL_CRUISER:
        OBJECT_CLASS(13, OBJrebelCruiserAI, OBJrebelCruiserAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_REBEL_CRUISER_ISON:
        OBJECT_CLASS(13, OBJrebelCruiserIsonAI, OBJrebelCruiserIsonAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_REBEL_TRANSPORT:
        OBJECT_CLASS(13, OBJrebelTransportAI, OBJrebelTransportAI::RS_create(priority),
                     object->RS_initFromLevel(static_cast<L3DrebelTransport *>(l3d_obj)), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BLOCKADE_RUNNER:
        OBJECT_CLASS(13, OBJblockadeRunnerAI, RS_blockadeRunnerCtorA(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CALAMARI_CRUISER:
        OBJECT_CLASS(13, OBJcalamariCruiserAI, OBJcalamariCruiserAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1,
                     1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CALAMARI_CRUISER_HQ:
        OBJECT_CLASS(13, OBJcalamariCruiserHQAI, OBJcalamariCruiserHQAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), 1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_STAR_DESTROYER:
        OBJECT_CLASS(13, OBJstarDestroyerAI, OBJstarDestroyerAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_starDestroyerDisableGunCreate(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_STAR_DESTROYER_SHIELD_GENERATOR:
        OBJECT_CLASS(13, OBJsdShieldGen, OBJsdShieldGen::RS_create(priority), object->RS_init(l3d_obj), RS_sdShieldGenDisableCreate(l3d_obj), 1,
                     OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_STAR_DESTROYER_COM_DECK:
        OBJECT_CLASS(13, OBJsdComDeck, OBJsdComDeck::RS_create(priority), object->RS_init(l3d_obj), RS_sdComDeckDisableCreate(l3d_obj), 1,
                     OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_GUN_56:
        OBJECT_CLASS(13, OBJsdIonCannonAI, OBJsdIonCannonAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_l3dDisableCreate(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_STAR_DESTROYER_GUN_58:
        OBJECT_CLASS(9, OBJsdSmallGunAI, OBJsdSmallGunAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     !(static_cast<L3DmodelObject *>(l3d_obj)->common.flags & L3D_COMMON_NOT_MARKED))
    case L3D_CLASS_GUN_57:
        OBJECT_CLASS(13, OBJsdIonCannonAI, OBJsdIonCannonAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_l3dDisableCreate(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_STAR_DESTROYER_GUN_59:
        OBJECT_CLASS(9, OBJsdSmallGunAI, OBJsdSmallGunAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_l3dDisableCreate(l3d_obj), 1, !(static_cast<L3DmodelObject *>(l3d_obj)->common.flags & L3D_COMMON_NOT_MARKED))
    case L3D_CLASS_IMPERIAL_LANDER:
        OBJECT_CLASS(13, OBJimperialLanderAI, OBJimperialLanderAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_imperialLanderHoldCargo(static_cast<const L3DimperialLander *>(l3d_obj)), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_IMPERIAL_ATST_LANDER:
        OBJECT_CLASS(13, OBJimperialATSTLanderAI, OBJimperialATSTLanderAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_atstLanderHoldCargo(static_cast<const L3DatstLander *>(l3d_obj)), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CRASHED_STAR_DESTROYER:
        OBJECT_CLASS(13, OBJcrashedStarDestroyerAI, new OBJcrashedStarDestroyerAI(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_IMPERIAL_TANKER:
        OBJECT_CLASS(13, OBJimperialTankerAI, OBJimperialTankerAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_IMPERIAL_LANDING_SHIP:
        OBJECT_CLASS(13, OBJimperialLandingShipAI, OBJimperialLandingShipAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_landingShipPrepareLevelData(static_cast<const L3DlandingShip *>(l3d_obj)), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_IMPERIAL_ESCORT_CARRIER:
        OBJECT_CLASS(13, OBJimperialEscortCarrierAI, OBJimperialEscortCarrierAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BAKURA_SPACE_STATION:
        OBJECT_CLASS(13, BakaraSpaceStationAI, RS_spaceStationCreate(priority), OBJbakaraSpaceStationAI__RS_initFromLevel(object, l3d_obj),
                     RS_spaceStationDisableGunCreate(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_GUN_298:
        OBJECT_CLASS(9, OBJbakuraStationGunAI, OBJbakuraStationGunAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TIE_FIGHTER_138:
        OBJECT_CLASS(13, OBJtieFighterAI, OBJtieFighterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_X_WING_133:
        OBJECT_CLASS(13, OBJxWingAI, OBJxWingAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_A_WING_134:
        OBJECT_CLASS(13, OBJaWingAI, OBJaWingAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_B_WING_135:
        OBJECT_CLASS(13, OBJbWingAI, OBJbWingAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_Y_WING_136:
        OBJECT_CLASS(13, OBJyWingAI, OBJyWingAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SNOW_SPEEDER_137:
        OBJECT_CLASS(13, OBJsnowSpeederAI, OBJsnowSpeederAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TIE_INTERCEPTOR_257:
        OBJECT_CLASS(13, OBJtieInterceptorAI, OBJtieInterceptorAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TIE_HUNTER_348:
        OBJECT_CLASS(13, OBJtieHunterAI, OBJtieHunterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SKY_HOPPER_256:
        OBJECT_CLASS(13, OBJskyHopperAI, OBJskyHopperAI::RS_create(priority), object->RS_initCraftAI(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_WINGMAN:
        switch (action) {
        case OBJECT_CREATE: {
            L3Dobject *start = RS_l3dObjectFromHandle(static_cast<L3Dwingman *>(l3d_obj)->wingman.leader);
            int player = start ? static_cast<L3DplayerStart *>(start)->player : 0;

            switch (player_manager->RS_getPlayer(player)->type) {
            case PLAYER::PLAYER_TYPE_XWING:
                return RS_wingmanCreateXWing(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_AWING:
                return RS_wingmanCreateAWing(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_BWING:
                return RS_wingmanCreateBWing(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_CLOUD_CAR:
                return RS_wingmanCreateCloudCar(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_SNOW_SPEEDER:
                return RS_wingmanCreateSnowSpeeder(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_YWING:
                return RS_wingmanCreateYWing(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_FALCON:
                return RS_wingmanCreateForFalcon(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_TIE_FIGHTER:
                return RS_wingmanCreateTieFighter(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_TIE_BOMBER:
                return RS_wingmanCreateTieBomber(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_TIE_HUNTER:
                return RS_wingmanCreateTieHunter(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_SKY_HOPPER:
                return RS_wingmanCreateSkyHopper(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_IMPERIAL_SHUTTLE:
                return RS_wingmanCreateImperialShuttle(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_TIE_INTERCEPTOR:
            case PLAYER::PLAYER_TYPE_TIE_VADER:
            case PLAYER::PLAYER_TYPE_SLAVE:
                return RS_wingmanCreateTieInterceptor(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_NSF:
                return RS_wingmanCreateNSF(l3d_obj, result);
            case PLAYER::PLAYER_TYPE_JSF:
                return RS_wingmanCreateJSF(l3d_obj, result);
            }
            result->handle = 0;
            return 0;
        }
        case OBJECT_LOAD:
            return RS_l3dDisableCreate(l3d_obj);
        case OBJECT_UNLOAD:
            return 1;
        case OBJECT_GET_SIZE:
            result->size_kind = OBJECT_SIZE_NONE;
            return 0;
        }
        break;
    case L3D_CLASS_SUBMARINE:
        OBJECT_CLASS(9, OBJimperialSubmarineAI, OBJimperialSubmarineAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), 1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_APC:
        OBJECT_CLASS(13, OBJaPCAI, OBJaPCAI::RS_create(priority), object->RS_initFromLevel(static_cast<L3DaPC *>(l3d_obj)), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BLOKE_STORMTROOPER:
        OBJECT_CLASS_BLOKE(9,
            OBJblokeStormtrooperAI, OBJblokeStormtrooperAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj),
            StormTrooperCharacterAI, OBJstormTrooperCharacterAI__RS_create(priority), OBJstormTrooperCharacterAI__RS_initFromLevel(object,
                l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj),
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_STORM_TROOPER:
        OBJECT_CLASS(9, StormTrooperCharacterAI, OBJstormTrooperCharacterAI__RS_create(priority), OBJstormTrooperCharacterAI__RS_initFromLevel(object,
            l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_STORM_TROOPER_PAD:
        OBJECT_CLASS(9, StormTrooperPadCharacterAI, OBJstormTrooperPadCharacterAI__RS_create(priority),
                     OBJstormTrooperPadCharacterAI__RS_initWithArmament(object,
                         l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BLOKE_IMPERIAL_SNOW_TROOPER:
        OBJECT_CLASS_BLOKE(9,
            OBJblokeImperialSnowTrooperAI, OBJblokeImperialSnowTrooperAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj),
            OBJsnowTrooperCharacterAI, OBJsnowTrooperCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj),
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SNOW_TROOPER:
        OBJECT_CLASS(9, OBJsnowTrooperCharacterAI, OBJsnowTrooperCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BLOKE_IMPERIAL_TIE_PILOT:
        OBJECT_CLASS_BLOKE(9,
            OBJblokeImperialTiePilotAI, OBJblokeImperialTiePilotAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj),
            OBJblokeImperialTiePilotAI, OBJblokeImperialTiePilotAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj),
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BLOKE_STORMTROOPER_150:
        OBJECT_CLASS_BLOKE(9,
            OBJblokeStormtrooperAI, OBJblokeStormtrooperAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj),
            OBJimperialOfficerBlackCharacterAI, OBJimperialOfficerBlackCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj),
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_IMPERIAL_OFFICER_BLACK:
        OBJECT_CLASS(9, OBJimperialOfficerBlackCharacterAI, OBJimperialOfficerBlackCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_BLOKE_STORMTROOPER_151:
        OBJECT_CLASS_BLOKE(9,
            OBJblokeStormtrooperAI, OBJblokeStormtrooperAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj),
            OBJimperialOfficerTanCharacterAI, OBJimperialOfficerTanCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj),
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_IMPERIAL_OFFICER_TAN:
        OBJECT_CLASS(9, OBJimperialOfficerTanCharacterAI, OBJimperialOfficerTanCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_BLOKE_STORMTROOPER_152:
        OBJECT_CLASS_BLOKE(9,
            OBJblokeStormtrooperAI, OBJblokeStormtrooperAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj),
            OBJimperialOfficerSecurityCharacterAI, OBJimperialOfficerSecurityCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj),
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_IMPERIAL_OFFICER_SECURITY:
        OBJECT_CLASS(9, OBJimperialOfficerSecurityCharacterAI, OBJimperialOfficerSecurityCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_BLOKE_STORMTROOPER_144:
        OBJECT_CLASS_BLOKE(9,
            OBJblokeStormtrooperAI, OBJblokeStormtrooperAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj),
            ScoutTrooperCharacterAI, OBJscoutTrooperCharacterAI__RS_create(priority), OBJscoutTrooperCharacterAI__RS_initFromLevel(object,
                l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj),
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SCOUT_TROOPER:
        OBJECT_CLASS(9, ScoutTrooperCharacterAI, OBJscoutTrooperCharacterAI__RS_create(priority), OBJscoutTrooperCharacterAI__RS_initFromLevel(object,
            l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_HOTH_TRIPOD_IMPERIAL_CARRY:
        OBJECT_CLASS_BLOKE(9,
            OBJhothTripodImperialCarryAI, OBJhothTripodImperialCarryAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), OBJhothTripodImperialCarryAI::RS_load(static_cast<L3DhothTripodCarry *>(l3d_obj)), 1,
            OBJhothTripodImperialCarryAI, OBJhothTripodImperialCarryAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), OBJhothTripodImperialCarryAI::RS_load(static_cast<L3DhothTripodCarry *>(l3d_obj)), 1,
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TRIPOD_IMPERIAL_CARRY:
        OBJECT_CLASS_BLOKE(9,
            OBJtripodImperialCarryAI, OBJtripodImperialCarryAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), OBJtripodImperialCarryAI::RS_load(static_cast<L3DtripodCarry *>(l3d_obj)), 1,
            OBJtripodImperialCarryAI, OBJtripodImperialCarryAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), OBJtripodImperialCarryAI::RS_load(static_cast<L3DtripodCarry *>(l3d_obj)), 1,
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_STORM_COMMANDO:
        OBJECT_CLASS(9, StormCommandoCharacterAI, OBJstormCommandoCharacterAI__RS_create(priority),
                     OBJstormCommandoCharacterAI__RS_initFromLevel(object,
                                                                   l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TUSKEN_RAIDER:
        OBJECT_CLASS(9, TuskenRaiderCharacterAI, OBJtuskenRaiderCharacterAI__RS_create(priority), OBJtuskenRaiderCharacterAI__RS_initFromLevel(object,
            l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_NIKTO:
        OBJECT_CLASS(9, NiktoCharacterAI, OBJniktoCharacterAI__RS_create(priority), OBJniktoCharacterAI__RS_initFromLevel(object, l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_QUEEQUAY:
        OBJECT_CLASS(9, QueequayCharacterAI, OBJqueequayCharacterAI__RS_create(priority), OBJqueequayCharacterAI__RS_initFromLevel(object, l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BOBA_FETT:
        OBJECT_CLASS(9, BobaFettCharacterAI, OBJbobaFettCharacterAI__RS_create(priority), OBJbobaFettCharacterAI__RS_initFromLevel(object, l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_DARTH_VADER:
        OBJECT_CLASS(9, OBJdarthVadarCharacterAI, OBJdarthVadarCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_IMPERIAL_SCIENTIST:
        OBJECT_CLASS(9, ImperialScientistCharacterAI, OBJimperialScientistCharacterAI__RS_create(priority),
                     OBJimperialScientistCharacterAI__RS_initFromLevel(object,
                         l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_GAMORREAN_GUARD:
        OBJECT_CLASS(9, OBJgamorreanGuardCharacterAI, OBJgamorreanGuardCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_BLOKE_REBEL_PILOT:
        OBJECT_CLASS_BLOKE(10,
            OBJblokeRebelPilotAI, OBJblokeRebelPilotAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj),
            OBJrebelPilotCharacterAI, OBJrebelPilotCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj),
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BLOKE_REBEL_ASSAULT_TROOPER:
        OBJECT_CLASS_BLOKE(10,
            OBJblokeRebelAssaultTrooperAI, OBJblokeRebelAssaultTrooperAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj),
            RebelAssaultTrooperCharacterAI, OBJrebelAssaultTrooperCharacterAI__RS_create(priority), OBJrebelAssaultTrooperCharacterAI__RS_initFromLevel(object, l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj),
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_REBEL_ASSAULT_TROOPER:
        OBJECT_CLASS(10, RebelAssaultTrooperCharacterAI, OBJrebelAssaultTrooperCharacterAI__RS_create(priority),
                     OBJrebelAssaultTrooperCharacterAI__RS_initFromLevel(object,
                         l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BLOKE_REBEL_SNOW_TROOPER:
        OBJECT_CLASS_BLOKE(10,
            OBJblokeRebelSnowTrooperAI, OBJblokeRebelSnowTrooperAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj),
            OBJrebelSecurityTrooperCharacterAI, OBJrebelSecurityTrooperCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj),
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_REBEL_SECURITY_TROOPER:
        OBJECT_CLASS(10, OBJrebelSecurityTrooperCharacterAI, OBJrebelSecurityTrooperCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_BLOKE_REBEL_SNOW_TROOPER_139:
        OBJECT_CLASS_BLOKE(10,
            OBJblokeRebelSnowTrooperAI, OBJblokeRebelSnowTrooperAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj),
            RebelHothTrooperCharacterAI, OBJrebelHothTrooperCharacterAI__RS_create(priority), OBJrebelHothTrooperCharacterAI__RS_initFromLevel(object,
                l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj),
            RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_REBEL_HOTH_TROOPER:
        OBJECT_CLASS(10, RebelHothTrooperCharacterAI, OBJrebelHothTrooperCharacterAI__RS_create(priority),
                     OBJrebelHothTrooperCharacterAI__RS_initFromLevel(object,
                                                                      l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_HAN_DS1:
        OBJECT_CLASS(10, HanDS1CharacterAI, OBJhanDS1CharacterIKAI__RS_create(priority), OBJhanDS1CharacterIKAI__RS_initFromLevel(object, l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_HAN_STORM_TROOPER_2:
        OBJECT_CLASS(10, HanStormTrooper2CharacterAI, OBJhanStormTrooper2CharacterIKAI__RS_create(priority),
                     OBJhanStormTrooper2CharacterIKAI__RS_initFromLevel(object,
                         l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_HAN_STORM_TROOPER_NH:
        OBJECT_CLASS(10, HanStormTrooperNHCharacterAI, OBJhanStormTrooperNHCharacterIKAI__RS_create(priority),
                     OBJhanStormTrooperNHCharacterIKAI__RS_initFromLevel(object,
                         l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_LEIA_DS1:
        OBJECT_CLASS(10, LeiaDS1CharacterAI, OBJleiaDS1CharacterIKAI__RS_create(priority), OBJleiaDS1CharacterIKAI__RS_initFromLevel(object, l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_LEIA_SLAVE:
        OBJECT_CLASS(10, LeiaSlaveCharacterAI, OBJleiaSlaveCharacterIKAI__RS_create(priority), OBJleiaSlaveCharacterIKAI__RS_initFromLevel(object,
            l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_LEIA_BESPIN:
        OBJECT_CLASS(10, LeiaBespinCharacterAI, OBJleiaBespinCharacterIKAI__RS_create(priority), OBJleiaBespinCharacterIKAI__RS_initFromLevel(object,
            l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_LANDO:
        OBJECT_CLASS(10, LandoCharacterAI, OBJlandoCharacterIKAI__RS_create(priority), OBJlandoCharacterIKAI__RS_initFromLevel(object, l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_EWOK:
        OBJECT_CLASS(10, OBJewokCharacterAI, OBJewokCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_EWOK_220:
        OBJECT_CLASS(10, OBJewokCharacterAI, OBJewokCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TAUN_TAUN_LUKE:
        OBJECT_CLASS(10, OBJtaunTaunLukeCharacterAI, OBJtaunTaunLukeCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), 1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TAUN_TAUN:
        OBJECT_CLASS(10, OBJtaunTaunCharacterAI, OBJtaunTaunCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), 1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TYCHO:
        OBJECT_CLASS(9, TychoCharacterAI, OBJtychoCharacterAI__RS_create(priority), OBJtychoCharacterAI__RS_initFromLevel(object, l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_WEDGE:
        OBJECT_CLASS(10, OBJwedgeCharacterIKAI, OBJwedgeCharacterIKAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CHEWBACCA:
        OBJECT_CLASS(10, OBJchewbaccaCharacterAI, OBJchewbaccaCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_CHEWBACCA_CUFFS:
        OBJECT_CLASS(10, OBJchewbaccaCuffsCharacterAI, OBJchewbaccaCuffsCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_CHEWBACCA_C3PO:
        OBJECT_CLASS(10, OBJchewbaccaC3POCharacterAI, OBJchewbaccaC3POCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_SARKLI:
        OBJECT_CLASS(10, OBJsarkliCharacterIKAI, OBJsarkliCharacterIKAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_SARKLI_285:
        OBJECT_CLASS(10, OBJsarkliCharacterIKAI, OBJsarkliCharacterIKAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_DODONNA:
        OBJECT_CLASS(10, DodonnaCharacterAI, OBJdodonnaCharacterAI__RS_create(priority), OBJdodonnaCharacterAI__RS_initFromLevel(object, l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_YODA:
        OBJECT_CLASS(10, OBJyodaCharacterAI, OBJyodaCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_JAWA:
        OBJECT_CLASS(10, OBJjawaCharacterAI, OBJjawaCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_JAWA_292:
        OBJECT_CLASS(10, OBJjawaCharacterAI, OBJjawaCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_UGNAUGHT:
        OBJECT_CLASS(10, OBJugnaughtCharacterAI, OBJugnaughtCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_UGNAUGHT_294:
        OBJECT_CLASS(10, OBJugnaughtCharacterAI, OBJugnaughtCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_DAGOBAH_SPIDER:
        OBJECT_CLASS(10, OBJdagobahSpiderCharacterAI, OBJdagobahSpiderCharacterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj,
                         &result->size))
    case L3D_CLASS_DAGOBAH_BIRD:
        OBJECT_CLASS(10, OBJdagobahBirdAI, OBJdagobahBirdAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_FLOATY_FORCE_OBJECT:
        OBJECT_CLASS(10, OBJfloatyForceObjectAI, new OBJfloatyForceObjectAI(priority), object->RS_init(l3d_obj), RS_floatyPrepareLevelData(l3d_obj),
                     1, OBJECT_SIZE_NONE)
    case L3D_CLASS_BANTHA:
        OBJECT_CLASS(10, OBJbanthaCharacterAI, OBJbanthaCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1,
                     1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BANTHA_90:
        OBJECT_CLASS(10, OBJbanthaCharacterAI, OBJbanthaCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1,
                     1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BLOKE_WOMPRAT:
        OBJECT_CLASS(10, OBJblokeWompratAI, OBJblokeWompratAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_figurePicturesLoad(l3d_obj), RS_figurePicturesFree(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SARLACC_PIT_MONSTER:
        OBJECT_CLASS(10, OBJsarlaccPitMonsterAI, OBJsarlaccPitMonsterAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), 1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_PROBE_DROID:
        OBJECT_CLASS(9, OBJprobeDroidAI, OBJprobeDroidAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_PROBE_DROID_BOT:
        OBJECT_CLASS(9, OBJprobeDroidAIBot, OBJprobeDroidAIBot::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_DROID_MOUSE_BOT:
        OBJECT_CLASS(9, OBJdroidMouseBotAI, OBJdroidMouseBotAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_DROID_MOUSE_BOT_325:
        OBJECT_CLASS(9, OBJdroidMouseBotAI, OBJdroidMouseBotAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_INTERROGATOR_DROID:
        OBJECT_CLASS(9, OBJinterrogatorDroidAI, OBJinterrogatorDroidAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), 1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_INTERROGATOR_DROID_224:
        OBJECT_CLASS(9, OBJinterrogatorDroidAI, OBJinterrogatorDroidAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), 1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_INTERROGATOR_DROID_221:
        OBJECT_CLASS(9, OBJinterrogatorDroidAI, OBJinterrogatorDroidAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), 1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_INTERROGATOR_DROID_222:
        OBJECT_CLASS(9, OBJinterrogatorDroidAI, OBJinterrogatorDroidAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), 1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BATTLE_DROID:
        OBJECT_CLASS(9, OBJbattleDroidCharacterAI, OBJbattleDroidCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_R2D2:
        OBJECT_CLASS(10, OBJr2D2CharacterAI, OBJr2D2CharacterAI::RS_create(priority), object->RS_setUp(l3d_obj), RS_characterPrepare(l3d_obj),
                     RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_R2D2_290:
        OBJECT_CLASS(10, OBJr2D2CharacterAI, OBJr2D2CharacterAI::RS_create(priority), object->RS_setUp(l3d_obj), RS_characterPrepare(l3d_obj),
                     RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_R5:
        OBJECT_CLASS(10, OBJr5CharacterAI, OBJr5CharacterAI::RS_create(priority), object->RS_setUp(l3d_obj), RS_characterPrepare(l3d_obj),
                     RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_C3PO:
        OBJECT_CLASS(10, OBJc3POCharacterAI, OBJc3POCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_C3PO_289:
        OBJECT_CLASS(10, OBJc3POCharacterAI, OBJc3POCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     RS_characterPrepare(l3d_obj), RS_characterFreePictures(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_C3PO_255:
        OBJECT_CLASS(10, OBJc3POCharacterAI, OBJc3POCharacterAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_ENDOR_ROLLING_LOG:
        OBJECT_CLASS(10, OBJendorRollingLog, OBJendorRollingLog::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_ENDOR_SMASHING_LOG:
        OBJECT_CLASS(10, OBJendorSmashingLog, OBJendorSmashingLog::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_ENDOR_CATAPULT:
        OBJECT_CLASS(10, OBJendorCatapult, OBJendorCatapult::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_INDESTRUCTIBLE_237:
        OBJECT_CLASS(9, OBJsimpleIndestructibleGeneric, OBJsimpleIndestructibleGeneric::RS_create(priority), object->RS_init(l3d_obj), 1, 1,
                     OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_STATIC_ENDOR_GENERATOR:
        OBJECT_CLASS(9, OBJstaticEndorGenerator, OBJstaticEndorGenerator::RS_create(priority), object->RS_init(l3d_obj),
                     OBJstaticEndorGenerator__RS_load(l3d_obj), OBJstaticEndorGenerator__RS_unload(l3d_obj), OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_DEATH_STAR_DEFLECTOR_TOWER:
        OBJECT_CLASS(9, OBJdsDeflectorTower, OBJdsDeflectorTower::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_INDESTRUCTIBLE_61:
        OBJECT_CLASS(9, OBJsimpleIndestructibleGeneric, OBJsimpleIndestructibleGeneric::RS_create(priority), object->RS_init(l3d_obj), 1, 1,
                     OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_DEATH_STAR_EXHAUST:
        OBJECT_CLASS(13, OBJdsExhaustAI, OBJdsExhaustAI::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_VOLUMETRIC_FOG:
        OBJECT_CLASS(15, OBJvolFog, OBJvolFog::RS_create(priority), RS_volFogLoadParams(object, l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_HOTH_GENERATOR:
        OBJECT_CLASS(9, OBJhothGenerator, OBJhothGenerator::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_INDESTRUCTIBLE_83:
        OBJECT_CLASS(9, OBJsimpleIndestructibleGeneric, OBJsimpleIndestructibleGeneric::RS_create(priority), object->RS_init(l3d_obj), 1, 1,
                     OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_HOTH_ION_CANNON:
        OBJECT_CLASS(9, OBJhothIonCannon, OBJhothIonCannon::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_GUN_77:
        OBJECT_CLASS(9, OBJhothImperialTripodAI, OBJhothImperialTripodAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), 1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_HOTH_REBEL_TRIPOD:
        OBJECT_CLASS(10, OBJhothRebelTripodAI, OBJhothRebelTripodAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1,
                     1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_HOTH_CANNON:
        OBJECT_CLASS(10, OBJhothCannonAI, OBJhothCannonAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_HOTH_TURRET:
        OBJECT_CLASS(10, OBJhothTurretAI, OBJhothTurretAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_HOTH_OBSERVATION_TOWER:
        OBJECT_CLASS(10, OBJhothObservationTowerAI, OBJhothObservationTowerAI::RS_create(priority),
                     object->RS_initFromLevel(l3d_obj), 1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_HOTH_CRATES:
        OBJECT_CLASS(10, OBJhothCratesAI, OBJhothCratesAI::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_MAW_BASE:
        OBJECT_CLASS(9, OBJmawBaseAI, OBJmawBaseAI::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_MAW_TRAIN_ENGINE:
        OBJECT_CLASS(9, OBJmawTrainEngineAI, OBJmawTrainEngineAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SHIELD_GEN:
        OBJECT_CLASS(9, OBJShieldGen, OBJShieldGen::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_MAW_GUN_SPHERE:
        OBJECT_CLASS(9, OBJmawGunSphereAI, new OBJmawGunSphereAI(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_MAW_GUN_TOWER:
        OBJECT_CLASS(9, OBJmawGunTowerAI, new OBJmawGunTowerAI(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_ACADEMY_BUILDING:
        OBJECT_CLASS(9, OBJacademyBuilding, OBJacademyBuilding::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_ACADEMY_RADAR:
        OBJECT_CLASS(9, OBJacademyRadarAI, OBJacademyRadarAI::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_ACADEMY_RADIO_TOWER:
        OBJECT_CLASS(9, OBJacademyRadioTower, OBJacademyRadioTower::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_ACADEMY_SEARCH_LIGHT:
        OBJECT_CLASS(9, OBJacademySearchLightAI, OBJacademySearchLightAI::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_ACADEMY_PLATFORM:
        OBJECT_CLASS(9, OBJacademyPlatform, OBJacademyPlatform::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_ACADEMY_SHUTTLE_PLATFORM:
        OBJECT_CLASS(9, OBJacademyShuttlePlatformAI, OBJacademyShuttlePlatformAI::RS_create(priority), object->RS_init(l3d_obj), 1, 1,
                     OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_ACADEMY_AA_BUILDING:
        OBJECT_CLASS(9, OBJacademyAABuildingAI, OBJacademyAABuildingAI::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_BESPIN_BRIDGE:
        OBJECT_CLASS(9, OBJbespinBridge, OBJbespinBridge::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_BESPIN_BALLOON:
        OBJECT_CLASS(9, OBJbespinBalloonAI, OBJbespinBalloonAI::RS_create(priority), object->RS_init(l3d_obj), OBJbespinBalloonAI::RS_load(l3d_obj),
                     1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_BESPIN_BALLOON_ENGINE:
        OBJECT_CLASS(9, OBJbespinBalloonEngineAI, OBJbespinBalloonEngineAI::RS_create(priority), object->RS_init(l3d_obj),
                     OBJbespinBalloonEngineAI::RS_load(l3d_obj), 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_BESPIN_GAS_PLATFORM:
        OBJECT_CLASS(9, OBJbespinGasPlatform, OBJbespinGasPlatform::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_BESPIN_GAS_CONTAINER:
        OBJECT_CLASS(9, OBJbespinGasContainerAI, OBJbespinGasContainerAI::RS_create(priority), object->RS_init(l3d_obj),
                     OBJbespinGasContainerAI::RS_load(l3d_obj), 1, OBJECT_SIZE_NONE)
    case L3D_CLASS_BESPIN_POWER_GENERATOR:
        OBJECT_CLASS(9, OBJbespinPowerGenerator, OBJbespinPowerGenerator::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_TURBO_LASER:
        OBJECT_CLASS(9, OBJturboLaserAI, new OBJturboLaserAI(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_DEATH_STAR_2_CORE:
        OBJECT_CLASS(13, OBJds2CoreAI, OBJds2CoreAI::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_DEATH_STAR_2_CORE_TOWER:
        OBJECT_CLASS(13, OBJds2CoreTowerAI, OBJds2CoreTowerAI::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_DEATH_STAR_2_FIRE:
        switch (action) {
        case OBJECT_CREATE: {
            const int priority = 15;
            last_object_priority = priority;
            OBJds2FireAI *fire = OBJds2FireAI::RS_alloc(priority);
            if (!fire) {
                result->handle = -1;
                return 1;
            }
            fire->RS_lock();
            fire->RS_init(l3d_obj);
            fire->RS_unlock();
            result->handle = fire->RS_getHandle();
            return 1;
        }
        case OBJECT_LOAD:
            return OBJds2FireAI__RS_load(l3d_obj);
        case OBJECT_UNLOAD:
            return 0;
        case OBJECT_GET_SIZE:
            result->size_kind = OBJECT_SIZE_NONE;
            return 0;
        }
        break;
    case L3D_CLASS_YAVIN_DECORATION:
        OBJECT_CLASS(9, OBJyavinDecorationAI, new OBJyavinDecorationAI(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_YAVIN_LIGHT:
        OBJECT_CLASS(9, OBJyavinLightAI, new OBJyavinLightAI(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_YAVIN_RADAR_SCREEN:
        OBJECT_CLASS(9, OBJyavinRadarScreenAI, new OBJyavinRadarScreenAI(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_YAVIN_TEMPLE_BUILDING:
        OBJECT_CLASS(9, OBJyavinTempleBuilding, OBJyavinTempleBuilding::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_INDESTRUCTIBLE_247:
        OBJECT_CLASS(9, OBJsimpleIndestructibleGeneric, OBJsimpleIndestructibleGeneric::RS_create(priority), object->RS_init(l3d_obj), 1, 1,
                     OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_RALLTIIR_SD_MISSILE:
        OBJECT_CLASS(15, OBJralltiirSDmissile, OBJralltiirSDmissile::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_RALLTIIR_BRIDGE:
        OBJECT_CLASS(9, OBJralltiirBridgeAI, OBJralltiirBridgeAI::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_RALLTIIR_BOMB:
        OBJECT_CLASS(10, OBJralltiirBombAI, new OBJralltiirBombAI(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_RALLTIIR_SHIELD_DOME:
        OBJECT_CLASS(10, OBJralltiirShieldDome, OBJralltiirShieldDome::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_GAS_COLLECTOR:
        OBJECT_CLASS(15, GasCollectorAI, OBJgasCollectorAI__RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CLOAKING_DEVICE:
        OBJECT_CLASS(15, OBJcloakingDeviceAI, new OBJcloakingDeviceAI(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_NONE)
    case L3D_CLASS_SUPER_STAR_DESTROYER:
        OBJECT_CLASS(9, OBJsuperStarDestroyer, OBJsuperStarDestroyer::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_NONE)
    case L3D_CLASS_FONDOR_SHIELD_STATION:
        OBJECT_CLASS(9, OBJfondorShieldStation, new OBJfondorShieldStation(priority), object->RS_init(l3d_obj),
                     OBJfondorShieldStation::RS_load(l3d_obj), 1, OBJECT_SIZE_NONE)
    case L3D_CLASS_MULTI_PLAYER_TAG_BASE:
        OBJECT_CLASS(15, OBJmultiPlayerTAG_Base, new OBJmultiPlayerTAG_Base(priority), object->RS_init(l3d_obj),
                     OBJmultiPlayerTAG_Base::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_MULTI_PLAYER_TAG_BUILDING:
        OBJECT_CLASS(15, OBJmultiPlayerTAG_BuildingAI, new OBJmultiPlayerTAG_BuildingAI(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_NONE)
    case L3D_CLASS_PLAYER_VS_MODE_SETTINGS:
        OBJECT_CLASS(15, OBJplayerVsModeSettings, new OBJplayerVsModeSettings(priority), object->RS_initFromLevel(l3d_obj),
                     OBJplayerVsModeSettings__RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_DUMMY:
        OBJECT_CLASS(10, OBJdummy, OBJdummy::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SPACE_DEBRIS:
        OBJECT_CLASS(10, OBJspaceDebrisAI, OBJspaceDebrisAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_ASTEROID:
        OBJECT_CLASS(10, OBJasteroidAI, OBJasteroidAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SKY:
        // BUG: there is no sky to set up. It never happens, because SKYgeneric::RS_load says that nothing is made of it: RS_skyCreate does it.
        OBJECT_CLASS(15, SKYgeneric, 0, RS_skyGenericInit(object, l3d_obj), SKYgeneric::RS_load(l3d_obj), 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TECH_UPGRADE:
        OBJECT_CLASS(10, OBJtechUpgradeAI, OBJtechUpgradeAI::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_HEALTH_PACK:
        OBJECT_CLASS(10, OBJhealthPackAI, new OBJhealthPackAI(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_CHARACTER_PICKUP:
        OBJECT_CLASS(14, OBJcharacterPickupAI, new OBJcharacterPickupAI(priority), object->RS_initFromLevel(l3d_obj), RS_pickupPrepare(l3d_obj), 1,
                     OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_GRAPPLING_HOOK_TARGET:
        OBJECT_CLASS(15, OBJgrapplingHookTargetAI, new OBJgrapplingHookTargetAI(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_MP_POWER_UP:
        OBJECT_CLASS(15, OBJmpPowerUpAI, new OBJmpPowerUpAI(priority), object->RS_initFromLevel(l3d_obj), 1, 1, OBJECT_SIZE_NONE)
    case L3D_CLASS_DETONATOR_CHARGE:
        OBJECT_CLASS(15, OBJdetonatorChargeAI, new OBJdetonatorChargeAI(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_IMPERIAL_TRIPOD:
        OBJECT_CLASS(9, OBJimperialTripodAI, new OBJimperialTripodAI(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_DEATH_STAR_GUN:
        OBJECT_CLASS(9, OBJdeathStarGunAI, new OBJdeathStarGunAI(priority),
                     object->RS_initFromLevel(static_cast<L3DdeathStarGun *>(l3d_obj)), 1, 1, OBJdeathStarGunAI::RS_getSize(l3d_obj, &result->size))
    case L3D_CLASS_DEATH_STAR_2_TURRET:
        OBJECT_CLASS(9, OBJdeathStar2TurretAI, new OBJdeathStar2TurretAI(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     OBJdeathStar2TurretAI::RS_getSize(l3d_obj, &result->size))
    case L3D_CLASS_WATER_PLANET_TURRET:
        OBJECT_CLASS(9, OBJwaterPlanetTurretAI, new OBJwaterPlanetTurretAI(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     OBJwaterPlanetTurretAI::RS_getSize(l3d_obj, &result->size))
    case L3D_CLASS_AUDIO_OBJECT:
        OBJECT_CLASS(15, OBJaudioObject, OBJaudioObject::RS_create(priority), object->RS_initFromLevel(static_cast<L3DaudioObject *>(l3d_obj)), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_DOOR:
        OBJECT_CLASS(9, OBJdoorAI, OBJdoorAI::RS_create(priority), object->RS_initFromLevel(static_cast<L3Ddoor *>(l3d_obj)), 1, 1,
                     OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_ELEVATOR_PLATFORM:
        OBJECT_CLASS(15, OBJelevatorPlatformAI, new OBJelevatorPlatformAI(priority), object->RS_initFromLevel(l3d_obj),
                     OBJelevatorPlatformAI::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_GENERIC_STATIC:
        OBJECT_CLASS(static_cast<L3DgenericStatic *>(l3d_obj)->kind == 2 || static_cast<L3DgenericStatic *>(l3d_obj)->has_priority == 1 ? 10 : 15,
            GenericStaticAI, OBJgenericStatic__RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1, RS_objectGetNoSize(l3d_obj,
                &result->size))
    case L3D_CLASS_GENERIC_STATIC_ANIMATED:
        OBJECT_CLASS(15, GenericStaticAnimatedAI, OBJgenericStaticAnimated__RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_GENERIC_STATIC_MOVIE:
        OBJECT_CLASS(15, GenericStaticMovieAI, OBJgenericStaticMovie__RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_GENERIC_STATIC_INVISIBLE:
        OBJECT_CLASS(15, GenericStaticInvisibleAI, OBJgenericStaticInvisible__RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_GENERIC_MOVING:
        OBJECT_CLASS(15, GenericMovingAI, OBJgenericMoving__RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_WATERFALL:
        OBJECT_CLASS(15, OBJwaterfall, OBJwaterfall::RS_create(priority), object->RS_initFromLevel(l3d_obj), RS_waterfallsLoad(l3d_obj),
                     1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_ENERGY_BAR:
        OBJECT_CLASS(15, OBJenergyBar, OBJenergyBar::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     OBJenergyBar::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_MONSTER_LASER:
        OBJECT_CLASS(9, OBJmonsterLaser, OBJmonsterLaser::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_BAKURA_MISSILE_TOWER:
        OBJECT_CLASS(9, OBJbakuraMissileTowerAI, new OBJbakuraMissileTowerAI(priority), object->RS_initFromLevel(l3d_obj), 1,
                     1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_WATER_SHIELD_OBJECT:
        OBJECT_CLASS(9, OBJwaterShieldObjectAI, OBJwaterShieldObjectAI::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_CRAFT_SELECT:
        OBJECT_CLASS(14, OBJcraftSelectAI, OBJcraftSelectAI::RS_create(priority), object->RS_initFromLevel(l3d_obj),
                     OBJcraftSelectCraft::RS_loadResources(l3d_obj), RS_craftSelectFreeModels(l3d_obj), RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CRAFT_SELECT_A_WING:
        OBJECT_CLASS(14, OBJcraftSelectCraftAWing, new OBJcraftSelectCraftAWing(priority), object->RS_initFromLevel(l3d_obj),
                     OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CRAFT_SELECT_B_WING:
        OBJECT_CLASS(14, OBJcraftSelectCraftBWing, new OBJcraftSelectCraftBWing(priority), object->RS_initFromLevel(l3d_obj),
                     OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CRAFT_SELECT_SNOWSPEEDER:
        OBJECT_CLASS(14, OBJcraftSelectCraftSnowspeeder, new OBJcraftSelectCraftSnowspeeder(priority),
                     object->RS_initFromLevel(l3d_obj), OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj,
                                                                          &result->size))
    case L3D_CLASS_CRAFT_SELECT_X_WING:
        OBJECT_CLASS(14, OBJcraftSelectCraftXWing, new OBJcraftSelectCraftXWing(priority), object->RS_initFromLevel(l3d_obj),
                     OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CRAFT_SELECT_Y_WING:
        OBJECT_CLASS(14, OBJcraftSelectCraftYWing, new OBJcraftSelectCraftYWing(priority), object->RS_initFromLevel(l3d_obj),
                     OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CRAFT_SELECT_SHUTTLE:
        OBJECT_CLASS(14, OBJcraftSelectCraftShuttle, new OBJcraftSelectCraftShuttle(priority), object->RS_initFromLevel(l3d_obj),
                     OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CRAFT_SELECT_TIE_FIGHTER:
        OBJECT_CLASS(14, OBJcraftSelectCraftTieFighter, new OBJcraftSelectCraftTieFighter(priority),
                     object->RS_initFromLevel(l3d_obj), OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj,
                                                                         &result->size))
    case L3D_CLASS_CRAFT_SELECT_TIE_HUNTER:
        OBJECT_CLASS(14, OBJcraftSelectCraftTieHunter, new OBJcraftSelectCraftTieHunter(priority),
                     object->RS_initFromLevel(l3d_obj), OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj,
                                                                        &result->size))
    case L3D_CLASS_CRAFT_SELECT_TAUN_TAUN:
        OBJECT_CLASS(14, OBJcraftSelectCraftTaunTaun, new OBJcraftSelectCraftTaunTaun(priority), object->RS_initFromLevel(l3d_obj),
                     OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CRAFT_SELECT_ATPT:
        OBJECT_CLASS(14, OBJcraftSelectCraftATPT, new OBJcraftSelectCraftATPT(priority), object->RS_initFromLevel(l3d_obj),
                     OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CRAFT_SELECT_ATST:
        OBJECT_CLASS(14, OBJcraftSelectCraftATST, new OBJcraftSelectCraftATST(priority), object->RS_initFromLevel(l3d_obj),
                     OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CRAFT_SELECT_CHARACTER:
        OBJECT_CLASS(14, OBJcraftSelectCraftCharacter, new OBJcraftSelectCraftCharacter(priority),
                     object->RS_initFromLevel(l3d_obj), OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj,
                                                                        &result->size))
    case L3D_CLASS_CRAFT_SELECT_CLOUDCAR:
        OBJECT_CLASS(14, OBJcraftSelectCraftCloudcar, new OBJcraftSelectCraftCloudcar(priority), object->RS_initFromLevel(l3d_obj),
                     OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_IMPERIAL_TRIPOD_GUN:
        OBJECT_CLASS(14, OBJimperialTripodGunAI, new OBJimperialTripodGunAI(priority),
                     object->RS_initFromLevel(static_cast<L3DtripodGun *>(l3d_obj)), OBJimperialTripodGunAI::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CRAFT_SELECT_NSF:
        OBJECT_CLASS(14, OBJcraftSelectCraftNSF, new OBJcraftSelectCraftNSF(priority), object->RS_initFromLevel(l3d_obj),
                     OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_CRAFT_SELECT_JSF:
        OBJECT_CLASS(14, OBJcraftSelectCraftJSF, new OBJcraftSelectCraftJSF(priority), object->RS_initFromLevel(l3d_obj),
                     OBJcraftSelectCraft::RS_load(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_SPAWNER:
        switch (action) {
        case OBJECT_CREATE:
            break;
        case OBJECT_LOAD:
            return RS_spawnerInit(static_cast<L3Dspawner *>(l3d_obj));
        case OBJECT_UNLOAD:
            return 1;
        }
        break;
    case L3D_CLASS_FLOCK:
        OBJECT_CLASS(11, OBJflock, OBJflock::RS_alloc(priority), object->RS_initFromLevel(static_cast<L3Dflock *>(l3d_obj)),
                     RS_flockPrepareLevelData(l3d_obj), 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_TREE:
        OBJECT_CLASS(9, OBJtreeAI, OBJtreeAI::RS_create(priority), object->RS_initFromLevel(l3d_obj), 1, 1, OBJECT_SIZE_OF_MODEL)
    case L3D_CLASS_DEATH_STAR_TRASH_COMPACTOR:
        OBJECT_CLASS(9, OBJDSTrashCompactor, OBJDSTrashCompactor::RS_create(priority), object->RS_init(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_DECOMPOSING:
        OBJECT_CLASS(9, OBJDecomposeBase, new OBJDecomposeBase(priority), object->RS_initFromLevel(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_LEVEL_SELECT_CAMERA:
        OBJECT_CLASS(15, FElevelSelectAnimCamera, new FElevelSelectAnimCamera(priority), object->RS_init(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_LEVEL_SELECT_TABLE:
        OBJECT_CLASS(15, FElevelSelectAnimTable, new FElevelSelectAnimTable(priority), object->RS_init(l3d_obj), 1, 1,
                     RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_LEVEL_SELECT_RING:
        OBJECT_CLASS(15, FElevelSelectAnimRing, new FElevelSelectAnimRing(priority),
                     object->RS_init(l3d_obj, &briefing_ring_node_names), 1, 1, RS_objectGetNoSize(l3d_obj, &result->size))
    case L3D_CLASS_HANGAR_DECORATION:
        OBJECT_CLASS(15, OBJhangarDecoration, OBJhangarDecoration::RS_create(priority), object->RS_init(l3d_obj), 1, 1, OBJECT_SIZE_NONE)
    case L3D_CLASS_HANGAR_CRAFT:
        switch (action) {
        case OBJECT_CREATE: {
            const int priority = 13;
            last_object_priority = priority;
            CREATE_OBJECT(R3Object, RS_hangarCraftCreate(priority, static_cast<L3DhangarCraft *>(l3d_obj)),
                          RS_hangarCraftInit(object, static_cast<L3DhangarCraft *>(l3d_obj)))
            return 1;
        }
        case OBJECT_LOAD:
            return RS_hangarCraftPrepareLevelData(static_cast<L3DhangarCraft *>(l3d_obj));
        case OBJECT_GET_SIZE:
            result->size_kind = OBJECT_SIZE_NONE;
            return 0;
        }
        break;
    case L3D_CLASS_ASTEROID_MODEL:
    case L3D_CLASS_ASTEROID_MINE:
    case L3D_CLASS_176:
    case L3D_CLASS_210:
    case L3D_CLASS_ASTEROID_STREAM:
    case L3D_CLASS_251:
        break; // other parts of the game make these
    default:
        if (action == OBJECT_CREATE) {
            result->handle = -1;
            return 0;
        }
        if (action == OBJECT_GET_SIZE) {
            result->size_kind = OBJECT_SIZE_NONE;
            return 0;
        }
        break;
    }
    return 0;
}

// Makes the object of an entry of the level data and runs its script for that, if it has one. Returns the handle of the object, or -1.
int RS_objectCreateFromRecord(L3Dobject *l3d_obj)
{
    ObjectResult result;

    result.handle = -1;
    RS_objectCreate(l3d_obj, OBJECT_CREATE, &result);
    if (result.handle != -1) {
        RS_l3dAddObject(l3d_obj, result.handle);

        L3DroamingPart *roaming = l3d_obj->RS_getRoamingPart();
        if (roaming && roaming->created_script)
            RS_scriptAddRunOnceScript(l3d_obj->RS_getAddress(roaming->created_script), 1, l3d_obj, l3d_obj);
        else {
            AIbotInfo *bot = l3d_obj->RS_getBotInfo();
            if (bot && bot->created_script && !RS_isMakingSquad())
                RS_scriptAddRunOnceScript(l3d_obj->RS_getAddress(bot->created_script), 1, l3d_obj, l3d_obj);
            else if (l3d_obj->object_class == L3D_CLASS_FLOCK) {
                L3Dflock *flock = static_cast<L3Dflock *>(l3d_obj);
                if (flock->created_script)
                    RS_scriptAddRunOnceScript(flock->RS_getAddress(flock->created_script), 1, flock, flock);
            }
        }
    }
    return result.handle;
}

// Lets a spawner make objects of one of its entries: one, or as many as attack in a wave. Returns whether it did.
int RS_spawnerSpawn(L3Dspawner *spawner, int entry)
{
    R3Object *carrier = 0;

    if (spawner->carrier_id) {
        int handle;
        if (RS_scriptResolveId(&handle, 1, (u16)spawner->carrier_id, 0) == 1)
            carrier = RS_handleToObject(handle);
        if (!carrier)
            return 0;
    }

    // The entries that there are.
    L3Dobject *l3d_objs[SPAWNER_ENTRY_COUNT];
    int count = 0;
    int i;
    for (i = 0; i < SPAWNER_ENTRY_COUNT; i++) {
        l3d_objs[count] = RS_l3dFromHandle(spawner->entries[i]);
        if (l3d_objs[count]) {
            if (i == entry) {
                i = count;
                break;
            }
            count++;
        }
    }
    if (i >= SPAWNER_ENTRY_COUNT) {
        if (entry < 0)
            i = count > 1 ? RS_randIntMax(count - 1) : 0;
        if (i >= SPAWNER_ENTRY_COUNT)
            return 0;
    }
    L3Dobject *l3d_obj = l3d_objs[i];
    if (!RS_l3dCanCreate(l3d_obj))
        return 0;

    if (carrier) {
        AI *ai = dynamic_cast<AI *>(carrier);
        if (ai) {
            Transform transform;
            ai->RS_getTransform(&transform, spawner->carrier_place);
            RS_recordPlaceAtObject(l3d_objs[i], &transform);
        }
    }

    AttackWave *wave = RS_attackWaveFind(spawner);
    int object_count;
    if (wave) {
        wave->spawner_entry = entry;
        wave->is_off = 0;
        object_count = wave->size;
    } else {
        object_count = 1;
    }

    for (i = 0; i < object_count; i++) {
        int handle = RS_objectCreateFromRecord(l3d_obj);
        R3Object *object;
        if (handle == -1 || !(object = RS_handleToObject(handle)))
            return 0;

        AI *ai = dynamic_cast<AI *>(object);
        if (ai) {
            ai->RS_setSpawner(spawner);
            if (spawner->is_hiding)
                RS_aiHide(ai);
            if (carrier) {
                AIMOVE *move = dynamic_cast<AIMOVE *>(object);
                if (move) {
                    if (move->bot) {
                        AIbot *leader = RS_botGetSquadLeader(move->bot);
                        if (leader != move->bot)
                            leader->move->RS_setSpawner(spawner);
                        RS_botStartBoarding(leader);
                    } else {
                        if (!move->free_roaming)
                            RS_aiMoveWake(move, 1);
                        if (move->free_roaming)
                            move->free_roaming->RS_launch();
                    }
                }
            }
        }

        int counter = spawner->spawner_events.counter & 0xffff;
        if (counter != 0 && counter != 0xffff && (spawner->spawner_events.counter >> 16 & 0xff) == HANDLE_COUNTER)
            level_counters[counter]++;
    }
    return 1;
}

// Prepares a spawner when the level is loaded: what it will make must not be there from the start.
int RS_spawnerInit(L3Dspawner *spawner)
{
    int i;
    unsigned int entries;

    for (i = 0, entries = 0; i < SPAWNER_ENTRY_COUNT; i++) {
        L3Dobject *l3d_obj = RS_l3dFromHandle(spawner->entries[i]);
        if (l3d_obj) {
            L3Dcommon *common = l3d_obj->RS_getCommon();
            if (common) {
                common->flags |= L3D_COMMON_NOT_MARKED | L3D_COMMON_NEVER_FAR;
                entries |= 1 << i;
            }
        }
    }
    spawner->spawner.entries = entries;
    if (entries && spawner->spawner_events.load_script)
        RS_scriptAddLevelScript(&spawner->bytes[spawner->spawner_events.load_script], 0, spawner);
    return 0;
}

// Loads what the class of an entry of the level data needs, and remembers that it was loaded.
int RS_l3dLoadClass(L3Dobject *l3d_obj)
{
    if (RS_objectCreate(l3d_obj, OBJECT_LOAD, 0))
        loaded_classes[l3d_obj->object_class / 32] |= 1 << l3d_obj->object_class % 32;
    return 1;
}

// Finds out how large an object will be, before it is made. Returns 0 if its class has no size; it gets a small one then.
int RS_l3dGetObjectSize(L3Dobject *l3d_obj, float *size)
{
    Vec3 center;
    ObjectResult result;
    float radius;

    RS_objectCreate(l3d_obj, OBJECT_GET_SIZE, &result);
    if (result.size_kind == OBJECT_SIZE_KNOWN)
        *size = result.size;
    else if (result.size_kind == OBJECT_SIZE_OF_MODEL) {
        if (RS_l3dGetModelSphere(l3d_obj, &center, &radius))
            *size = RS_vec3Length(&center) + radius;
        else
            *size = 500.0f;
    } else
        *size = 10.0f;
    return result.size_kind != OBJECT_SIZE_NONE;
}

// For level data that is not made into an object by itself, but for example by the ship that carries it: marks it as such and returns 0.
// SKYgeneric::RS_load is nearly the same.
int RS_l3dDisableCreate(L3Dobject *l3d_obj)
{
    L3Dcommon *common = l3d_obj->RS_getCommon();

    if (common)
        common->flags |= L3D_COMMON_NOT_MARKED | L3D_COMMON_NEVER_FAR;
    return 0;
}

// Finds the file of an animation, which has "_an" after its name, among the loaded files.
void *RS_animationFindFile(const char *name, unsigned int *size)
{
    char file_name[64];

    RS_gsysStrcpy(file_name, name);
    RS_gsysStrcat(file_name, "_an");
    return RS_textureFind(file_name, size);
}

// Forgets which classes of objects were loaded.
void RS_loadedClassesClear(int unused)
{
    RS_memClear(loaded_classes, sizeof(loaded_classes));
}

// Unloads all classes that were loaded for the level.
void RS_loadedClassesUnload()
{
    for (int i = 0; i < OBJECT_CLASS_MAX; i++) {
        if (loaded_classes[i >> 5] & 1 << (i & 31)) {
            RS_objectCreate(level_data.table->class_defaults[i], OBJECT_UNLOAD, 0);
            loaded_classes[i >> 5] &= ~(1 << (i & 31));
        }
    }
}

int RS_wingmanCreateXWing(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJxWingAI *craft = OBJxWingAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initFromLevel(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateAWing(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJaWingAI *craft = OBJaWingAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initFromLevel(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateBWing(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJbWingAI *craft = OBJbWingAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initFromLevel(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateCloudCar(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJcloudCarAI *craft = OBJcloudCarAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initFromLevel(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateSnowSpeeder(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJsnowSpeederAI *craft = OBJsnowSpeederAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initFromLevel(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateYWing(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJyWingAI *craft = OBJyWingAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initFromLevel(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

// Makes the wingman of a player with the Millenium Falcon: an ordinary X-wing. See RS_wingmanCreateXWing for the other crafts.
int RS_wingmanCreateForFalcon(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJxWingAI *craft = OBJxWingAI::RS_create(priority);
    craft->RS_lock();
    craft->RS_initFromLevel(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateTieFighter(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJtieFighterAI *craft = OBJtieFighterAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initFromLevel(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateTieInterceptor(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJtieInterceptorAI *craft = OBJtieInterceptorAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initFromLevel(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateTieBomber(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJtieBomberAI *craft = OBJtieBomberAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initFromLevel(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateTieHunter(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJtieHunterAI *craft = OBJtieHunterAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initFromLevel(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateSkyHopper(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJskyHopperAI *craft = OBJskyHopperAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initCraftAI(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateImperialShuttle(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJimperialShuttleAI *craft = OBJimperialShuttleAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initFromLevel(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateNSF(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJnSFAI *craft = OBJnSFAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initCraftAI(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}

int RS_wingmanCreateJSF(L3Dobject *l3d_obj, ObjectResult *result)
{
    const int priority = 13;
    last_object_priority = priority;

    OBJjSFAI *craft = OBJjSFAI::RS_create(priority);
    craft->RS_lock();
    craft->object_flags |= OBJECT_USES_PLAYER_MODEL;
    craft->RS_initCraftAI(l3d_obj);
    craft->RS_unlock();
    result->handle = craft->RS_getHandle();
    return 1;
}
