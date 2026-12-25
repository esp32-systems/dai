// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_keyboard.c
//      Purpose :   The DAI's keyboard : 8 rows of 7 columns, scanned by the ROM.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The ROM writes a 1 bit for each row to scan to the TICC's output port, and reads the
//      columns pressed (a 1 each) from its input port. The ROM's key tables (bank 3, $E8C5
//      and $E8FD) list the keys column by column : key n is row n % 8, column n / 8.
//
//      From the PC, each frame : the letters by where they are (a gives the DAI's A,
//      unshifted, which is a capital ; with SHIFT, a), the other characters by what the PC
//      key gives (SHIFT 2 is ", typed as the DAI's SHIFT 2 ; SHIFT ; is :, the DAI's own
//      : key, so SHIFT is let go). The DAI's other keys :
//
//          RETURN              Return              CHAR DEL    Backspace, Delete
//          the arrows          the arrows          TAB         Tab
//          BREAK               Esc                 CTRL        Ctrl (a lock on the DAI)
//          REPT                Alt                 SHIFT       Shift
//
//      Typed keys (dai_type.c) are pressed in the matrix as well.
//

#include <string.h>
#include "dai_module.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"

#define KEY_RETURN_DAI  (16)                                                        // Key numbers, as in the ROM's tables
#define KEY_SPACE_DAI   (45)
#define KEY_REPT        (46)
#define KEY_CHARDEL     (47)
#define KEY_UP_DAI      (48)
#define KEY_DOWN_DAI    (49)
#define KEY_LEFT_DAI    (50)
#define KEY_RIGHT_DAI   (51)
#define KEY_TAB_DAI     (52)
#define KEY_CTRL_DAI    (53)
#define KEY_BREAK       (54)
#define KEY_SHIFT_DAI   (55)

static uint8_t matrix[8];                                                           // Columns pressed, each row
static uint8_t typedMatrix[8];                                                      // Pressed by typing

//
//      What the DAI's keys give (the ROM's tables), 0 to 45 : unshifted and shifted.
//
static const char daiUnshifted[] = "0123456789:;,-./\rABCDEFGHIJKLMNOPQRSTUVWXYZ[^ ";
static const char daiShifted[]   = "0!\"#$%&'()*+<=>?\rabcdefghijklmnopqrstuvwxyz]~ ";

//
//      What the PC's keys give (US layout), from KEY_1 ($1E) to KEY_SLASH ($38).
//
static const char pcUnshifted[] = "1234567890\r\x1b\b\t -=[]\\#;'`,./";
static const char pcShifted[]   = "!@#$%^&*()\r\x1b\b\t _+{}|~:\"~<>?";

//
//      The PC's other keys : USB code, the DAI's key.
//
static const uint8_t otherKeys[][2] = {
    { KEY_ENTER,KEY_RETURN_DAI },{ KEY_KPENTER,KEY_RETURN_DAI },
    { KEY_BACKSPACE,KEY_CHARDEL },{ KEY_DELETE,KEY_CHARDEL },
    { KEY_UP,KEY_UP_DAI },{ KEY_DOWN,KEY_DOWN_DAI },{ KEY_LEFT,KEY_LEFT_DAI },{ KEY_RIGHT,KEY_RIGHT_DAI },
    { KEY_TAB,KEY_TAB_DAI },{ KEY_ESC,KEY_BREAK },
    { KEY_LEFTCTRL,KEY_CTRL_DAI },{ KEY_RIGHTCTRL,KEY_CTRL_DAI },
    { KEY_LEFTALT,KEY_REPT },{ KEY_RIGHTALT,KEY_REPT },
};

static bool waiting = false;                                                        // For all the keys to be let go

static inline void _Press(uint8_t *m,int key) {
    m[key & 7] |= 1 << (key >> 3);
}

void DAIKeyboardReset(void) {
    memset(matrix,0,sizeof(matrix));
    memset(typedMatrix,0,sizeof(typedMatrix));
}

/**
 * @brief      See no keys until they are all up, so the DAI doesn't get one that closed the menu.
 */
void DAIKeyboardWait(void) { waiting = true; }

void DAIKeyboardSet(int row,int column,bool down) {
    if (down) typedMatrix[row & 7] |= (1 << column); else typedMatrix[row & 7] &= ~(1 << column);
}

/**
 * @brief      The DAI's key for a character, and whether it is shifted.
 *
 * @param      c      The character
 * @param      shift  Set true if SHIFT is needed with it
 *
 * @return     The key, 0-43, or -1 if the DAI has none.
 */
int DAIKeyboardFind(char c,bool *shift) {
    const char *p = strchr(daiUnshifted,c);
    if (c != '\0' && p != NULL) { *shift = false;return p - daiUnshifted; }
    p = strchr(daiShifted,c);
    if (c != '\0' && p != NULL) { *shift = true;return p - daiShifted; }
    return -1;
}

/**
 * @brief      What the TICC's input port reads : the columns pressed in every row whose
 *             bit is set in the output port.
 */
uint8_t DAIKeyboardColumns(uint8_t rows) {
    uint8_t columns = 0;
    for (int r = 0;r < 8;r++) if (rows & (1 << r)) columns |= matrix[r] | typedMatrix[r];
    return columns & 0x7F;
}

/**
 * @brief      The matrix, from the keys held on the PC.
 */
void DAIKeyboardUpdate(void) {
    memset(matrix,0,sizeof(matrix));
    if (waiting) {
        for (int i = KEY_A;i < 256;i++) if (KBDIsUSBKeyDown(i)) return;
        waiting = false;
    }
    bool pcShift = KBDIsUSBKeyDown(KEY_LEFTSHIFT) || KBDIsUSBKeyDown(KEY_RIGHTSHIFT);
    bool daiShift = pcShift;                                                        // Unless a key needs otherwise
    for (int code = KEY_A;code <= KEY_SLASH;code++) {
        if (!KBDIsUSBKeyDown(code)) continue;
        if (code <= KEY_Z) {                                                        // A letter, where it is
            _Press(matrix,17 + code - KEY_A);
            continue;
        }
        char c = (pcShift ? pcShifted : pcUnshifted)[code - KEY_1];
        bool shift;
        int key = DAIKeyboardFind(c,&shift);
        if (key >= 0) { _Press(matrix,key);daiShift = shift; }
    }
    for (unsigned i = 0;i < sizeof(otherKeys) / sizeof(otherKeys[0]);i++) {
        if (KBDIsUSBKeyDown(otherKeys[i][0])) _Press(matrix,otherKeys[i][1]);
    }
    if (daiShift) _Press(matrix,KEY_SHIFT_DAI);
}
