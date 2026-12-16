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
//      Runs the DAI in real time, a frame every 50th of a second. F12 is the tape menu, F8
//      the tape popup (dai_tapemenu.c), F10 the debugger, and F11, held, runs it flat out
//      (warp). The menu's choices are kept in dai.cfg ; these options, in the runtime (as
//      make run ARGS="..."), are used over it :
//
//          -speed 2|4|16|unlimited The 8080 at 2MHz (the DAI's), 4MHz, 16MHz, or flat out
//          -fast                   The same as -speed unlimited
//          -originalrom            The DAI's own fixed ROM, not the patched one (its start
//                                  screen dark blue, "DAI Personal Computer" centred)
//          -originalfont           The DAI's own characters, not Carton's (documents/carton.h)
//          -load <tape>            A tape in the deck : a .dai (.bas .bin .tab), a composite
//                                  (.dtp) or a directory, in the storage
//          -run <tape>             The same, then what starts it typed when BASIC is ready (its
//                                  boot line, or LOAD:RUN for BASIC)
//          -type <text>            Typed when BASIC is ready (after -run's boot) : \n is RETURN
//
//      -load, -run and -type press SPACE at the start screen, and run flat out until BASIC
//      is ready and the typing is done. The DAI is also run flat out while the tape's motor
//      runs.
//

#include "daipc.h"
#include "cpu_module.h"
#include "dai_module.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#include <string.h>

extern const uint8_t characterRom[],characterCartonRom[],fixedRom[],fixed_patchedRom[],bank0Rom[],bank1Rom[],bank2Rom[],bank3Rom[];   // bin2c.py
extern const uint32_t characterRom_size,characterCartonRom_size,fixedRom_size,fixed_patchedRom_size,bank0Rom_size,bank1Rom_size,bank2Rom_size,bank3Rom_size;

#define FRAME_US        (20000)                                                     // 50 frames a second

static const char *tapeName = NULL;
static bool runTape = false;                                                        // -run : boot it
static const char *typeText = NULL;                                                 // -type

/**
 * @brief      Read the command line (the runtime's ; the board has none), over dai.cfg.
 */
static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        const char *a = COMArgument(i);
        bool more = i + 1 < COMArgumentCount();
        if (strcmp(a,"-fast") == 0) daiConfig.speed = DAI_SPEED_UNLIMITED;
        if (strcmp(a,"-speed") == 0 && more) {
            int speed = DAISpeedFromName(COMArgument(++i));
            if (speed >= 0) daiConfig.speed = speed; else LOG("-speed : 2, 4, 16 or unlimited");
        }
        if (strcmp(a,"-originalrom") == 0) daiConfig.originalRom = true;
        if (strcmp(a,"-originalfont") == 0) daiConfig.originalFont = true;
        if (strcmp(a,"-load") == 0 && more) tapeName = COMArgument(++i);
        if (strcmp(a,"-run") == 0 && more) { tapeName = COMArgument(++i);runTape = true; }
        if (strcmp(a,"-type") == 0 && more) typeText = COMArgument(++i);
    }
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
    DAIConfigLoad();
    _Options();
    if (characterRom_size != DAI_CHARROM_SIZE || characterCartonRom_size != DAI_CHARROM_SIZE || fixedRom_size != DAI_ROM_FIXED_SIZE || fixed_patchedRom_size != DAI_ROM_FIXED_SIZE || bank0Rom_size != DAI_ROM_BANK_SIZE || bank1Rom_size != DAI_ROM_BANK_SIZE || bank2Rom_size != DAI_ROM_BANK_SIZE || bank3Rom_size != DAI_ROM_BANK_SIZE) {
        LOG("The ROMs are not the right size");
        while (COMAppRunning()) COMUpdate();
        return 1;
    }
    const uint8_t *banks[4] = { bank0Rom,bank1Rom,bank2Rom,bank3Rom };
    DAIInitialise(daiConfig.originalRom ? fixedRom : fixed_patchedRom,banks,daiConfig.originalFont ? characterRom : characterCartonRom);
    DAITapeMenuSetRoms(fixedRom,fixed_patchedRom,characterRom,characterCartonRom);
    #ifdef CPU_DEBUGGER
    DBGSetIdle(CTLUpdate);                                                          // control.py, while it is stopped
    #endif
    if (tapeName != NULL) {                                                         // The command line's tape,
        if (!DAITapeInsert(tapeName)) LOG("No tape %s",tapeName);
    } else if (daiConfig.tape[0] != '\0') {                                         // else dai.cfg's, where it was.
        if (DAITapeInsert(daiConfig.tape)) DAITapeSetPosition(daiConfig.position);
    }
    if (tapeName != NULL || typeText != NULL) DAIBootStart(runTape,typeText);
    LOG("DAI running, 48K");
    uint64_t next = COMClockMicroseconds(),busy = 0,cycles = cpu8080.totalCycles,timed = next;
    uint32_t frames = 0;
    while (COMAppRunning()) {
        CTLUpdate();                                                                // Commands from the PC
        uint64_t now = COMClockMicroseconds();
        if (DAITapeMenuUpdate()) { COMUpdate();next = now;continue; }               // The menu open : the DAI stopped.
        bool flatOut = daiConfig.speed == DAI_SPEED_UNLIMITED || DAIBootIsStarting() || DAITapeMotor() ||
                                                                KBDIsUSBKeyDown(KEY_F11);           // F11 held : warp
        if (flatOut) next = now;                                                    // Flat out : no waiting.
        if (now >= next && !CTLIsPaused()) {
            if (now - next > 10 * FRAME_US) next = now;                             // Too far behind : catch up.
            next += FRAME_US;
            DAIBootUpdate();
            DAIRunFrame();
            for (int n = 1;!flatOut && n < DAISpeedFrames(daiConfig.speed);n++) DAIRunFrame();  // 4MHz, 16MHz : more in one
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
