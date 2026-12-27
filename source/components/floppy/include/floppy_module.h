// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      floppy_module.h
//      Purpose :   The DAI Floppy Disk Drive : its controller card, and its disks. Interface.
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>

#define FLP_DRIVES          (2)
#define FLP_ROM_SIZE        (0x1000)                                                // The card's, "SDOS/80 290783"
#define FLP_CLOCK           (4000000)                                               // Its 8085, with an 8MHz crystal

//
//      The card (floppy_card.c). It is only there if it has its ROM, and a disk was in when the DAI was
//      last reset, or one has been put in since.
//
void FLPSetROM(const uint8_t *rom);                                                 // NULL : there is no card
bool FLPHasROM(void);
bool FLPIsOn(void);
void FLPReset(void);                                                                // With the DAI
void FLPRunTo(uint64_t cycles);                                                     // The DAI's 2MHz cycles, since its reset
uint8_t FLPRead(int port,uint64_t cycles);                                          // The DAI's 8255 : 0-2 are A to C, 3 control
void FLPWrite(int port,uint8_t data,uint64_t cycles);
bool FLPIsBusy(void);                                                                // A disk is being used, or was just now
void FLPShowState(char *buffer,int size);                                           // For control.py

//
//      The disks (floppy_disk.c, floppy_hfe.c)
//
bool FLPInsert(int drive,const char *name);                                         // NULL or "" takes it out. false : it can't be used
bool FLPNew(const char *name);                                                      // Make an empty one, for IDISK
const char *FLPName(int drive);                                                     // The file, or ""
bool FLPIsProtected(int drive);
void FLPUpdate(void);                                                               // Each frame : saves what was written
void FLPSave(void);                                                                 // Now
