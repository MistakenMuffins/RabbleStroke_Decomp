#include "characters/character.h"
#include "level_data/level_data.h"
#include "scripts/script.h"

struct CountersCondition {
    unsigned char type;
    unsigned char size;
    unsigned char counter; // 1 to 127, there is no number 0
    unsigned char comparison; // see COMPARE_...
    unsigned char other_counter;
};

struct LoadObjectsCommand {
    unsigned char type;
    unsigned char size;
    u16 object_id; // or a list of them
};

// Script condition: compares two of the numbers of the level.
int RS_scriptCondCounterCompare(const CountersCondition *condition)
{
    int counter;
    int other_counter;
    if (!(counter = condition->counter & 127) || !(other_counter = condition->other_counter & 127))
        return 0;
    int value = level_counters[counter];
    int other = level_counters[other_counter];
    switch (condition->comparison) {
    case COMPARE_EQUAL:
        return value == other;
    case COMPARE_NOT_EQUAL:
        return value != other;
    case COMPARE_LESS:
        return value < other;
    case COMPARE_NOT_MORE:
        return value <= other;
    case COMPARE_MORE:
        return value > other;
    case COMPARE_NOT_LESS:
        return value >= other;
    }
    return 0;
}

// Script command: marks objects of the level data, and looks at all the objects that were made from them.
int RS_scriptCutsceneEnableSpecialDestruct(const LoadObjectsCommand *command, L3Dobject *, L3Dobject *sender)
{
    L3Dobject *l3d_objects[20];
    int count = RS_scriptResolveIdList(l3d_objects, 20, command->object_id, sender);
    for (int i = 0; i < count; i++) {
        L3Dcommon *common = l3d_objects[i]->RS_getCommon();
        if (common)
            common->flags |= L3D_COMMON_SPECIAL_DESTRUCT;
        RecordObjectIterator position;
        for (int handle = RS_recordObjectIterFirst(l3d_objects[i], &position); handle != -1; handle = RS_recordObjectIterNext(&position)) {
            R3Object *object = RS_handleToObject(handle);
            if (object)
                dynamic_cast<AI *>(object); // nothing is done with it
        }
    }
    return 0;
}
