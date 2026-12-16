// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_state.c
//      Purpose :   Intel 8080 CPU emulation : its state, and what changes it from outside.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include "cpu_module.h"

CPU8080STATE cpu8080 = { .f = CPU_F_1,.breakAddress = { -1,-1 } };

/**
 * @brief      Set the INT line. An interrupt is taken at the end of an instruction, if
 *             interrupts are enabled (ei) ; the line stays as it is until changed.
 *
 * @param      asserted  true if a device is interrupting
 */
void CPUSetINT(bool asserted) {
    cpu8080.intLine = asserted;
}

/**
 * @brief      End CPUExecute() at the end of this instruction.
 */
void CPUStopExecution(void) {
    cpu8080.stopExecution = true;
}
