// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_run.c
//      Purpose :   Running the DAI in real time, or faster.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A frame is 312 lines of 64us, 50.08 a second, and the next is due that long after the last was.
//      Starting up for -load, -run or -type is flat out, and so is the DAI while the tape's motor runs.
//
//      One that is late is still run, but isn't drawn, though 10 a second always are. If it is very late
//      it starts again from now. Faster than real, only as many are drawn as can be seen. While it is
//      paused (control.py) nothing runs, but for the frames RUN asked for.
//

#include "storage_module.h"
#include "dai_module.h"
#include "floppy_module.h"
#include "common_module.h"
#include "commit.h"                                                                 // BUILD_COMMIT (made by the build)
#include "sound_module.h"

#define SEEN_US         (16000)                                                     // Faster than real, one is only drawn this often.
#define ALWAYS_US       (100000)                                                    // However late, one is drawn this often.
#define VERY_LATE       (10)                                                        // Frames

static int speed = 1;                                                               // Times real speed, 0 for flat out
static bool paused = false;
static bool fastDisks = true;                                                       // Flat out while one is used
static uint32_t framesLeft = 0;                                                     // Paused, but run these first
static bool drawNext = false;                                                       // Whatever else, draw the next
static uint64_t nextTime = 0;                                                       // When the next is due
static uint32_t framesRun = 0,framesDrawn = 0;

//
//      Flat out it is silent, as the sound would be too fast.
//
static void _StartAgain(void) {
    SNDMute(paused || speed == 0);
    nextTime = COMClockMicroseconds();
}

void DAIStartClock(void) { _StartAgain(); }

void DAISetSpeed(int times) {
    speed = (times < 0) ? 0 : (times > DAI_MAX_SPEED) ? DAI_MAX_SPEED : times;
    _StartAgain();
}

int DAIGetSpeed(void) { return speed; }

void DAIPause(bool on) {
    paused = on;framesLeft = 0;
    _StartAgain();
}

bool DAIIsPaused(void) { return paused; }
void DAISetFastDisks(bool on) { fastDisks = on; }
bool DAIHasFastDisks(void) { return fastDisks; }

/**
 * @brief      Run some frames, then pause.
 */
void DAIRunFrames(uint32_t frames) { DAIPause(true);framesLeft = frames; }

uint32_t DAIFramesLeft(void) { return framesLeft; }
uint32_t DAIGetFrameCount(void) { return framesRun; }
uint32_t DAIGetFramesDrawn(void) { return framesDrawn; }
void DAIDrawNextFrame(void) { drawNext = true; }
const char *DAIBuildCommit(void) { return BUILD_COMMIT; }

/**
 * @brief      Run a frame if it is time for one. Call it all the time.
 *
 * @return     true if it did.
 */
bool DAIUpdate(void) {
    static uint64_t lastDrawn = 0;
    static bool wasFast = false;
    if (paused && framesLeft == 0) return false;
    const uint64_t now = COMClockMicroseconds();
    const bool fast = (speed == 0 || DAIBootIsStarting() || DAITapeMotor() || (fastDisks && FLPIsBusy()));                                          // Chosen, or needed
    if (wasFast && !fast) _StartAgain();
    wasFast = fast;
    bool draw = true;
    if (!fast) {
        const uint64_t frame = DAI_FRAME_US / speed;
        if (now < nextTime) return false;
        if (now - nextTime > frame * VERY_LATE) _StartAgain();
        else draw = now - nextTime < frame || now - lastDrawn >= ALWAYS_US;
    }
    if (fast || speed != 1) draw = now - lastDrawn >= SEEN_US;
    if (drawNext) { drawNext = false;draw = true; }
    if (draw) { lastDrawn = now;framesDrawn++; }
    DAIBootUpdate();
    DAIRunFrame(draw);
    if (DAITapeMotor() || FLPIsBusy()) STGLoading();                                               // Flash the LED
    if (!fast) nextTime += DAI_FRAME_US / speed;
    framesRun++;
    if (framesLeft != 0) framesLeft--;
    return true;
}
