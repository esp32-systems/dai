// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_screen.c
//      Purpose :   The DAI's screen as text (control.py screen).
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Text lines hold the characters themselves, so this walks the video's list of lines
//      (daivideo.c) and takes them : at 528 dots the 60 between the ROM's margins of 3,
//      otherwise all of them, until the field is full. Graphics lines, and lines of unit
//      colour, are left out.
//      $00 is shown as a space, other characters outside $20-$7E as '.'.
//

#include <string.h>
#include "dai_module.h"

#define SCREEN_TOP      (0xBFFF)
#define FIELD_LINES     (312 - 20)                                                  // TV lines the list can fill (daivideo.c)

static const int dotsAcross[4] = { 88,176,352,528 };

/**
 * @brief      The screen as text.
 *
 * @param      text  Where it goes : lines ending in $0A, trailing spaces removed
 * @param      size  Room there
 *
 * @return     The length.
 */
int DAIScreenText(char *text,int size) {
    const uint8_t *ram = DAIGetRAM();
    uint16_t address = SCREEN_TOP;
    int n = 0;
    for (int tvLines = 0;tvLines < FIELD_LINES && address > 0x100;) {
        uint8_t mode = ram[address],colour = ram[address - 1];
        int width = (mode >> 4) & 3;
        int pairs = 1;
        if (colour & 0x40) {
            pairs = dotsAcross[width] / 8;
            if ((mode & 0x40) && width != 3) pairs++;
        }
        if ((mode & 0x40) && (colour & 0x40) && n + 70 < size) {                    // Text, not unit colour
            int first = (width == 3) ? 4 : 1,last = (width == 3) ? 63 : pairs;
            int start = n;
            for (int c = first;c <= last;c++) {
                uint8_t ch = ram[address - 2 * c];
                text[n++] = (ch == 0x00) ? ' ' : (ch >= 0x20 && ch < 0x7F) ? ch : '.';
            }
            while (n > start && text[n - 1] == ' ') n--;
            text[n++] = '\n';
        }
        tvLines += (mode & 15) + 1;
        address = address - 2 - pairs * 2;
    }
    return n;
}
