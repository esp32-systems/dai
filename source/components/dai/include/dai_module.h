// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_module.h
//      Purpose :   The DAI Personal Computer : the machine.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>

#define DAI_RAM_SIZE        (0xC000)                                                // 48K
#define DAI_ROM_FIXED_SIZE  (0x2000)                                                // $C000-$DFFF
#define DAI_ROM_BANK_SIZE   (0x1000)                                                // Each of the four banks at $E000
#define DAI_ROM_BANKS_SIZE  (DAI_ROM_BANK_SIZE * 4)
#define DAI_CHARROM_SIZE    (0x1000)                                                // 256 characters of 16 rows

#define DAI_CLOCK           (2000000)                                               // The 8080 at 2MHz
#define DAI_FRAME_US        (312 * 64)                                              // How long a frame is
#define DAI_FRAME_LINES     (312)                                                   // A PAL field, 64us lines
#define DAI_LINE_CYCLES     (128)                                                   // (2MHz x 64us)
#define DAI_RAM_WAIT_CYCLES (2)                                                     // The 8080 waits so long for RAM, as the video shares it

//
//      The machine (dai_machine.c)
//
void DAIInitialise(void);                                                           // After DAISetROMs()
void DAIReset(void);                                                                // As at power on : RAM cleared
void DAIRunFrame(bool draw);                                                        // A 50th of a second ; false : it isn't drawn
uint64_t DAICycles(void);                                                           // The CPU's, exactly (mid line too)
uint8_t DAIRead(uint16_t address);                                                  // As the CPU sees it (I/O too)
uint8_t DAIPeek(uint16_t address);                                                  // With nothing else happening
void DAIWrite(uint16_t address,uint8_t data);
uint8_t *DAIGetRAM(void);
bool DAIIsReady(void);                                                              // Waiting for a line, nothing typed
bool DAIIsWaitingForLine(void);
bool DAIIsWaitingForKey(void);
extern uint64_t daiTimeCPU,daiTimeVideo,daiTimeOther;                               // Microseconds spent, in all
int DAIGetBank(void);                                                               // The ROM bank at $E000, 0-3
void DAISetBank(int n);
uint8_t *DAISetFixedRom(const uint8_t *rom);                                        // Copies it, and gives where it is
void DAISetBankRoms(const uint8_t *const banks[4]);
void DAIGetDebugInfo(int n,char *buffer);                                           // A name, a tab and a value

//
//      The ROMs, and changes to them (dai_roms.c)
//
void DAISetROMs(const uint8_t *fixed,const uint8_t *const banks[4],const uint8_t *characters);
void DAISetOwnRom(bool own);                                                        // The start screen as it was (then reset)
void DAISetOwnFont(bool own);                                                       // The DAI's characters, not Carton's, at once
bool DAIHasOwnRom(void);
bool DAIHasOwnFont(void);
const uint8_t *DAIGetCharRom(void);                                                 // The one in use

//
//      Running it at the right speed (dai_run.c)
//
#define DAI_MAX_SPEED       (16)
bool DAIUpdate(void);                                                               // Call it all the time : true if it ran a frame
void DAIStartClock(void);
void DAISetSpeed(int times);                                                        // Times real speed, 0 for flat out
int DAIGetSpeed(void);
void DAIPause(bool on);
bool DAIIsPaused(void);
void DAISetFastDisks(bool on);                                                      // Flat out while a disk is used
bool DAIHasFastDisks(void);
void DAIRunFrames(uint32_t frames);                                                 // Run some, then pause
uint32_t DAIFramesLeft(void);
uint32_t DAIGetFrameCount(void);
uint32_t DAIGetFramesDrawn(void);
void DAIDrawNextFrame(void);                                                        // Whatever else
const char *DAIBuildCommit(void);

//
//      The devices at $F000-$FFFF (dai_io.c)
//
uint8_t DAIReadIO(uint16_t address);
void DAIWriteIO(uint16_t address,uint8_t data);
void DAIResetIO(void);

//
//      The sound and the paddles (dai_sound.c)
//
void DAISoundInitialise(void);
void DAISoundReset(void);
uint8_t DAISoundRead(uint16_t address);                                             // $FCxx : the 8253
void DAISoundWrite(uint16_t address,uint8_t data);
void DAISoundSetVolumes(int port,uint8_t data);                                     // $FD04 (0), $FD05 (1)
void DAISoundState(uint32_t frequency[3],int volume[4]);                            // For control.py
void DAIPaddleTrigger(uint8_t outputPort);                                          // $FD01 : a pot's pulse starts
uint8_t DAIPaddleButtons(void);                                                     // $FD00's bits 4, 5
void DAIPaddleUpdate(void);                                                         // Each frame : the mouse, gamepads
void DAIPaddleSet(int pot,int value);                                               // Pots 0-5, 0-255
int DAIPaddleGet(int pot);
void DAIPaddleSetButtons(int bits);                                                 // Bit 0 paddle 1, 1 paddle 2

//
//      The keyboard (dai_keyboard.c) : 8 rows of 7 columns.
//
void DAIKeyboardReset(void);
void DAIKeyboardWait(void);                                                         // See no keys until they are all up
uint8_t DAIKeyboardColumns(uint8_t rows);                                           // The columns pressed in the rows selected
void DAIKeyboardUpdate(void);                                                       // From the PC's keyboard, each frame
void DAIKeyboardSet(int row,int column,bool down);                                  // Press or release a key of the matrix
int DAIKeyboardFind(char c,bool *shift);                                            // The key for a character (-1 none)

//
//      Typing (dai_type.c)
//
bool DAITypeText(const uint8_t *text,int count);                                    // false if it can't be typed
bool DAIIsTyping(void);
int DAITypingLeft(void);                                                            // Characters still to be typed
void DAITypeUpdate(void);                                                           // Each frame
void DAITypeReset(void);

//
//      The tape deck (dai_tape.c, dai_tapeimage.c)
//
typedef enum { DAI_TAPE_NONE,DAI_TAPE_RECORD,DAI_TAPE_COMPOSITE,DAI_TAPE_DIRECTORY } DAITAPEKIND;
#ifdef RUNTIME
#define DAI_TAPE_SAVES      "saves.dtp"                                             // Saves with no composite in the deck
#else
#define DAI_TAPE_SAVES      "/dai/saves.dtp"                                        // (The rest of the card is for other things.)
#endif

bool DAITapeInsert(const char *name);                                               // NULL or "" empties the deck
bool DAITapeStart(const char *name,bool run);                                       // The same, then reset and load it, if it is to be run
DAITAPEKIND DAITapeKind(void);
const char *DAITapeName(void);
int DAITapeCount(void);                                                             // Records on the tape
int DAITapePosition(void);                                                          // The next to be read
void DAITapeSetPosition(int n);                                                     // 0 rewinds
bool DAITapeRecord(int n,char *name,int size,uint8_t *type,uint32_t *length);
bool DAITapeKey(const char *key,char *value,int size);                              // A composite's header
bool DAITapeBootText(char *text,int size);                                          // What starts it
void DAITapeSetMotor(bool on);
bool DAITapeMotor(void);
bool DAITapeTrap(uint16_t pc);                                                      // Fast mode : true if done

//
//      Starting up (dai_boot.c) : past the start screen, then typing once BASIC is ready
//
void DAIBootStart(bool runTape,const char *text);                                   // The tape's boot, then text (or NULL)
bool DAIBootUpdate(void);                                                           // Each frame : true while starting
bool DAIBootIsStarting(void);                                                       // It is run flat out
void DAIBootStop(void);

//
//      The screen as text (dai_screen.c)
//
int DAIScreenText(char *text,int size);
