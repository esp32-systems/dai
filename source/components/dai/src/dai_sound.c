// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_sound.c
//      Purpose :   The sound (the 8253's three oscillators, the noise, the four volumes,
//                  stereo) and the paddles, which are timed by oscillator 0.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The 8253 ($FC00, $FC02, $FC04 the counters, $FC06 control) counts at 2MHz. The ROM
//      puts each in mode 3, a square wave of 2MHz / its count : that is all the sound is,
//      with the volumes ($FD04 : oscillator 0 in bits 0-3, 1 in 4-7 ; $FD05 : 2, and the
//      noise) at 0 (off) to 15. Envelopes, glissando and tremolo are the ROM's sound
//      interrupt rewriting them, so need nothing here.
//
//      Stereo, as the schematics have it : left oscillator 0, right oscillator 2, and
//      oscillator 1 and the noise in both through bigger resistors (3.3K against 5.6K).
//
//      The samples are made by the sound task (another core, on the board) from the
//      counts and volumes as they are now : changes are heard at the next block, a few
//      milliseconds later.
//
//      Paddles (RunPdl, bank 0) : the ROM selects a pot (0-2 paddle 1, 3-5 paddle 2) in bits
//      0-2 of $FD06 with bit 3 set, puts oscillator 0 in mode 0 with a count of $FFFF, and
//      reads $FD01, which starts a pulse as long as the pot is turned. Oscillator 0 counts
//      down while it lasts, and the ROM latches and reads it until it stops changing : the
//      count taken off, plus one, less 50, is the position (0-255). So here a pot at p makes
//      a pulse of p + 49 counts. Sound on oscillator 0 stops while a paddle is read, as on a DAI.
//
//      The pots come from the mouse (paddle 1 : across, down, the wheel ; its left button
//      the button) and from gamepads 1 and 2 (paddles 1 and 2 : left, right moves pot 1, up,
//      down pot 2 ; A or B the button), whichever moved last. control.py's paddle command
//      sets them too.
//

#include <string.h>
#include <stdlib.h>
#include "dai_module.h"
#include "sound_module.h"
#include "hid_module.h"

#define CLOCK           (2000000)                                                   // The 8253's clock
#define LEVEL           (5000)                                                      // A square wave at volume 15
#define SIDE            (59)                                                        // Oscillator 1, noise : 3.3K / 5.6K, %
#define HIGHEST         (20000)                                                     // Above this, no sound (aliasing)
#define PULSE_EXTRA     (49)                                                        // RunPdl takes 49 off the count
#define PAD_STEP        (4)                                                         // A gamepad turns a pot this much a frame

typedef struct {
    uint16_t count;                                                                 // As loaded (0 : 65536)
    uint8_t mode;                                                                   // 0-5
    uint8_t access;                                                                 // 1 low, 2 high, 3 low then high
    bool second;                                                                    // The next byte is the high one
    uint8_t loadLow;                                                                // The low byte, waiting for the high
    bool latched;                                                                   // A count latched, to be read
    uint16_t latch;
    bool readSecond;                                                                // Reading : the high byte next
} COUNTER;

static COUNTER counters[3];
static volatile uint8_t volumes[2];                                                 // $FD04, $FD05
static volatile uint32_t frequency[3];                                              // Each oscillator's square wave, 0 none

static uint8_t pots[6];                                                             // Paddle positions, 0-255
static uint8_t buttons;                                                             // Bit 0 paddle 1, bit 1 paddle 2
static bool controlButtons;                                                         // Set by control.py : the mouse's ignored
static uint64_t pulseStart;                                                         // When $FD01 was read (cycles)
static uint32_t pulseLength;                                                        // and how long the pulse is
static bool pulsing;
static int32_t lastX = -1,lastY = -1,lastWheel;

// *******************************************************************************************
//
//                                          The 8253
//
// *******************************************************************************************

static void _Frequency(int n) {                                                     // What oscillator n now sounds
    COUNTER *c = &counters[n];
    uint32_t count = (c->count == 0) ? 65536 : c->count;
    uint32_t f = (c->mode == 3) ? CLOCK / count : 0;
    frequency[n] = (f > HIGHEST) ? 0 : f;
}

static uint16_t _Count(int n) {                                                     // The count now
    COUNTER *c = &counters[n];
    uint32_t count = (c->count == 0) ? 65536 : c->count;
    if (n == 0 && c->mode == 0) {                                                   // A paddle being timed
        if (!pulsing) return c->count;
        uint64_t done = DAICycles() - pulseStart;
        if (done > pulseLength) done = pulseLength;
        return (uint16_t)(c->count - done);
    }
    return (uint16_t)(count - (DAICycles() % count));
}

void DAISoundReset(void) {
    memset(counters,0,sizeof(counters));
    for (int i = 0;i < 3;i++) { counters[i].access = 3;frequency[i] = 0; }
    volumes[0] = volumes[1] = 0;
    pulsing = false;
}

uint8_t DAISoundRead(uint16_t address) {
    int n = (address >> 1) & 3;
    if (n == 3) return 0xFF;                                                        // (Control can't be read.)
    COUNTER *c = &counters[n];
    uint16_t value = c->latched ? c->latch : _Count(n);
    uint8_t result;
    if (c->access == 1) result = value & 0xFF;
    else if (c->access == 2) result = value >> 8;
    else {
        result = c->readSecond ? (value >> 8) : (value & 0xFF);
        c->readSecond = !c->readSecond;
    }
    if (c->latched && (c->access != 3 || !c->readSecond)) c->latched = false;      // Both bytes read
    return result;
}

void DAISoundWrite(uint16_t address,uint8_t data) {
    int n = (address >> 1) & 3;
    if (n == 3) {                                                                   // Control
        int which = data >> 6;
        if (which == 3) return;                                                     // (Not an 8253 command.)
        COUNTER *c = &counters[which];
        if ((data & 0x30) == 0) {                                                   // Latch the count
            c->latch = _Count(which);c->latched = true;c->readSecond = false;
            return;
        }
        c->access = (data >> 4) & 3;
        c->mode = (data >> 1) & 7;if (c->mode > 5) c->mode -= 4;                    // (6, 7 are 2, 3.)
        c->second = c->readSecond = c->latched = false;
        if (which == 0) pulsing = false;
        _Frequency(which);
        return;
    }
    COUNTER *c = &counters[n];
    if (c->access == 1) c->count = data;
    else if (c->access == 2) c->count = data << 8;
    else if (!c->second) { c->loadLow = data;c->second = true;return; }
    else { c->count = c->loadLow | (data << 8);c->second = false; }
    if (n == 0) pulsing = false;
    _Frequency(n);
}

void DAISoundSetVolumes(int port,uint8_t data) {
    volumes[port & 1] = data;
}

// *******************************************************************************************
//
//                                          The paddles
//
// *******************************************************************************************

/**
 * @brief      $FD01 read : the selected pot's pulse starts, if the paddles are enabled.
 */
void DAIPaddleTrigger(uint8_t outputPort) {
    if ((outputPort & 0x08) == 0) return;
    int pot = outputPort & 7;
    pulseLength = (pot < 6 ? pots[pot] : 0) + PULSE_EXTRA;
    pulseStart = DAICycles();
    pulsing = true;
}

/**
 * @brief      The buttons, as $FD00 has them : bit 4 paddle 1, bit 5 paddle 2.
 */
uint8_t DAIPaddleButtons(void) {
    return (buttons & 3) << 4;
}

void DAIPaddleSet(int pot,int value) {
    if (pot >= 0 && pot < 6) pots[pot] = (value < 0) ? 0 : (value > 255) ? 255 : value;
}

void DAIPaddleSetButtons(int bits) {
    buttons = bits & 3;
    controlButtons = (bits != 0);
}

int DAIPaddleGet(int pot) {
    return (pot >= 0 && pot < 6) ? pots[pot] : 0;
}

static void _Nudge(int pot,int by) {
    DAIPaddleSet(pot,pots[pot] + by);
}

/**
 * @brief      Each frame : the pots and buttons from the mouse and the gamepads.
 */
void DAIPaddleUpdate(void) {
    int32_t x,y,mouseButtons,wheel = HIDGetMouseWheel();
    HIDGetMouseStatus(&x,&y,&mouseButtons);
    if (lastX >= 0 && (x != lastX || y != lastY)) {                                 // The mouse moved : paddle 1's pots
        pots[0] = x * 256 / 1280;pots[1] = y * 256 / 960;
    }
    if (lastX >= 0 && wheel != lastWheel) _Nudge(2,(wheel - lastWheel) * 8);
    lastX = x;lastY = y;lastWheel = wheel;
    int pressed = (mouseButtons & 1) ? 1 : 0;
    for (int p = 0;p < 2;p++) {
        HIDGAMEPAD *pad = HIDReadGamepad(p);
        if (pad == NULL || !pad->connected) continue;
        _Nudge(p * 3,pad->dx * PAD_STEP);_Nudge(p * 3 + 1,pad->dy * PAD_STEP);
        if (pad->a || pad->b) pressed |= 1 << p;
    }
    if (!controlButtons) buttons = pressed;
}

// *******************************************************************************************
//
//                                      The sound task's side
//
// *******************************************************************************************

static uint32_t phase[3];                                                           // Each oscillator, 32 bit fixed point
static uint32_t noise = 0x12345;                                                    // A shift register

static void _Source(int16_t *stereo,int frames) {
    int rate = SNDGetSampleFrequency();
    if (rate <= 0) rate = 44100;
    uint32_t step[3];
    int level[3];
    uint8_t v01 = volumes[0],v23 = volumes[1];
    int vol[4] = { v01 & 15,v01 >> 4,v23 & 15,v23 >> 4 };
    for (int i = 0;i < 3;i++) {
        uint32_t f = frequency[i];
        step[i] = (uint32_t)(((uint64_t)f << 32) / rate);
        level[i] = (f == 0) ? 0 : LEVEL * vol[i] / 15;
    }
    int noiseLevel = LEVEL * vol[3] / 15;
    for (int s = 0;s < frames;s++) {
        int out[3];
        for (int i = 0;i < 3;i++) {
            phase[i] += step[i];
            out[i] = (phase[i] & 0x80000000) ? level[i] : -level[i];
        }
        noise = (noise >> 1) ^ (-(noise & 1) & 0xB400u);                           // (16 bit Galois LFSR)
        int n = (noise & 1) ? noiseLevel : -noiseLevel;
        int middle = (out[1] + n) * SIDE / 100;
        int left = out[0] + middle,right = out[2] + middle;
        stereo[s * 2] = (int16_t)(left > 32767 ? 32767 : left < -32768 ? -32768 : left);
        stereo[s * 2 + 1] = (int16_t)(right > 32767 ? 32767 : right < -32768 ? -32768 : right);
    }
}

/**
 * @brief      Start the sound : the source played.
 */
void DAISoundInitialise(void) {
    DAISoundReset();
    SNDSetSource(_Source);
}

/**
 * @brief      What the sound is doing, for control.py : each oscillator's frequency (0
 *             none) and the four volumes.
 */
void DAISoundState(uint32_t freq[3],int vol[4]) {
    for (int i = 0;i < 3;i++) freq[i] = frequency[i];
    vol[0] = volumes[0] & 15;vol[1] = volumes[0] >> 4;vol[2] = volumes[1] & 15;vol[3] = volumes[1] >> 4;
}
