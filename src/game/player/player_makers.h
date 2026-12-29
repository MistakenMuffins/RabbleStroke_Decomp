#ifndef PLAYER_MAKERS_H
#define PLAYER_MAKERS_H

// The functions that make what a player can be, for PLAYERmanager::RS_spawnCraft. They only create the object: a virtual function of it sets it up as
// a certain player afterwards. priority: goes to the constructor of R3Object.

#include "player_craft/player_gun.h"
#include "player/player_kinds.h"

extern "C" {

LukeSpeederBikePlayer *OBJspeederBikeBase__OBJlukeEndorJediRiderCharacterIK__RS_create(int priority);
LukeDantooineSpeederBikePlayer *OBJspeederBikeBase__OBJlukeDantooineRiderCharacterIK__RS_create(int priority);
LukeSwoopBikePlayer *OBJswoopBikeBase__RS_create(int priority);

// On foot, and the tauntaun, whose function is in player_kinds.h.
HanEndorPlayer *OBJlukePlayerBase__OBJhanEndorCharacterIK__RS_create(int priority);
HanEmpirePlayer *OBJlukePlayerBase__OBJhanEmpireCharacterIK__RS_create(int priority);
LeiaBespinPlayer *OBJlukePlayerBase__OBJleiaBespinCharacterIK__RS_create(int priority);
LukeSnowSpeederPlayer *OBJlukePlayerBase__OBJlukeSnowSpeederCharacterIK__RS_create(int priority);
LukeDagobahPlayer *OBJlukePlayerBase__OBJlukeDagobahCharacterIK__RS_create(int priority);
LukeDantooinePlayer *OBJlukePlayerBase__OBJlukeDantooineCharacterIK__RS_create(int priority);
LukeEndorPlayer *OBJlukePlayerBase__OBJlukeEndorCharacterIK__RS_create(int priority);
LukeEndorJediPlayer *OBJlukePlayerBase__OBJlukeEndorJediCharacterIK__RS_create(int priority);
LukeFarmboyPlayer *OBJlukePlayerBase__OBJlukeFarmboyCharacterIK__RS_create(int priority);
LukeFarmboyRegBeltPlayer *OBJlukePlayerBase__OBJlukeFarmboyRegBeltCharacterIK__RS_create(int priority);
LukeJediPlayer *OBJlukePlayerBase__OBJlukeJediCharacterIK__RS_create(int priority);
LukePilotPlayer *OBJlukePlayerBase__OBJlukePilotCharacterIK__RS_create(int priority);
LukeRalltiirPlayer *OBJlukePlayerBase__OBJlukeRalltiirCharacterIK__RS_create(int priority);
LukeStormTrooperPlayer *OBJlukePlayerBase__OBJlukeStormTrooperCharacterIK__RS_create(int priority);
LukeStormTrooperNHPlayer *OBJlukePlayerBase__OBJlukeStormTrooperNHCharacterIK__RS_create(int priority);
LukeYavinPlayer *OBJlukePlayerBase__OBJlukeYavinCharacterIK__RS_create(int priority);
WedgePlayer *OBJlukePlayerBase__OBJwedgeCharacterIK__RS_create(int priority);

}

#endif
