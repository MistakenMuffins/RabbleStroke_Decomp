#ifndef LEVELS_H
#define LEVELS_H

// All levels of the game: the number and the name of each one.

#include "menus/frontend.h"
#include "levels/hangar.h"
#include "levels/level.h"
#include "levels/level_special.h"
#include "levels/level_versus.h"

// The level whose files have the name that RS_levelCreate got: for names that no other level has.
struct LEVELtestUnknown : GAMElevel {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
};

struct LEVELtest : GAMElevel {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_free();
};

struct LEVELtestSigmund : GAMElevel {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVELtestTony : GAMElevel {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
};

struct LEVELtestThomas : GAMElevel {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVELtestAlisha : GAMElevel {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVELtestAchim : GAMElevel {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_end();
};

struct LEVELimperialIndoorBonusCommon : LEVELbonus {
    virtual void RS_playHitEffects(Message *message);
};

struct LEVEL_B_01_DeathStarEscape : LEVELimperialIndoorBonusCommon {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
    virtual void RS_playHitEffects(Message *message);
    virtual void RS_free();
};

struct LEVEL_B_02_Hoth : LEVELbonus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_playHitEffects(Message *message);
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
};

struct LEVEL_B_05_SarlaccPit : LEVELbonus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_playHitEffects(Message *message);
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
};

struct LEVEL_B_07_Endurance : LEVELbonus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_playHitEffects(Message *message);
};

struct LEVEL_E_01_Luke : LEVELcamp {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_setLights();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
    virtual void RS_playHitEffects(Message *message);
    virtual void RS_free();
};

struct LEVELendorCommon : LEVELcamp {
    virtual void RS_overrideDefaults() NAMED(LEVELendorCommon__RS_overrideDefaults);
    virtual void RS_playHitEffects(Message *message);
};

struct LEVEL_E_02_Han : LEVELendorCommon {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_setLights();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
    virtual void RS_free();
};

struct LEVEL_L_04_Ralltiir_Part2 : LEVELcamp {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
    virtual void RS_playHitEffects(Message *message);
};

struct LEVEL_W_02_Ep2 : LEVELcamp {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
    virtual void RS_playHitEffects(Message *message);
};

struct LEVEL_coop_02_Ison : LEVELcoop {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_coop_03_Hoth : LEVELcoop {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
};

struct LEVEL_coop_06_Kothlis : LEVELcoop {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_playHitEffects(Message *message);
};

struct LEVEL_coop_11_FalconGunner : LEVELcoop {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
};

struct LEVEL_coop_12_Asteroids : LEVELcoop {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_DOG_F_DeathStar2 : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_DOG_F_Asteroids : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_DOG_F_Bespin : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_DOG_F_Hoth : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
};

struct LEVEL_vs_DOG_F_Ison : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_DOG_F_EndorSpace : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_RAC_F_DeathStarTrench : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_RAC_S_EndorSurface : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_setLights();
    virtual void RS_free();
};

struct LEVEL_vs_RAC_S_Tatooine : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_RAM_F_Asteroids : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_RAM_F_DeathStar : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_RAM_F_GasPlatform : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_RAM_F_Hoth : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
};

struct LEVEL_vs_RAM_F_Kothlis : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_playHitEffects(Message *message);
};

struct LEVEL_vs_RAM_S_Hoth : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_startAmbience();
    virtual void RS_stopAmbience();
};

struct LEVEL_vs_RAM_W_Endor : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_setLights();
    virtual void RS_free();
};

struct LEVEL_vs_RAM_W_Tatooine : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_TAG_F_Academy : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_TAG_F_Asteroids : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_TAG_F_Kothlis : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_playHitEffects(Message *message);
};

struct LEVEL_vs_TAG_F_Maw : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_TAG_F_Tatooine : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

struct LEVEL_vs_TAG_S_Hoth : LEVELversus {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual int RS_keepsPlayerType(int part, int player);
    virtual void RS_levelStart();
};

// The number and the name of each level. The names stand in the names of the files and in the scripts.
#define LEVEL_INFO(LEVEL_CLASS, NUMBER, NAME) \
    inline int LEVEL_CLASS::RS_getNumber() { return NUMBER; } \
    inline const char *LEVEL_CLASS::RS_getName() { return NAME; }

LEVEL_INFO(LEVELtestUnknown, LEVEL_NUMBER_TEST_UNKNOWN, test_unknown_level_name)
LEVEL_INFO(LEVEL_frontend, LEVEL_NUMBER_FRONTEND, "frontend")
LEVEL_INFO(LEVELtest, LEVEL_NUMBER_TEST, "test01")
LEVEL_INFO(LEVELtestSigmund, LEVEL_NUMBER_TEST_SIGMUND, "testSigmund")
LEVEL_INFO(LEVELtestTony, LEVEL_NUMBER_TEST_TONY, "testTony")
LEVEL_INFO(LEVELtestThomas, LEVEL_NUMBER_TEST_THOMAS, "testThomas")
LEVEL_INFO(LEVELtestAlisha, LEVEL_NUMBER_TEST_ALISHA, "testAlisha")
LEVEL_INFO(LEVELtestAchim, LEVEL_NUMBER_TEST_ACHIM, "testAchim")
LEVEL_INFO(LEVEL_B_01_DeathStarEscape, LEVEL_NUMBER_B_01_DEATH_STAR_ESCAPE, "B_01_DeathStarEscape")
LEVEL_INFO(LEVEL_B_02_Hoth, LEVEL_NUMBER_B_02_HOTH, "B_02_Hoth")
LEVEL_INFO(LEVEL_B_03_Bespin, LEVEL_NUMBER_B_03_BESPIN, "B_03_Bespin")
LEVEL_INFO(LEVEL_B_04_Dagobah, LEVEL_NUMBER_B_04_DAGOBAH, "B_04_Dagobah")
LEVEL_INFO(LEVEL_B_05_SarlaccPit, LEVEL_NUMBER_B_05_SARLACC_PIT, "B_05_SarlaccPit")
LEVEL_INFO(LEVEL_B_06_Executor, LEVEL_NUMBER_B_06_EXECUTOR, "B_06_Executor")
LEVEL_INFO(LEVEL_B_07_Endurance, LEVEL_NUMBER_B_07_ENDURANCE, "B_07_Endurance")
LEVEL_INFO(LEVEL_Training, LEVEL_NUMBER_TRAINING, "Training")
LEVEL_INFO(LEVEL_E_01_Luke, LEVEL_NUMBER_E_01_LUKE, "E_01_Luke")
LEVEL_INFO(LEVEL_E_02_Han, LEVEL_NUMBER_E_02_HAN, "E_02_Han")
LEVEL_INFO(LEVEL_L_01_Yavin, LEVEL_NUMBER_L_01_YAVIN, "L_01_Yavin")
LEVEL_INFO(LEVEL_L_02_Dantooine, LEVEL_NUMBER_L_02_DANTOOINE, "L_02_Dantooine")
LEVEL_INFO(LEVEL_L_03_Ralltiir, LEVEL_NUMBER_L_03_RALLTIIR, "L_03_Ralltiir")
LEVEL_INFO(LEVEL_L_04_Ralltiir_Part2, LEVEL_NUMBER_L_04_RALLTIIR_PART2, "L_04_Ralltiir_Part2")
LEVEL_INFO(LEVEL_L_06_Hoth, LEVEL_NUMBER_L_06_HOTH, "L_06_Hoth")
LEVEL_INFO(LEVEL_W_01_Bakura, LEVEL_NUMBER_W_01_BAKURA, "W_01_Bakura")
LEVEL_INFO(LEVEL_W_02_Ep2, LEVEL_NUMBER_W_02_EP2, "W_02_Ep2")
LEVEL_INFO(LEVEL_W_03_Omega3and4, LEVEL_NUMBER_W_03_OMEGA3AND4, "W_03_Omega3and4")
LEVEL_INFO(LEVEL_W_04_Omega4, LEVEL_NUMBER_W_04_OMEGA4, "W_04_Omega4")
LEVEL_INFO(LEVEL_W_05_FondorShipyards, LEVEL_NUMBER_W_05_FONDOR_SHIPYARDS, "W_05_FondorShipyards")
LEVEL_INFO(LEVEL_coop_01_DS1, LEVEL_NUMBER_COOP_01_DS1, "coop_01_DS1")
LEVEL_INFO(LEVEL_coop_02_Ison, LEVEL_NUMBER_COOP_02_ISON, "coop_02_Ison")
LEVEL_INFO(LEVEL_coop_03_Hoth, LEVEL_NUMBER_COOP_03_HOTH, "coop_03_Hoth")
LEVEL_INFO(LEVEL_coop_04_Maw, LEVEL_NUMBER_COOP_04_MAW, "coop_04_Maw")
LEVEL_INFO(LEVEL_coop_05_Razor, LEVEL_NUMBER_COOP_05_RAZOR, "coop_05_Razor")
LEVEL_INFO(LEVEL_coop_06_Kothlis, LEVEL_NUMBER_COOP_06_KOTHLIS, "coop_06_Kothlis")
LEVEL_INFO(LEVEL_coop_07_Academy, LEVEL_NUMBER_COOP_07_ACADEMY, "coop_07_Academy")
LEVEL_INFO(LEVEL_coop_08_Bespin, LEVEL_NUMBER_COOP_08_BESPIN, "coop_08_Bespin")
LEVEL_INFO(LEVEL_coop_09_Endor, LEVEL_NUMBER_COOP_09_ENDOR, "coop_09_Endor")
LEVEL_INFO(LEVEL_coop_10_DS2, LEVEL_NUMBER_COOP_10_DS2, "coop_10_DS2")
LEVEL_INFO(LEVEL_coop_11_FalconGunner, LEVEL_NUMBER_COOP_11_FALCON_GUNNER, "coop_11_FalconGunner")
LEVEL_INFO(LEVEL_coop_12_Asteroids, LEVEL_NUMBER_COOP_12_ASTEROIDS, "coop_12_Asteroids")
LEVEL_INFO(LEVEL_coop_15_Endurance, LEVEL_NUMBER_COOP_15_ENDURANCE, "coop_15_Endurance")
LEVEL_INFO(LEVEL_vs_DOG_F_DeathStar2, LEVEL_NUMBER_VS_DOG_F_DEATH_STAR2, "DOG_F_DeathStar2")
LEVEL_INFO(LEVEL_vs_DOG_F_Asteroids, LEVEL_NUMBER_VS_DOG_F_ASTEROIDS, "DOG_F_Asteroids")
LEVEL_INFO(LEVEL_vs_DOG_F_Bespin, LEVEL_NUMBER_VS_DOG_F_BESPIN, "DOG_F_Bespin")
LEVEL_INFO(LEVEL_vs_DOG_F_Hoth, LEVEL_NUMBER_VS_DOG_F_HOTH, "DOG_F_Hoth")
LEVEL_INFO(LEVEL_vs_DOG_F_Ison, LEVEL_NUMBER_VS_DOG_F_ISON, "DOG_F_Ison")
LEVEL_INFO(LEVEL_vs_DOG_F_EndorSpace, LEVEL_NUMBER_VS_DOG_F_ENDOR_SPACE, "DOG_F_EndorSpace")
LEVEL_INFO(LEVEL_vs_RAC_F_DeathStarTrench, LEVEL_NUMBER_VS_RAC_F_DEATH_STAR_TRENCH, "RAC_F_DeathStarTrench")
LEVEL_INFO(LEVEL_vs_RAC_S_EndorSurface, LEVEL_NUMBER_VS_RAC_S_ENDOR_SURFACE, "RAC_S_EndorSurface")
LEVEL_INFO(LEVEL_vs_RAC_S_Tatooine, LEVEL_NUMBER_VS_RAC_S_TATOOINE, "RAC_S_Tatooine")
LEVEL_INFO(LEVEL_vs_RAM_F_Asteroids, LEVEL_NUMBER_VS_RAM_F_ASTEROIDS, "RAM_F_Asteroids")
LEVEL_INFO(LEVEL_vs_RAM_F_DeathStar, LEVEL_NUMBER_VS_RAM_F_DEATH_STAR, "RAM_F_DeathStar")
LEVEL_INFO(LEVEL_vs_RAM_F_GasPlatform, LEVEL_NUMBER_VS_RAM_F_GAS_PLATFORM, "RAM_F_GasPlatform")
LEVEL_INFO(LEVEL_vs_RAM_F_Hoth, LEVEL_NUMBER_VS_RAM_F_HOTH, "RAM_F_Hoth")
LEVEL_INFO(LEVEL_vs_RAM_F_Kothlis, LEVEL_NUMBER_VS_RAM_F_KOTHLIS, "RAM_F_Kothlis")
LEVEL_INFO(LEVEL_vs_RAM_S_Hoth, LEVEL_NUMBER_VS_RAM_S_HOTH, "RAM_S_Hoth")
LEVEL_INFO(LEVEL_vs_RAM_W_Endor, LEVEL_NUMBER_VS_RAM_W_ENDOR, "RAM_W_Endor")
LEVEL_INFO(LEVEL_vs_RAM_W_Tatooine, LEVEL_NUMBER_VS_RAM_W_TATOOINE, "RAM_W_Tatooine")
LEVEL_INFO(LEVEL_vs_TAG_F_Academy, LEVEL_NUMBER_VS_TAG_F_ACADEMY, "TAG_F_Academy")
LEVEL_INFO(LEVEL_vs_TAG_F_Asteroids, LEVEL_NUMBER_VS_TAG_F_ASTEROIDS, "TAG_F_Asteroids")
LEVEL_INFO(LEVEL_vs_TAG_F_Kothlis, LEVEL_NUMBER_VS_TAG_F_KOTHLIS, "TAG_F_Kothlis")
LEVEL_INFO(LEVEL_vs_TAG_F_Maw, LEVEL_NUMBER_VS_TAG_F_MAW, "TAG_F_Maw")
LEVEL_INFO(LEVEL_vs_TAG_F_Tatooine, LEVEL_NUMBER_VS_TAG_F_TATOOINE, "TAG_F_Tatooine")
LEVEL_INFO(LEVEL_vs_TAG_S_Hoth, LEVEL_NUMBER_VS_TAG_S_HOTH, "TAG_S_Hoth")
LEVEL_INFO(LEVEL_TEST_E3_All, LEVEL_NUMBER_E3_TEST, "E3_Test")
LEVEL_INFO(LEVEL_Hangar_Calamari, LEVEL_NUMBER_HANGAR_CALAMARI, "hangarcalamari")
LEVEL_INFO(LEVEL_Hangar_Hoth, LEVEL_NUMBER_HANGAR_HOTH, "hangarhoth")
LEVEL_INFO(LEVEL_Hangar_Imperial, LEVEL_NUMBER_HANGAR_IMPERIAL, "hangarimperial")
LEVEL_INFO(LEVEL_Hangar_Yavin, LEVEL_NUMBER_HANGAR_YAVIN, "hangaryavin")
LEVEL_INFO(LEVEL_Arcade, LEVEL_NUMBER_ARCADE, "arcade")

#endif
