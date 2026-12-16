// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_disassemble.c
//      Purpose :   Intel 8080 disassembler, in Z80 mnemonics.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      As the ROM source writes them : ld a,(hl), jp nz,$C000, rst $20, numbers in hex with
//      a $. The opcodes the 8080 doesn't document have a * after their name (nop*, call*).
//

#include "cpu_module.h"

/**
 * @brief      Disassemble one instruction.
 *
 * @param      address  Where it is
 * @param      read8    Reads a byte of memory
 * @param      buffer   The text goes here (at least 32 characters)
 *
 * @return     Its length, 1 to 3 bytes.
 */
int CPUDisassemble(uint16_t address,uint8_t (*read8)(uint16_t),char *buffer) {
    const CPUOPCODEINFO *info = &cpuOpcodes[read8(address)];
    uint8_t n = read8((uint16_t)(address + 1));
    uint16_t nn = n | (read8((uint16_t)(address + 2)) << 8);
    char *out = buffer;
    for (const char *p = info->name;*p != '\0';) {
        if (strncmp(p,"{nn}",4) == 0) { out += sprintf(out,"$%04X",nn);p += 4; }
        else if (strncmp(p,"{n}",3) == 0) { out += sprintf(out,"$%02X",n);p += 3; }
        else *out++ = *p++;
    }
    *out = '\0';
    return info->length;
}
