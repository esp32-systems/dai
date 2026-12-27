// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      floppy_card.c
//      Purpose :   The DAI Floppy Disk Drive's controller card : an 8085, running its own ROM.
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The card has an 8085, a ROM, 4K of RAM, a WD2797 and an 8255, which is wired straight to the DAI's
//      own, port to port (the DCE bus). The DAI sends it commands, and it does the rest. It has no ports :
//
//          $0000   the ROM
//          $8000   RAM, 2K
//          $A000   RAM, 2K
//          $C000   the 8255 : A, B, C and control
//          $D000   written : bit 0 the motor, 2 double density, 3 single, 5 drive 1, 6 drive 0
//          $E000   the WD2797
//          $F000   the WD2797 too, but the 8085 waits until it wants a byte, or has finished
//
//      Its interrupts : RST 5.5 is the WD2797's, and RST 7.5 a clock, which times the motor. The ROM shows
//      all of that. It doesn't show how fast the clock is, so TICK_US is a guess, from what is counted by
//      it : 16 until the motor is up to speed, and 200 until it is turned off, or given up on.
//
//      The 8085 is the 8080's emulator, with RIM, SIM and those interrupts here. A few of its instructions
//      take a cycle or two more or less than an 8080's, which nothing depends on.
//
//      It runs when the DAI looks at the port, or a line of the display is over, up to that time. When it
//      only waits for the DAI, it isn't run.
//

#include <stdio.h>
#include <string.h>
#include "floppy_local.h"
#include "cpu_module.h"

FDC floppyFDC;

#define CYCLES_PER_US   (FLP_CLOCK / 1000000)
#define TICK_US         (20000)
#define DAI_TIMES       (2)                                                         // Its cycles, in one of the DAI's
#define BUSY_US         (100000)
#define POLLS_ASLEEP    (500)                                                       // Reads of the ports with nothing changing

enum { LATCH_MOTOR = 0x01,LATCH_DOUBLE = 0x04,LATCH_DRIVE1 = 0x20,LATCH_DRIVE0 = 0x40 };
enum { MASK_55 = 1,MASK_65 = 2,MASK_75 = 4 };

typedef struct { uint8_t control,out[3]; } PPI;                                     // An 8255, in its mode 0

static const uint8_t *cardRom = NULL;
static uint8_t low[0x800],high[0x800];                                              // The RAM
static PPI dai,card;                                                                // Each end's 8255
static uint8_t latch,masks;
static bool isOn = false,isStuck,tickPending;
static uint64_t cardCycles,nextTick;                                                // Its own, and the clock's next
static int polls;                                                                   // Since anything changed

// *******************************************************************************************
//
//                                      The two 8255s
//
// *******************************************************************************************

static uint8_t _Drives(const PPI *p,int port) {                                     // Which bits it puts out
    if (port == 0) return (p->control & 0x10) ? 0 : 0xFF;
    if (port == 1) return (p->control & 0x02) ? 0 : 0xFF;
    return ((p->control & 0x08) ? 0 : 0xF0) | ((p->control & 0x01) ? 0 : 0x0F);
}

/**
 * @brief      What an 8255 reads. A line that neither end puts out is taken to be 0 : the DAI's ROM would find a
 *             disk drive that isn't ready if one were 1.
 */
static uint8_t _ReadPPI(const PPI *p,const PPI *other,int port) {
    if (port == 3) return 0xFF;
    const uint8_t mine = _Drives(p,port);
    return (p->out[port] & mine) | (other->out[port] & _Drives(other,port) & ~mine);
}

static void _WritePPI(PPI *p,int port,uint8_t d) {
    if (port < 3) p->out[port] = d;
    else if (d & 0x80) { p->control = d;memset(p->out,0,sizeof(p->out)); }          // (Which clears them.)
    else {
        const uint8_t bit = 1 << ((d >> 1) & 7);                                    // Set or clear a bit of C
        p->out[2] = (d & 1) ? p->out[2] | bit : p->out[2] & ~bit;
    }
}

static void _ResetPPI(PPI *p) { memset(p,0,sizeof(*p));p->control = 0x9B; }         // All inputs

// *******************************************************************************************
//
//                                         The card
//
// *******************************************************************************************

static int _cpuCycles;                                                              // (cpu_execute.h's)

static inline int64_t _Now(void) { return (int64_t)((cardCycles + _cpuCycles) / CYCLES_PER_US); }

static void _SetLatch(uint8_t d) {
    latch = d;
    floppyFDC.drive = (d & LATCH_DRIVE0) ? 0 : (d & LATCH_DRIVE1) ? 1 : 2;          // (There is nothing in 2.)
    floppyFDC.isSingle = !(d & LATCH_DOUBLE);
}

/**
 * @brief      The 8085 is held until the WD2797 wants a byte, or has finished.
 */
static void _WaitForByte(void) {
    FDCRun(&floppyFDC,_Now());
    while (!floppyFDC.request && !floppyFDC.interrupt) {
        if (!FDCIsBusy(&floppyFDC)) { isStuck = true;return; } // It never will.
        const int64_t late = FDCNext(&floppyFDC) - _Now();
        if (late > 0) _cpuCycles += late * CYCLES_PER_US;
        FDCRun(&floppyFDC,_Now());
    }
}

static uint8_t _Read(uint16_t a) {
    switch (a >> 12) {
        case 0x0: case 0x1: return cardRom[a & (FLP_ROM_SIZE - 1)];
        case 0x8: case 0x9: return low[a & 0x7FF];
        case 0xA: case 0xB: return high[a & 0x7FF];
        case 0xC: polls++;return _ReadPPI(&card,&dai,a & 3);
        case 0xE: return FDCRead(&floppyFDC,a & 3,_Now());
        case 0xF: _WaitForByte();return FDCRead(&floppyFDC,a & 3,_Now());
    }
    return 0xFF;
}

static void _Write(uint16_t a,uint8_t d) {
    switch (a >> 12) {
        case 0x8: case 0x9: low[a & 0x7FF] = d;break;
        case 0xA: case 0xB: high[a & 0x7FF] = d;break;
        case 0xC: polls = 0;_WritePPI(&card,a & 3,d);break;
        case 0xD: polls = 0;_SetLatch(d);break;
        case 0xF: _WaitForByte(); __attribute__((fallthrough));
        case 0xE: polls = 0;FDCWrite(&floppyFDC,a & 3,d,_Now());break;
    }
}

//
//      The 8080's emulator again, with its own state.
//
static CPU8080STATE cpu8085;
#define cpu8080                     cpu8085
#define CPUReset                    FLPResetCPU
#define CPUExecute                  FLPExecuteCPU
#undef CPU_DEBUGGER
#define CPU_READ8(a)                _Read(a)
#define CPU_WRITE8(a,d)             _Write(a,d)
#include "cpu_execute.h"

static uint8_t _RIM(void) {                                                         // Bit 7 is the drive being ready, for a later ROM
    const bool isReady = floppyFDC.disk[floppyFDC.drive].data != NULL;
    return (isReady ? 0x80 : 0) | (tickPending ? 0x40 : 0) | (floppyFDC.interrupt ? 0x10 : 0) | (cpu8085.iff ? 8 : 0) | masks;
}

static void _SIM(uint8_t a) {
    if (a & 0x08) masks = a & 7;
    if (a & 0x10) tickPending = false;
}

static void _Interrupt(uint16_t address) {
    cpu8085.iff = cpu8085.halted = false;polls = 0;
    _Push(cpu8085.pc);cpu8085.pc = address;CYC(12);
}

static void _Run(uint64_t to) {
    while (cardCycles < to) {
        _cpuCycles = 0;
        const int64_t now = _Now();
        if (cardCycles >= nextTick) { nextTick += TICK_US * CYCLES_PER_US;tickPending = true; }
        if (now >= FDCNext(&floppyFDC)) FDCRun(&floppyFDC,now);
        if (isStuck) { cardCycles = to;return; }
        if (cpu8085.eiPending) cpu8085.eiPending = false;
        else if (cpu8085.iff && tickPending && !(masks & MASK_75)) { tickPending = false;_Interrupt(0x3C); }
        else if (cpu8085.iff && floppyFDC.interrupt && !(masks & MASK_55)) _Interrupt(0x2C);
        if (cpu8085.halted) CYC(4);
        else {
            const uint8_t opcode = _F8();
            if (opcode == 0x20) { cpu8085.a = _RIM();CYC(4); }
            else if (opcode == 0x30) { _SIM(cpu8085.a);CYC(4); }
            else _CPUExecuteOpcode(opcode);
        }
        cardCycles += _cpuCycles;
    }
    _cpuCycles = 0;
}

// *******************************************************************************************
//
//                                      The DAI's end
//
// *******************************************************************************************

void FLPSetROM(const uint8_t *rom) { cardRom = rom; }
bool FLPHasROM(void) { return cardRom != NULL; }
bool FLPIsOn(void) { return isOn; }

/**
 * @return     true if a disk is being read or written, or was a tenth of a second ago : the card stops for a moment between
 *             sectors, as it and the DAI talk.
 */
bool FLPIsBusy(void) { return isOn && (FDCIsBusy(&floppyFDC) || (floppyFDC.used > 0 && _Now() - floppyFDC.used < BUSY_US)); }

static void _StartCard(void) {
    memset(low,0,sizeof(low));memset(high,0,sizeof(high));
    floppyFDC.is2797 = true;
    FDCReset(&floppyFDC);
    _ResetPPI(&card);
    _SetLatch(0);
    masks = 7;tickPending = isStuck = false;polls = 0;
    nextTick = cardCycles + TICK_US * CYCLES_PER_US;
    FLPResetCPU();
}

static bool _HasDisk(void) { return floppyFDC.disk[0].data != NULL || floppyFDC.disk[1].data != NULL; }

/**
 * @brief      Reset it, with the DAI, whose cycles start from 0 again.
 */
void FLPReset(void) {
    cardCycles = 0;
    _ResetPPI(&dai);
    isOn = cardRom != NULL && _HasDisk();
    if (isOn) _StartCard();
}

/**
 * @brief      A disk has gone in, or come out. The first turns the card on. It stays on until the DAI is reset.
 */
void FLPDiskChanged(void) {
    polls = 0;
    if (isOn || cardRom == NULL || !_HasDisk()) return;
    isOn = true;
    _StartCard();
}

static bool _IsAsleep(void) { return polls > POLLS_ASLEEP && !(latch & LATCH_MOTOR) && !FDCIsBusy(&floppyFDC); }

void FLPRunTo(uint64_t cycles) {
    const uint64_t to = cycles * DAI_TIMES;
    if (cardCycles >= to) return;
    if (!isOn || _IsAsleep()) { cardCycles = to;if (nextTick < to) nextTick = to; return; }
    _Run(to);
}

uint8_t FLPRead(int port,uint64_t cycles) {
    if (!isOn) return 0;                                                            // Nothing there
    FLPRunTo(cycles);
    return _ReadPPI(&dai,&card,port);
}

void FLPWrite(int port,uint8_t data,uint64_t cycles) {
    if (isOn) FLPRunTo(cycles);
    _WritePPI(&dai,port,data);
    polls = 0;
}

void FLPShowState(char *buffer,int size) {
    snprintf(buffer,size,"%d %d %04X %02X %d %d %02X%02X%02X %02X%02X%02X",isOn,isStuck,cpu8085.pc,latch,floppyFDC.head[0],floppyFDC.head[1],
             _ReadPPI(&card,&dai,0),_ReadPPI(&card,&dai,1),_ReadPPI(&card,&dai,2),dai.out[0],dai.out[1],dai.out[2]);
}
