#ifndef PROGRAM_START_H
#define PROGRAM_START_H

// What the start of the program calls: main (mainBoot.cpp) and RS_memInit, which sets up the memory before that.

#include "console.h"

extern "C" {

void fn_8002C134(); // starts the output to the TV
void fn_8002E4B0(); // starts the library for the controllers
void LCEnable(); // the locked cache
unsigned int fn_80023A7C(); // how much memory the console has, in bytes
void fn_80024308(void *start, void *end); // what stays when the game is started anew

void fn_7F200E74(); // does nothing
void RS_padInit(); // sets up the controllers
void RS_programInit(); // sets up the memory, before main

}

#endif
