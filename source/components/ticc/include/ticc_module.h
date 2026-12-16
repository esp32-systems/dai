// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ticc_module.h
//      Purpose :   The TMS 5501 (the DAI's TICC) : timers, interrupts, keyboard ports, serial.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>

//
//      The eight interrupts, in priority order (0 first) : each is taken as rst n * 8.
//
#define TICC_INT_TIMER1     (0x01)                                                  // rst $00
#define TICC_INT_TIMER2     (0x02)                                                  // rst $08
#define TICC_INT_EXTERNAL   (0x04)                                                  // rst $10 : on the DAI, stack overflow
#define TICC_INT_TIMER3     (0x08)                                                  // rst $18
#define TICC_INT_RECEIVE    (0x10)                                                  // rst $20
#define TICC_INT_TRANSMIT   (0x20)                                                  // rst $28
#define TICC_INT_TIMER4     (0x40)                                                  // rst $30
#define TICC_INT_IN7        (0x80)                                                  // rst $38 : IN7 or timer 5

#define TICC_TICK_US        (64)                                                    // Timers count in 64us

void TICCReset(void);
uint8_t TICCRead(int reg);                                                          // Registers 0-15 ($FFF0-$FFFF)
void TICCWrite(int reg,uint8_t data);
void TICCTick(void);                                                                // 64us have passed
void TICCSetIN7(bool level);                                                        // The IN7 input (a rising edge interrupts)
bool TICCGetIN7(void);
void TICCInterrupt(uint8_t source);                                                 // An interrupt from outside (TICC_INT_EXTERNAL)
uint8_t TICCAcknowledge(void);                                                      // INTA : the rst to run, the interrupt cleared
uint8_t TICCKeyboardRows(void);                                                     // The output port : the keyboard rows
