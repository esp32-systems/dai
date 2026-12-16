// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_config.c
//      Purpose :   dai.cfg : the tape menu's choices, kept on the storage.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      dai.cfg is text, a setting a line, written by the tape menu whenever one is changed :
//
//          speed 2                 2, 4, 16 (MHz) or unlimited (flat out)
//          rom patched             patched or original (the DAI's own fixed ROM)
//          font carton             carton or original (the DAI's own characters)
//          tape games/x/x.dtp      What is in the deck : a tape file or a directory
//          position 0              and the record it is before (a line not there : empty,
//                                  at the start)
//
//      Lines it doesn't know are ignored. The command line's options are used over it.
//

#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <stdio.h>
#include "dai_module.h"
#include "storage_module.h"

#define CONFIG_FILE     "dai.cfg"
#define CONFIG_MAX      (1024)                                                      // The file, at most

DAICONFIG daiConfig;                                                                // 0 : 2MHz, patched, Carton, empty

static const char *speedNames[DAI_SPEEDS] = { "2","4","16","unlimited" };

int DAISpeedFromName(const char *name) {
    for (int i = 0;i < DAI_SPEEDS;i++) if (strcasecmp(name,speedNames[i]) == 0) return i;
    if (strcasecmp(name,"2mhz") == 0) return DAI_SPEED_2MHZ;
    if (strcasecmp(name,"4mhz") == 0) return DAI_SPEED_4MHZ;
    if (strcasecmp(name,"16mhz") == 0) return DAI_SPEED_16MHZ;
    return -1;
}

/**
 * @brief      The DAI's frames run in each 50th of a second : 2MHz is one, 16MHz eight
 *             (unlimited : as many as can be, 0).
 */
int DAISpeedFrames(DAISPEED speed) {
    return (speed == DAI_SPEED_4MHZ) ? 2 : (speed == DAI_SPEED_16MHZ) ? 8 : (speed == DAI_SPEED_UNLIMITED) ? 0 : 1;
}

const char *DAISpeedName(DAISPEED speed) {
    return speedNames[(speed >= 0 && speed < DAI_SPEEDS) ? speed : 0];
}

/**
 * @brief      A line of dai.cfg : "name value".
 */
static void _Line(char *line) {
    while (isspace((unsigned char)*line)) line++;
    char *value = line;
    while (*value != '\0' && !isspace((unsigned char)*value)) value++;
    if (*value != '\0') *value++ = '\0';
    while (isspace((unsigned char)*value)) value++;
    int n = strlen(value);
    while (n > 0 && isspace((unsigned char)value[n-1])) value[--n] = '\0';
    if (strcasecmp(line,"speed") == 0 && DAISpeedFromName(value) >= 0) daiConfig.speed = DAISpeedFromName(value);
    if (strcasecmp(line,"rom") == 0) daiConfig.originalRom = strcasecmp(value,"original") == 0;
    if (strcasecmp(line,"font") == 0) daiConfig.originalFont = strcasecmp(value,"original") == 0;
    if (strcasecmp(line,"tape") == 0 && n < (int)sizeof(daiConfig.tape)) strcpy(daiConfig.tape,value);
    if (strcasecmp(line,"position") == 0) daiConfig.position = atoi(value);
}

/**
 * @brief      Read dai.cfg into daiConfig.
 *
 * @return     false if there is none (daiConfig is then as it was).
 */
bool DAIConfigLoad(void) {
    if (!STGIsAvailable()) return false;
    int32_t h = FSOpen(CONFIG_FILE);
    if (h < 0) return false;
    static char text[CONFIG_MAX + 1];
    int32_t n = FSRead(h,text,CONFIG_MAX);
    FSClose(h);
    if (n < 0) return false;
    text[n] = '\0';
    daiConfig.found = true;
    daiConfig.tape[0] = '\0';daiConfig.position = 0;
    char *line = text;
    while (*line != '\0') {
        char *end = line + strcspn(line,"\r\n");
        bool last = (*end == '\0');
        *end = '\0';
        if (line[0] != '#') _Line(line);
        line = last ? end : end + 1;
    }
    return true;
}

/**
 * @brief      Write daiConfig, with what is in the deck now, to dai.cfg.
 *
 * @return     false if it couldn't be written.
 */
bool DAIConfigSave(void) {
    if (!STGIsAvailable()) return false;
    const char *tape = (DAITapeKind() == DAI_TAPE_NONE) ? "" : DAITapeName();
    if (strlen(tape) < sizeof(daiConfig.tape)) strcpy(daiConfig.tape,tape);
    daiConfig.position = DAITapePosition();
    static char text[CONFIG_MAX + 256];
    int n = snprintf(text,sizeof(text),"speed %s\nrom %s\nfont %s\n",DAISpeedName(daiConfig.speed),
                     daiConfig.originalRom ? "original" : "patched",daiConfig.originalFont ? "original" : "carton");
    if (daiConfig.tape[0] != '\0') n += snprintf(text + n,sizeof(text) - n,"tape %s\nposition %d\n",daiConfig.tape,daiConfig.position);
    if (FSCreate(CONFIG_FILE) < 0) return false;
    int32_t h = FSOpen(CONFIG_FILE);
    if (h < 0) return false;
    bool ok = FSWrite(h,text,n) == n;
    FSClose(h);
    daiConfig.found = true;
    return ok;
}
