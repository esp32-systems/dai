// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      settings.c
//      Purpose :   Keeps the menu's settings in a file on the storage.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The file is dai.cfg : a line for each, its name and a number. A line that isn't known,
//      or a number that can't be, is ignored. It is written when the menu closes, if something was
//      changed. The command line's options are used after it is read, and aren't kept.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menu.h"
#include "dai_module.h"
#include "storage_module.h"
#include "floppy_module.h"

#ifdef RUNTIME
#define FILE_NAME       "/dai.cfg"
#else
#define FILE_NAME       "/software/dai/dai.cfg"                                     // The rest of the card is for other things.
#endif
#define FILE_SIZE       (1024)                                                      // The most that is read

static int _GetOwnRom(void) { return DAIHasOwnRom(); }
static void _SetOwnRom(int on) { DAISetOwnRom(on != 0); }
static int _GetOwnFont(void) { return DAIHasOwnFont(); }
static void _SetOwnFont(int on) { DAISetOwnFont(on != 0); }

static int _GetFastDisks(void) { return DAIHasFastDisks(); }
static void _SetFastDisks(int on) { DAISetFastDisks(on != 0); }

static const struct {
    const char *name;
    int low,high;                                                                   // What it can be
    int (*get)(void);
    void (*set)(int value);
} settings[] = {
    { "ownrom",0,1,_GetOwnRom,_SetOwnRom },                                         // The DAI's own start screen
    { "ownfont",0,1,_GetOwnFont,_SetOwnFont },                                      // and characters
    { "fastdisks",0,1,_GetFastDisks,_SetFastDisks },                                // Flat out while a disk is used
    { "speed",0,DAI_MAX_SPEED,DAIGetSpeed,DAISetSpeed }                          // Times real speed, 0 for flat out
};

#define SETTINGS        ((int)(sizeof(settings) / sizeof(settings[0])))

/**
 * @brief      Read the settings, if there are any. The storage must have been started.
 */
void SETLoad(void) {
    char data[FILE_SIZE+1],name[16];
    int value;
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_READ) : -1;
    if (h < 0) return;
    int32_t size = FSRead(h,data,FILE_SIZE);
    FSClose(h);
    data[size < 0 ? 0 : size] = '\0';
    for (char *line = strtok(data,"\r\n");line != NULL;line = strtok(NULL,"\r\n")) {
        if (strncmp(line,"tape ",5) == 0) { DAITapeInsert(line + 5);continue; }     // The one that was in,
        if (strncmp(line,"disk",4) == 0 && (line[4] == '0' || line[4] == '1') && line[5] == ' ') { FLPInsert(line[4] - '0',line + 6);continue; }
        if (sscanf(line,"%15s %d",name,&value) != 2) continue;
        if (strcmp(name,"position") == 0) DAITapeSetPosition(value);                // and where (this comes after it)
        for (int i = 0;i < SETTINGS;i++) {
            if (strcmp(name,settings[i].name) == 0 && value >= settings[i].low && value <= settings[i].high) settings[i].set(value);
        }
    }
}

/**
 * @brief      Write the settings.
 *
 * @return     false if they can't be.
 */
bool SETSave(void) {
    char data[FILE_SIZE];
    int size = 0;
    for (int i = 0;i < SETTINGS;i++) size += snprintf(data + size,sizeof(data) - size,"%s %d\n",settings[i].name,settings[i].get());
    if (DAITapeKind() != DAI_TAPE_NONE) size += snprintf(data + size,sizeof(data) - size,"tape %s\nposition %d\n",DAITapeName(),DAITapePosition());
    for (int i = 0;i < FLP_DRIVES;i++) if (FLPName(i)[0] != '\0') size += snprintf(data + size,sizeof(data) - size,"disk%d %s\n",i,FLPName(i));
    #ifndef RUNTIME
    if (STGIsAvailable()) FSCreateDirectory("/software"),FSCreateDirectory("/software/dai");
    #endif
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_WRITE | FSMODE_CREATE) : -1;
    if (h < 0) return false;
    bool ok = FSWrite(h,data,size) == size;
    return FSClose(h) >= 0 && ok;
}
