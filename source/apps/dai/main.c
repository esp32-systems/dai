// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The DAI Personal Computer : for now (step 1 of the plan) a test pattern.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Shows the DAI's 16 colours as bars, and its character ROM (documents/nch.bin), all
//      256 characters, to check the hardware layer on the board and the PC, and the order
//      of the dots in the character ROM (the left one is bit 0). control.py works : shot,
//      key, the files.
//
//      The colours are chosen here from their names in the manual ; they move to the video
//      part (daivideo) with the machine.
//

#include "daipc.h"
#include <string.h>

extern const uint8_t nchRom[];                                                      // nch_rom.c : documents/nch.bin
extern const uint32_t nchRom_size;

static const uint32_t daiColours[16] = {
    0x000000,0x1F1F8F,0x8F1F5F,0xCF1F1F,                                            // black, dark blue, purple red, red
    0x7F3F5F,0x1F9F3F,0x9F7F3F,0xBF9F1F,                                            // purple brown, emerald green,
                                                                                    // khaki brown, mustard brown
    0x8F8F8F,0x3F6FDF,0xEF7F1F,0xEF8FBF,                                            // grey, middle blue, orange, pink
    0x7FBFFF,0x7FEF7F,0xFFFF8F,0xFFFFFF                                             // light blue, light green,
};                                                                                  // light yellow, white

/**
 * @brief      Draw a character from the character ROM, each dot 2 x 2.
 *
 * @param      x,y     Where, on the display
 * @param      c       The character code
 * @param      ink     Its colour
 */
static void _DrawCharacter(int x,int y,int c,uint32_t ink) {
    const uint8_t *rows = nchRom + c * 16;                                          // 16 rows a character
    for (int r = 0;r < 16;r++) {
        for (int b = 0;b < 8;b++) {
            if (rows[r] & (1 << b)) DSPFillRect(x + b * 2,y + r * 2,2,2,ink);       // Bit 0 is the left dot.
        }
    }
}

/**
 * @brief      Draw a string, each dot 2 x 2.
 */
static void _DrawText(int x,int y,const char *s,uint32_t ink) {
    while (*s != '\0') { _DrawCharacter(x,y,*s++,ink);x += 16; }
}

/**
 * @brief      The test pattern.
 */
static void _DrawTestPattern(void) {
    DSPFillRect(0,0,DSP_WIDTH,DSP_HEIGHT,0x000000);
    for (int c = 0;c < 16;c++) {                                                    // The colours, across the top
        DSPFillRect(c * DSP_WIDTH / 16,0,DSP_WIDTH / 16,160,daiColours[c]);
    }
    if (nchRom_size == 4096) {
        for (int c = 0;c < 256;c++) {                                               // The characters, 32 x 8
            _DrawCharacter(256 + (c % 32) * 16,216 + (c / 32) * 32,c,daiColours[c / 32 + 8]);
        }
        _DrawText(256,520,"DAI PERSONAL COMPUTER",daiColours[15]);
        _DrawText(256,560,"STEP 1 : THE SKELETON",daiColours[14]);
    }
    DSPFlush(0,DSP_HEIGHT);
}

/**
 * @brief      Show the test pattern, and answer control.py.
 *
 * @return     Never returns on the board.
 */
int MAINPROGRAM(void) {
    DSPInitialise();
    HIDInitialise();
    SNDInitialise();
    STGInitialise();
    _DrawTestPattern();
    LOG("DAI : the skeleton, a test pattern (%u bytes of character ROM)",(unsigned)nchRom_size);
    while (COMAppRunning()) {
        CTLUpdate();                                                                // Commands from the PC
        COMUpdate();
    }
    return 0;
}
