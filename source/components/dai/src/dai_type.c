// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_type.c
//      Purpose :   Typing into the DAI's keyboard (control.py type, -type).
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Each character is pressed in the matrix (with SHIFT if the DAI needs it) for a few
//      frames, then let go for as many : the ROM scans the keyboard every 33ms, and sees a
//      key again only after it has been let go. After RETURN (or BREAK), the next waits
//      until the ROM waits for a key again, in the line input, the editor or the tape's wait for a space (it doesn't
//      look at the keyboard while it encodes a line, and a key pressed while it lists or
//      runs one stops it), or ten seconds, for a program that doesn't. Characters the DAI
//      has no key for are refused. Also :
//
//          $0A, $0D    RETURN          $08     CHAR DEL        $09     TAB
//          $1B         BREAK           $10-$13 up, down, left, right
//

#include <string.h>
#include "dai_module.h"

#define TYPE_MAX        (1024)                                                      // Waiting to be typed, at most
#define DOWN_FRAMES     (3)                                                         // A key is held so long,
#define UP_FRAMES       (3)                                                         // then let go so long.
#define RETURN_FRAMES   (500)                                                       // At most, after RETURN

#define KEY_SHIFT_DAI   (55)

static char typing[TYPE_MAX];
static int typeStart,typeCount;
static int frames;                                                                  // Into the current key
static int pressedKey = -1;
static bool pressedShift;
static bool afterReturn;                                                            // Waiting for the line input

static const uint8_t specialKeys[][2] = {                                           // Character, the DAI's key
    { 0x0A,16 },{ 0x0D,16 },{ 0x08,47 },{ 0x09,52 },{ 0x1B,54 },
    { 0x10,48 },{ 0x11,49 },{ 0x12,50 },{ 0x13,51 }
};

/**
 * @brief      The DAI's key for a character typed.
 */
static int _KeyFor(char c,bool *shift) {
    for (unsigned i = 0;i < sizeof(specialKeys) / sizeof(specialKeys[0]);i++) {
        if (specialKeys[i][0] == (uint8_t)c) { *shift = false;return specialKeys[i][1]; }
    }
    return DAIKeyboardFind(c,shift);
}

static void _Set(int key,bool down) {
    DAIKeyboardSet(key & 7,key >> 3,down);
}

/**
 * @brief      Add text to be typed.
 *
 * @return     false if a character has no key, or there is no room : nothing is added.
 */
bool DAITypeText(const uint8_t *text,int count) {
    if (typeCount + count > TYPE_MAX) return false;
    bool shift;
    for (int i = 0;i < count;i++) if (_KeyFor(text[i],&shift) < 0) return false;
    for (int i = 0;i < count;i++) typing[(typeStart + typeCount++) % TYPE_MAX] = text[i];
    return true;
}

bool DAIIsTyping(void) {
    return typeCount > 0 || pressedKey >= 0;
}

int DAITypingLeft(void) { return typeCount + (pressedKey >= 0 ? 1 : 0); }

void DAITypeReset(void) {
    typeStart = typeCount = frames = 0;
    pressedKey = -1;
}

/**
 * @brief      Each frame : press the next key, or let it go.
 */
void DAITypeUpdate(void) {
    if (pressedKey >= 0) {
        frames++;
        if (frames == DOWN_FRAMES) {                                                // Let go
            _Set(pressedKey,false);
            if (pressedShift) _Set(KEY_SHIFT_DAI,false);
        }
        if (frames < DOWN_FRAMES + UP_FRAMES) return;
        if (afterReturn && !DAIIsWaitingForKey() && frames < DOWN_FRAMES + UP_FRAMES + RETURN_FRAMES) return;
        pressedKey = -1;
    }
    if (typeCount == 0) return;
    char c = typing[typeStart];
    typeStart = (typeStart + 1) % TYPE_MAX;typeCount--;
    pressedKey = _KeyFor(c,&pressedShift);
    afterReturn = (c == 0x0A || c == 0x0D || c == 0x1B);
    frames = 0;
    if (pressedShift) _Set(KEY_SHIFT_DAI,true);
    _Set(pressedKey,true);
}
