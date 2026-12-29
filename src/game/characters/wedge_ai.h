#ifndef WEDGE_AI_H
#define WEDGE_AI_H

// Wedge and Sarkli when the computer controls them.

#include "characters/character.h"

extern const char *const sarkli_animation_names[]; // the files of the animations that both have then, in the order of those of Luke

struct OBJwedgeCharacterIKAI : OBJwedgeCharacterIK<LukeCharacter>, AIMOVEcharacter {
    OBJwedgeCharacterIKAI(int type) : OBJwedgeCharacterIK<LukeCharacter>(type), AIMOVEcharacter(this) {}
    static OBJwedgeCharacterIKAI *RS_create(int type) NAMED(OBJwedgeCharacterIKAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJwedgeCharacterIKAI__RS_initFromLevel);
    virtual int RS_getBotFlags();
    virtual void RS_delete();
    virtual void RS_update();
    AIMOVE *RS_getAi();
    virtual int RS_handleMessage(Message *message);
    virtual void RS_getAnimationClass(const char **class_name, int *clips);
    virtual const char *const *RS_getAnimationNames();
};

struct OBJsarkliCharacterIKAI : OBJsarkliCharacterIK<LukeCharacter>, AIMOVEcharacter {
    OBJsarkliCharacterIKAI(int type) : OBJsarkliCharacterIK<LukeCharacter>(type), AIMOVEcharacter(this) {}
    virtual ~OBJsarkliCharacterIKAI() {}
    static OBJsarkliCharacterIKAI *RS_create(int type) NAMED(OBJsarkliCharacterIKAI__RS_create);
    void RS_initFromLevel(void *record) NAMED(OBJsarkliCharacterIKAI__RS_initFromLevel);
    virtual void RS_delete();
    virtual void RS_update();
    AIMOVE *RS_getAi();
    virtual int RS_handleMessage(Message *message);
};

#endif
