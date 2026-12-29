#ifndef HUD_SWITCHES_H
#define HUD_SWITCHES_H

// Whether there are health displays, targeting displays and targeting computers in the cockpits. Their constructors run in the initializers of the files with
// their functions, so each is a type of its own.
struct HealthDisplaySwitch {
    unsigned char is_on;
    unsigned char unk_1[0x4 - 0x1];

    HealthDisplaySwitch() : is_on(0) {}
};

struct TargetDisplaySwitch {
    unsigned char is_on;
    unsigned char unk_1[0x4 - 0x1];

    TargetDisplaySwitch() : is_on(0) {}
};

struct TargetComputerSwitch {
    unsigned char is_on;
    unsigned char unk_1[0x4 - 0x1];

    TargetComputerSwitch() : is_on(0) {}
};

// What a targeting computer is for: how its crosshair looks (RS_targetCompTurnOn).
enum {
    TARGET_COMPUTER_CRAFT = 0, // the crosshair, and a second part of it at a nearer place
    TARGET_COMPUTER_GUN = 1, // only the crosshair
    TARGET_COMPUTER_SPEEDER_BIKE = 2, // the same, smaller
    TARGET_COMPUTER_WALKER = 3, // of the AT-ST and the AT-PT; it does not change its color with the charge of a weapon
    TARGET_COMPUTER_TIE_BOMBER = 4, // no crosshair but a sight, which is shown while locks are made
    TARGET_COMPUTER_ON_FOOT = 5 // on the line that a player on foot or on a tauntaun shoots along
};

#endif
