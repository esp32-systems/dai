// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      floppy_local.h
//      Purpose :   The DAI Floppy Disk Drive : what its files share.
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include "floppy_module.h"
#include "wd1793_module.h"

#define FLP_TRACKS          (80)                                                    // One side, double density
#define FLP_SECTORS         (16)
#define FLP_SECTOR_SIZE     (256)
#define FLP_DISK_SIZE       (FLP_TRACKS * FLP_SECTORS * FLP_SECTOR_SIZE)            // 320K

extern FDC floppyFDC;

void FLPDiskChanged(void);                                                          // One has gone in, or come out
void *FLPAllocate(int size);                                                        // Cleared ; PSRAM on the board
uint8_t *FLPFromHFE(const uint8_t *file,int size,int *bad);                         // Its sectors, or NULL
