// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_boot.c
//      Purpose :   Starting up : -load, -run, -type, and the tape menu's "reset and run".
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      After a reset the ROM shows its start screen and waits for a key, which chooses
//      the input : SPACE is pressed for it (once the ROM has had a second to get there).
//      Then, once BASIC is ready, what is to be typed is : the tape's boot line (its
//      "boot", or LOAD and RUN for a BASIC record) and then -type's text, "\n" in either
//      being RETURN. The DAI is run flat out until then (DAIBootUpdate is true).
//

#include <string.h>
#include "dai_module.h"
#include "cpu_module.h"
#include "common_module.h"

#define TEXT_MAX    (512)

static enum { IDLE,START_KEY,READY } state = IDLE;
static uint64_t startCycles;
static bool bootTape;
static char text[TEXT_MAX];

/**
 * @brief      Start : from now (just after a reset, or power on).
 *
 * @param      runTape  Type the tape's boot line
 * @param      extra    Then this (\n, the two characters, as RETURN) : NULL for nothing
 */
void DAIBootStart(bool runTape,const char *extra) {
    bootTape = runTape;
    int n = 0;
    for (const char *p = extra;p != NULL && *p != '\0' && n < TEXT_MAX - 1;p++) {
        if (p[0] == '\\' && p[1] == 'n') { text[n++] = '\n';p++; }
        else text[n++] = *p;
    }
    text[n] = '\0';
    startCycles = cpu8080.totalCycles;
    state = START_KEY;
}

void DAIBootStop(void) { state = IDLE; }

bool DAIBootIsStarting(void) {
    return state != IDLE;
}

/**
 * @brief      Each frame, before it is run.
 *
 * @return     true while still starting : the DAI is run flat out.
 */
bool DAIBootUpdate(void) {
    if (state == IDLE) return false;
    if (state == START_KEY) {                                                       // The start screen's key
        if (cpu8080.totalCycles - startCycles > 2 * DAI_CLOCK) {
            DAITypeText((const uint8_t *)" ",1);
            state = READY;
        }
        return true;
    }
    if (!DAIIsReady()) return true;
    char boot[256];
    if (bootTape) {
        if (DAITapeBootText(boot,sizeof(boot))) DAITypeText((const uint8_t *)boot,strlen(boot));
        else LOG("Nothing known to type to start the tape");
    }
    if (text[0] != '\0' && !DAITypeText((const uint8_t *)text,strlen(text))) LOG("-type : the text can't be typed");
    state = IDLE;
    return false;
}
