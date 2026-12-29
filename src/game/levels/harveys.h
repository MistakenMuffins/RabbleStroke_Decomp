#ifndef HARVEYS_H
#define HARVEYS_H

// HARVEYS (a class of the game; level.h): what happens in the background of a level, such as distant explosions and laser shots. These
// methods give it random places and directions. None of them uses the object itself.

#include "levels/level.h"
#include "level_data/level_data.h"
#include "player/player.h"
#include "scripts/script.h"
#include "graphics/view.h"
#include "weapons/weapon.h"

extern "C" {

// The laser shots of the battles: all red, only their speed is not the same.
extern LaserShot executor_battle_laser; // Executor
extern LaserShot yavin_battle_laser; // Yavin; its color changes
extern LaserShot ralltiir_battle_laser; // Ralltiir
extern LaserShot hoth_battle_laser; // Hoth
extern LaserShot bakura_battle_laser; // Bakura
extern LaserShot fondor_battle_laser; // Fondor
extern LaserShot death_star_battle_laser; // the first Death Star
extern LaserShot bespin_battle_laser; // Bespin
extern LaserShot endor_battle_laser; // Endor

extern const u16 endor_battle_ship_classes[4]; // four classes of objects (L3D_CLASS_...) in the battle of Endor: 114, 116, 118 and 119

}

#endif
