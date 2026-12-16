// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_tape_local.h
//      Purpose :   The tape held in memory : its records, and where it came from.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include "dai_module.h"
#include "storage_module.h"

#define TAPE_MAX_RECORDS    (256)
#define TAPE_HEADER_SIZE    (2048)
#define TAPE_MAX_SIZE       (4 * 1024 * 1024)                                       // The most a tape may hold

typedef struct _Tape {
    DAITAPEKIND kind;                                                               // What the deck was given
    char name[FS_MAXFILENAMESIZE+1];                                                // Its name in the storage
    uint8_t *data;                                                                  // The records, one after another
    uint32_t size,capacity;
    int count;                                                                      // The records : where, how long
    uint32_t start[TAPE_MAX_RECORDS],length[TAPE_MAX_RECORDS];
    char header[TAPE_HEADER_SIZE];                                                  // A composite's "key: value" lines
} TAPE;

void TAPEmpty(TAPE *t);
bool TAPLoad(TAPE *t,const char *name);                                             // A file or a directory
bool TAPAppend(TAPE *t,const uint8_t *record,uint32_t length);                      // A record, in memory
uint32_t TAPRecordLength(const uint8_t *p,uint32_t available);                      // 0 if not a whole, good record
bool TAPRecordName(const uint8_t *record,uint32_t length,char *name,int size);
bool TAPSaveRecord(TAPE *t,const uint8_t *record,uint32_t length);                 // To the storage, as section 3.6
