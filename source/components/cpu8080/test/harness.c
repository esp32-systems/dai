// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      harness.c
//      Purpose :   Runs a CP/M 8080 test program (.COM) on the 8080 core.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      harness <program.COM> [cycles expected]
//
//      As much of CP/M as the test programs use : the program at $0100, a call to $0005 is
//      the BDOS (C = 2 prints E, C = 9 prints the text at DE up to a $), a jump to $0000
//      ends it. Prints what the program prints, then the instructions and cycles run.
//      Exits 1 if the program printed "ERROR" or "FAIL", or the cycles are not those
//      expected.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

static uint8_t memory[0x10000];

#define CPU_READ8(a)        (memory[a])
#define CPU_WRITE8(a,d)     memory[a] = (d)
#include "cpu_execute.h"

static char output[1 << 16];
static int outputLength = 0;

static void _Print(char c) {
    putchar(c);fflush(stdout);
    if (outputLength < (int)sizeof(output) - 1) output[outputLength++] = c;
}

int main(int argc,char *argv[]) {
    if (argc < 2) { fprintf(stderr,"harness <program.COM> [cycles]\n");return 2; }
    FILE *f = fopen(argv[1],"rb");
    if (f == NULL) { perror(argv[1]);return 2; }
    size_t n = fread(memory + 0x100,1,0x10000 - 0x100,f);
    fclose(f);
    memory[0x0005] = 0xC9;                                                          // ret : the BDOS returns.
    CPUReset();
    cpu8080.pc = 0x100;
    cpu8080.sp = 0xF000;
    uint64_t instructions = 0;
    while (true) {
        if (cpu8080.pc == 0x0000) break;                                            // Warm boot : the end.
        if (cpu8080.pc == 0x0005) {                                                 // The BDOS
            if (cpu8080.c == 2) _Print(cpu8080.e);
            if (cpu8080.c == 9) {
                for (uint16_t a = (cpu8080.d << 8) | cpu8080.e;memory[a] != '$';a++) _Print(memory[a]);
            }
        }
        CPUExecute(1);                                                              // One instruction
        instructions++;
        if (cpu8080.halted) { printf("\n(halted at $%04X)\n",cpu8080.pc - 1);break; }
    }
    output[outputLength] = '\0';
    printf("\n%s : %zu bytes, %llu instructions, %llu cycles\n",argv[1],n,
           (unsigned long long)instructions,(unsigned long long)cpu8080.totalCycles);
    bool failed = strstr(output,"ERROR") != NULL || strstr(output,"FAIL") != NULL || strstr(output,"failed") != NULL;
    if (argc > 2 && strtoull(argv[2],NULL,10) != cpu8080.totalCycles) {
        printf("Expected %s cycles\n",argv[2]);
        failed = true;
    }
    return failed ? 1 : 0;
}
