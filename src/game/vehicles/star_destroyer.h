#ifndef STAR_DESTROYER_H
#define STAR_DESTROYER_H

// Star destroyers: OBJstarDestroyer, OBJcrashedStarDestroyer and what belongs to them.

#include "characters/character.h"
#include "audio/events.h"
#include "objects/object_table.h"
#include "player/player.h"

enum {
    SD_BOMB_TARGET_COUNT = 3,
    SD_BOMB_TARGET_HEALTH = 150, // in each stage but the last one
    SD_BOMB_TARGET_DAMAGED_STAGES = 3, // stage 0 is not damaged, and there is one more after the damaged ones
    SD_BOMB_TARGET_DESTROYED = 4
};

// One of the three places of a crashed star destroyer that have to be bombed. It gets another model for each stage of its damage.
struct OBJsdBombTarget : R3Object {
    int number; // which of the three
    int ship_handle;
    int stage; // 0 to SD_BOMB_TARGET_DESTROYED

    OBJsdBombTarget(int type) : R3Object(type) {}
    virtual void RS_draw(int mode);
    virtual void RS_update();
    virtual int RS_destroyed(Message *message);
};

struct OBJsdBombTargetAI : OBJsdBombTarget, AI {
    OBJsdBombTargetAI(int type) : OBJsdBombTarget(type), AI(this) { object_flags |= OBJECT_ON_GROUND; }
    void RS_init(OBJcrashedStarDestroyer *ship, int number) NAMED(OBJsdBombTargetAI__RS_init); // sets a target up
    virtual int RS_destroyObject(Message *message);
    virtual void RS_delete();
    virtual void RS_update();
    virtual int RS_handleMessage(Message *message);
};

extern "C" {

// The nodes of a star destroyer's model where its parts are.
extern const int star_destroyer_part_nodes[4];
extern const int star_destroyer_ion_cannon_nodes[8];
extern const int star_destroyer_small_gun_nodes[42];
extern const NodeNames star_destroyer_node_names; // the names of its models
extern const int star_destroyer_engine_nodes[3]; // the nodes where it is so hot that players burn
extern const unsigned char saved_small_gun_numbers[]; // the small guns that SavedGame remembers, from 1 on; 255 ends the list
extern const NodeNames sd_small_gun_node_names; // the names of the models of a small gun

// For a crashed one:
extern const NodeNames crashed_star_destroyer_node_names;
extern const int crashed_star_destroyer_ion_cannon_nodes[8];
extern const int crashed_star_destroyer_small_gun_nodes[14];
extern const char *const sd_bomb_target_model_names[SD_BOMB_TARGET_COUNT][SD_BOMB_TARGET_DAMAGED_STAGES + 1]; // the models of the bomb targets by number and stage

void RS_starDestroyerBurnPlayers(OBJstarDestroyer *ship); // damages players who are near one of its engines
int RS_crashedStarDestroyerPassOnHit(OBJcrashedStarDestroyerAI *ship, Message *message, int target_handle); // a bomb has hit one of its targets; returns the health that is left, or -1
void RS_sdBombTargetSetStage(OBJsdBombTarget *target, int stage); // sets its stage
int RS_sdBombTargetDamage(OBJsdBombTargetAI *target, Message *message); // damages it; returns its health

}

#endif
