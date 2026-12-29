#ifndef LEVEL_SPECIAL_H
#define LEVEL_SPECIAL_H

// Two levels that are no missions: that of a trade fair, and that of the old arcade games.

#include "cutscene/cutscene.h"
#include "levels/level.h"

struct LEVEL_TEST_E3_All : LEVELcamp {
    static int RS_getNumber();
    static const char *RS_getName();

    CSSequence sequence; // what it shows by itself, one after the other

    virtual void RS_overrideDefaults();
    virtual int RS_getPartPlayerType(int part, int player);
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_setLights();
    virtual void RS_loadFiles();
    virtual void RS_freeFiles();
    virtual void RS_free();
};

extern "C" {

// The settings of the parts of LEVEL_TEST_E3_All: the forest of Endor, and two others.
void RS_e3EndorSetDefaults(GAMElevel *level);
void RS_e3HothSetDefaults(GAMElevel *level);
void RS_e3ThirdPartSetDefaults(GAMElevel *level);
void RS_e3EndorUpdate(GAMElevel *level, int is_paused, float seconds); // updates the first part

}

// The old arcade games.
struct LEVEL_Arcade : GAMElevel {
    static int RS_getNumber();
    static const char *RS_getName();
    virtual void RS_overrideDefaults();
    virtual void RS_levelStart();
    virtual void RS_update(float seconds, int is_paused);
    virtual void RS_updateCameras(float seconds);
    virtual void RS_free();
};

#endif
