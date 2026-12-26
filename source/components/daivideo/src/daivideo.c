// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      daivideo.c
//      Purpose :   The DAI's video : a list of lines from the top of RAM down.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The picture is a list of lines, read from $BFFF (the top of 48K) downwards. Each
//      starts with two bytes, the mode (high address) and the colour (low address) :
//
//          mode    bits 0-3  height - 1, in TV lines (each field shows the same lines)
//                  bits 4-5  dots across : 88, 176, 352, 528
//                  bits 6-7  0 4 colour graphics, 1 4 colour text,
//                            2 16 colour graphics, 3 16 colour text
//          colour  bits 0-3  a colour, bits 4-5 the colour register to load with it,
//                  bit 6     0 : unit colour, one pair of data repeated across the line,
//                  bit 7     1 : load the register
//
//      then the data in pairs of bytes (high address first), each pair 8 dots :
//
//          4 colour graphics   a bit of each byte for each dot (left in bit 7) : the
//                              colour register, the high byte's bit 1, the low's bit 0
//          16 colour graphics  the low byte's two colours (background bits 0-3,
//                              foreground 4-7), the high byte's bits choosing. A new
//                              background starts only where its foreground is first used.
//          4 colour text       the character (high byte) from the character ROM : its
//                              bit (left in bit 0) is register bit 0, the low byte's bit
//                              for that column (left in bit 7) register bit 1
//          16 colour text      the character's bits choose the low byte's colours
//
//      A line of graphics has dots / 8 pairs ; a line of text the same at 528 dots (66, the
//      ROM's lines of 134 bytes) and 352 (44 : Phoenix's page of keys), but one more at 176
//      (23 : the ROM's banner relies on it). What it has at 88 isn't known : taken as one more.
//
//      The field is 312 lines : 20 of blanking (IN7 high), then the list, of which the 288
//      from line 24 are shown. The ROM's text screen is 292 lines : a header of 28 (its
//      first 4 not shown) and 24 lines of 11.
//
//      On the display : all 528 dots across, each 2 pixels (a dot at 352 is 3, at 176 6, at 88
//      12), with 112 pixels of black each side ; the 288 lines 3, 2, 3, 2 ... rows, 720 in all.
//      See documents/components/daivideo.md
//
//      A line is drawn only if what it is made from (its mode, colour byte, the registers,
//      the character row, its data) differs from the last frame's : the frame buffer keeps
//      the rest. Copying every row each frame (2.4MB) is more than the board can do 50
//      times a second. DAIVideoRedraw() draws everything again, after something else has
//      drawn on the display.
//

#include <string.h>
#include "daivideo_module.h"
#include "display_module.h"

#define SCREEN_TOP      (0xBFFF)                                                    // Where the list starts (48K)
#define LIST_START      (20)                                                        // The field line it starts on
#define FIRST_SHOWN     (24)                                                        // and the first shown
#define LINES_SHOWN     (288)
#define UNITS           (528)                                                       // Dots across, at the finest
#define ROW_PIXELS      (UNITS * 2)                                                 // 2 pixels each
#define LEFT            ((DSP_WIDTH - ROW_PIXELS) / 2)                              // The black each side

static const uint8_t *ram;
static const uint8_t *charRom;
static uint8_t registers[4];                                                        // The colour registers
static uint16_t address;                                                            // The next line's mode byte
static int linesLeft;                                                               // Of the line being shown
static int lineRow;                                                                 // Its row being shown
static uint8_t lineMode,lineColour;
static uint16_t lineData;                                                           // Its first pair of data
static int outY[LINES_SHOWN],outRows[LINES_SHOWN];

#define MAX_PAIRS       (67)                                                        // A line's data, at most
#define KEY_SIZE        (7 + MAX_PAIRS * 2)
static uint8_t drawnFrom[LINES_SHOWN][KEY_SIZE];                                    // What each line was drawn from
static bool redrawAll;
static bool drawing;                                                                // This frame is to be drawn

//
//      The colours, as the display wants them (blue, green, red), chosen from their names
//      in the manual.
//
static const uint32_t rgb[16] = {
    0x000000,0x1F1F8F,0x8F1F5F,0xCF1F1F,                                            // black, dark blue, purple red, red
    0x7F3F5F,0x1F9F3F,0x9F7F3F,0xBF9F1F,                                            // purple brown, emerald green,
                                                                                    // khaki brown, mustard brown
    0x8F8F8F,0x3F6FDF,0xEF7F1F,0xEF8FBF,                                            // grey, middle blue, orange, pink
    0x7FBFFF,0x7FEF7F,0xFFFF8F,0xFFFFFF                                             // light blue, light green,
};                                                                                  // light yellow, white
static uint8_t bgr[16][3];

static const int dotsAcross[4] = { 88,176,352,528 };

static inline uint8_t _Byte(uint16_t a) {
    return (a < 0xC000) ? ram[a] : 0;
}

/**
 * @brief      Set up the video.
 *
 * @param      ramMemory  The DAI's RAM, $0000-$BFFF
 * @param      chars      The character ROM, 256 characters of 16 rows
 */
void DAIVideoInitialise(const uint8_t *ramMemory,const uint8_t *chars) {
    ram = ramMemory;
    charRom = chars;
    for (int c = 0;c < 16;c++) {
        bgr[c][0] = rgb[c] & 0xFF;bgr[c][1] = (rgb[c] >> 8) & 0xFF;bgr[c][2] = rgb[c] >> 16;
    }
    int y = 0;
    for (int v = 0;v < LINES_SHOWN;v++) {                                           // 3, 2 rows : 720 in all
        outY[v] = y;outRows[v] = (v & 1) ? 2 : 3;
        y += outRows[v];
    }
    memset(registers,0,sizeof(registers));
    redrawAll = true;
}

/**
 * @brief      Draw every line again at the next frame.
 */
void DAIVideoRedraw(void) {
    redrawAll = true;
}

void DAIVideoSetCharRom(const uint8_t *chars) {
    charRom = chars;
    redrawAll = true;
}

/**
 * @brief      Has the current row changed since it was last drawn at v ? Keeps it if so.
 */
static bool _Changed(int v) {
    uint8_t key[KEY_SIZE];
    int width = (lineMode >> 4) & 3;
    int pairs = (lineColour & 0x40) ? dotsAcross[width] / 8 : 1;
    key[0] = lineMode;key[1] = lineColour & 0x40;key[2] = (uint8_t)lineRow;
    memcpy(key + 3,registers,4);
    for (int i = 0;i < pairs * 2;i++) key[7 + i] = _Byte(lineData - i);
    int size = 7 + pairs * 2;
    if (!redrawAll && memcmp(drawnFrom[v],key,size) == 0) return false;
    memcpy(drawnFrom[v],key,size);
    return true;
}

/**
 * @brief      A new frame : the list from the top again.
 *
 * @param[in]  draw  false : only go through it, drawing nothing
 */
void DAIVideoStartFrame(bool draw) {
    drawing = draw;
    address = SCREEN_TOP;
    linesLeft = 0;
}

/**
 * @brief      The page blanking signal, which is IN7 : high before the list starts.
 */
bool DAIVideoBlanking(int line) {
    return line < LIST_START;
}

/**
 * @brief      Start the next line of the list : its mode and colour, the register it loads.
 */
static void _NextLine(void) {
    lineMode = _Byte(address);
    lineColour = _Byte(address - 1);
    if (lineColour & 0x80) registers[(lineColour >> 4) & 3] = lineColour & 0x0F;
    lineData = address - 2;
    int pairs = 1;                                                                  // Unit colour : one pair
    if (lineColour & 0x40) {
        int width = (lineMode >> 4) & 3;
        pairs = dotsAcross[width] / 8;
        if ((lineMode & 0x40) && width < 2) pairs++;                                // Text, at 88 and 176 dots
    }
    address = address - 2 - pairs * 2;
    linesLeft = (lineMode & 0x0F) + 1;
    lineRow = 0;
}

/**
 * @brief      Put a dot in the row : its colour, so many pixels wide.
 */
static inline uint8_t *_Dot(uint8_t *out,int colour,int pixels) {
    const uint8_t *c = bgr[colour];
    for (int i = 0;i < pixels;i++) { out[0] = c[0];out[1] = c[1];out[2] = c[2];out += 3; }
    return out;
}

/**
 * @brief      Draw a row of the current line.
 *
 * @param      out  Where its pixels go
 */
static void _DrawRow(uint8_t *out) {
    int width = (lineMode >> 4) & 3;
    int pairs = dotsAcross[width] / 8;                                              // Shown across the picture
    int pixels = (UNITS * 2) / dotsAcross[width];                                   // Each dot
    bool unit = (lineColour & 0x40) == 0;
    int type = lineMode >> 6;
    int background = -1;
    for (int p = 0;p < pairs;p++) {
        uint16_t a = unit ? lineData : lineData - p * 2;
        uint8_t high = _Byte(a),low = _Byte(a - 1);
        switch(type) {
            case 0:                                                                 // 4 colour graphics
                for (int b = 7;b >= 0;b--) {
                    out = _Dot(out,registers[(((high >> b) & 1) << 1) | ((low >> b) & 1)],pixels);
                }
                break;
            case 1: {                                                               // 4 colour text
                uint8_t bits = (lineRow < 16) ? charRom[high * 16 + lineRow] : 0;
                for (int b = 0;b < 8;b++) {
                    out = _Dot(out,registers[((bits >> b) & 1) | (((low >> (7 - b)) & 1) << 1)],pixels);
                }
                break;
            }
            case 2: {                                                               // 16 colour graphics
                if (background < 0) background = low & 0x0F;
                for (int b = 7;b >= 0;b--) {
                    if ((high >> b) & 1) {                                          // The foreground : the new
                        out = _Dot(out,low >> 4,pixels);                            // background starts.
                        background = low & 0x0F;
                    } else {
                        out = _Dot(out,background,pixels);
                    }
                }
                break;
            }
            case 3: {                                                               // 16 colour text
                uint8_t bits = (lineRow < 16) ? charRom[high * 16 + lineRow] : 0;
                for (int b = 0;b < 8;b++) {
                    out = _Dot(out,((bits >> b) & 1) ? (low >> 4) : (low & 0x0F),pixels);
                }
                break;
            }
        }
    }
}

/**
 * @brief      The beam has passed a line of the field : draw it, if it is shown.
 *
 * @param      line  0-311
 */
void DAIVideoLine(int line) {
    if (line < LIST_START) return;
    if (linesLeft == 0) _NextLine();
    if (drawing && line >= FIRST_SHOWN && line < FIRST_SHOWN + LINES_SHOWN) {
        int v = line - FIRST_SHOWN;
        if (_Changed(v)) {
            uint8_t *buffer = DSPRowBuffer();
            _DrawRow(buffer + LEFT * DSP_BYTES_PER_PIXEL);
            DSPRowOutput(buffer,LEFT * DSP_BYTES_PER_PIXEL,ROW_PIXELS * DSP_BYTES_PER_PIXEL,outY[v],outRows[v]);
        }
    }
    linesLeft--;
    lineRow++;
}

void DAIVideoEndFrame(void) {
    if (drawing) redrawAll = false;
}
