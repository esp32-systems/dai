// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_io.c
//      Purpose :   The DAI's devices, $F000-$FFFF.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      $F000-$F7FF  nothing : reads $FF ; a write is the stack overflow interrupt
//      $F800-$F8FF  static RAM, the stack
//      $F900-$FAFF  nothing
//      $FBxx        the AMD 9511 : none, so its status reads $FF (bit 7 : not there)
//      $FCxx        the 8253 (sound, and the paddles' timer : dai_sound.c)
//      $FDxx        discrete I/O : $FD00 read, $FD01 starts the paddles, $FD04-$FD06 write
//      $FExx        the 8255 (DCE bus) : the disk drives' card (floppy). Without it its ports read
//                   0 (a 1 in bit 5 of port C is a disk offering a bootstrap, which the ROM waits for)
//      $FFxx        the TICC (the low 4 bits)
//
//      Each device decodes only the top byte and a few low bits, so they repeat through
//      their page ($FFF3 is $FF03).
//

#include <string.h>
#include <stdlib.h>
#include "dai_module.h"
#include "ticc_module.h"
#include "floppy_module.h"

static uint8_t stackRam[256];
static uint8_t outputPort;                                                          // $FD06

void DAIResetIO(void) {
    memset(stackRam,0,sizeof(stackRam));
    outputPort = 0;
    DAISoundReset();
}

/**
 * @brief      $FD00 : bit 2 page signal, 3 serial output ready, 4 and 5 paddle buttons,
 *             6 random (the noise), 7 cassette input.
 */
static uint8_t _InputPort(void) {
    return 0x08 | DAIPaddleButtons() | ((rand() & 1) ? 0x40 : 0);
}

uint8_t DAIReadIO(uint16_t address) {
    switch(address >> 8) {
        case 0xF8:
            return stackRam[address & 0xFF];
        case 0xFC:
            return DAISoundRead(address);
        case 0xFD:
            if ((address & 7) == 0) return _InputPort();
            if ((address & 7) == 1) DAIPaddleTrigger(outputPort);                   // Starts the paddle's pulse
            return 0xFF;
        case 0xFE:
            return FLPRead(address & 3,DAICycles());
        case 0xFF:
            if ((address & 15) == 1) {                                              // The keyboard's columns, and IN7
                return DAIKeyboardColumns(TICCKeyboardRows()) | (TICCGetIN7() ? 0x80 : 0);
            }
            return TICCRead(address & 15);
    }
    return 0xFF;
}

void DAIWriteIO(uint16_t address,uint8_t data) {
    if (address < 0xF800) {                                                         // Stack overflow
        TICCInterrupt(TICC_INT_EXTERNAL);
        return;
    }
    switch(address >> 8) {
        case 0xF8:
            stackRam[address & 0xFF] = data;break;
        case 0xFC:
            DAISoundWrite(address,data);break;
        case 0xFD:
            switch(address & 7) {
                case 1:
                    DAIPaddleTrigger(outputPort);break;
                case 4:case 5:
                    DAISoundSetVolumes((address & 7) - 4,data);break;
                case 6:
                    outputPort = data;
                    DAISetBank(data >> 6);
                    DAITapeSetMotor((data & 0x30) != 0x30);                         // Bits 4, 5 : a motor, if low
                    break;
            }
            break;
        case 0xFE:
            FLPWrite(address & 3,data,DAICycles());break;
        case 0xFF:
            TICCWrite(address & 15,data);break;
    }
}
