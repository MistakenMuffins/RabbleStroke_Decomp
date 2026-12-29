#ifndef LEVEL_DATA_H
#define LEVEL_DATA_H

// The entries of the level data, which the objects of a level are made from.

#include "shading/texture_priority.h"
#include "math/vector.h"

enum {
    L3D_PART_AI_MODE = 10,
    L3D_PART_WINGMAN = 12,
    L3D_PART_ROAMING = 13,
    L3D_PART_BOT = 14,
    L3D_PART_VIEW = 15, // how far an object sees, the start of it is the same as in the next two
    L3D_PART_MISSILE_TARGET = 16,
    L3D_PART_TARGET = 17,
    L3D_PART_SPEED = 18,
    L3D_PART_HINT = 19,
    L3D_PART_LINE = 21, // only objects with this one can follow a line
    L3D_PART_CONDITION = 22,
    L3D_PART_HEALTH = 23,
    L3D_PART_PICKUP = 24,
    L3D_PART_ION = 25,
    L3D_PART_FLOOR_SHADOW = 26,
    L3D_PART_COMMON = 28
};

// In shape.
enum {
    L3D_SHAPE_LINE = 3, // not an area but a line to follow
    L3D_SHAPE_BOX = 6,
    L3D_SHAPE_ROUND = 7
};

// Where each optional part of an object is, for one object class: bytes from its start, or 0 if that class lacks the part.
struct L3DpartOffsets {
    u16 offsets[30];
};

extern "C" const L3DpartOffsets l3d_part_offsets[]; // by object class

// In flags of L3Dcommon.
enum {
    L3D_COMMON_UNK_2 = 2, // vrml is not a pointer then (RS_levelDataInit)
    L3D_COMMON_NEVER_FAR = 4, // it is never put into the lists of objects that wait or are too far away
    L3D_COMMON_NOT_MARKED = 0x10000, // it does not get the next one
    L3D_COMMON_IS_SHARED_TARGET = 0x40000, // counts for all players when it is destroyed (shared_targets in stats.h)
    L3D_COMMON_IS_DESTROYED = 0x80000, // its object was destroyed (RS_aiOnDestroyed)
    L3D_COMMON_IS_WAITING = 0x100000, // it is in the list of the objects that were not made yet (level_objects.h)
    // it is not made again when a player comes near (RS_levelObjectsAddFar); also set for the craft and the symbol of a craft selection when they are gone for good. A
    // base of the versus mode clears it together with the one before (RS_baseStartStage).
    L3D_COMMON_IS_GONE = 0x200000,
    L3D_COMMON_SPECIAL_DESTRUCT = 0x400000, // set by scripts (RS_scriptCutsceneEnableSpecialDestruct)
    L3D_COMMON_IS_HIDDEN = 0x800000, // set by scripts (RS_l3dSetHidden)
    L3D_COMMON_HAS_CARRIER = 0x2000000 // a ship brings it: a landing ship, probably, whose level data has a list of what it carries (RS_landingShipFindForCargo)
};

struct L3Dcommon {
    unsigned int flags; // see L3D_COMMON_...
    unsigned char unk_4[0x8 - 0x4];
    // Tangents, below 0 from 90 to 180 degrees: an object that roams stands still when its place is farther to the side. The second: when it attacks.
    float stop_slopes[2];
    const char *vrml; // name of the model

    float RS_getStopSlope(int is_attacking) const { return *(stop_slopes + is_attacking); }
};

// Values of object_class.
enum {
    L3D_CLASS_PLAYER_START = 11, // one for each player: see L3DplayerStart
    L3D_CLASS_RESTART = 12,
    L3D_CLASS_CRAFT_SELECT = 14, // see L3DcraftSelect
    // Which class of object RS_objectCreate makes for them is given where it is not in the name. RS_commandCrossAddTarget has all of them.
    L3D_CLASS_LIGHT = 5, // a light that stays where it is, see point_lights.h
    L3D_CLASS_PLAYER_10 = 10, // belongs to a player as well: see L3Dplayer10
    L3D_CLASS_LINE_TRIGGER = 36, // these four are on lines, see L3DlineEvent
    L3D_CLASS_LINE_SPEED = 37,
    L3D_CLASS_LINE_38 = 38, // an L3DlineWait; is passed on to AIMOVE::RS_onLineEvent
    L3D_CLASS_LINE_TURN = 39,
    L3D_CLASS_CAMERA_ZONE = 43, // becomes a CAMERAzoneBox
    L3D_CLASS_RADAR_GOAL = 45, // what the arrow of the radar points at: see L3DradarGoal
    L3D_CLASS_TIE_FIGHTER = 47,
    L3D_CLASS_TIE_INTERCEPTOR = 49,
    L3D_CLASS_TIE_BOMBER = 50,
    L3D_CLASS_TIE_VADER = 51,
    L3D_CLASS_STAR_DESTROYER_BALL = 54, // OBJsdShieldGen; also the big ball below, by the names of the models
    L3D_CLASS_STAR_DESTROYER_DECK = 55, // probably OBJsdComDeck
    L3D_CLASS_GUN_56 = 56, // some guns; the model StarDestroyerIonGun is one of them
    L3D_CLASS_GUN_57 = 57,
    L3D_CLASS_STAR_DESTROYER_GUN_58 = 58, // both OBJsdSmallGunAI
    L3D_CLASS_STAR_DESTROYER_GUN_59 = 59,
    L3D_CLASS_DEATH_STAR_GUN = 60, // OBJdeathStarGunAI
    L3D_CLASS_DEATH_STAR_2_TURRET = 64, // OBJdeathStar2TurretAI
    L3D_CLASS_TURBO_LASER = 68, // OBJturboLaserAI
    L3D_CLASS_GUN_77 = 77, // a gun as well, probably OBJwaterPlanetTurret
    L3D_CLASS_SHIELD_GENERATOR = 99, // OBJShieldGen, see shield_generator.h
    L3D_CLASS_MAW_GUN_SPHERE = 97, // OBJmawGunSphereAI
    L3D_CLASS_MAW_GUN_TOWER = 98, // OBJmawGunTowerAI
    L3D_CLASS_SPAWNER = 167, // L3Dspawner
    L3D_CLASS_ASTEROID_MODEL = 171, // these four and L3D_CLASS_ASTEROID_STREAM: see asteroids.h
    L3D_CLASS_ASTEROID_MINE = 172,
    L3D_CLASS_ASTEROID_BALL = 174,
    L3D_CLASS_ASTEROID_BOX = 175,
    L3D_CLASS_PLANT = 176, // L3Dplant
    L3D_CLASS_ATAT = 185, // OBJaTATAI
    L3D_CLASS_ATST = 186,
    L3D_CLASS_ATPT = 187,
    L3D_CLASS_SMOKE_BALL = 200, // these two become an OBJflakSmokeHarvey
    L3D_CLASS_SMOKE_BOX = 201,
    L3D_CLASS_FLAK_202 = 202, // these two become an OBJflakExploHarvey
    L3D_CLASS_FLAK_203 = 203,
    L3D_CLASS_BLACKOUT = 204, // in this area the lights of the buildings go out when its flag is set, see tile_map.h
    L3D_CLASS_MOVIE_SCRIPTS = 205, // see L3DmovieScripts
    L3D_CLASS_LEVEL_SELECT_CAMERA = 211, // these three are for the menu with the levels: FElevelSelectAnimCamera, ...Table and ...Ring
    L3D_CLASS_TREE = 215,
    L3D_CLASS_CAMERA_ZONE_TRANSITION = 218, // becomes a CAMERAzoneTransition
    L3D_CLASS_RADAR_AREA = 233, // these two are goals that the radars show (RS_radarMarksInit): L3DradarArea and L3DradarPlace
    L3D_CLASS_RADAR_PLACE = 234,
    L3D_CLASS_LEVEL_SELECT_TABLE = 235,
    L3D_CLASS_SUBMARINE = 236,
    L3D_CLASS_GUN_241 = 241, // some gun; the guns of an APC and of an escort carrier are made like it if they have no level data
    L3D_CLASS_APC = 243,
    L3D_CLASS_LEVEL_SELECT_RING = 245,
    L3D_CLASS_SKY = 249,
    L3D_CLASS_ASTEROID_STREAM = 250,
    L3D_CLASS_PRESET_EFFECT = 271, // these four: see placed_effects.h
    L3D_CLASS_CUSTOM_EFFECT = 272,
    L3D_CLASS_HIT_BOX = 273,
    L3D_CLASS_EFFECT_BOX = 350,
    L3D_CLASS_GUN_298 = 298, // some gun, probably of a space station
    L3D_CLASS_WINGMAN = 311, // probably: RS_objectCreate makes a craft for it of the same kind as the one of a player
    L3D_CLASS_RALLTIIR_BOMB = 326, // RS_ralltiirBombCreate creates the bomb with it
    L3D_CLASS_FRAME_SCRIPT = 331, // see L3DframeScript
    L3D_CLASS_COUNT = 353
};

// The other classes that RS_objectCreate knows. A number tells apart what becomes the same object.
enum {
    L3D_CLASS_CRAFT_SELECT_CLOUDCAR = 15,
    L3D_CLASS_CRAFT_SELECT_A_WING = 16,
    L3D_CLASS_CRAFT_SELECT_X_WING = 17,
    L3D_CLASS_CRAFT_SELECT_SNOWSPEEDER = 18,
    L3D_CLASS_CRAFT_SELECT_Y_WING = 19,
    L3D_CLASS_CRAFT_SELECT_TIE_FIGHTER = 20,
    L3D_CLASS_CRAFT_SELECT_SHUTTLE = 21,
    L3D_CLASS_CRAFT_SELECT_B_WING = 22,
    L3D_CLASS_CRAFT_SELECT_NSF = 24,
    L3D_CLASS_CRAFT_SELECT_JSF = 25,
    L3D_CLASS_CRAFT_SELECT_TAUN_TAUN = 29,
    L3D_CLASS_CRAFT_SELECT_ATPT = 30,
    L3D_CLASS_CRAFT_SELECT_ATST = 31,
    L3D_CLASS_IMPERIAL_TRIPOD_GUN = 32,
    L3D_CLASS_CRAFT_SELECT_CHARACTER = 33,
    L3D_CLASS_TECH_UPGRADE = 35,
    L3D_CLASS_STAR_DESTROYER = 52,
    L3D_CLASS_CRASHED_STAR_DESTROYER = 53,
    L3D_CLASS_STAR_DESTROYER_SHIELD_GENERATOR = 54,
    L3D_CLASS_STAR_DESTROYER_COM_DECK = 55,
    L3D_CLASS_INDESTRUCTIBLE_61 = 61,
    L3D_CLASS_DEATH_STAR_DEFLECTOR_TOWER = 62,
    L3D_CLASS_DEATH_STAR_EXHAUST = 63,
    L3D_CLASS_DEATH_STAR_2_CORE = 65,
    L3D_CLASS_DEATH_STAR_2_CORE_TOWER = 66,
    L3D_CLASS_DEATH_STAR_2_FIRE = 67,
    L3D_CLASS_BESPIN_BRIDGE = 69,
    L3D_CLASS_BESPIN_BALLOON = 70,
    L3D_CLASS_BESPIN_BALLOON_ENGINE = 71,
    L3D_CLASS_BESPIN_GAS_PLATFORM = 72,
    L3D_CLASS_BESPIN_GAS_CONTAINER = 73,
    L3D_CLASS_BESPIN_POWER_GENERATOR = 74,
    L3D_CLASS_HOTH_CANNON = 75,
    L3D_CLASS_HOTH_REBEL_TRIPOD = 76,
    L3D_CLASS_HOTH_TRIPOD_IMPERIAL_CARRY = 78,
    L3D_CLASS_HOTH_ION_CANNON = 79,
    L3D_CLASS_HOTH_TURRET = 80,
    L3D_CLASS_HOTH_GENERATOR = 81,
    L3D_CLASS_HOTH_CRATES = 82,
    L3D_CLASS_INDESTRUCTIBLE_83 = 83,
    L3D_CLASS_HOTH_OBSERVATION_TOWER = 84,
    L3D_CLASS_IMPERIAL_TRIPOD = 85,
    L3D_CLASS_TRIPOD_IMPERIAL_CARRY = 86,
    L3D_CLASS_BANTHA_90 = 90,
    L3D_CLASS_MAW_BASE = 95,
    L3D_CLASS_MAW_TRAIN_ENGINE = 96,
    L3D_CLASS_SHIELD_GEN = 99,
    L3D_CLASS_ACADEMY_BUILDING = 100,
    L3D_CLASS_ACADEMY_AA_BUILDING = 101,
    L3D_CLASS_ACADEMY_PLATFORM = 102,
    L3D_CLASS_ACADEMY_RADAR = 103,
    L3D_CLASS_ACADEMY_SEARCH_LIGHT = 104,
    L3D_CLASS_ACADEMY_RADIO_TOWER = 105,
    L3D_CLASS_ACADEMY_SHUTTLE_PLATFORM = 106,
    L3D_CLASS_YAVIN_TEMPLE_BUILDING = 107,
    L3D_CLASS_YAVIN_LIGHT = 111,
    L3D_CLASS_YAVIN_DECORATION = 112,
    L3D_CLASS_YAVIN_RADAR_SCREEN = 113,
    L3D_CLASS_REBEL_CRUISER = 114,
    L3D_CLASS_REBEL_CRUISER_ISON = 115,
    L3D_CLASS_BLOCKADE_RUNNER = 116,
    L3D_CLASS_REBEL_TRANSPORT = 117,
    L3D_CLASS_CALAMARI_CRUISER = 118,
    L3D_CLASS_CALAMARI_CRUISER_HQ = 119,
    L3D_CLASS_IMPERIAL_TANKER = 120,
    L3D_CLASS_SPACE_DEBRIS = 121,
    L3D_CLASS_A_WING = 122,
    L3D_CLASS_B_WING = 123,
    L3D_CLASS_X_WING = 124,
    L3D_CLASS_Y_WING = 125,
    L3D_CLASS_SNOW_SPEEDER = 126,
    L3D_CLASS_MILLENIUM_FALCON = 127,
    L3D_CLASS_SKY_HOPPER = 129,
    L3D_CLASS_CLOUD_CAR = 130,
    L3D_CLASS_IMPERIAL_SHUTTLE = 131,
    L3D_CLASS_X_WING_133 = 133,
    L3D_CLASS_A_WING_134 = 134,
    L3D_CLASS_B_WING_135 = 135,
    L3D_CLASS_Y_WING_136 = 136,
    L3D_CLASS_SNOW_SPEEDER_137 = 137,
    L3D_CLASS_TIE_FIGHTER_138 = 138,
    L3D_CLASS_BLOKE_REBEL_SNOW_TROOPER_139 = 139,
    L3D_CLASS_BLOKE_REBEL_SNOW_TROOPER = 140,
    L3D_CLASS_BLOKE_REBEL_PILOT = 141,
    L3D_CLASS_BLOKE_REBEL_ASSAULT_TROOPER = 142,
    L3D_CLASS_BLOKE_IMPERIAL_SNOW_TROOPER = 143,
    L3D_CLASS_BLOKE_STORMTROOPER_144 = 144,
    L3D_CLASS_BLOKE_STORMTROOPER = 146,
    L3D_CLASS_BLOKE_IMPERIAL_TIE_PILOT = 149,
    L3D_CLASS_BLOKE_STORMTROOPER_150 = 150,
    L3D_CLASS_BLOKE_STORMTROOPER_151 = 151,
    L3D_CLASS_BLOKE_STORMTROOPER_152 = 152,
    L3D_CLASS_EWOK = 153,
    L3D_CLASS_BLOKE_WOMPRAT = 154,
    L3D_CLASS_C3PO = 160,
    L3D_CLASS_R2D2 = 161,
    L3D_CLASS_DROID_MOUSE_BOT = 164,
    L3D_CLASS_DUMMY = 165,
    L3D_CLASS_FLOCK = 166,
    L3D_CLASS_176 = 176,
    L3D_CLASS_HANGAR_PLACE = 180, // where a player stands to take a craft
    L3D_CLASS_HANGAR_CRAFT = 181,
    L3D_CLASS_HANGAR_DECORATION = 182,
    L3D_CLASS_ASTEROID = 184,
    L3D_CLASS_TAUN_TAUN_LUKE = 188,
    L3D_CLASS_TAUN_TAUN = 189,
    L3D_CLASS_VOLUMETRIC_FOG = 190,
    L3D_CLASS_PROBE_DROID = 191,
    L3D_CLASS_IMPERIAL_LANDER = 193,
    L3D_CLASS_IMPERIAL_ATST_LANDER = 194,
    L3D_CLASS_IMPERIAL_LANDING_SHIP = 195,
    L3D_CLASS_IMPERIAL_ESCORT_CARRIER = 196,
    L3D_CLASS_ENDOR_ROLLING_LOG = 197,
    L3D_CLASS_ENDOR_SMASHING_LOG = 198,
    L3D_CLASS_ENDOR_CATAPULT = 199,
    L3D_CLASS_SPEEDER_BIKE = 209,
    L3D_CLASS_210 = 210,
    L3D_CLASS_DOOR = 213,
    L3D_CLASS_STORM_TROOPER = 217,
    L3D_CLASS_REBEL_ASSAULT_TROOPER = 219,
    L3D_CLASS_EWOK_220 = 220,
    L3D_CLASS_INTERROGATOR_DROID_221 = 221,
    L3D_CLASS_INTERROGATOR_DROID_222 = 222,
    L3D_CLASS_INTERROGATOR_DROID = 223,
    L3D_CLASS_INTERROGATOR_DROID_224 = 224,
    L3D_CLASS_SNOW_TROOPER = 226,
    L3D_CLASS_SCOUT_TROOPER = 227,
    L3D_CLASS_IMPERIAL_OFFICER_BLACK = 228,
    L3D_CLASS_IMPERIAL_OFFICER_TAN = 229,
    L3D_CLASS_IMPERIAL_OFFICER_SECURITY = 230,
    L3D_CLASS_REBEL_HOTH_TROOPER = 231,
    L3D_CLASS_REBEL_SECURITY_TROOPER = 232,
    L3D_CLASS_INDESTRUCTIBLE_237 = 237,
    L3D_CLASS_BATTLE_DROID = 238,
    L3D_CLASS_PROBE_DROID_BOT = 240,
    L3D_CLASS_ATPT_242 = 242,
    L3D_CLASS_ELEVATOR_PLATFORM = 244,
    L3D_CLASS_BAKURA_SPACE_STATION = 246,
    L3D_CLASS_INDESTRUCTIBLE_247 = 247,
    L3D_CLASS_RALLTIIR_SD_MISSILE = 248,
    L3D_CLASS_251 = 251,
    L3D_CLASS_GENERIC_STATIC = 252,
    L3D_CLASS_GENERIC_MOVING = 253,
    L3D_CLASS_TYCHO = 254,
    L3D_CLASS_C3PO_255 = 255,
    L3D_CLASS_SKY_HOPPER_256 = 256,
    L3D_CLASS_TIE_INTERCEPTOR_257 = 257,
    L3D_CLASS_STORM_COMMANDO = 258,
    L3D_CLASS_TIE_HUNTER = 259,
    L3D_CLASS_CHARACTER_PICKUP = 260,
    L3D_CLASS_IMPERIAL_DRONE = 262,
    L3D_CLASS_REPUBLIC_GUNSHIP = 263,
    L3D_CLASS_NIKTO = 264,
    L3D_CLASS_QUEEQUAY = 265,
    L3D_CLASS_TUSKEN_RAIDER = 266,
    L3D_CLASS_SKIFF = 267,
    L3D_CLASS_BAKURA_MISSILE_TOWER = 268,
    L3D_CLASS_RALLTIIR_BRIDGE = 269,
    L3D_CLASS_DEATH_STAR_TRASH_COMPACTOR = 270,
    L3D_CLASS_WEDGE = 274,
    L3D_CLASS_ATST_275 = 275,
    L3D_CLASS_DARTH_VADER = 276,
    L3D_CLASS_BOBA_FETT = 277,
    L3D_CLASS_HAN_DS1 = 278,
    L3D_CLASS_CHEWBACCA = 279,
    L3D_CLASS_HAN_STORM_TROOPER_NH = 280,
    L3D_CLASS_IMPERIAL_SCIENTIST = 281,
    L3D_CLASS_LEIA_DS1 = 282,
    L3D_CLASS_LEIA_SLAVE = 283,
    L3D_CLASS_SARKLI = 284,
    L3D_CLASS_SARKLI_285 = 285,
    L3D_CLASS_LEIA_BESPIN = 286,
    L3D_CLASS_LANDO = 288,
    L3D_CLASS_C3PO_289 = 289,
    L3D_CLASS_R2D2_290 = 290,
    L3D_CLASS_JAWA = 291,
    L3D_CLASS_JAWA_292 = 292,
    L3D_CLASS_UGNAUGHT = 293,
    L3D_CLASS_UGNAUGHT_294 = 294,
    L3D_CLASS_GAMORREAN_GUARD = 295,
    L3D_CLASS_DAGOBAH_SPIDER = 296,
    L3D_CLASS_DAGOBAH_BIRD = 297,
    L3D_CLASS_SKIFF_RAIL_GUNNER = 299,
    L3D_CLASS_DECOMPOSING = 300,
    L3D_CLASS_HEALTH_PACK = 301,
    L3D_CLASS_STATIC_MILLENIUM_FALCON = 302,
    L3D_CLASS_GAS_COLLECTOR = 303,
    L3D_CLASS_REPUBLIC_GUNSHIP_WING_GUN = 304,
    L3D_CLASS_REPUBLIC_GUNSHIP_DOOR_GUN = 305,
    L3D_CLASS_GRAPPLING_HOOK_TARGET = 306,
    L3D_CLASS_MULTI_PLAYER_TAG_BASE = 308,
    L3D_CLASS_MULTI_PLAYER_TAG_BUILDING = 309,
    L3D_CLASS_MP_POWER_UP = 310,
    L3D_CLASS_R5 = 313,
    L3D_CLASS_BANTHA = 314,
    L3D_CLASS_STORM_TROOPER_PAD = 315,
    L3D_CLASS_HAN_STORM_TROOPER_2 = 316,
    L3D_CLASS_CLOAKING_DEVICE = 318,
    L3D_CLASS_PLAYER_VS_MODE_SETTINGS = 319,
    L3D_CLASS_CHEWBACCA_CUFFS = 320,
    L3D_CLASS_SUPER_STAR_DESTROYER = 321,
    L3D_CLASS_DODONNA = 322,
    L3D_CLASS_AUDIO_OBJECT = 323,
    L3D_CLASS_DROID_MOUSE_BOT_325 = 325,
    L3D_CLASS_SEEKER_BALL = 327,
    L3D_CLASS_FONDOR_SHIELD_STATION = 328,
    L3D_CLASS_SARLACC_PIT_MONSTER = 332,
    L3D_CLASS_DETONATOR_CHARGE = 333,
    L3D_CLASS_YODA = 334,
    L3D_CLASS_GENERIC_STATIC_ANIMATED = 335,
    L3D_CLASS_GENERIC_STATIC_MOVIE = 336,
    L3D_CLASS_WATERFALL = 337,
    L3D_CLASS_RALLTIIR_SHIELD_DOME = 338,
    L3D_CLASS_SAIL_BARGE = 339,
    L3D_CLASS_GENERIC_STATIC_INVISIBLE = 340,
    L3D_CLASS_WATER_PLANET_TURRET = 341,
    L3D_CLASS_FLOATY_FORCE_OBJECT = 342,
    L3D_CLASS_TYCHO_SPEEDER_BIKE = 343,
    L3D_CLASS_STATIC_ENDOR_GENERATOR = 344,
    L3D_CLASS_CHEWBACCA_C3PO = 345,
    L3D_CLASS_ENERGY_BAR = 346,
    L3D_CLASS_WATER_SHIELD_OBJECT = 347,
    L3D_CLASS_TIE_HUNTER_348 = 348,
    L3D_CLASS_CRAFT_SELECT_TIE_HUNTER = 351,
    L3D_CLASS_MONSTER_LASER = 352
};

struct AIbotInfo; // in character.h

// What ion weapons do to an object. The scripts are given in bytes from the start of the L3Dobject; 0: none.
struct L3DionPart {
    int ion_health; // how much it stands of ion weapons
    int hit_script; // runs when it is switched off
    float seconds; // how long it stays switched off; 0: for good
    int end_script; // runs when it works again
};

// In side of L3DaiModePart.
enum {
    L3D_SIDE_IMPERIAL = 0,
    L3D_SIDE_REBEL = 1,
    L3D_SIDE_NEUTRAL = 2,
    L3D_SIDE_TEAM_1 = 3,
    L3D_SIDE_TEAM_2 = 4,
    L3D_SIDE_TEAM_3 = 5,
    L3D_SIDE_TEAM_4 = 6,
    L3D_SIDE_8 = 7 // becomes SIDE_8
};

// In radar_color of L3DaiModePart.
enum {
    L3D_RADAR_RED = 0,
    L3D_RADAR_GREEN = 1,
    L3D_RADAR_BLUE = 2,
    L3D_RADAR_SPECIAL = 3
};

// What an object does at first.
struct L3DaiModePart {
    unsigned int side; // that it is on, see L3D_SIDE_...
    unsigned int radar_color; // see L3D_RADAR_...
    unsigned int mode; // 1 to 9, see RS_simpleObjectInit
};

// Of an object that is a wingman of a player.
struct L3DwingmanPart {
    int leader; // a handle: the level data of the player, an L3DplayerStart
};

// How an object roams.
struct L3DroamingPart {
    float sway_strength; // see AIMOVEfreeRoaming, like most of these
    float attack_turn_speed; // these two in degrees per second
    float follow_turn_speed;
    float avoid_turn_factor;
    int looks_far; // 1: it gets ROAMING_LOOKS_FAR
    unsigned char unk_14[0x17 - 0x14];
    unsigned char avoid_way; // becomes avoid_way of AIMOVEfreeRoaming, see AVOID_...
    float nearby_radius; // how near others may come to a character, -1: the usual distance (RS_aiCollisionSetRadius)
    float axes_time;
    int unk_20; // not 0: a hit from close by does not push a character away (AIMOVEcharacter::RS_reactToHit)
    float reaction_time;
    unsigned char unk_28[0x2b - 0x28];
    unsigned char evade_chance;
    int never_dives; // it gets ROAMING_NO_DIVE
    int moves_on_ground; // it gets ROAMING_ON_GROUND, and moves so high above that:
    float min_height;
    float max_height; // at random between the two
    int stands_to_turn; // it gets ROAMING_STANDS_TO_TURN
    int has_closed_wings; // 1: its wings are closed at first
    int bloke_plane; // the plane that it stands on (RS_blokePlaneGet), -1: none
    int is_roaming; // it roams from the start, if attack_wave is set, too (RS_aiMoveInit)
    unsigned int area; // a handle: becomes area of AIMOVEfreeRoaming
    float far_speed; // how fast it may fly when its target is far away
    float far_distance; // from here on; -1: never
    int is_special; // it gets the type GRP_AI_SPECIAL_FLAG
    int weapon_chance; // of 100: how likely a character leaves its weapon behind when it dies (AIMOVEcharacter::RS_takeHit)
    int created_script; // runs when the object is made; in bytes from the start of the L3Dobject, 0: none
    float stand_angle; // in degrees: when its place is farther to the side it slows down or stops, until it has turned there; 0: 90
    float attack_stand_angle; // the same when it attacks
    unsigned char unk_6c[0x74 - 0x6c];
    int is_staying; // it stays at the first place that it goes to
    float target_range; // how near its target has to be, -1: the usual distance (RS_roamGetAttackDistance)
    unsigned char unk_7c[0x7f - 0x7c];
    unsigned char attack_way; // see ATTACK_...
    // While its weapon has something to fire at, or if it has no weapon, it moves for some time, then stands still for some time, and so on
    // (RS_roamUpdate). All in seconds.
    float move_time; // 0: it does not do this
    float move_time_variation; // and up to so many more at random; the same with the others
    float stop_time;
    float stop_time_variation;
    int may_fire_moving; // 0: it only fires while it stands
    unsigned char unk_94[0x98 - 0x94];
    int may_be_moved; // when it is far behind the player whom it chases, and out of view, it is put somewhere near him (RS_roamChaseTarget)
    int attack_wave; // the number of the attack wave that it belongs to, or 0 (RS_attackWaveFromNumber)
    unsigned char unk_a0[0xa3 - 0xa0];
    unsigned char attacks_any_craft; // see AIMOVEfreeRoaming: it may attack any object of the other side
    int flock_leave_members; // when fewer of its flock than this are left, in percent, all of them leave the fight (RS_flockLoseMember)
    int leave_counter; // a handle; 0: none. It leaves the fight when this counter compares with leave_value as leave_comparison says (RS_roamUpdate)
    int leave_comparison; // see LEAVE_AT_...
    int leave_value;
    int flock_leave_script; // runs when the whole flock leaves the fight and this is its leader; the same as leave_script
    int leave_health; // it leaves the fight when it has less health than this, in percent
    int leave_script; // runs then; in bytes from the start of the L3Dobject, 0: none
    unsigned char unk_c0[0xc4 - 0xc0];
    int leaves_to_place; // not 0: it always leaves as in L3D_LEAVE_PLACE
    int is_leave_place_relative; // the place where it goes when it leaves the fight is given as seen from the object itself
    unsigned int leave_way; // where it goes then, see L3D_LEAVE_...
    int leave_area; // for L3D_LEAVE_AREA: a handle of level data
    float leave_speed;
    float near_range; // these scripts run when the nearest player comes nearer than this, and when he is farther away again; 0: they do not
    int near_script; // in bytes from the start of the L3Dobject, 0: none
    unsigned char unk_e0[0xe4 - 0xe0];
    int far_script; // the same
    unsigned char unk_e8[0xec - 0xe8];
    int max_courage; // it gets back up to this
    int courage_gain; // how much it gets back per second
    int courage_loss; // how much courage the bots of its side near it lose when it is destroyed
    int low_courage; // with less than this it may leave the fight; 0: its courage does not matter
    int leave_chance; // how likely that is, in percent
    // It stands still until a player is near, waits, and moves until somebody of its kind is very near to him; then all stop after a while (RS_roamUpdate).
    float start_range; // how near the player has to be; 0: it does not do this
    float start_delay; // in seconds
    float start_delay_variation; // and up to so many more at random
    float reach_range; // this near is very near
    float stop_delay;
    float stop_delay_variation;
};

// In leave_comparison: what the counter has to be.
enum {
    LEAVE_AT_LEAST = 0,
    LEAVE_AT_MOST = 1
};

// In leave_way.
enum {
    L3D_LEAVE_PLACE = 0, // the position in the level data, of its flock if it has one
    L3D_LEAVE_FAR = 1, // far away in any direction
    L3D_LEAVE_AREA = 2, // any place in an area
    L3D_LEAVE_WAYPOINT = 3, // the nearest waypoint for the defence
    L3D_LEAVE_NOT = 4 // it only runs its script
};

// L3DtargetPart::targets.
enum {
    L3D_TARGETS_ENEMIES = 1, // all of the other side
    L3D_TARGETS_ENEMIES_AND_NEUTRAL = 2,
    L3D_TARGETS_CRAFTS = 3, // this and the next ones, up to 8, only of the other side
    L3D_TARGETS_GROUND_UNITS = 4,
    L3D_TARGETS_INSTALLATIONS = 5,
    L3D_TARGETS_CRAFTS_AND_GROUND_UNITS = 6,
    L3D_TARGETS_CRAFTS_AND_INSTALLATIONS = 7,
    L3D_TARGETS_GROUND_UNITS_AND_INSTALLATIONS = 8,
    L3D_TARGETS_NEUTRAL = 9
};

// What something attacks, and how it fires at that: a gun or missiles. AIfire::RS_set reads all but the first ones.
struct L3DtargetPart {
    int targets; // which objects: L3D_TARGETS_... (RS_targetFinderAddKind)
    float angle; // how far to the side it sees, in degrees
    float range;
};

struct L3DgunPart : L3DtargetPart {
    float min_distance;
    float aim_angle; // how far to the side the target may be for it to fire, in degrees
    float aim_range; // the same for how far away
    int burst_size; // how many shots
    float shot_gap; // between two shots, in seconds
    float burst_gap; // between two bursts
    float side_angle; // how far to the side it aims at most, in degrees
};

struct L3DmissilePart : L3DtargetPart {
    float aim_angle; // these are the same as for a gun
    float aim_range;
    int burst_size;
    float shot_gap;
    float burst_gap;
    float side_angle;
    unsigned char unk_24[0x26 - 0x24];
    unsigned short ammo;
};

// How fast an object moves.
struct L3DspeedPart {
    float turn_speed; // in degrees per second
    float max_lean; // how far it leans into a turn at most, in degrees
    float lean_factor; // how strongly it leans
    float speed; // on its path; the usual one when it roams
    float low_speed; // these three only when it roams
    float high_speed;
    float acceleration; // per second
};

// How an object follows a line.
struct L3DlinePart {
    unsigned int line; // the handle of an L3Dline
    int unk_4;
    unsigned int flag; // a handle: it stands still until this flag is set
    int unk_c;
    float line_start; // the same as start, but for something without a Path (RS_pathLineInitFromPart)
    float unk_14; // is only given to RS_pathSetLine, which does not use it
    float start; // where on the line it starts: 0 to 1, as a part of the length
    float height; // above 0: it stays so high above the ground, not on the line
    float height_change; // at most so much it goes up and down then
};

// What happens when something enters or leaves an area.
struct L3DareaAction {
    unsigned int flag; // a handle
    unsigned int flag_change; // see FLAG_...
    unsigned int counter; // a handle
    int amount; // is added to the counter
    int script; // in bytes from the start of the L3Dobject, 0: none
};

enum {
    FLAG_CLEAR = 0,
    FLAG_SET = 1,
    FLAG_TOGGLE = 2
};

// When an area counts, and what it does.
struct L3DhintPart {
    unsigned int flag; // a handle: this flag has to be set
    unsigned int counter; // a handle: this counter has to be at least minimum
    int minimum;
    int carrier; // the handle of the object that the area moves with
    int is_flat; // it counts at any height
    L3DareaAction enter;
    L3DareaAction leave;
};

// When the explosions or the smoke of a place appear, or when an object may be made.
struct L3DharveyCondition {
    unsigned int flag; // a handle: this flag has to be set
    unsigned int counter; // a handle: this counter has to be at least minimum
    int minimum;
};

// An object that has health; also something that the player can pick up.
struct L3DpickupPart {
    int is_held; // probably 1 while a landing ship still brings it, so it is not there yet
    L3DharveyCondition condition; // when it may be made (RS_l3dCanCreate)
    int health;
    int unk_14;
    int hit_script; // runs whenever it is hit and has health left
    // runs when it is destroyed (AIMOVEwalker::RS_destroy), or when a player picks it up; in bytes from the start of the L3Dobject, 0: none
    int pickup_script;
    L3DionPart ion; // what ion weapons do to it
};

// For objects that have neither health nor can be picked up.
struct L3DconditionPart {
    int is_held; // as in L3DpickupPart
    L3DharveyCondition condition;
};

// An object that only has health.
struct L3DhealthPart {
    int is_held; // as in L3DpickupPart
    L3DharveyCondition condition;
    int health;
    int unk_14;
    int destroyed_script; // runs when it is destroyed; as in L3DpickupPart
};

// Something on a line that changes what follows it: an L3DlineEvent.
struct L3DlinePlace {
    float distance; // from the start of the line
    unsigned int event; // the handle of its level data
};

// The soft shadow that something throws into the lightmaps (lightmaps.h).
struct L3DfloorShadowPart {
    int number; // 0 in the level data; later its place in PortalLightmaps::shadows
    int kind; // 1: with corners, like the box around its model; 2: there is none
    unsigned char unk_8[0xc - 0x8];
    int pass; // see L3DfloorLight
    float margin; // how much larger it is than its model
    float softness; // 0 to 1: how much of it is not quite dark
    int red;
    int green;
    int blue;
};

// An object as level data describes it.
struct L3Dobject {
    union {
        u16 object_class;
        unsigned char bytes[2]; // the real length depends on the class
    };
    unsigned char shape; // of an area, see L3D_SHAPE_...
    unsigned char unk_3;
    unsigned short number; // of an area, for areas_by_number
    unsigned char unk_6[2];
    unsigned int data_size; // of all of its data, in bytes
    const char *name; // or 0; see RS_l3dFindByName. The craft selection remembers what was chosen by it
    Vec3 position; // this and the next one: where it is in the level; not every class has them
    union {
        float rotation[3]; // around x, y and z, in degrees
        Vec3 angles; // the same
        float radius; // of an area with L3D_SHAPE_ROUND
        Vec3 forward; // of an L3DcameraPlace: the way that the camera looks
        struct {
            int point_count; // three more than it has parts: the curve needs one more at each end
            union {
                float *distances; // where each part starts, and the length of the line
                const int *offsets; // the same memory: only the number behind the length is one of these, see RS_linePlaceInit
            };
            int event_count;
        } line; // of L3D_SHAPE_LINE, see L3Dline
        struct {
            unsigned char unk_0[8];
            unsigned int entries; // which of its five entries are there, one bit for each
        } spawner; // of L3D_CLASS_SPAWNER, see L3Dspawner; so is the next one
    };
    union {
        Vec3 size; // of an area with L3D_SHAPE_BOX
        Vec3 up; // of an L3DcameraPlace
        L3DlinePlace *events; // of L3D_SHAPE_LINE; sorted by their distance
        struct {
            float length; // on the floor
            Color color; // color.a is not 0 if it is to be drawn in another way
            float degrees; // how far it is turned on the floor
        } light; // of L3D_CLASS_LIGHT; its size is in radius, and its width on the floor in rotation[1]
        struct {
            unsigned char unk_0[8];
            unsigned int flag; // a handle: the lights go out when it is set. 0xffff once they do
        } blackout; // of L3D_CLASS_BLACKOUT
        struct {
            L3DlinePlace *events;
            unsigned int unk_2c; // set to 0xffff when the level is loaded
        } line_object; // of L3D_SHAPE_LINE
        struct {
            unsigned char unk_0[4];
            int load_script; // runs when the level starts; in bytes from the start of the L3Dobject, 0: none
            unsigned int counter; // a handle: counts how many objects it has made
        } spawner_events;
    };

    // Whether it was added while the level runs.
    int RS_isAdded() { return number >> 15; }

    // The game's own table gives the offset, so this one address has to be worked out at run time.
    L3Dcommon *RS_getCommon()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_COMMON];
        if (!offset)
            return 0;
        return (L3Dcommon *)&bytes[offset];
    }

    L3DfloorShadowPart *RS_getFloorShadowPart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_FLOOR_SHADOW];
        if (!offset)
            return 0;
        return (L3DfloorShadowPart *)&bytes[offset];
    }

    L3DionPart *RS_getIonPart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_ION];
        if (!offset)
            return 0;
        return (L3DionPart *)&bytes[offset];
    }

    L3DaiModePart *RS_getAiModePart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_AI_MODE];
        if (!offset)
            return 0;
        return (L3DaiModePart *)&bytes[offset];
    }

    L3DpickupPart *RS_getPickupPart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_PICKUP];
        if (!offset)
            return 0;
        return (L3DpickupPart *)&bytes[offset];
    }

    L3DhealthPart *RS_getHealthPart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_HEALTH];
        if (!offset)
            return 0;
        return (L3DhealthPart *)&bytes[offset];
    }

    L3DconditionPart *RS_getConditionPart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_CONDITION];
        if (!offset)
            return 0;
        return (L3DconditionPart *)&bytes[offset];
    }

    L3DlinePart *RS_getLinePart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_LINE];
        if (!offset)
            return 0;
        return (L3DlinePart *)&bytes[offset];
    }

    L3DspeedPart *RS_getSpeedPart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_SPEED];
        if (!offset)
            return 0;
        return (L3DspeedPart *)&bytes[offset];
    }

    L3DtargetPart *RS_getViewPart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_VIEW];
        if (!offset)
            return 0;
        return (L3DtargetPart *)&bytes[offset];
    }

    L3DwingmanPart *RS_getWingmanPart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_WINGMAN];
        if (!offset)
            return 0;
        return (L3DwingmanPart *)&bytes[offset];
    }

    L3DroamingPart *RS_getRoamingPart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_ROAMING];
        if (!offset)
            return 0;
        return (L3DroamingPart *)&bytes[offset];
    }

    AIbotInfo *RS_getBotInfo()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_BOT];
        if (!offset)
            return 0;
        return (AIbotInfo *)&bytes[offset];
    }

    L3DgunPart *RS_getTargetPart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_TARGET];
        if (!offset)
            return 0;
        return (L3DgunPart *)&bytes[offset];
    }

    L3DmissilePart *RS_getMissileTargetPart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_MISSILE_TARGET];
        if (!offset)
            return 0;
        return (L3DmissilePart *)&bytes[offset];
    }

    L3DhintPart *RS_getHintPart()
    {
        int offset = l3d_part_offsets[object_class].offsets[L3D_PART_HINT];
        if (!offset)
            return 0;
        return (L3DhintPart *)&bytes[offset];
    }

    // Where something is that a part gives as a distance from the start of the object. Known at run time only, so it has to be
    // worked out from the address.
    const void *RS_getAddress(int distance) { return (const void *)(distance + (int)this); }
    const void *RS_getScript(int distance) { return &bytes[distance]; } // the same; in RS_levelLoad the sum has its parts the other way around
};

struct VegetationModels; // in vegetation.h
struct RecordObject;

struct L3D_24 {
    unsigned char unk_0[0xc];
    const char *name;
    unsigned char unk_10[0x1c - 0x10];
    void *unk_1c;
    unsigned char unk_20[0x24 - 0x20];
    void *unk_24;
};

// An object with a model.
struct L3DmodelObject : L3Dobject {
    // The areas that it runs the scripts of, or 0: handles, -1 behind the last one. With their highest bit set it is inside, unless that is
    // kept elsewhere (RS_areasRunTriggers).
    int *areas;
    RecordObject *made; // the objects that were made from it
    L3Dcommon common;
};

// The tables of level data, for handles.
struct Waypoint; // in character.h, like the next one
struct WaypointPath;
struct L3Dprojector;

struct LevelDataTable {
    int has_landscape;
    unsigned int model_object_count;
    L3DmodelObject **model_objects; // the objects with a model. They are in objects as well, like those of all other lists
    unsigned char unk_c[0x14 - 0xc];
    unsigned int unk_14;
    L3Dobject **unk_18; // unk_14 of them
    unsigned int line_count;
    L3Dobject **lines; // with L3D_SHAPE_LINE
    unsigned int unk_24;
    L3Dobject **unk_28;
    unsigned int waypoint_count;
    Waypoint *waypoints;
    unsigned int waypoint_path_count;
    WaypointPath *waypoint_paths;
    unsigned int projector_count;
    L3Dprojector **projectors;
    unsigned int unk_44;
    L3Dobject **unk_48;
    unsigned int box_area_count; // how many box_areas there are
    L3Dobject **box_areas;
    unsigned int round_area_count;
    L3Dobject **round_areas;
    unsigned int unk_5c;
    L3D_24 **unk_60;
    unsigned char unk_64[0x6c - 0x64];
    unsigned int object_count;
    L3Dobject **objects;
    unsigned int unk_74;
    void *unk_78;
    unsigned int class_default_count;
    L3Dobject **class_defaults; // one for each class, for objects without level data of their own.
    void *unk_84;
    unsigned int saved_flag_count;
    const char **saved_flags; // names of values that stay from one level to the next, see level_objects.h
    unsigned int saved_counter_count;
    const char **saved_counters;
    unsigned int saved_number_count;
    const char **saved_numbers;
    unsigned char unk_a0[0xa4 - 0xa0];
    VegetationModels *vegetation_models; // 0 if the level has none
};

// Where the level data is.
struct LevelData {
    LevelDataTable *table;
    unsigned int more_count;
    L3Dobject **more_objects; // for the handles with 0x8000: what was added while the level runs (RS_l3dAddOfClass)
    float min_x; // how large the level is, in multiples of 4; these are only set
    float min_z;
    float max_x;
    float max_z;
    int width; // in steps of 4
    int depth;
};

extern LevelData level_data;

extern "C" void RS_levelDataInit(LevelDataTable *table, void *splines, void *debug); // takes over the files with the level data.

// The level data for a handle: its lowest 15 bits are the number.
inline L3Dobject *RS_l3dFromHandle(unsigned int handle)
{
    int number = handle & 0xffff;

    if (number == 0 || number == 0xffff || (handle >> 16 & 0xff) != 0)
        return 0;
    if (!(handle & 0x8000))
        return level_data.table->objects[(handle & 0x7fff) - 1];
    return level_data.more_objects[handle & 0x7fff];
}

// An object of L3D_CLASS_LIGHT with what is needed for its picture in the lightmaps (lightmaps.h).
struct L3DfloorLight : L3Dobject {
    int kind; // 0: it is not on the floor; 1: round; 2: with corners
    int pass; // when it is drawn, see RS_lightmapDrawLightsAndShadows
    float softness; // 0 to 1: how much of it is not at its full strength
    float taper; // how much one end is wider than the other
    int full_end; // 0: all of it is strong; 1 or 2: it fades from one end to the other
};

// A plant of a level with VegetationSettings::uses_sprites (RS_placedPlantsAddAll).
struct L3Dplant : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    int is_not_placed; // 1: only its model counts, for the plants at random places
    int scale; // which one of Vegetation::random_scales it uses; from VegetationSettings::random_scale_count on once more, with a shadow
    int is_on_ground; // else it stands as high as the level data says
};

// See RS_getAddress.
inline const void *RS_l3dGetAddress(int distance, L3Dobject *l3d_obj) { return l3d_obj->RS_getAddress(distance); }

// The guns of an APC.
struct L3DaPC : L3Dobject {
    unsigned char unk_34[0x210 - 0x34];
    int front_gun; // handles of L3Dobjects, or 0
    int turret;
};

// An OBJaudioObject.
struct L3DaudioObject : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    int event_name; // where the name of its sound event is, from the start of this
    unsigned char unk_54[0x58 - 0x54];
    int areas[10]; // handles of L3Dobjects: where it is heard, or what kind of ground they have

    const char *RS_getEventName() const { return (const char *)&bytes[event_name]; }
};

// An AT-ST.
struct L3DaTST : L3Dobject {
    unsigned char unk_34[0xfb - 0x34];
    unsigned char is_attacking; // see AIMOVEwalker::unk_61
};

// An AT-AT.
struct L3DaTAT : L3Dobject {
    unsigned char unk_34[0x214 - 0x34];
    int unk_214; // sets a flag of the walker (OBJaTATAI::RS_initFromLevel)
};

// One of the lines that may follow a line.
struct L3DlineExit {
    unsigned int flag; // a handle: only if this flag is set
    unsigned int counter; // a handle: only if this counter compares with value as comparison says
    unsigned int comparison; // see EXIT_...
    int value;
    unsigned int line; // the handle of the next line
};

// In comparison: what the counter has to be.
enum {
    EXIT_NOT_LESS = 0,
    EXIT_MORE = 1,
    EXIT_EQUAL = 2,
    EXIT_NOT_EQUAL = 3,
    EXIT_LESS = 4,
    EXIT_NOT_MORE = 5
};

// A spline that objects follow (L3D_SHAPE_LINE).
struct L3Dline : L3Dobject {
    unsigned char unk_34[0x40 - 0x34];
    unsigned int counter; // a handle: this counter is changed when something comes to the end of the line
    int amount; // is added to it
    unsigned int flag; // a handle: this flag is changed then, too
    unsigned int flag_change; // see FLAG_...
    int script; // and this runs; in bytes from the start of the L3Dobject, 0: none
    int is_last; // no other line follows
    L3DlineExit exits[4];
};

// The level data of a line, or 0 if the handle is of something else.
inline L3Dline *RS_l3dLineFromHandle(unsigned int handle)
{
    int number = handle & 0xffff;

    if (number == 0 || number == 0xffff || (handle >> 16 & 0xff) != 0)
        return 0;
    L3Dobject *l3d_obj = level_data.table->objects[(handle & 0x7fff) - 1];
    if (l3d_obj->shape == L3D_SHAPE_LINE)
        return static_cast<L3Dline *>(l3d_obj);
    return 0;
}

// How the brightness or the size of a projector's picture changes (PORTALprojector::RS_flicker).
enum {
    FLICKER_NONE = 0,
    FLICKER_RANDOM = 1,
    FLICKER_WAVE = 2,
    FLICKER_RANDOM_OPPOSITE = 3, // like the two before, but the other way round: dark but for a flash
    FLICKER_WAVE_OPPOSITE = 4
};

struct L3Dflicker {
    int kind; // FLICKER_...
    float strength; // 0 to 1
    float length; // in seconds
    float pause; // about so many seconds until it comes again
};

// The light of a projector.
struct L3DprojectorLight {
    const char *name; // for the texture manager, by what RS_materialTextureInit does with it; or 0
    int unk_4;
    float repeat_x; // how often the picture is there side by side
    float repeat_y;
    int repeats;
    int distance_brightness; // 0 to 255, probably
    int unk_18;
    int is_picture_only; // no light of its own
    int has_distance;
    float distance; // how far it shines
};

// How a projector moves.
struct L3DprojectorMotion {
    int turns;
    int turns_on; // round and round, else to and fro
    float turn_speed; // in degrees per second
    float turn_angle; // how far to and fro
    L3Dflicker brightness;
    L3Dflicker size;
    int scrolls;
    float scroll_x; // per second
    float scroll_y;
};

// Shows a picture on the walls of rooms (PORTALprojector).
struct L3Dprojector : L3Dobject {
    unsigned char unk_34[0x3c - 0x34];
    TextureChecksum texture;
    unsigned short texture_width;
    unsigned short texture_height;
    unsigned char unk_54;
    unsigned char texture_format;
    unsigned short texture_levels;
    unsigned char unk_58[0x6c - 0x58];
    int is_parallel; // the size is in units then, else in degrees
    float height;
    float width;
    float length;
    L3DprojectorLight shine;
    unsigned int from; // handles of what it moves with: where it is and what it looks at; or 0
    unsigned int to;
    L3DprojectorMotion motion;
};

// A place for the camera, and what it does there (RS_cameraZonesSetupCamera).
struct L3DcameraPlace : L3Dobject {
    Vec3 target_offset; // how far from the player it looks, in the axes of the level
    unsigned char unk_40[0x50 - 0x40];
    int is_fixed; // it stays there; else it goes with the player
    unsigned int camera_line; // the handle of an L3Dline that it follows, or 0
    float distance; // how far it stays away, or 0: as far as the place is from the player when he comes in
    unsigned char unk_5c[0x60 - 0x5c];
    int is_height_fixed; // see CAMERAfollow
    int height_mode;
    unsigned char unk_68[0x6c - 0x68];
    int keeps_direction; // it starts where the camera before it would see the player from the same side
    int has_no_blend;
    float blend_time; // -1: that of the camera stays
    float fov; // 0: the same
    int turns_to_target; // whether the camera turns to what it looks at
    int has_angle_limits; // for the next two: how far it can look up or down
    float low_angle;
    float high_angle;
    int has_near_distance;
    float near_distance;
    // The rest is for a camera on a line. The handles are of the objects at its start, its middle and its end, or 0.
    int line_mode; // see FOLLOW_LINE_AT_DISTANCE
    unsigned int line_start_object;
    unsigned int line_middle_object;
    unsigned int line_end_object;
    int line_start_choice; // see LINE_START_AT_PLACE
    int has_max_distance_factor;
    float max_distance_factor; // for PLAYERcamera::RS_setMaxDistanceFactor
    int is_letterboxed; // whether its camera is letterboxed and has the priority 10
    int varies_line_distance;

    // Its place and how the camera is turned there.
    void RS_getTransform(Transform *result) const
    {
        RS_transformReset(result);
        result->position = position;
        result->rotation[2] = forward;
        result->rotation[1] = up;
        RS_transformStraighten(result);
    }
};

// A part of the level with a camera behaviour of its own (L3D_CLASS_CAMERA_ZONE).
struct L3DcameraZone : L3Dobject {
    unsigned char unk_34[0x44 - 0x34];
    unsigned int place; // the handle of an L3DcameraPlace
    int other_place; // the same, or 0
    int place_choice; // which of the two is taken, see ZONE_PLACE_DEFAULT
    unsigned int target; // a handle
    float border_percent; // how far around it the player can go before he leaves the zone: on each side twice this percentage of its size
    int script; // runs when the player comes in; in bytes from the start of the L3Dobject, 0: none
    int carrier; // the handle of the object that it moves with, see RS_areaGetCarrier
};

// What happens to the camera between two zones (L3D_CLASS_CAMERA_ZONE_TRANSITION).
struct L3DcameraZoneTransition : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    int from; // the numbers of the two zones
    int to;
    float time; // see CAMERAzoneTransition
    float time_back;
    unsigned int camera_line; // the handle of an L3Dline for the camera, or 0
    int starts_at_line_end; // these two give the way along camera_line: 0: from its beginning, else from its end. This one: from the first to the second zone
    int starts_at_line_end_back; // for the way back
    unsigned int direction; // these two are handles: the way that they look is the direction
    unsigned int direction_back;
};

enum { SPAWNER_ENTRY_COUNT = 5 };

// Brings objects into the level.
struct L3Dspawner : L3Dobject {
    int carrier_id; // the object that it is on, for example a big ship; an id for RS_scriptResolveId in the low half, 0: none
    int carrier_place; // the place on that object, for RS_getTransform of its AIMOVE
    unsigned int entries[SPAWNER_ENTRY_COUNT]; // handles: the level data that it makes objects of
    int is_hiding; // what it makes is not visible at first (RS_aiHide)
};

// A box in the axes of the level data, where y and z point the other way than in the game.
struct L3Dbox {
    float minimum_x;
    float maximum_x;
    float minimum_y;
    float maximum_y;
    float minimum_z;
    float maximum_z;
};

// Where one of the players starts (L3D_CLASS_PLAYER_START), also what stands for him in scripts. RS_playerFindStart finds it by his number;
// for the first player it can also be the one with the name "player_StartPosition" (RS_findPlayerStartPosition).
struct L3DplayerStart : L3Dobject {
    unsigned char unk_34[0x5c - 0x34];
    int player; // his number
    int destroyed_script; // runs when the player who started here has been destroyed; in bytes from the start of the L3Dobject, 0: none
    unsigned char unk_64[0x70 - 0x64];
    int part_script; // these five are for the whole level, too. This one and the next run when a part of a level was loaded
    int level_script;
    int frame_scripts[3]; // and these in every frame
    unsigned char unk_84[0x88 - 0x84];
    int restart_script; // runs when he starts again after that; only the one of the first player counts
    int end_script; // runs when the part of the level is over
    unsigned char unk_90[0x94 - 0x90];
    L3Dbox area; // where the players may fly, see PLAYERmanager::RS_setAreas
    L3Dbox outer_area; // all 0: there is none
};

// Where a player starts again after he was shot down (L3D_CLASS_RESTART).
struct L3Drestart : L3Dobject {
    unsigned char unk_34[0x54 - 0x34];
    int carrier; // the handle of what the place moves with, or 0
};

// A place where things for the players appear in turn (L3D_CLASS_MP_POWER_UP).
struct L3DmpPowerUp : L3Dobject {
    unsigned char unk_34[0x80 - 0x34];
    float delay; // seconds until the first one appears, and each time after a player has taken one; 0: then there is no other one
    int is_shuffled; // they come in a random order
    int kinds[5]; // POWER_UP_...

    void RS_removeKind(int kind) NAMED(L3DmpPowerUp__RS_removeKind);
};

// Something that the grappling hook can be shot at (L3D_CLASS_GRAPPLING_HOOK_TARGET).
struct L3DgrapplingHookTarget : L3Dobject {
    unsigned char unk_34[0x84 - 0x34];
    unsigned int area; // the handle of the area where the player has to be
    int script; // runs when he does it; in bytes from the start of the L3Dobject, 0: none
};

// A charge that a player on foot places (L3D_CLASS_DETONATOR_CHARGE).
struct L3DdetonatorCharge : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name; // its model once it is placed
    float reach; // how near the player has to be
    int script; // the same as that of L3DgrapplingHookTarget
};

// Runs a script in every frame (L3D_CLASS_FRAME_SCRIPT).
struct L3DframeScript : L3Dobject {
    unsigned char unk_34[0x54 - 0x34];
    int script; // in bytes from the start of the L3Dobject, 0: none
};

// A place where players change to another craft (OBJcraftSelectAI).
struct L3DcraftSelect : L3Dobject {
    unsigned char unk_34[0x80 - 0x34];
    int craft; // the craft that is there: a handle; switched on and off together with it (RS_scriptChangeCraftSelect)
    int places[5]; // handles of L3DcraftPlaces
    int carrier; // it and the places move with this object: a handle
    int script; // runs when a player changes; in bytes from the start of the L3Dobject, 0: none
    int wingman_l3d_handle; // what the player's wingmen are after that
    int is_for_two; // 1: both players change to one craft
    float show_distance; // for the rest see OBJcraftSelectAI
    float take_distance;
    int unk_b0;
    float far_distance;
    float near_distance;
    float far_growth;
    float far_height;
};

// The craft that fit an L3DcraftPlace.
enum CraftPlaceKind {
    CRAFT_PLACE_X_WING = 1,
    CRAFT_PLACE_B_WING = 2,
    CRAFT_PLACE_A_WING = 3,
    CRAFT_PLACE_CLOUD_CAR = 4,
    CRAFT_PLACE_SNOW_SPEEDER = 5,
    CRAFT_PLACE_Y_WING = 6,
    CRAFT_PLACE_FALCON = 7,
    CRAFT_PLACE_8 = 8,
    CRAFT_PLACE_TIE_FIGHTER = 9,
    CRAFT_PLACE_TIE_VADER = 10,
    CRAFT_PLACE_SKY_HOPPER = 11,
    CRAFT_PLACE_SHUTTLE = 12,
    CRAFT_PLACE_SLAVE = 13,
    CRAFT_PLACE_NSF = 14,
    CRAFT_PLACE_RUDI = 15
};

// A character of the craft selection.
struct L3DselectCharacter : L3Dobject {
    unsigned char unk_34[0x80 - 0x34];
    unsigned int character; // which one, see RS_l3dSelectCharacterGetType
};

// Where the old craft of a player goes.
struct L3DcraftPlace : L3Dobject {
    unsigned char unk_34[0x48 - 0x34];
    int is_taken; // probably: nothing fits then
    unsigned char unk_4c[0x80 - 0x4c];
    CraftPlaceKind kinds[6]; // what fits; 0: none
};

// The level data of an OBJimperialEscortCarrierAI.
struct L3DescortCarrier : L3Dobject {
    unsigned char unk_34[0x1e4 - 0x34];
    unsigned int gun; // the handle of the level data for its guns
};

// A door.
struct L3Ddoor : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    int is_open; // its object is made open
    int is_locked;
    float open_time; // after so many seconds it closes by itself; 0: it stays open
    float opening_speed; // how much faster than usual it opens
    int open_script; // runs when it is opened; in bytes from the start of the L3Dobject, 0: none
    float closing_speed;
    int close_script;
    int has_no_switch; // players can't open or close it
};

// Like RS_l3dFromHandle, but 0 for an area, which can't be made into an object.
inline L3Dobject *RS_l3dObjectFromHandle(unsigned int handle)
{
    int number = handle & 0xffff;

    if (number == 0 || number == 0xffff || (handle >> 16 & 0xff) != 0)
        return 0;
    L3Dobject *l3d_obj;
    if (handle & 0x8000) {
        l3d_obj = level_data.more_objects[handle & 0x7fff];
        if (!l3d_obj)
            return 0;
    } else
        l3d_obj = level_data.table->objects[(handle & 0x7fff) - 1];
    if (!l3d_obj->shape)
        return l3d_obj;
    return 0;
}

// The number of the player whose wingman an object is, 0 if the level data does not say it.
inline int RS_getLeadingPlayer(L3Dobject *l3d_obj)
{
    L3DwingmanPart *part = l3d_obj->RS_getWingmanPart();

    if (part) {
        L3DplayerStart *start = (L3DplayerStart *)RS_l3dObjectFromHandle(part->leader);
        return start ? start->player : 0;
    }
    return 0;
}

// What happens at a place on a line, for an object that follows it (RS_pathRunEvent).
struct L3DlineEvent : L3Dobject {
    unsigned char unk_34[0x54 - 0x34];
    unsigned int flag; // a handle: only if this flag is set
    unsigned int counter; // a handle: only if this counter is at least minimum
    int minimum;
};

struct L3DlineTrigger : L3DlineEvent { // L3D_CLASS_LINE_TRIGGER
    L3DareaAction action;
};

struct L3DlineSpeed : L3DlineEvent { // L3D_CLASS_LINE_SPEED
    float speed; // the object gets this speed
    int is_factor; // not 0: its speed is multiplied by it
    float time; // over so many seconds
    unsigned int place; // or until it is at this event of the same line; a handle, 0: time counts
    int script; // in bytes from the start of the L3Dobject, 0: none
};

// A walker stops here and waits until one of these is true.
struct L3DlineWait : L3DlineEvent { // L3D_CLASS_LINE_38
    int script; // runs when it stops; in bytes from the start of the L3Dobject, 0: none
    float time; // so many seconds are over; 0: time does not matter
    int ends_with_hit; // something has hit the walker
    unsigned int end_flag; // a handle: this flag is set
    unsigned int end_counter; // a handle: this counter is at least end_minimum
    int end_minimum;
    unsigned int other_counter; // the handles of two counters: value compares with other in this way (COMPARE_...)
    unsigned int comparison;
    unsigned int value_counter;
};

// The object turns away from the way that it flies, to its rotation.
struct L3DlineTurn : L3DlineEvent { // L3D_CLASS_LINE_TURN
    int is_turning_back; // it looks where it flies again
    int is_off; // it does nothing
    int looks_ahead; // it turns to the rotation of the next one on the line
    float time; // these two are like those of L3DlineSpeed
    unsigned int place;
    unsigned int easing; // see LINE_TURN_...
};

enum {
    LINE_TURN_EVENLY = 0,
    LINE_TURN_EASE_BOTH = 1, // slowly at the start and at the end
    LINE_TURN_EASE_IN = 2, // slowly at the start
    LINE_TURN_EASE_OUT = 3 // slowly at the end
};

// Two kinds of objects that hover from waypoint to waypoint.
struct L3DinterrogatorDroid : L3Dobject {
    unsigned char unk_34[0x20e - 0x34];
    u16 waypoint; // one of the net that it keeps to
    unsigned char unk_210[0x213 - 0x210];
    unsigned char is_using_routes; // it goes from waypoint to waypoint along their links, not straight ahead
};

struct L3DimperialDrone : L3Dobject {
    unsigned char unk_34[0x236 - 0x34];
    u16 waypoint; // the same
    unsigned char unk_238[0x23b - 0x238];
    unsigned char is_using_routes; // the same
    float player_distance; // how far from the player it stays at least; 0 or less: it does not matter
};

struct L3Dasteroid : L3Dobject {
    unsigned char unk_34[0xc0 - 0x34];
    float turn_speeds[2]; // in degrees per second
    float speed;
};

struct L3DspaceDebris : L3Dobject {
    unsigned char unk_34[0xcc - 0x34];
    float turn_speeds[2]; // the same
    float speed;
};

// An object that breaks into pieces (OBJDecomposeBase).
struct L3Ddecompose : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
};

struct L3Dds2Fire : L3Dobject {
    unsigned char unk_34[0xcc - 0x34];
    float far_distance; // see OBJds2Fire
    float near_distance;
};

struct L3DdeathStarExhaust : L3Dobject {
    unsigned char unk_34[0x8c - 0x34];
    unsigned int hit_flag; // a handle: it is set when a proton torpedo has gone in
};

struct L3DacademyRadar : L3Dobject {
    unsigned char unk_34[0x8c - 0x34];
    int alarm_distance; // a player who comes nearer than this starts the alarm; 0: nobody does
    int alarm_script; // runs then; in bytes from the start of the L3Dobject, 0: none
};

struct L3DacademySearchLight : L3Dobject {
    unsigned char unk_34[0x8c - 0x34];
    unsigned int flag; // a handle: it is off until this flag is set
};

struct L3DacademyShuttlePlatform : L3Dobject {
    unsigned char unk_34[0x8c - 0x34];
    unsigned int flag; // a handle: it rises when this flag is set
};

struct L3DendorGenerator : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    int number; // two generators with the same number work together
    float start_time; // see OBJstaticEndorGenerator
    float cycle_time;
    float on_time;
};

// A building or a rail of the Maw.
struct L3DmawBase : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    unsigned char unk_50[0x8c - 0x50];
    unsigned int others[5]; // handles: what is destroyed together with it
};

// A gun tower of the Maw.
struct L3DmawGunTower : L3Dobject {
    unsigned char unk_34[0xb4 - 0x34];
    unsigned int target; // a handle: it aims at this place instead of a target
};

struct L3DbespinBridge : L3Dobject {
    unsigned char unk_34[0x8c - 0x34];
    unsigned int other; // a handle: what is destroyed together with the bridge
    int plane; // the bloke plane that it is (RS_blokePlaneSet), -1: none
};

struct L3DbespinBalloon : L3Dobject {
    unsigned char unk_34[0x8c - 0x34];
    unsigned int engine; // handles: what its engine and its turrets are made from
    unsigned int turret;
};

struct L3DbespinGasPlatform : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    unsigned int first_container; // handles: what its containers are made from
    unsigned int second_container;
    int has_few_containers; // most of the second ones are left out
};

// The trash compactor of the Death Star.
struct L3DtrashCompactor : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
};

// The platform of an elevator (OBJelevatorPlatformAI).
struct L3DelevatorPlatform : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    unsigned int end; // where it goes to: a handle
    int travel_time; // in seconds
};

// A stack of logs on Endor.
struct L3DendorRollingLog : L3Dobject {
    unsigned char unk_34[0x80 - 0x34];
    int height; // how many logs lie on top of each other
    int stack_count; // and how many such stacks behind each other
    float start_distance; // a player who hits it from nearer than this makes it roll
};

// Two logs that swing against each other: each has its own.
struct L3DendorSmashingLog : L3Dobject {
    unsigned char unk_34[0x80 - 0x34];
    unsigned int partner; // the other one: a handle
    int is_right; // which side it hangs on at first
    float start_distance; // as for the stack
    float angle; // of its ropes at first, in degrees
};

struct L3DendorCatapult : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    int ammo_model; // where the name of its stones' model is, in bytes from the start of the L3Dobject
    unsigned char unk_54[0xb8 - 0x54];
    float spread; // how far from the target the stones go
    float unk_bc;
};

// Of a speeder bike that chases a player.
struct L3DspeederBike : L3Dobject {
    unsigned char unk_34[0x20c - 0x34];
    float ahead_time; // while it flies ahead of him: after so many seconds it may start to ram him
    float ahead_extra_time; // up to so many more
    int ahead_ram_chance; // that it does it then; in percent
    float behind_time; // the same while it flies behind him
    float behind_extra_time;
    int behind_ram_chance;
};

// The gunship.
struct L3DrepublicGunship : L3Dobject {
    unsigned char unk_34[0x234 - 0x34];
    unsigned int wing_guns; // these four are handles in the level data: what its guns are made from
    unsigned int door_guns;
    unsigned int left_turret;
    unsigned int right_turret;
};

// One of its guns (OBJrepublicGunshipWingGunAI, OBJrepublicGunshipDoorGunAI).
struct L3DrepublicGunshipGun : L3Dobject {
    unsigned char unk_34[0xb4 - 0x34];
    int is_right;
};

// How a probe droid blows itself up next to its target.
struct L3DselfDestructPart {
    float range; // how near it has to be; 0: it never does it
    int damage; // for the target
    int is_on; // for a droid with a bot: also when it does not go straight to its target
};

// A probe droid that flies on a path or by itself (OBJprobeDroidAI).
struct L3DprobeDroid : L3Dobject {
    unsigned char unk_34[0x210 - 0x34];
    L3DselfDestructPart self_destruct;
};

// A probe droid with a bot (OBJprobeDroidAIBot).
struct L3DprobeDroidBot : L3Dobject {
    unsigned char unk_34[0xd0 - 0x34];
    L3DselfDestructPart self_destruct;
};

// Probably of the training ball (OBJseekerBall), which hovers near one place and turns to the player.
struct L3DseekerBall : L3Dobject {
    unsigned char unk_34[0x20c - 0x34];
    float side_distance; // how far from its place it goes at most, along x and z
    float height_distance; // the same up and down
    float player_distance; // it only moves while a player is nearer than this
    float wait_time; // seconds between two moves, at least
    float extra_wait_time; // up to so many more
};

// A gun on a tripod that a player can take over.
struct L3DtripodGun : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    unsigned char unk_50[0x80 - 0x50];
    int player_script; // runs when a player takes the gun over or leaves it; in bytes from the start of the L3Dobject, 0: none
};

// How a gun of the first Death Star looks (OBJdeathStarGunAI::RS_initFromLevel).
enum {
    DEATH_STAR_GUN_MID = 1,
    DEATH_STAR_GUN_LOW = 2
};

// How a turret of the second Death Star looks (OBJdeathStar2TurretAI::RS_initFromLevel).
enum {
    DEATH_STAR_2_TURRET_01 = 0,
    DEATH_STAR_2_TURRET_02 = 1,
    DEATH_STAR_2_TURRET_03 = 2
};

// A gun of the first Death Star (OBJdeathStarGunAI), or a turret of the second one (OBJdeathStar2TurretAI).
struct L3DdeathStarGun : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name; // used if look says nothing
    unsigned char unk_50[0xb4 - 0x50];
    int look;
};

// The kinds of ships in the hangar.
enum HangarShip {
    HANGAR_X_WING, HANGAR_Y_WING, HANGAR_A_WING, HANGAR_B_WING, HANGAR_SNOW_SPEEDER, HANGAR_MILLENIUM_FALCON, HANGAR_TIE_FIGHTER,
    HANGAR_TIE_VADER, HANGAR_TIE_BOMBER, HANGAR_TIE_HUNTER, HANGAR_CLOUD_CAR, HANGAR_NSF, HANGAR_SLAVE_1, HANGAR_RUDIS_CAR,
    HANGAR_UNK_14, HANGAR_IMPERIAL_SHUTTLE, HANGAR_JSF, // the ones without a name get an empty place
    HANGAR_UNK_17, HANGAR_UNK_18, HANGAR_UNK_19 // these three stand for the arcade games (RS_hangarShipGetPlayerType and RS_hangarUpdateChoice)
};

// A craft that stands in a hangar (L3D_CLASS_HANGAR_CRAFT).
struct L3DhangarCraft : L3Dobject {
    unsigned int *areas; // handles, 0 at the end: a player in one of them stands before it
    unsigned char unk_38[0x3c - 0x38];
    L3Dcommon common;
    unsigned int ship; // see HangarShip; RS_hangarShipGetPlayerType gives the PLAYER::PLAYER_TYPE for it
    unsigned int other_handle; // of another craft, which stands at the same place instead when the players have it; or 0
    int scene; // the number of its cutscene, an index into cutscene_scenes
    int is_always_there; // even if the players don't have it
    int is_not_flyable; // it only stands there; RS_hangarPlacePlayers sets it for one craft
    int is_still; // it does not sway
};

// The place in front of a craft in a hangar, where a player stands to take it.
struct L3DhangarPlace : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    unsigned int craft_handle; // of an L3DhangarCraft
    unsigned int order; // if a craft has several places, the one with the highest number counts
};

// L3D_CLASS_WINGMAN: it gets the craft of a player.
struct L3Dwingman : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    int model_name; // in bytes from the start of the L3Dobject; only used for two of the crafts (RS_aiSetModel)
    unsigned char unk_54[0xf8 - 0x54];
    L3DwingmanPart wingman; // its leader is that player

    const char *RS_getModelName() { return (const char *)RS_getAddress(model_name); }
};

// An object that only needs a model and stays where it is (L3D_CLASS_GENERIC_STATIC), see generic_object.h.
struct L3DgenericStatic : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    unsigned char unk_50[0x78 - 0x50];
    int kind; // see GENERIC_STATIC_...; for its sounds 0: metal, 7: wood, 3 and others: earth; 8: wood too, but only for steps
    int is_always_destructible; // copied to the object
    int hit_script; // runs whenever something hits it; in bytes from the start of the L3Dobject, 0: none
    int is_walkable; // it gets the type GRP_WALKABLE
    int has_shadow;
    int shades_itself;
    int sinks; // DRAW_SINKS
    unsigned char unk_94[0x98 - 0x94];
    int stage_health[3]; // with so much health or less it gets the first, second and third damaged model
    int has_priority; // 1: it is created with priority, like one of kind 2
    float turn_speed; // in degrees per frame unit of frame_seconds; 0: it does not turn
    int target_id; // an id for RS_scriptResolveId in the low half: the object that it turns to; 0: none
    int has_impostor; // 0: its model gets INSTANCE_NO_EXTRA
};

// The same for one that can move (L3D_CLASS_GENERIC_MOVING).
struct L3DgenericMoving : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    unsigned char unk_50[0xb8 - 0x50];
    int kind; // see GENERIC_MOVING_...; for its sounds 4: mud, 5: gritty, 6: wood
    int is_always_destructible; // copied to the object
    int is_walkable; // as in L3DgenericStatic
    int has_shadow;
    int shades_itself;
    int update_script; // runs in every frame; in bytes from the start of the L3Dobject, 0: none
    float explosion_radius; // these five: see RS_damageArea
    float explosion_height;
    int explosion_damage;
    int explosion_hits_players;
    int explosion_is_less_far_away;
    int stage_health[3]; // as in L3DgenericStatic
};

// L3D_CLASS_CHARACTER_PICKUP
struct L3DcharacterPickup : L3Dobject {
    unsigned char unk_34[0x80 - 0x34];
    unsigned int kind;
};

// An object with the part that most have, where it always is.
struct L3DcommonObject : L3Dobject {
    unsigned char unk_34[0x3c - 0x34];
    L3Dcommon common;
};

// An officer or a security trooper, or what makes more of him while the level runs.
struct L3DofficerCharacter : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    int model_name; // of the character itself; in bytes from the start of this
    int made_model_name; // of what is of another class and makes him

    const char *RS_getModelName(int own_class)
    {
        if (object_class == own_class)
            return (const char *)RS_getAddress(model_name);
        return (const char *)RS_getAddress(made_model_name);
    }
};

// Ships that fly together (L3D_CLASS_FLOCK).
struct L3Dflock : L3Dobject {
    unsigned char unk_34[0xc0 - 0x34];
    unsigned int member; // a handle: each member is made from this object
    unsigned char unk_c4[0xc6 - 0xc4];
    u16 member_count;
    unsigned char unk_c8[0xcb - 0xc8];
    unsigned char formation;
    int row_size;
    int spacing;
    float player_distance; // these are copied to AIMOVEflock; at least 45, if it is not 0
    int is_loss_ignored; // its members do not evade when their leader is destroyed
    int unk_dc;
    int unk_e0;
    int has_width; // it keeps so much distance to obstacles as it is wide
    int created_script; // runs when it is made; in bytes from the start of the L3Dobject, 0: none
    unsigned char unk_ec[0xf0 - 0xec];
    unsigned int wait_flag; // a handle: it waits until this flag is set
};

// When something in the hangar is there: what must be so for both of its places.
enum {
    HANGAR_SHOW_ALWAYS,
    HANGAR_SHOW_THERE, // the ship is there
    HANGAR_SHOW_FLYABLE, // the ship can be flown
    HANGAR_SHOW_NOT_FLYABLE, // the ship is there, and the player may not take it
    HANGAR_SHOW_NOT_THERE,
    HANGAR_SHOW_NEVER_FLYABLE // the ship can't be flown, whether it is there or not
};

// Something that stands in the hangar.
struct L3DhangarDecoration : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    unsigned int places[2]; // two handles of L3DhangarCrafts: whether it is there can depend on them (RS_hangarDecorationIsThere)
    unsigned int condition; // how it depends on them: HANGAR_SHOW_...
    int unk_5c; // not 0: it does not get the shadows of others, probably
};

// Decoration on Yavin (OBJyavinDecorationAI).
struct L3DyavinDecoration : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    int gets_no_shadows; // not 0: it does not get the shadows of others, probably (OBJyavinDecorationAI::RS_init)
};

// The submarine of the Empire.
struct L3Dsubmarine : L3Dobject {
    unsigned char unk_34[0x20c - 0x34];
    float submerged_time; // how many seconds it stays under water, at least
    float extra_submerged_time; // up to so many more
    float surfaced_time; // the same for how long it stays up
    float extra_surfaced_time;
};

// Two soldiers who carry a tripod gun (OBJtripodImperialCarryAI).
struct L3DtripodCarry : L3Dobject {
    unsigned char unk_34[0x90 - 0x34];
    L3DlinePart line_part;
    L3DspeedPart speed_part;
    unsigned int tripod; // the handle of the gun
};

struct L3DhothTripodCarry : L3Dobject {
    unsigned char unk_34[0x8c - 0x34];
    L3DlinePart line_part;
    L3DspeedPart speed_part;
    unsigned int tripod;
};

// A storm trooper on a pad (OBJstormTrooperPadCharacterAI).
struct L3DstormTrooperPad : L3Dobject {
    unsigned char unk_34[0xa4 - 0x34];
    int armament; // TROOPER_PAD_..., TROOPER_PAD_ANY: one of the other two
};

// A star destroyer. All of these are handles of what its parts are made from.
struct L3DstarDestroyer : L3Dobject {
    unsigned char unk_34[0xf4 - 0x34];
    unsigned int parts[4]; // OBJstarDestroyer::part_handles
    unsigned int small_guns; // OBJstarDestroyer::small_gun_handles
};

struct L3DcrashedStarDestroyer : L3Dobject {
    unsigned char unk_34[0xb4 - 0x34];
    unsigned int parts; // OBJcrashedStarDestroyer::small_gun_handles
    int plane; // the bloke plane that it is (RS_blokePlaneSet), -1: none
};

// A generator of a force field (OBJShieldGen).
struct L3DshieldGenerator : L3Dobject {
    unsigned char unk_34[0x48 - 0x34];
    int used_corners; // a bit for each two neighboring links that a force field is between already (RS_shieldGenFollowRing)
    unsigned char unk_4c[0x8c - 0x4c];
    unsigned int links[4]; // handles of the generators that it has beams to, or 0; found by RS_shieldGensCreateCores
    int kind; // like that of OBJShieldGen
    int state; // that it has at first: SHIELD_GEN_...
};

// A part of the superlaser (OBJmonsterLaser).
struct L3DmonsterLaser : L3Dobject {
    unsigned char unk_34[0x6c - 0x34];
    int is_big;
    int waits_for_event; // for a script to fire it
};

// Fog in the shape of a model (OBJvolFog). Its scale is in size.
struct L3DvolFog : L3Dobject {
    unsigned char unk_34[0x4c - 0x34];
    const char *model_name;
    unsigned char unk_50[0x90 - 0x50];
    int kind; // these are as in OBJvolFog
    int red;
    int green;
    int blue;
    int inside_strength;
};

// The space station of Bakura (L3D_CLASS_BAKURA_SPACE_STATION).
struct L3DbakuraSpaceStation : L3Dobject {
    unsigned char unk_34[0xb4 - 0x34];
    unsigned int objects; // the handle of the first of the objects that belong to it
};

struct L3DenergyBar : L3Dobject {
    unsigned char unk_34[0x70 - 0x34];
    int has_four_parts; // or one
};

// A shield station over Fondor.
struct L3DfondorShieldStation : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    unsigned int objects; // the handle of the first of the objects that stand on it
};

// A TIE Hunter.
struct L3DtieHunter : L3Dobject {
    unsigned char unk_34[0x20c - 0x34];
    int fire_mode; // see OBJtieHunterLaser; 2: one of 0 and 2
};

// The transport of the rebels, which can land on its way and take off again.
struct L3DrebelTransport : L3Dobject {
    unsigned char unk_34[0x1e4 - 0x34];
    unsigned int landing_event; // the place on its line where it lands; a handle
    unsigned int leave_flag; // it takes off when this flag is set; a handle, or 0 for the time below
    float landed_time; // how many seconds it stays on the ground
    float braking_time; // so many seconds before the place it gets slower; below 0: it is on the ground at first
    float acceleration_time; // how many seconds it takes to reach its old speed again
};

// What the two landers of the Empire share (AIMOVElander).
struct L3DlanderBase : L3Dobject {
    unsigned char unk_34[0xd0 - 0x34];
    unsigned int drop_event; // the place on its line where it drops what it brings; a handle
    unsigned int leave_flag; // it leaves when this flag is set; a handle, or 0: at once
    float braking_time; // so many seconds before the place it gets slower, in whole seconds; below 0: it stands there at first
    float drop_pitch; // how far its nose goes up or down while it gets slower, in degrees
    float drop_pitch_time; // how many seconds that takes
    float leave_pitch; // the same for when it leaves
    float leave_pitch_time;
    float level_time; // and how many seconds it takes to come out of that again
};

// The lander that brings objects.
struct L3DimperialLander : L3DlanderBase {
    unsigned int cargo[3]; // what it brings: handles
};

// The large landing ship of the Empire, with doors.
struct L3DlandingShip : L3Dobject {
    unsigned char unk_34[0xd0 - 0x34];
    unsigned int landing_event; // the first five as in L3DrebelTransport
    unsigned int leave_flag;
    float landed_time;
    float braking_time;
    float acceleration_time;
    float cargo_time; // see OBJimperialLandingShipAI
    unsigned int cargo[4]; // what it brings: handles
};

// The one that brings an AT-ST in a box.
struct L3DatstLander : L3DlanderBase {
    float door_delay; // seconds from the landing of the box until its doors open
    int destroyed_script; // of the box; these two are in bytes from the start of the L3Dobject, 0: none
    int drop_script; // runs when the lander drops the box
    int box_health;
    int explosion_radius; // of the box, in the measure of RS_damageArea, like the height
    int explosion_height;
    int explosion_damage;
    int explosion_is_less_far_away; // it does less damage to what is not near its middle
    int explosion_hits_players;
    unsigned int cargo[4]; // what it brings: handles
    unsigned char unk_124[0x23c - 0x124];
    L3DgunPart gun;
    L3DmissilePart missiles;

    // One of the two scripts above, or 0.
    const void *RS_getBoxScript(int script)
    {
        if (script)
            script += (int)this;
        return (const void *)script;
    }
};

// L3D_CLASS_WATERFALL. OBJwaterfall::RS_initFromLevel copies most of it into the OBJwaterfall.
struct L3Dwaterfall : L3DmodelObject {
    unsigned char unk_50[0x6c - 0x50];
    int has_foam; // it has a second layer of water
    float first_speed;
    float first_scale;
    int texture_strength; // the strengths and the colors: 0 to 255
    float foam_second_speed;
    float foam_second_scale;
    float foam_third_speed;
    float foam_third_scale;
    float foam_third_offset;
    int foam_strength;
    float plain_second_speed;
    float plain_second_scale;
    float plain_third_speed;
    float plain_third_scale;
    float plain_third_offset;
    int plain_strength;
    int red;
    int blue;
    int green;
};

// A tree.
struct L3Dtree : L3Dobject {
    unsigned char unk_34[0x50 - 0x34];
    int is_placed;
};

// What PLAYER::RS_getOtherL3dObject can return besides an L3DplayerStart (L3D_CLASS_PLAYER_10; only RS_commandCrossRunOrderScript looks for it).
struct L3Dplayer10 : L3Dobject {
    unsigned char unk_34[0x90 - 0x34];
    int order_script; // runs when the player has given an order with the command cross (RS_commandCrossRunOrderScript); 0: none
};

// A goal that the radars show; the player has reached it when he is in this area.
struct L3DradarArea : L3Dobject {
    unsigned char unk_34[0x3c - 0x34];
    int next_l3d_handle; // the goal after it
};

// The same with only a place, probably.
struct L3DradarPlace {
    unsigned char unk_0[0x10];
    Vec3 position;
    unsigned char unk_1c[0x28 - 0x1c];
    int next_l3d_handle;
};

// What happens before and after the movies that scripts show (L3D_CLASS_MOVIE_SCRIPTS): RS_scriptPlayMovieWithScripts.
enum { MOVIE_COUNT = 20 };

struct L3DmovieScripts : L3Dobject {
    struct Movie {
        int name; // like the next two: in bytes; an empty text if there is no such movie
        int start_script; // these two: in bytes from the start of the L3DmovieScripts, 0: none
        int end_script;
    };

    unsigned char unk_34[0x50 - 0x34];
    Movie movies[MOVIE_COUNT];

    void *RS_getScript(int distance) { return distance ? (void *)RS_getAddress(distance) : 0; }
};

// What the arrow of a radar points at (L3D_CLASS_RADAR_GOAL): the nearest one of those that the flags and counters of the level allow now.
// See RS_radarGoalIsShown and RS_radarUpdateNearestGoal.
struct L3DradarGoal {
    unsigned char unk_0[0x10];
    Vec3 position; // follows the object, if there is one
    unsigned char unk_1c[0x24 - 0x1c];
    int is_off;
    unsigned char unk_28[0x2c - 0x28];
    int object_l3d_handle; // the level data of the object that is the goal; none: only the place
    int is_for_player[4];
    // Shown while this flag is set and the comparison is true, each only if there is one.
    int shown_flag;
    int shown_counter;
    unsigned int shown_comparison; // COMPARE_..., see script.h
    int shown_value;
    // The same for when it is not shown any more.
    int done_flag;
    int done_counter;
    unsigned int done_comparison;
    int done_value;
};

// What the explosions of a place do to a player who flies through them.
struct L3DharveyHit {
    int is_dangerous;
    int damage; // in the middle of an explosion
    float radius; // as a part of the size that the explosion has at the moment
};

// Random numbers for the explosions of a place.
struct L3DflakNumbers {
    float rate_low; // how many there are in a second
    float rate_high;
    float radius_low;
    float radius_high;
    float unk_10; // these two are copied, but not used
    float unk_14;
    float speed_low; // of the animation; 19.5 is the usual speed
    float speed_high;
    int rotation_low; // in degrees per second, to either side
    int rotation_high;
    L3DharveyHit hit;
};

// The same for smoke.
struct L3DsmokeNumbers {
    unsigned int place_kind; // see SMOKE_PLACE_...
    float height_low; // of the place; not used with SMOKE_PLACE_ANY
    float height_high;
    float rate_low; // how many puffs there are in a second
    float rate_high;
    float size_low;
    float size_high;
    float growth_low;
    float growth_high;
    float life_time_low; // in seconds
    float life_time_high;
    int rotation_low; // in degrees per second, to either side
    int rotation_high;
    float speed_low;
    float speed_high;
    float angle_low; // how far from straight up it flies, in degrees
    float angle_high;
    L3DharveyHit hit;
};

// Where a puff of smoke appears.
enum {
    SMOKE_PLACE_GROUND = 0, // as high above the ground as the numbers say
    SMOKE_PLACE_HEIGHT = 1, // at a height in the level
    SMOKE_PLACE_ANY = 2 // anywhere in the ball or the box
};

// Explosions in the air, again and again, in a ball (L3D_CLASS_FLAK_202) or in a box (L3D_CLASS_FLAK_203).
struct L3DflakBall {
    unsigned char unk_0[0x10];
    Vec3 position;
    float radius;
    int unk_20;
    L3DharveyCondition condition;
    L3DflakNumbers numbers;
};

struct L3DflakBox {
    unsigned char unk_0[0x10];
    Vec3 position; // a corner
    float rotation[3]; // around x, y and z, in degrees
    Vec3 size;
    int unk_34;
    L3DharveyCondition condition;
    L3DflakNumbers numbers;
};

// The same for smoke (L3D_CLASS_SMOKE_BALL and L3D_CLASS_SMOKE_BOX).
struct L3DsmokeBall {
    unsigned char unk_0[0x10];
    Vec3 position;
    float radius;
    int unk_20;
    L3DharveyCondition condition;
    L3DsmokeNumbers numbers;
};

struct L3DsmokeBox {
    unsigned char unk_0[0x10];
    Vec3 position; // a corner
    float rotation[3]; // around x, y and z, in degrees
    Vec3 size;
    int unk_34;
    L3DharveyCondition condition;
    L3DsmokeNumbers numbers;
};

// An entry in the list of the objects that were made from one L3Dobject.
struct RecordObject {
    RecordObject *previous;
    RecordObject *next;
    int handle;
};

struct RecordObjectIterator {
    RecordObject *current;
};

extern "C" {

// Counts that an object of this level data is destroyed. killer: a player (0 to 3), 4 and up: the wingman of a player, 8: anybody else.
void RS_destroyedCountsAdd(L3Dobject *l3d_obj, int killer);
// Flags, counters and timers of the level that later levels can look at. They belong to a name, not to a number, so all these look the name up.
// Those that return a number return 0 if there is no such thing yet. The numbers count from 1 in the names of the level.
int RS_persistFlagGet(int flag, int *is_set);
void RS_persistFlagSet(int flag, int is_set);
int RS_persistCounterGet(int counter, int *value);
void RS_persistCounterSet(int counter, int value);
int RS_persistTimerGet(int timer, float *seconds);
void RS_persistTimerSet(int timer, float seconds);
L3DplayerStart *RS_playerFindStart(int player); // where he starts, or 0
// Adds an object of this class to the level data. model_name may be 0.
L3Dobject *RS_l3dAddOfClass(int object_class, const char *model_name);
void RS_l3dOnObjectRemoved(L3Dobject *l3d_obj); // does nothing

// These five are for a door that has no object now. Opening and closing return whether it was not locked.
int RS_l3dDoorIsClosed(L3Ddoor *l3d_door); // whether it is closed
int RS_l3dDoorIsLocked(L3Ddoor *l3d_door); // whether it is locked
int RS_l3dDoorOpen(L3Ddoor *l3d_door); // opens it
int RS_l3dDoorClose(L3Ddoor *l3d_door); // closes it
int RS_l3dDoorSetLocked(L3Ddoor *l3d_door, int is_locked);
void RS_l3dSetHidden(L3Dobject *l3d_obj, int is_hidden); // sets L3D_COMMON_IS_HIDDEN

// Runs a script of the level. sender: the object that has caused it, or 0.
int RS_scriptRun(const void *script, int is_repeated, L3Dobject *area, L3Dobject *sender); // returns 1
int RS_spawnerSpawn(L3Dspawner *spawner, int entry); // makes objects of one of its five kinds; below 0: any one of them. Returns whether it did
void RS_areaGetCenter(Vec3 *result, const L3Dobject *l3d_obj); // where an object is; follows the object that it is fixed to
int RS_areaContainsPoint(const Vec3 *place, const L3Dobject *l3d_obj, float scale); // whether a place is in an area; scale: as if the area were that much larger
int RS_landingShipFindForCargo(L3Dobject *l3d_obj); // the handle of the ship that brings the object, or -1
int RS_l3dCanCreate(L3Dobject *l3d_obj); // whether the level data allows it to be made now: that can depend on flags and counters of the level
// Adds an object of the same class and with the same data as another one to the level data. model_name may be 0.
L3Dobject *RS_l3dAddCopy(L3Dobject *other, const char *model_name);
const char *RS_l3dGetClassModelName(unsigned int object_class); // the name of the model that objects of a class have, or 0
int RS_l3dLoadClass(L3Dobject *l3d_obj); // loads what its class needs; always returns 1
int RS_objectCreateFromRecord(L3Dobject *l3d_obj); // makes the object and returns its handle, or -1
// The handle of the first object that was made from it, or -1. iterator can be 0.
L3Dobject *RS_l3dFindByName(const char *name); // the one with this name, or 0
int RS_recordObjectIterFirst(L3Dobject *l3d_obj, RecordObjectIterator *iterator);
int RS_recordObjectIterNext(RecordObjectIterator *iterator); // the handle of the next one, or -1
int RS_l3dAddObjectHandles(int *handles, int max_count, int l3d_handle, int count); // adds the handles of all objects made from it to a list; returns the new count
void RS_scriptRunByHandle(const void *script, int is_repeated, L3Dobject *l3d_obj, int sender_handle); // the same with the sender's handle

}

extern "C" void RS_l3dAddObject(L3Dobject *l3d_obj, int handle); // adds the object to those that were made from it
extern "C" unsigned int RS_l3dFindByClass(int object_class, unsigned int start); // the first object of a class from start on, or 0xffff

// What a handle stands for is in its bits 16 to 23.
enum {
    HANDLE_LEVEL_DATA = 0, // an L3Dobject
    HANDLE_FLAG_2 = 1, // a flag from 128 on
    HANDLE_FLAG = 3,
    HANDLE_COUNTER = 4,
    HANDLE_NONE = 9
};

// Which kind of handle it is. 2 is not used.
inline int RS_getHandleKind(unsigned int handle)
{
    int number = handle & 0xffff;

    if (number == 0 || number == 0xffff)
        return HANDLE_NONE;

    switch (handle >> 16 & 0xff) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        return handle >> 16 & 0xff;
    }
    return HANDLE_NONE;
}

// The number that a handle has in its kind, or -1 if there is none. Level data is counted from 1 in handles, but from 0 here.
inline int RS_getHandleIndex(unsigned int handle)
{
    int number = handle & 0xffff;

    if (number == 0 || number == 0xffff)
        return -1;
    if ((handle >> 16 & 0xff) == HANDLE_LEVEL_DATA)
        return number - 1;
    return number;
}

// The number of a flag of the level, or 0 if the handle is not one's.
inline int RS_getFlagNumber(unsigned int handle)
{
    int number = handle & 0xffff;

    if (number == 0 || number == 0xffff)
        return 0;
    if ((handle >> 16 & 0xff) == HANDLE_FLAG)
        return number;
    if ((handle >> 16 & 0xff) == HANDLE_FLAG_2)
        return number + 128;
    return 0;
}

// The same for a counter.
inline int RS_getCounterNumber(unsigned int handle)
{
    int number = handle & 0xffff;

    if (number == 0 || number == 0xffff || (handle >> 16 & 0xff) != HANDLE_COUNTER)
        return 0;
    return number;
}

#endif
