// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ticc.c
//      Purpose :   The TMS 5501 (the DAI's TICC) : timers, interrupts, keyboard ports, serial.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Registers (the DAI's addresses $FFF0-$FFFF ; the low 4 bits are used, so they repeat
//      down to $FF00) :
//
//      read  0  serial input           write 4  command : 0 reset, 1 break, 2 interrupt 7
//            1  input port (the                       from IN7 (1) or timer 5 (0), 3 INTA
//               machine's : keyboard)                 enable
//            2  interrupt address      write 5  baud rate
//               (rst of the first      write 6  serial output
//               pending, cleared)      write 7  output port (keyboard rows)
//            3  status                 write 8  interrupt mask
//                                      write 9-13  timers 1-5, in 64us
//
//      A timer counts down one each 64us, and interrupts when it reaches 0 (written as 0,
//      at once). An interrupt stays pending until it is taken (INTA, or the interrupt
//      address register read) or the TICC is reset ; INT is asserted while one that the
//      mask allows is pending. Serial : nothing is ever received, and the transmitter is
//      always ready (the base machine has no RS232).
//
//      See documents/library/ticc.md
//

#include "ticc_module.h"
#include "cpu_module.h"

static uint8_t pending;                                                             // Interrupts waiting
static uint8_t mask;                                                                // Interrupt mask
static uint8_t command;
static uint8_t outputPort;
static uint16_t timers[5];                                                          // 0 : stopped
static bool in7;

static const uint8_t timerInterrupt[5] = { TICC_INT_TIMER1,TICC_INT_TIMER2,TICC_INT_TIMER3,TICC_INT_TIMER4,TICC_INT_IN7 };

/**
 * @brief      INT to the CPU, from the pending interrupts the mask allows.
 */
static void _Update(void) {
    CPUSetINT((pending & mask) != 0);
}

/**
 * @brief      Reset, as at power on.
 */
void TICCReset(void) {
    pending = mask = command = outputPort = 0;
    for (int i = 0;i < 5;i++) timers[i] = 0;
    _Update();
}

/**
 * @brief      The first (highest priority) interrupt pending and allowed, cleared.
 *
 * @return     Its rst instruction ($C7, $CF ... $FF), or rst $38 if there is none.
 */
uint8_t TICCAcknowledge(void) {
    uint8_t ready = pending & mask;
    int n = 0;
    while (n < 7 && (ready & (1 << n)) == 0) n++;
    pending &= ~(1 << n);
    _Update();
    return 0xC7 | (n << 3);
}

/**
 * @brief      Read a register.
 *
 * @param      reg   0-15
 */
uint8_t TICCRead(int reg) {
    switch(reg & 15) {
        case 0:
            return 0;                                                               // Serial input : nothing received
        case 2:
            return TICCAcknowledge();
        case 3:
            return 0x10 | 0x04 | ((pending & mask) ? 0x20 : 0);                     // Ready to send, the input line idle
    }
    return 0xFF;                                                                    // (1 is the machine's.)
}

/**
 * @brief      Write a register.
 *
 * @param      reg   0-15
 * @param      data  The byte
 */
void TICCWrite(int reg,uint8_t data) {
    reg &= 15;
    switch(reg) {
        case 4:
            command = data;
            if (data & 1) {                                                         // Reset : nothing pending, timers stop.
                pending = 0;
                for (int i = 0;i < 5;i++) timers[i] = 0;
            }
            break;
        case 7:
            outputPort = data;break;
        case 8:
            mask = data;break;
        case 9:case 10:case 11:case 12:case 13:
            timers[reg - 9] = data;
            if (data == 0) TICCInterrupt(timerInterrupt[reg - 9]);                  // 0 : at once.
            break;
    }
    _Update();
}

/**
 * @brief      64us have passed : the timers count.
 */
void TICCTick(void) {
    for (int i = 0;i < 5;i++) {
        if (timers[i] != 0 && --timers[i] == 0) {
            if (i < 4 || (command & 4) == 0) TICCInterrupt(timerInterrupt[i]);      // (Timer 5 only if IN7 isn't used.)
        }
    }
}

/**
 * @brief      The IN7 input : on the DAI, the video's page blanking (20ms).
 *
 * @param      level  Its level : a rising edge interrupts, if command bit 2 chooses it.
 */
void TICCSetIN7(bool level) {
    if (level && !in7 && (command & 4)) TICCInterrupt(TICC_INT_IN7);
    in7 = level;
}

bool TICCGetIN7(void) {
    return in7;
}

/**
 * @brief      An interrupt, from a timer or from outside.
 *
 * @param      source  TICC_INT_...
 */
void TICCInterrupt(uint8_t source) {
    pending |= source;
    _Update();
}

/**
 * @brief      The output port, which selects the keyboard's rows.
 */
uint8_t TICCKeyboardRows(void) {
    return outputPort;
}
