// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The DAI Personal Computer.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Runs the DAI in real time, a frame every 50th of a second. In the runtime, these
//      options can be given too (as make run ARGS="...") :
//
//          -fast               Run flat out
//          -originalrom        The DAI's own fixed ROM, not the patched one (its start
//                              screen dark blue, "DAI Personal Computer" centred)
//          -originalfont       The DAI's own characters, not Carton's (documents/carton.h)
//          -load <tape>        A tape in the deck : a .dai (.bas .bin .tab), a composite
//                              (.dtp) or a directory, in the storage
//          -run <tape>         The same, then what starts it typed when BASIC is ready (its
//                              boot line, or LOAD and RUN for BASIC) ; flat out until then
//

#include "daipc.h"
#include "cpu_module.h"
#include "dai_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#include <string.h>

extern const uint8_t characterRom[],characterCartonRom[],fixedRom[],fixed_patchedRom[],bank0Rom[],bank1Rom[],bank2Rom[],bank3Rom[];   // bin2c.py
extern const uint32_t characterRom_size,characterCartonRom_size,fixedRom_size,fixed_patchedRom_size,bank0Rom_size,bank1Rom_size,bank2Rom_size,bank3Rom_size;

#define FRAME_US        (20000)                                                     // 50 frames a second

static bool fast = false;
static bool originalRom = false;
static bool originalFont = false;
static const char *tapeName = NULL;
static bool runTape = false;                                                        // -run : boot it
static int startState = 0;                                                          // 1 start key sent, 2 booted

/**
 * @brief      Read the command line (the runtime's ; the board has none).
 */
static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        if (strcmp(COMArgument(i),"-fast") == 0) fast = true;
        if (strcmp(COMArgument(i),"-originalrom") == 0) originalRom = true;
        if (strcmp(COMArgument(i),"-originalfont") == 0) originalFont = true;
        if (strcmp(COMArgument(i),"-load") == 0 && i + 1 < COMArgumentCount()) tapeName = COMArgument(++i);
        if (strcmp(COMArgument(i),"-run") == 0 && i + 1 < COMArgumentCount()) { tapeName = COMArgument(++i);runTape = true; }
    }
}

/**
 * @brief      -run : past the start screen, then the boot typed once BASIC is ready.
 *
 * @return     true while it is still to be done (the DAI is run flat out till then).
 */
static bool _Starting(void) {
    if (!runTape || startState == 2) return false;
    if (startState == 0) {                                                          // The start screen's key
        if (cpu8080.totalCycles > 2 * DAI_CLOCK) { DAITypeText((const uint8_t *)" ",1);startState = 1; }
        return true;
    }
    if (!DAIIsReady()) return true;
    char boot[256];
    if (DAITapeBootText(boot,sizeof(boot))) DAITypeText((const uint8_t *)boot,strlen(boot));
    else LOG("Nothing known to type to start the tape");
    startState = 2;
    return false;
}

/**
 * @brief      Run the DAI.
 *
 * @return     Never returns on the board.
 */
int MAINPROGRAM(void) {
    DSPInitialise();
    HIDInitialise();
    SNDInitialise();
    STGInitialise();
    _Options();
    if (characterRom_size != DAI_CHARROM_SIZE || characterCartonRom_size != DAI_CHARROM_SIZE || fixedRom_size != DAI_ROM_FIXED_SIZE || fixed_patchedRom_size != DAI_ROM_FIXED_SIZE || bank0Rom_size != DAI_ROM_BANK_SIZE || bank1Rom_size != DAI_ROM_BANK_SIZE || bank2Rom_size != DAI_ROM_BANK_SIZE || bank3Rom_size != DAI_ROM_BANK_SIZE) {
        LOG("The ROMs are not the right size");
        while (COMAppRunning()) COMUpdate();
        return 1;
    }
    const uint8_t *banks[4] = { bank0Rom,bank1Rom,bank2Rom,bank3Rom };
    DAIInitialise(originalRom ? fixedRom : fixed_patchedRom,banks,originalFont ? characterRom : characterCartonRom);
    #ifdef CPU_DEBUGGER
    DBGSetIdle(CTLUpdate);                                                          // control.py, while it is stopped
    #endif
    if (tapeName != NULL && !DAITapeInsert(tapeName)) LOG("No tape %s",tapeName);
    LOG("DAI running, 48K");
    uint64_t next = COMClockMicroseconds(),busy = 0,cycles = cpu8080.totalCycles,timed = next;
    uint32_t frames = 0;
    while (COMAppRunning()) {
        CTLUpdate();                                                                // Commands from the PC
        uint64_t now = COMClockMicroseconds();
        if (fast || _Starting()) next = now;                                        // Flat out : no waiting.
        if (now >= next && !CTLIsPaused()) {
            if (now - next > 10 * FRAME_US) next = now;                             // Too far behind : catch up.
            next += FRAME_US;
            DAIRunFrame();
            busy += COMClockMicroseconds() - now;
            if (++frames == 250) {                                                  // Every 5 seconds, how busy.
                uint64_t all = COMClockMicroseconds() - timed;
                uint64_t mhz100 = (cpu8080.totalCycles - cycles) * 100 / all;
                LOG("%u%% of the time running the DAI, the CPU at %u.%02uMHz, PC $%04X",
                    (unsigned)(busy * 100 / all),(unsigned)(mhz100 / 100),(unsigned)(mhz100 % 100),cpu8080.pc);
                cycles = cpu8080.totalCycles;timed = COMClockMicroseconds();
                frames = 0;busy = 0;
            }
        }
        COMUpdate();
    }
    return 0;
}
