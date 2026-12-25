// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      disassembler.c
//      Purpose :   8080 debugger : disassembly, and where step over stops.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "common_module.h"
#include "cpu_module.h"
#include "cpu_debugger.h"
#include "debugger_local.h"

/**
 * @brief      A byte of memory, as the CPU sees it, with no I/O side effects.
 */
static uint8_t _Peek(uint16_t address) {
    return dbgPeek(address);
}

/**
 * @brief      Disassemble one instruction (Z80 mnemonics).
 *
 * @param[in]  address  Where it is
 * @param      buffer   The text
 *
 * @return     The instruction's length
 */
int DBGDisassemble(uint16_t address,char *buffer) {
    return CPUDisassemble(address,_Peek,buffer);
}

/**
 * @brief      Where step over stops : after a call (call, call cc, and the undocumented
 *             $DD $ED $FD, which an 8080 runs as call) or an rst.
 *
 * @param[in]  address  The instruction
 *
 * @return     The address after it, or -1 if it is not one of those.
 */
int32_t DBGStepOverAddress(uint16_t address) {
    uint8_t op = _Peek(address);
    bool call = op == 0xCD || op == 0xDD || op == 0xED || op == 0xFD ||             // call nn, call* nn
                (op & 0xC7) == 0xC4 ||                                              // call cc,nn
                (op & 0xC7) == 0xC7;                                                // rst n
    if (!call) return -1;
    char text[64];
    return (uint16_t)(address + DBGDisassemble(address,text));
}
