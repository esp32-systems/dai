// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The DAI Personal Computer emulator
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Runs the DAI in real time, a frame (a 50th of a second) at a time. Scroll Lock stops it, in the
//      debugger (the runtime's -debug starts it stopped), and Print Screen opens the menu. In the runtime
//      the options in help.txt can be given.
//

#include "daipc.h"
#include "cpu_module.h"
#include "dai_module.h"
#include "floppy_module.h"
#include "storage_module.h"
#include "input.h"
#include "menu.h"
#include "roms_module.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

static ROMFILE romFiles[] = {                                                       // In /systems/roms/dai
    { "fixed.rom",DAI_ROM_FIXED_SIZE,NULL },
    { "bank0.rom",DAI_ROM_BANK_SIZE,NULL },
    { "bank1.rom",DAI_ROM_BANK_SIZE,NULL },
    { "bank2.rom",DAI_ROM_BANK_SIZE,NULL },
    { "bank3.rom",DAI_ROM_BANK_SIZE,NULL },
    { "character.rom",DAI_CHARROM_SIZE,NULL },
    { NULL,0,NULL }
};

static ROMFILE diskRom[] = { { "disk.rom",FLP_ROM_SIZE,NULL },{ NULL,0,NULL } };     // The same, but it needn't be there

static const char *tapeOption = NULL,*typeOption = NULL,*screenshot = NULL,*dumpFile = NULL;
static int framesOption = 0,speedOption = -1;
static bool runOption = false;

/**
 * @brief      Read the command line (the runtime's ; the board has none), over the settings.
 */
static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        char *option = COMArgument(i),*value = COMArgument(i + 1);
        if (strcmp(option,"-originalrom") == 0) DAISetOwnRom(true);
        if (strcmp(option,"-originalfont") == 0) DAISetOwnFont(true);
        if (strcmp(option,"-realdisks") == 0) DAISetFastDisks(false);
        if (strcmp(option,"-run") == 0) runOption = true;
        if (value == NULL) continue;
        if (strcmp(option,"-load") == 0) tapeOption = value;
        if ((strcmp(option,"-disk") == 0 || strcmp(option,"-disk1") == 0) && !FLPInsert(option[5] == '1',strcmp(value,"-") == 0 ? "" : value)) LOG("No disk %s",value);
        if (strcmp(option,"-type") == 0) typeOption = value;
        if (strcmp(option,"-speed") == 0) speedOption = (strcasecmp(value,"max") == 0) ? 0 : atoi(value);
        if (strcmp(option,"-frames") == 0) framesOption = atoi(value);
        if (strcmp(option,"-screenshot") == 0) screenshot = value;
        if (strcmp(option,"-dump") == 0) dumpFile = value;
    }
}

/**
 * @brief      Save the display, for -screenshot : a PPM file, red, green and blue bytes (the
 *             frame buffer is blue, green, red).
 *
 * @return     false if it can't be.
 */
static bool _SavePicture(void) {
    FILE *f = fopen(screenshot,"wb");
    if (f == NULL) { LOG("Can't write %s",screenshot);return false; }
    fprintf(f,"P6\n%d %d\n255\n",DSP_WIDTH,DSP_HEIGHT);
    const uint8_t *p = DSPGetFrameBuffer();
    for (int i = 0;i < DSP_WIDTH * DSP_HEIGHT;i++,p += 3) { fputc(p[2],f);fputc(p[1],f);fputc(p[0],f); }
    return fclose(f) == 0;
}

/**
 * @brief      Save memory, for -dump : the RAM, the stack's, and a line of text about the rest.
 *
 * @return     false if it can't be.
 */
static bool _SaveMemory(void) {
    FILE *f = fopen(dumpFile,"wb");
    if (f == NULL) { LOG("Can't write %s",dumpFile);return false; }
    fwrite(DAIGetRAM(),1,DAI_RAM_SIZE,f);
    for (int a = 0xF800;a < 0xF900;a++) fputc(DAIPeek(a),f);
    uint32_t hertz[3];
    int volume[4];
    DAISoundState(hertz,volume);
    fprintf(f,"%02X%02X %02X%02X %02X%02X %02X%02X %04X %04X %d bank %d cycles %llu ",cpu8080.a,cpu8080.f,cpu8080.b,cpu8080.c,
            cpu8080.d,cpu8080.e,cpu8080.h,cpu8080.l,cpu8080.sp,cpu8080.pc,cpu8080.iff,DAIGetBank(),(unsigned long long)cpu8080.totalCycles);
    fprintf(f,"sound %u %u %u %d %d %d %d tape %d\n",(unsigned)hertz[0],(unsigned)hertz[1],(unsigned)hertz[2],
            volume[0],volume[1],volume[2],volume[3],DAITapePosition());
    return fclose(f) == 0;
}

/**
 * @return     true if the disk drives' ROM is there, and is the right size.
 */
static bool _IsDiskROM(void) {
    FSOBJECTINFO info;
    if (STGIsAvailable() && FSStatus(STG_ROMS "dai/disk.rom",&info) == 0) return info.size == FLP_ROM_SIZE;
    #ifdef RUNTIME
    char path[1024];
    snprintf(path,sizeof(path),"%sroms/dai/disk.rom",SYSProgramDirectory());        // (As ROMLoad() looks)
    FILE *f = fopen(path,"rb");
    if (f == NULL) return false;
    fseek(f,0,SEEK_END);
    const bool ok = ftell(f) == FLP_ROM_SIZE;
    fclose(f);
    return ok;
    #else
    return false;
    #endif
}

/**
 * @brief      Get its ROMs, from the storage : it waits until they are all there.
 *
 * @return     false if they never will be, or it is being closed.
 */
static bool _LoadROMs(void) {
    CTLSetWaiting(true);
    if (!ROMLoad("dai",romFiles,CTLUpdate)) return false;
    CTLSetWaiting(false);
    if (_IsDiskROM() && ROMLoad("dai",diskRom,CTLUpdate)) FLPSetROM(diskRom[0].data);
    return true;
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
    if (!_LoadROMs()) return 1;
    static const CTLMENU menu = { MEN_ROWS,MEN_COLUMNS,MENIsOpen,MENGetSelected,MENGetText };
    CTLSetMenu(&menu);INPInitialise();
    const uint8_t *banks[4] = { romFiles[1].data,romFiles[2].data,romFiles[3].data,romFiles[4].data };
    DAISetROMs(romFiles[0].data,banks,romFiles[5].data);
    SETLoad();
    _Options();
    DAIInitialise();
    if (speedOption >= 0) DAISetSpeed(speedOption);
    if (tapeOption != NULL && !DAITapeInsert(tapeOption)) LOG("No tape %s",tapeOption);
    if (tapeOption != NULL || typeOption != NULL) DAIBootStart(runOption,typeOption);
    #ifdef CPU_DEBUGGER
    DBGSetMachine(DAIPeek,DAIGetDebugInfo,DAIReset);
    DBGSetIdle(CTLUpdate);                                                          // Commands work in the debugger too.
    #endif
    LOG("DAI Personal Computer : Print Screen the menu, Scroll Lock the debugger");
    DAIStartClock();
    while (COMAppRunning()) {
        CTLUpdate();                                                                // Commands from control.py
        if (MENUpdate()) { COMUpdate();continue; }                                  // It is open : the DAI is stopped
        INPUpdate();
        const int next = DAIGetFrameCount() + 1;
        if (framesOption > 0 && next >= framesOption) DAIDrawNextFrame();
        const bool frame = DAIUpdate();
        if (frame && framesOption > 0 && next >= framesOption) break;
        COMUpdate();
    }
    FLPSave();
    if (screenshot != NULL && !_SavePicture()) return 1;
    if (dumpFile != NULL && !_SaveMemory()) return 1;
    return 0;
}
