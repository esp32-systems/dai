// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      floppy_disk.c
//      Purpose :   The disks in the DAI Floppy Disk Drive, and their files.
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A .dsk is only the sectors, 320K : each track's 16, of 256 bytes, in order. What is written to the disk is written to its
//      place in the file, once the disk has been quiet for a second.
//
//      A .hfe is never written. The first time one is put in, a .dsk is made beside it with the same name, and that is what
//      goes in, then and every time after. If it can't be made, the disk is only in memory, and can't be written.
//
//      The WD2797 has all of each track, with its gaps, marks and CRCs. (_MakeTrack is from x1's x1_disk.c, and sam-coupe's.)
//

#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "common_module.h"
#include "storage_module.h"
#include "floppy_local.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define TRACK_SIZE      (6250)
#define MOST_FILE       (4 * 1024 * 1024)
#define SAVE_FRAMES     (50)                                                        // After it is quiet
#define EMPTY           (0xE5)

static char where[FLP_DRIVES][FS_MAXFILENAMESIZE+1];
static uint8_t *sectors[FLP_DRIVES];                                                // As they are in the file

const char *FLPName(int drive) { return where[drive]; }
bool FLPIsProtected(int drive) { return floppyFDC.disk[drive].isProtected; }

void *FLPAllocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    #endif
}

// *******************************************************************************************
//
//                                          Tracks
//
// *******************************************************************************************

static uint8_t *_Fill(uint8_t *p,uint8_t d,int count) { memset(p,d,count);return p + count; }

static uint16_t _CRC(const uint8_t *from,const uint8_t *end) {
    uint16_t crc = 0xFFFF;
    for (;from < end;from++) {
        crc ^= *from << 8;
        for (int i = 0;i < 8;i++) crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
    }
    return crc;
}

static uint8_t *_EndBlock(const uint8_t *from,uint8_t *p) {                         // Its CRC, from its mark
    const uint16_t crc = _CRC(from,p);
    *p++ = crc >> 8;*p++ = crc;
    return p;
}

static void _MakeTrack(uint8_t *to,int track,const uint8_t *data) {                 // The gaps are the card's own, as IDISK has them.
    uint8_t *p = _Fill(to,0x4E,80),*from,*end = to + TRACK_SIZE;
    for (int s = 1;s <= FLP_SECTORS;s++,data += FLP_SECTOR_SIZE) {
        p = _Fill(p,0,12);from = p;p = _Fill(p,0xA1,3);
        *p++ = 0xFE;*p++ = track;*p++ = 0;*p++ = s;*p++ = 1;
        p = _EndBlock(from,p);
        p = _Fill(p,0x4E,22);p = _Fill(p,0,12);from = p;p = _Fill(p,0xA1,3);
        *p++ = 0xFB;memcpy(p,data,FLP_SECTOR_SIZE);
        p = _EndBlock(from,p + FLP_SECTOR_SIZE);
        p = _Fill(p,0x4E,54);
    }
    _Fill(p,0x4E,end - p);
}

/**
 * @brief      Find a track's sectors.
 *
 * @param      found  Set to where each one's data is, or NULL
 */
static void _FindSectors(const uint8_t *b,int track,const uint8_t *found[FLP_SECTORS]) {
    int wanted = -1;
    memset(found,0,FLP_SECTORS * sizeof(found[0]));
    for (int i = 0;i + 10 < TRACK_SIZE;i++) {
        if (b[i] != 0xA1 || b[i + 1] != 0xA1 || b[i + 2] != 0xA1) continue;
        if (b[i + 3] == 0xFE) {
            const uint8_t *id = b + i + 4;
            wanted = (id[0] == track && id[3] == 1 && id[2] >= 1 && id[2] <= FLP_SECTORS) ? id[2] - 1 : -1;
            i += 9;
        } else if ((b[i + 3] == 0xFB || b[i + 3] == 0xF8) && wanted >= 0 && i + 6 + FLP_SECTOR_SIZE <= TRACK_SIZE) {
            found[wanted] = b + i + 4;wanted = -1;
            i += 5 + FLP_SECTOR_SIZE;
        }
    }
}

// *******************************************************************************************
//
//                                         The files
//
// *******************************************************************************************

/**
 * @brief      Write what has changed on a disk to its file.
 */
static void _Save(int drive) {
    FDCDISK *d = &floppyFDC.disk[drive];
    int32_t h = -1;
    bool ok = true,isOpen = false;
    if (d->data == NULL) return;
    for (int t = 0;t < FLP_TRACKS;t++) {
        const uint8_t *found[FLP_SECTORS];
        if (!d->isChanged[0][t]) continue;
        d->isChanged[0][t] = false;
        _FindSectors(d->data + t * TRACK_SIZE,t,found);
        for (int s = 0;s < FLP_SECTORS;s++) {
            const int at = (t * FLP_SECTORS + s) * FLP_SECTOR_SIZE;
            if (found[s] == NULL) { LOG("%s : track %d has no sector %d now",where[drive],t,s + 1);continue; }
            if (memcmp(sectors[drive] + at,found[s],FLP_SECTOR_SIZE) == 0) continue;
            memcpy(sectors[drive] + at,found[s],FLP_SECTOR_SIZE);
            if (!isOpen) { h = FSOpenMode(where[drive],FSMODE_READ | FSMODE_WRITE);isOpen = true;ok = h >= 0; }
            if (ok) ok = FSSeek(h,at) >= 0 && FSWrite(h,sectors[drive] + at,FLP_SECTOR_SIZE) == FLP_SECTOR_SIZE;
        }
    }
    if (h >= 0 && FSClose(h) < 0) ok = false;
    if (!ok) { LOG("Can't write to %s : it can't be written to now",where[drive]);d->isProtected = true; }
}

void FLPSave(void) { for (int i = 0;i < FLP_DRIVES;i++) _Save(i); }

void FLPUpdate(void) {
    static int quiet = 0;
    quiet = FDCIsBusy(&floppyFDC) ? 0 : quiet + 1;
    if (quiet == SAVE_FRAMES) FLPSave();
}

static uint8_t *_ReadFile(const char *name,int *size) {
    const int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_READ) : -1;
    if (h < 0) return NULL;
    *size = FSSize(h);
    uint8_t *data = (*size > 0 && *size <= MOST_FILE) ? FLPAllocate(*size) : NULL;
    if (data != NULL && FSRead(h,data,*size) != *size) { free(data);data = NULL; }
    FSClose(h);
    return data;
}

/**
 * @brief      Make a .dsk. One that is there already is left as it is.
 */
static bool _WriteNew(const char *name,const uint8_t *data) {
    const int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_WRITE | FSMODE_NEW) : -1;
    if (h < 0) return false;
    bool ok = FSWrite(h,(void *)data,FLP_DISK_SIZE) == FLP_DISK_SIZE;
    if (FSClose(h) < 0) ok = false;
    if (!ok) FSDelete((char *)name);                                                // (Only part of it is there.)
    return ok;
}

bool FLPNew(const char *name) {
    uint8_t *data = FLPAllocate(FLP_DISK_SIZE);
    if (data == NULL) return false;
    memset(data,EMPTY,FLP_DISK_SIZE);
    const bool ok = _WriteNew(name,data);
    free(data);
    return ok;
}

/**
 * @brief      Put a disk in, or take one out. What was written to the last one is saved. The same file can't be in both.
 */
bool FLPInsert(int drive,const char *name) {
    FDCDISK new = { NULL };
    uint8_t *data = NULL;
    char file[FS_MAXFILENAMESIZE+1] = "";
    if (name != NULL && name[0] != '\0') {
        int size,bad = 0;
        const char *dot = strrchr(name,'.');
        if (strlen(name) > FS_MAXFILENAMESIZE) return false;
        strcpy(file,name);
        if (dot != NULL && strcasecmp(dot,".hfe") == 0) {
            strcpy(file + (dot - name),".dsk");
            FSOBJECTINFO info;
            if (FSStatus(file,&info) != 0) {                                        // Not made yet
                uint8_t *hfe = _ReadFile(name,&size);
                if (hfe != NULL) data = FLPFromHFE(hfe,size,&bad);
                free(hfe);
                if (data == NULL) return false;
                if (bad > 0) LOG("%s : %d sectors are damaged",name,bad);
                if (!_WriteNew(file,data)) { strcpy(file,name);new.isProtected = true; }
            }
        }
        if (strcasecmp(file,where[1 - drive]) == 0) { free(data);return false; }    // (Each would write over the other's.)
        if (data == NULL) {
            data = _ReadFile(file,&size);
            if (data == NULL) return false;
            if (size != FLP_DISK_SIZE) { free(data);return false; }
            FSOBJECTINFO info;
            if (FSStatus(file,&info) == 0 && info.isProtected) new.isProtected = true;
        }
        new.tracks = FLP_TRACKS;new.sides = 1;new.trackSize = TRACK_SIZE;
        new.data = FLPAllocate(FLP_TRACKS * TRACK_SIZE);
        if (new.data == NULL) { free(data);return false; }
        for (int t = 0;t < FLP_TRACKS;t++) _MakeTrack(new.data + t * TRACK_SIZE,t,data + t * FLP_SECTORS * FLP_SECTOR_SIZE);
    }
    _Save(drive);
    if (FDCIsBusy(&floppyFDC) && floppyFDC.drive == drive) {                        // It has a pointer to the old one.
        FDCReset(&floppyFDC);
        floppyFDC.drive = drive;floppyFDC.interrupt = true;                         // (The card is told that it is over.)
    }
    free(floppyFDC.disk[drive].data);free(sectors[drive]);
    floppyFDC.disk[drive] = new;sectors[drive] = data;
    strcpy(where[drive],file);
    FLPDiskChanged();
    return true;
}
