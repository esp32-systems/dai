// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_debugger.h
//      Purpose :   8080 debugger, on the board and in the runtime.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Compiled when CPU_DEBUGGER is defined. cpu_execute.h then calls its run loop
//      CPUExecuteInstructions(), which stops before an instruction at a break address
//      (cpu8080.breakAddress[]), and defines CPUExecute() to call DBGExecute(). Nothing is
//      written into memory. Scroll Lock stops the program and shows the debugger ; the runtime's -debug
//      option starts it stopped. See documents/components/cpu8080.md
//
//      The screen is drawn in the middle of the display's frame buffer, over what is there,
//      which is put back when it goes. While it shows, the application should not draw
//      (DBGIsShowing()).
//

#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef void (*DBGINFOFUNCTION)(int line,char *buffer);                             // A line of the machine's own (0)

void DBGStartStopped(void);                                                         // Start in the debugger (-debug)
int DBGExecute(int cycles);                                                         // CPUExecute(), under the debugger
bool DBGIsStopped(void);
void DBGNewFrame(void);                                                             // The machine : a frame begins (CY counts from it)
bool DBGIsShowing(void);                                                            // The debugger's screen is on the display.
void DBGKeyPressed(uint8_t code);                                                   // For every key, as it goes down, that isn't the menu's
int DBGDisassemble(uint16_t address,char *buffer);                                  // One instruction, returns its length.
int32_t DBGStepOverAddress(uint16_t address);                                       // After a call or rst there, else -1.
void DBGSetMachine(uint8_t (*peek)(uint16_t address),DBGINFOFUNCTION info,void (*reset)(void));
void DBGSetIdle(void (*idle)(void));                                                // Called while stopped (the control link)

//
//      Defined in cpu_execute.h, with the application's memory macros.
//
int CPUExecuteInstructions(int cycles);                                             // The emulator's run loop.
