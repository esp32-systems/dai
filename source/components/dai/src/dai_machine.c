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
#include "floppy_module.h"
#include "common_module.h"
#include "dai_symbols.h"

static uint8_t ram[DAI_RAM_SIZE];
static uint8_t fixedRom[DAI_ROM_FIXED_SIZE];                                        // (It can have changes : dai_roms.c)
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

//
//      The video shares the RAM (not the ROMs, the I/O or the stack's own RAM) : it reads in
//      one part of each group of eight clocks and the 8080 in the other, so the 8080 waits
//      for its turn. Two cycles is the average, measured : development/hardware.md.
//
#define RAM_WAIT(a)         (((a) < 0xC000) ? DAI_RAM_WAIT_CYCLES : 0)

static int _cpuCycles;                                                              // (cpu_execute.h's)

static inline uint8_t _CPURead(uint16_t a) { _cpuCycles += RAM_WAIT(a);return _Read(a); }
static inline uint8_t _CPUFetch(uint16_t a) { _cpuCycles += RAM_WAIT(a);return _Fetch(a); }
static inline void _CPUWrite(uint16_t a,uint8_t d) { _cpuCycles += RAM_WAIT(a);_Write(a,d); }

#define CPU_READ8(a)        _CPURead(a)
#define CPU_FETCH8(a)       _CPUFetch(a)
#define CPU_WRITE8(a,d)     _CPUWrite(a,d)
#define CPU_INTERRUPT_ACK() TICCAcknowledge()
#include "cpu_execute.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

/**
 * @brief      The CPU's cycles since the reset, exactly : the instructions of the line being
 *             run too (totalCycles adds them only at its end). The 8253 counts by it.
 */
uint64_t DAICycles(void) {
    return cpu8080.totalCycles + _cpuCycles;
}

/**
 * @brief      The debugger's fields about the machine : the ROM bank, and RST while the reset mapping is on.
 *
 * @param[in]  n       Which
 * @param      buffer  Its name, a tab, and its value ; or nothing
 */
void DAIGetDebugInfo(int n,char *buffer) {
    if (n == 0) sprintf(buffer,"BK\t%d%s",DAIGetBank(),resetMapping ? " RST" : "");
}

/**
 * @brief      Set up the machine, and start it. DAISetROMs() must have been called.
 */
void DAIInitialise(void) {
    DAIVideoInitialise(ram,DAIGetCharRom());
    DAISoundInitialise();
    DAIReset();
}

/**
 * @brief      Reset, as at power on. The RAM comes up in stripes of 64 bytes of 0 and 64 of
 *             $FF, about as its 4116s do : some games use RAM that nothing has written to.
 *             All 0 stops Dairunner, Asteroids and Bearing, and all $FF stops Phoenix.
 */
void DAIReset(void) {
    for (unsigned a = 0;a < sizeof(ram);a++) ram[a] = (a & 0x40) ? 0xFF : 0;
    TICCReset();
    FLPSave();
    DAIResetIO();
    DAIKeyboardReset();
    DAITypeReset();
    DAIBootStop();
    DAISetBank(0);
    resetMapping = true;
    overshoot = 0;
    framesSinceInput = framesSinceWait = 1000;
    CPUReset();
    FLPReset();
}

/**
 * @brief      Choose the ROM bank at $E000 (from $FD06).
 */
void DAISetBank(int n) {
    bank = n & 3;
    bankRom = bankRoms + bank * DAI_ROM_BANK_SIZE;
}

/**
 * @brief      Copy the fixed ROM ($C000-$DFFF) in.
 *
 * @return     Where it is, so it can be changed.
 */
uint8_t *DAISetFixedRom(const uint8_t *rom) {
    memcpy(fixedRom,rom,DAI_ROM_FIXED_SIZE);
    return fixedRom;
}

void DAISetBankRoms(const uint8_t *const banks[4]) {
    for (int i = 0;i < 4;i++) memcpy(bankRoms + i * DAI_ROM_BANK_SIZE,banks[i],DAI_ROM_BANK_SIZE);
}

int DAIGetBank(void) {
    return bank;
}

uint8_t *DAIGetRAM(void) {
    return ram;
}

/**
 * @brief      Read memory for the debugger : nothing else happens. I/O, but the stack's RAM, is $FF.
 */
uint8_t DAIPeek(uint16_t address) {
    return (address < 0xF000 || (address >> 8) == 0xF8) ? DAIRead(address) : 0xFF;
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

uint64_t daiTimeCPU = 0,daiTimeVideo = 0,daiTimeOther = 0;

/**
 * @brief      Run a frame : 312 lines, each 128 cycles and a count of the timers.
 *
 * @param[in]  draw  false : the picture isn't drawn (the machine is the same)
 */
void DAIRunFrame(bool draw) {
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    const uint64_t start = COMClockMicroseconds();
    uint64_t cpu = 0,video = 0,before,after;
    DAIKeyboardUpdate();
    DAIPaddleUpdate();
    DAITypeUpdate();
    DAIVideoStartFrame(draw);
    for (int line = 0;line < DAI_FRAME_LINES;line++) {
        TICCSetIN7(DAIVideoBlanking(line));                                         // IN7 : the page blanking signal
        const int cycles = DAI_LINE_CYCLES - overshoot;
        before = COMClockMicroseconds();
        overshoot = (cycles > 0) ? CPUExecute(cycles) - cycles : -cycles;
        TICCTick();
        FLPRunTo(cpu8080.totalCycles);                                              // (DAICycles() has this line twice until the next.)
        after = COMClockMicroseconds();
        DAIVideoLine(line);
        cpu += after - before;video += COMClockMicroseconds() - after;
    }
    DAIVideoEndFrame();
    FLPUpdate();
    daiTimeCPU += cpu;daiTimeVideo += video;
    daiTimeOther += COMClockMicroseconds() - start - cpu - video;
    framesSinceInput = inputSeen ? 0 : framesSinceInput + 1;
    framesSinceWait = waitSeen ? 0 : framesSinceWait + 1;
    inputSeen = waitSeen = false;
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
