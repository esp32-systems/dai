// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      floppy_hfe.c
//      Purpose :   Reading .hfe files : disks as they were read from real ones.
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A .hfe has each track's bits, as they came off the disk. There are two kinds of DAI disk :
//
//          320K    80 tracks of 16 sectors of 256 bytes, in MFM : the card's own
//          80K     35 tracks of 18 sectors of 128 bytes, in FM, for an earlier card, whose ROM isn't known. A
//                  sector's ID is only its track, its number and a CRC, so a WD2797 can't read it.
//
//      Both have the same directory : at track 0, sector 1, 21 bytes for each file, and none goes over two sectors.
//
//          0-15    Its name (11), and spaces
//          16      N, W if it can't be written, F0 if it was deleted, or FF for the end
//          17,18   The track and sector it starts at (at the end, where the next will be)
//          19,20   How many sectors it has, the high byte first
//
//      So an 80K disk is made into a 320K one, by copying its files. Two of its sectors go in one, but of the
//      directory : the card's DOS puts only 6 entries in a sector of either size, and leaves the rest 0.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "floppy_local.h"

#define TRACKS_80K      (35)
#define SECTORS_80K     (18)
#define SIZE_80K        (128)
#define COUNT_80K       (TRACKS_80K * SECTORS_80K)

#define ENTRY_SIZE      (21)
#define ENTRY_KIND      (16)
#define ENTRIES         (6)                                                         // In a sector
#define KIND_END        (0xFF)
#define EMPTY           (0xE5)                                                      // What formatting fills it with

//
//      Marks. In MFM three $A1s without a clock bit, then the byte. In FM the byte's own clock is missing some, and each
//      of its bits is two of the file's.
//
#define MFM_SYNC        (0x448944894489ULL)
#define MFM_SYNC_BITS   (0xFFFFFFFFFFFFULL)
#define FM_ID           (0xAA222AA8UL)
#define FM_DATA         (0xAA2228AAUL)
#define FM_DELETED      (0xAA222888UL)

static const uint8_t *file;
static int fileSize;
static uint8_t *cells = NULL;                                                       // A track of side 0, a bit in each byte
static int cellCount;

/**
 * @brief      Get a track's bits. Its two sides are in turn, 256 bytes of each, and the lowest bit is first.
 */
static bool _ReadCells(int track) {
    const uint8_t *entry = file + (file[18] | (file[19] << 8)) * 512 + track * 4;
    if (track >= file[9] || entry + 4 > file + fileSize) return false;
    const int at = (entry[0] | (entry[1] << 8)) * 512,bytes = (entry[2] | (entry[3] << 8)) / 2;
    cellCount = 0;
    for (int i = 0;i < bytes;i++) {
        const int p = at + (i / 256) * 512 + (i & 255);
        if (p >= fileSize) return false;
        for (int bit = 0;bit < 8;bit++) cells[cellCount++] = (file[p] >> bit) & 1;
    }
    return cellCount > 0;
}

static uint8_t _Byte(int at,int width) {                                            // width is 1 in MFM, 2 in FM
    uint8_t b = 0;
    for (int bit = 0;bit < 8;bit++) {
        int p = (at + (bit * 2 + 1) * width) % cellCount;
        b = (b << 1) | (cells[p] | ((width == 2) ? cells[(p + 1) % cellCount] : 0));
    }
    return b;
}

static uint16_t _CRC(uint16_t crc,uint8_t d) {
    crc ^= d << 8;
    for (int i = 0;i < 8;i++) crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
    return crc;
}

/**
 * @brief      Read a block : its mark, its bytes and its CRC.
 *
 * @return     true if the CRC is right
 */
static bool _Block(int at,bool isFM,uint8_t *to,int count) {
    uint16_t crc = isFM ? 0xFFFF : 0xCDB4;                                          // (After the three $A1s)
    const int width = isFM ? 2 : 1;
    crc = _CRC(crc,_Byte(at,width));
    for (int i = 0;i < count + 2;i++) {
        const uint8_t d = _Byte(at + (i + 1) * 16 * width,width);
        if (i < count) to[i] = d;
        crc = _CRC(crc,d);
    }
    return crc == 0;
}

/**
 * @brief      Find a track's sectors.
 *
 * @param[in]  isFM   An 80K disk's
 * @param      to     Where the track's sectors go, in the order of their numbers
 * @param      state  Of each : 0 it isn't there, 1 it is damaged, 2 it is right
 *
 * @return     How many there are
 */
static int _ReadTrack(int track,bool isFM,uint8_t *to,uint8_t *state) {
    const int count = isFM ? SECTORS_80K : FLP_SECTORS,size = isFM ? SIZE_80K : FLP_SECTOR_SIZE;
    static uint8_t data[FLP_SECTOR_SIZE];
    int found = 0,wanted = -1,since = 0;
    uint64_t last = 0;
    if (!_ReadCells(track) || cellCount < 4096) return 0;
    for (int i = 0;i < cellCount + 4096;i++) {                                      // (One can go over the end.)
        last = (last << 1) | cells[i % cellCount];
        since++;
        int mark = -1,at = 0;
        if (isFM) {
            const uint32_t now = (uint32_t)last;
            if (now == FM_ID || now == FM_DATA || now == FM_DELETED) { at = i - 31 + cellCount;mark = _Byte(at % cellCount,2); }
        } else if ((last & MFM_SYNC_BITS) == MFM_SYNC) { at = i + 1;mark = _Byte(at,1); }
        if (mark == 0xFE) {
            uint8_t id[4] = { 0,0,0,1 };
            const bool isRight = _Block(at,isFM,id,isFM ? 2 : 4);
            const int sector = isFM ? id[1] : id[2];
            wanted = (isRight && id[0] == track && id[3] == 1 && sector >= 1 && sector <= count) ? sector - 1 : -1;
            since = 0;
        } else if ((mark == 0xFB || mark == 0xF8) && wanted >= 0 && since < 2048) {
            const bool isRight = _Block(at,isFM,data,size);
            if (state[wanted] == 0) found++;
            if (state[wanted] != 2) { memcpy(to + wanted * size,data,size);state[wanted] = isRight ? 2 : 1; }
            wanted = -1;
        }
    }
    return found;
}

/**
 * @brief      Make a 320K disk with an 80K one's files.
 *
 * @param[in]  old    Its sectors
 * @param[in]  state  and how they were read
 * @param      new    The new disk
 * @param      bad    Counts those in files that were damaged
 */
static bool _Convert(const uint8_t *old,const uint8_t *state,uint8_t *new,int *bad) {
    int next = 0,count = 0;
    memset(new,0,FLP_SECTOR_SIZE * FLP_SECTORS);
    for (int n = 0;n <= SECTORS_80K * ENTRIES;n++) {
        if (count == FLP_SECTORS * ENTRIES) return false;                           // The 320K disk's is shorter.
        const uint8_t *from = old + n / ENTRIES * SIZE_80K + n % ENTRIES * ENTRY_SIZE;
        const bool isEnd = n == SECTORS_80K * ENTRIES || from[ENTRY_KIND] == KIND_END || from[0] == 0 || from[0] == EMPTY;
        if (n < SECTORS_80K * ENTRIES && n % ENTRIES == 0 && state[n / ENTRIES] != 2) (*bad)++;
        uint8_t *to = new + count / ENTRIES * FLP_SECTOR_SIZE + count % ENTRIES * ENTRY_SIZE;
        count++;
        if (isEnd) {
            to[ENTRY_KIND] = KIND_END;to[17] = next / FLP_SECTORS;to[18] = next % FLP_SECTORS + 1;
            return count > 1;
        }
        const int start = from[17] * SECTORS_80K + from[18] - 1;
        int length = (from[19] << 8) | from[20];
        if (from[18] == 0 || start + length > COUNT_80K) return false;
        int size = (length + 1) / 2;
        if (n == 0) { size = FLP_SECTORS;length = 0; }                              // The directory itself
        if (next + size > FLP_TRACKS * FLP_SECTORS) return false;
        memcpy(to,from,ENTRY_SIZE);
        to[17] = next / FLP_SECTORS;to[18] = next % FLP_SECTORS + 1;to[19] = size >> 8;to[20] = size;
        uint8_t *data = new + next * FLP_SECTOR_SIZE;
        if (n > 0) memset(data,0,size * FLP_SECTOR_SIZE);
        memcpy(data,old + start * SIZE_80K,length * SIZE_80K);
        for (int i = 0;i < length;i++) if (state[start + i] != 2) (*bad)++;
        next += size;
    }
    return false;
}

/**
 * @brief      Get the sectors from a .hfe file.
 *
 * @param[in]  data  All of it
 * @param[in]  size  and its size
 * @param      bad   Set to how many sectors with something in them couldn't be read
 *
 * @return     A 320K disk's, to be freed, or NULL if it isn't one
 */
uint8_t *FLPFromHFE(const uint8_t *data,int size,int *bad) {
    *bad = 0;
    if (size < 1024 || memcmp(data,"HXCPICFE",8) != 0) return NULL;
    file = data;fileSize = size;
    uint8_t *new = FLPAllocate(FLP_DISK_SIZE),*old = FLPAllocate(COUNT_80K * SIZE_80K);
    uint8_t *state = FLPAllocate(FLP_TRACKS * FLP_SECTORS);
    cells = FLPAllocate(65536 * 4);                                                 // The most a track can have
    bool ok = new != NULL && old != NULL && state != NULL && cells != NULL;
    if (ok) {
        memset(new,EMPTY,FLP_DISK_SIZE);
        int found = 0;
        for (int t = 0;t < FLP_TRACKS && t < data[9];t++) {
            found += _ReadTrack(t,false,new + t * FLP_SECTORS * FLP_SECTOR_SIZE,state + t * FLP_SECTORS);
            if (t == 0 && found == 0) break;                                        // It isn't one of these.
        }
        for (int i = 0;i < FLP_TRACKS * FLP_SECTORS && found > 0;i++) if (state[i] == 1) (*bad)++;
        if (found == 0) {
            memset(state,0,FLP_TRACKS * FLP_SECTORS);
            for (int t = 0;t < TRACKS_80K;t++) found += _ReadTrack(t,true,old + t * SECTORS_80K * SIZE_80K,state + t * SECTORS_80K);
            ok = found > 0 && _Convert(old,state,new,bad);
        }
    }
    free(cells);cells = NULL;
    free(old);free(state);
    if (!ok) { free(new);new = NULL; }
    return new;
}
