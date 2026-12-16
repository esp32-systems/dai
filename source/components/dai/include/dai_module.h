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
#define DAI_FRAME_LINES     (312)                                                   // A PAL field, 64us lines
#define DAI_LINE_CYCLES     (128)                                                   // (2MHz x 64us)

//
//      The machine (dai_machine.c)
//
bool DAIInitialise(const uint8_t *fixedRom,const uint8_t *const banks[4],const uint8_t *charRom);
void DAIReset(void);                                                                // As at power on : RAM cleared
void DAIRunFrame(void);                                                             // A 50th of a second
uint8_t DAIRead(uint16_t address);                                                  // As the CPU sees it (I/O too)
void DAIWrite(uint16_t address,uint8_t data);
uint8_t *DAIGetRAM(void);
bool DAIIsReady(void);                                                              // Waiting for a line, nothing typed
bool DAIIsWaitingForLine(void);
bool DAIIsWaitingForKey(void);
void DAIGetTimes(uint64_t *cpu,uint64_t *video,uint64_t *frame,uint64_t *frames);
int DAIGetBank(void);                                                               // The ROM bank at $E000, 0-3
void DAISetBank(int n);

//
//      The devices at $F000-$FFFF (dai_io.c)
//
uint8_t DAIReadIO(uint16_t address);
void DAIWriteIO(uint16_t address,uint8_t data);
void DAIResetIO(void);

//
//      The keyboard (dai_keyboard.c) : 8 rows of 7 columns.
//
void DAIKeyboardReset(void);
uint8_t DAIKeyboardColumns(uint8_t rows);                                           // The columns pressed in the rows selected
void DAIKeyboardUpdate(void);                                                       // From the PC's keyboard, each frame
void DAIKeyboardSet(int row,int column,bool down);                                  // Press or release a key of the matrix
int DAIKeyboardFind(char c,bool *shift);                                            // The key for a character (-1 none)

//
//      Typing (dai_type.c)
//
bool DAITypeText(const uint8_t *text,int count);                                    // false if it can't be typed
bool DAIIsTyping(void);
void DAITypeUpdate(void);                                                           // Each frame
void DAITypeReset(void);

//
//      The tape deck (dai_tape.c, dai_tapeimage.c)
//
typedef enum { DAI_TAPE_NONE,DAI_TAPE_RECORD,DAI_TAPE_COMPOSITE,DAI_TAPE_DIRECTORY } DAITAPEKIND;
#define DAI_TAPE_SAVES      "saves.dtp"                                             // Saves with no composite in the deck

bool DAITapeInsert(const char *name);                                               // NULL or "" empties the deck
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
//      The screen as text (dai_screen.c)
//
int DAIScreenText(char *text,int size);
