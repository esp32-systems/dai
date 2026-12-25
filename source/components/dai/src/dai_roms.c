// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_roms.c
//      Purpose :   The ROMs, and the changes that can be made to them.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The ROMs are files (documents/roms.md), and are kept as they came. Two changes are made to a copy,
//      unless the menu or an option says not to :
//
//          The start screen is dark blue, with "DAI Personal Computer" in the middle of it. Only these
//          bytes of the fixed ROM change, so everything else in it is where it was.
//
//          The characters $20-$7E are the Carton font's (carton.h). It has eight rows each, the left dot
//          in bit 7. The DAI's have 16, the left dot in bit 0. The graphics characters are the DAI's own,
//          and so is $60, as a ZX Spectrum's font has a pound sign there.
//

#include <string.h>
#include "dai_module.h"
#include "daivideo_module.h"
#include "carton.h"

#define FIRST_CHANGED   (0x20)
#define LAST_CHANGED    (0x7E)
#define NOT_CHANGED     (0x60)

static const uint8_t *fixedRom;                                                     // As they came
static const uint8_t *charRom;
static uint8_t cartonRom[DAI_CHARROM_SIZE];
static bool ownRom = false,ownFont = false;                                         // The DAI's, not changed

static const uint8_t change1[] = { 0x0D,0x0B,0x19,0x11,0xCC,0xFF,0xCD,0xF9,0xCE };
static const uint8_t change2[] = "  DAI Personal      _         Computer";
static const uint8_t change3[] = { 0x01,0x0F,0x01,0x01 };

static const struct {                                                               // Where in the ROM, what, and how much
    uint16_t offset;
    const uint8_t *bytes;
    uint16_t count;
} changes[] = {
    { 0x075A,change1,sizeof(change1) },                                             // Drawing it
    { 0x07AB,change2,sizeof(change2) - 1 },                                         // The words (without the C string's 0)
    { 0x07E2,change3,sizeof(change3) }                                              // The colours
};

static void _MakeCarton(void) {
    memcpy(cartonRom,charRom,DAI_CHARROM_SIZE);
    for (int c = FIRST_CHANGED;c <= LAST_CHANGED;c++) {
        if (c == NOT_CHANGED) continue;
        uint8_t *out = cartonRom + c * 16;
        memset(out,0,16);
        for (int row = 0;row < 8;row++) {
            const uint8_t bits = FONT_CARTON_BITMAP[(c - FIRST_CHANGED) * 8 + row];
            for (int i = 0;i < 8;i++) if (bits & (0x80 >> i)) out[row] |= 1 << i;
        }
    }
}

static void _UseRom(void) {
    uint8_t *rom = DAISetFixedRom(fixedRom);
    for (unsigned i = 0;!ownRom && i < sizeof(changes) / sizeof(changes[0]);i++) memcpy(rom + changes[i].offset,changes[i].bytes,changes[i].count);
}

/**
 * @brief      Give it its ROMs, before DAIInitialise(). They must stay where they are.
 *
 * @param[in]  fixed       $C000-$DFFF, 8K
 * @param[in]  banks       The four at $E000, 4K each
 * @param[in]  characters  4K
 */
void DAISetROMs(const uint8_t *fixed,const uint8_t *const banks[4],const uint8_t *characters) {
    fixedRom = fixed;charRom = characters;
    DAISetBankRoms(banks);
    _MakeCarton();
    _UseRom();
}

/**
 * @brief      Use the DAI's own fixed ROM, or the one with the new start screen. It should be reset after.
 */
void DAISetOwnRom(bool own) {
    ownRom = own;
    if (fixedRom != NULL) _UseRom();
}

void DAISetOwnFont(bool own) {
    ownFont = own;
    DAIVideoSetCharRom(DAIGetCharRom());
}

bool DAIHasOwnRom(void) { return ownRom; }
bool DAIHasOwnFont(void) { return ownFont; }
const uint8_t *DAIGetCharRom(void) { return ownFont ? charRom : cartonRom; }
