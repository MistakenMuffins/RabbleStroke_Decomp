// The classes OBJsarlaccPitMonster and OBJsarlaccPitMonsterAI.

class type_info;
#pragma implementation "OBJsarlaccPitMonster"
#pragma implementation "OBJsarlaccPitMonsterAI"

#include "audio/events.h"
#include "characters/character.h"
#include "globals.h"
#include "objects/object.h"

extern const NodeNames sarlacc_node_names;
extern AnimationSet sarlacc_animations;
extern const char *const sarlacc_animation_names[];

void OBJsarlaccPitMonster::RS_delete()
{
    RS_free();
    delete this;
}

// Sets up the monster in the Sarlacc's pit without its AI: its animation, the one of its tentacles, and its sound.
void OBJsarlaccPitMonster::RS_init()
{
    node_names = &sarlacc_node_names;
    RS_astLoadAnimations(*this, 50, &sarlacc_animations, "sarlaccPitMonster", sarlacc_animation_names, sarlacc_animations.name_count, 0);
    RS_setSoundOn(1);
}

void OBJsarlaccPitMonster::RS_free()
{
    RS_setSoundOn(0);
    if (model_handle) {
        RS_modelInstanceRemove(model_handle);
        model_handle = 0;
    }
}

void OBJsarlaccPitMonster::RS_update()
{
    RS_astUpdate(*this);
}

// Starts or stops the sound that the monster in the Sarlacc's pit always makes.
void OBJsarlaccPitMonster::RS_setSoundOn(int is_on)
{
    if (is_on)
        RS_eventTurnOnAtObject(*this, "sarlacc_engine");
    else
        RS_eventTurnOffAtObject(*this, "sarlacc_engine");
}

OBJsarlaccPitMonsterAI *OBJsarlaccPitMonsterAI::RS_create(int type)
{
    return new OBJsarlaccPitMonsterAI(type);
}

// Sets up the monster in the Sarlacc's pit with its AI. It can be walked on.
void OBJsarlaccPitMonsterAI::RS_initFromLevel(void *record)
{
    RS_init();
    RS_aiInit(record, AI_SETS_ALL, 0);
    RS_astStartPlaying(*this);
    RS_objectAddType(this, GRP_WALKABLE);
    bite_position = 0.0f;
    turn_position = 0.0f;
}

// Updates the monster in the Sarlacc's pit for one frame: its AI, the two parts of its model that bite and turn, then its animation. Nothing moves the two
// parts: bite_position and turn_position are always 0.
void OBJsarlaccPitMonsterAI::RS_update()
{
    AstHandler &animation = *this;

    RS_aiUpdate(frame_seconds);
    RS_astSetPartValue(animation, 0, bite_position);
    RS_astSetPartValue(animation, 1, turn_position);
    RS_astUpdate(animation);
}
