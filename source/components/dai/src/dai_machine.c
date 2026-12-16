// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_machine.c
//      Purpose :   The DAI : memory, the ROM banks, reset, the frame.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      $0000-$BFFF RAM (48K), $C000-$DFFF the fixed ROM, $E000-$EFFF ROM bank 0-3 (bits 6-7
//      of $FD06 : bank0.bin to bank3.bin, joined, so bank n is at n * $1000), $F000-$FFFF
//      the devices (dai_io.c).
//
//      At reset the 8080 starts at $0000, but the hardware turns the top two address lines
//      over until the processor first gives an address of $8000 or more, so it runs from
//      $C000 (the schematics) : done here as it is done there.
//
//      A frame is 312 lines of 64us : 128 of the 8080's cycles, and one count of the TICC's
//      timers, each. The video is drawn a line at a time, as the beam would.
//

#include <string.h>
#include <stdio.h>
#include "dai_module.h"
#include "ticc_module.h"
#include "daivideo_module.h"
#include "common_module.h"
#include "dai_symbols.h"

static uint8_t ram[DAI_RAM_SIZE];
static uint8_t fixedRom[DAI_ROM_FIXED_SIZE];
static uint8_t bankRoms[DAI_ROM_BANKS_SIZE];
static const uint8_t *bankRom = bankRoms;                                           // The bank at $E000
static int bank = 0;
static bool resetMapping = true;                                                    // A15, A14 inverted after reset
static int overshoot = 0;                                                           // Cycles run past the last line
static bool inputSeen = false;                                                      // The line input's wait run, this frame
static int framesSinceInput = 1000;                                                 // Frames since it was
static bool waitSeen = false;                                                       // A wait for a key run, this frame
static int framesSinceWait = 1000;                                                  // Frames since one was

/**
 * @brief      Read memory, as the CPU does.
 */
static inline uint8_t _Read(uint16_t a) {
    if (resetMapping) {
        if (a >= 0x8000) resetMapping = false; else a ^= 0xC000;
    }
    if (a < 0xC000) return ram[a];
    if (a < 0xE000) return fixedRom[a - 0xC000];
    if (a < 0xF000) return bankRom[a - 0xE000];
    return DAIReadIO(a);
}

/**
 * @brief      Write memory, as the CPU does (ROM writes are lost).
 */
static inline void _Write(uint16_t a,uint8_t d) {
    if (a < 0xC000) ram[a] = d;
    else if (a >= 0xF000) DAIWriteIO(a,d);
}

//
//      Fetching an instruction : the ROM's waits for a key are noticed, the line input's
//      and the monitor's (ready), the editor's and the tape's wait for a space (the typing's pace) ; and the tape's traps, in the fixed
//      ROM's cassette code (dai_tape.c), done there and a ret run instead.
//
#define TRAPS_FROM  (DAI_SYM_TapeMotorOn)
#define TRAPS_TO    (DAI_SYM_Delay)

static inline uint8_t _Fetch(uint16_t a) {
    if (a >= TRAPS_FROM && a <= TRAPS_TO && DAITapeTrap(a)) return 0xC9;           // ret
    if (a == DAI_SYM_InputLine20) inputSeen = waitSeen = true;
    if ((a == DAI_SYM_RunEditAll10 || a == DAI_SYM_RunEditGo10) && DAIGetBank() == DAI_SYM_RunEditAll10_BANK) waitSeen = true;
    if (a == DAI_SYM_WaitForSpace) waitSeen = true;
    if (a == DAI_SYM_UtilityScanKeyboard && DAIGetBank() == DAI_SYM_UtilityScanKeyboard_BANK) inputSeen = waitSeen = true;
    return _Read(a);
}

#define CPU_READ8(a)        _Read(a)
#define CPU_FETCH8(a)       _Fetch(a)
#define CPU_WRITE8(a,d)     _Write(a,d)
#define CPU_PEEK8(a)        (((a) < 0xF000 || ((a) >> 8) == 0xF8) ? _Read(a) : 0xFF)   // Memory, and the stack RAM : not I/O
#define CPU_INTERRUPT_ACK() TICCAcknowledge()
#include "cpu_execute.h"

/**
 * @brief      The CPU's cycles since the reset, exactly : the instructions of the line being
 *             run too (totalCycles adds them only at its end). The 8253 counts by it.
 */
uint64_t DAICycles(void) {
    return cpu8080.totalCycles + _cpuCycles;
}

#ifdef CPU_DEBUGGER
/**
 * @brief      The debugger's line about the machine : the ROM bank, and the reset mapping.
 */
static const char *_DebuggerInfo(void) {
    static char text[24];
    snprintf(text,sizeof(text),"Bank %d%s",DAIGetBank(),resetMapping ? " Reset" : "");
    return text;
}
#endif

/**
 * @brief      Set up the machine.
 *
 * @param      fixedRom   The fixed ROM, 8K (rom-source/fixed.bin)
 * @param      banks      Banks 0 to 3, 4K each (bank0.bin to bank3.bin)
 * @param      charRom    The character ROM, 4K (documents/character.bin)
 *
 * @return     true
 */
bool DAIInitialise(const uint8_t *fixed,const uint8_t *const banks[4],const uint8_t *charRom) {
    memcpy(fixedRom,fixed,DAI_ROM_FIXED_SIZE);
    for (int i = 0;i < 4;i++) memcpy(bankRoms + i * DAI_ROM_BANK_SIZE,banks[i],DAI_ROM_BANK_SIZE);
    DAIVideoInitialise(ram,charRom);
    DAISoundInitialise();
    DAIReset();
    #ifdef CPU_DEBUGGER
    DBGSetInfo(_DebuggerInfo);
    DBGSetReset(DAIReset);
    #endif
    return true;
}

/**
 * @brief      Reset, as at power on : RAM cleared.
 */
void DAIReset(void) {
    memset(ram,0,sizeof(ram));
    TICCReset();
    DAIResetIO();
    DAIKeyboardReset();
    DAITypeReset();
    DAISetBank(0);
    resetMapping = true;
    overshoot = 0;
    framesSinceInput = framesSinceWait = 1000;
    CPUReset();
}

/**
 * @brief      Choose the ROM bank at $E000 (from $FD06).
 */
void DAISetBank(int n) {
    bank = n & 3;
    bankRom = bankRoms + bank * DAI_ROM_BANK_SIZE;
}

/**
 * @brief      Another fixed ROM ($C000-$DFFF) : the DAI should be reset after.
 */
void DAISetFixedRom(const uint8_t *fixed) {
    memcpy(fixedRom,fixed,DAI_ROM_FIXED_SIZE);
}

/**
 * @brief      Another character ROM : the screen is drawn again with it.
 */
void DAISetCharRom(const uint8_t *chars) {
    DAIVideoSetCharRom(chars);
}

const uint8_t *DAIGetCharRom(void) {
    return DAIVideoGetCharRom();
}

int DAIGetBank(void) {
    return bank;
}

uint8_t *DAIGetRAM(void) {
    return ram;
}

uint8_t DAIRead(uint16_t address) {
    if (address < 0xC000) return ram[address];                                      // (Not through the reset mapping.)
    if (address < 0xE000) return fixedRom[address - 0xC000];
    if (address < 0xF000) return bankRom[address - 0xE000];
    return DAIReadIO(address);
}

void DAIWrite(uint16_t address,uint8_t data) {
    _Write(address,data);
}

/**
 * @brief      Run a frame : 312 lines, each 128 cycles and a count of the timers.
 */
static uint64_t cpuTime,videoTime,frameTime,timedFrames;                          // For DAIGetTimes

void DAIRunFrame(void) {
    uint64_t start = COMClockMicroseconds(),t0,t1;
    DAIKeyboardUpdate();
    DAIPaddleUpdate();
    DAITypeUpdate();
    DAIVideoStartFrame();
    for (int line = 0;line < DAI_FRAME_LINES;line++) {
        TICCSetIN7(DAIVideoBlanking(line));                                         // IN7 : the page blanking signal
        int cycles = DAI_LINE_CYCLES - overshoot;
        t0 = COMClockMicroseconds();
        overshoot = (cycles > 0) ? CPUExecute(cycles) - cycles : -cycles;
        TICCTick();
        t1 = COMClockMicroseconds();
        DAIVideoLine(line);
        cpuTime += t1 - t0;videoTime += COMClockMicroseconds() - t1;
    }
    DAIVideoEndFrame();
    frameTime += COMClockMicroseconds() - start;timedFrames++;
    framesSinceInput = inputSeen ? 0 : framesSinceInput + 1;
    framesSinceWait = waitSeen ? 0 : framesSinceWait + 1;
    inputSeen = waitSeen = false;
}

/**
 * @brief      Where the time has gone since the last call, in microseconds : the CPU (and
 *             the TICC), the video's lines, and the whole of DAIRunFrame, and the frames run.
 */
void DAIGetTimes(uint64_t *cpu,uint64_t *video,uint64_t *frame,uint64_t *frames) {
    *cpu = cpuTime;*video = videoTime;*frame = frameTime;*frames = timedFrames;
    cpuTime = videoTime = frameTime = timedFrames = 0;
}

/**
 * @brief      Ready : BASIC (or a program's INPUT) waiting for a line from the keyboard,
 *             in the last two frames, and nothing being typed.
 */
bool DAIIsReady(void) {
    return DAIIsWaitingForLine() && !DAIIsTyping();
}

/**
 * @brief      The line input's wait for a key has run in the last two frames.
 */
bool DAIIsWaitingForLine(void) {
    return framesSinceInput <= 2;
}

/**
 * @brief      The ROM has waited for a key (the line input, the editor) in the last two
 *             frames.
 */
bool DAIIsWaitingForKey(void) {
    return framesSinceWait <= 2;
}
