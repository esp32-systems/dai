//
//      Made by source/scripts/romsymbols.py from rom-source/build/*.sym : do not edit.
//

#pragma once

#define DAI_SYM_InputLine20                  (0xDD2A)                                // the line input's wait for a key : ready (fixed)
#define DAI_SYM_InputLine                    (0xDD1F)                                // the line input (fixed)
#define DAI_SYM_RunEditAll10                 (0xE20D)                                // the editor's wait for a key (bank0)
#define DAI_SYM_RunEditAll10_BANK            (0)
#define DAI_SYM_RunEditGo10                  (0xE21F)                                // the editor's wait for a key after BREAK (bank0)
#define DAI_SYM_RunEditGo10_BANK             (0)
#define DAI_SYM_WaitForSpace                 (0xD6DA)                                // the tape's wait for a space (SAVE, CHECK ...) (fixed)
#define DAI_SYM_ColdStart                    (0xC719)                                // the reset (fixed)
#define DAI_SYM_UtilityScanKeyboard          (0xEF83)                                // the monitor's wait for a key : ready (bank3)
#define DAI_SYM_UtilityScanKeyboard_BANK     (3)
#define DAI_SYM_TapeReadLeader               (0xD480)                                // tape trap : find a leader (fixed)
#define DAI_SYM_TapeReadByte                 (0xD4D4)                                // tape trap : read a byte (fixed)
#define DAI_SYM_TapeWriteLeader              (0xD4ED)                                // tape trap : write a leader (fixed)
#define DAI_SYM_TapeWriteByte                (0xD509)                                // tape trap : write a byte (fixed)
#define DAI_SYM_TapeWriteTrailer             (0xD550)                                // tape trap : write a trailer (fixed)
#define DAI_SYM_TapeMotorOn                  (0xD42E)                                // the motor on, then a wait (fixed)
#define DAI_SYM_TapeMotorOff                 (0xD445)                                // the motor off (fixed)
#define DAI_SYM_Delay                        (0xDE41)                                // the wait after the motor goes on (fixed)
