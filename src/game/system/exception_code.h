#ifndef EXCEPTION_CODE_H
#define EXCEPTION_CODE_H

// The code that the processor jumps to for an exception. The game puts its own piece in front of the usual one for the two that the virtual memory needs.

#include "console.h"

// Where the processor looks for the code of each exception, as physical addresses. The processor's design fixes them. DSI: a data address could not be used;
// ISI: the address of the next instruction could not.
enum { EXCEPTION_DSI = 0x300, EXCEPTION_ISI = 0x400 };
enum { EXCEPTION_CODE_SIZE = 0x100 };

// Which instructions of an exception's code are meant. The game's own piece goes to the end of it.
enum {
    CODE_FIRST = 0, // the first instruction: now a branch to the game's piece
    CODE_SECOND = 1, // where the usual code goes on
    CODE_HANDLER = 47, // the game's own piece
    CODE_CALL = 58, // in it: a branch to the function that calls the one of the game, if the address is in the virtual memory
    CODE_OLD_FIRST = 62, // the first instruction that was there, in case it is not
    CODE_GO_ON = 63 // a branch to CODE_SECOND
};
enum { HANDLER_LENGTH = 17 };

typedef unsigned int Instruction;
#define EXCEPTION_CODE(exception) ((Instruction *)OSPhysicalToCached(exception))

#define INSTRUCTION_BRANCH 0x48000000 // b, with the distance in these bits:
#define BRANCH_DISTANCE 0x03fffffc
#define BRANCH(from, to) (INSTRUCTION_BRANCH | ((unsigned int)(to) - (unsigned int)(from)) & BRANCH_DISTANCE)

typedef void (*ExceptionFunction)(int error, OSContext *context, ...);

extern "C" {

extern ExceptionFunction data_exception_function; // who is called for a DSI exception
extern ExceptionFunction instruction_exception_function; // and for an ISI one

void RS_vmSetDataExceptionFunction(ExceptionFunction function); // sets them
void RS_vmSetInstructionExceptionFunction(ExceptionFunction function);
void fn_8003D264(void); // from these two the exception goes on to fn_8003D190 and fn_8003D2D0, which save the registers and call the function
void fn_8003D3A4(void);
extern const Instruction fn_8003D28C[HANDLER_LENGTH]; // these two are copied
extern const Instruction fn_8003D3CC[HANDLER_LENGTH];

}

#endif
