// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_tapeimage.c
//      Purpose :   Tape images : .dai (.bas .bin .tab) files, composites (.dtp), directories.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A record is the bytes of one recording, a .dai file's : a type byte, then three
//      blocks, each a length (high byte first), a checksum on it, the data, a checksum on
//      that. A composite is "DTP" $1A, a text length (low first) and "key: value" lines,
//      then records ; or records with no header at all, so a .dai file is one too. A
//      directory is its tape files, in name order (numbers in names counted as numbers, so
//      part-2 comes before part-10, and a name before itself with more : x before x-2). resources/dai-files.md has the layout.
//

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "dai_tape_local.h"
#include "common_module.h"

static const char *tapeExtensions[] = { ".dai",".bas",".bin",".tab",".dtp",NULL };

/**
 * @brief      The DAI's checksum on some bytes : from $56, exclusive or each in and rotate.
 */
static uint8_t _Checksum(const uint8_t *p,uint32_t n) {
    uint8_t c = 0x56;
    while (n-- > 0) {
        c ^= *p++;
        c = (uint8_t)((c << 1) | (c >> 7));
    }
    return c;
}

/**
 * @brief      The length of the record at p, if it is whole and its checksums are right.
 *
 * @param      p          The record's first byte (its type)
 * @param      available  The bytes there are from p on
 *
 * @return     Its length in bytes, 0 if it is cut short or a checksum is wrong.
 */
uint32_t TAPRecordLength(const uint8_t *p,uint32_t available) {
    uint32_t at = 1;
    if (available < 1) return 0;
    for (int block = 0;block < 3;block++) {
        if (at + 3 > available) return 0;
        uint32_t n = (p[at] << 8) | p[at+1];
        if (_Checksum(p + at,2) != p[at+2]) return 0;
        at += 3;
        if (at + n + 1 > available) return 0;
        if (_Checksum(p + at,n) != p[at+n]) return 0;
        at += n + 1;
    }
    return at;
}

/**
 * @brief      A record's name (its first block), made safe as part of a file name.
 */
bool TAPRecordName(const uint8_t *record,uint32_t length,char *name,int size) {
    int n = 0;
    if (length >= 4) {
        uint32_t count = (record[1] << 8) | record[2];
        for (uint32_t i = 0;i < count && 4 + i < length && n < size - 1;i++) {
            char c = (char)record[4+i];
            name[n++] = (isalnum((unsigned char)c) || c == '-' || c == '_') ? c : '_';
        }
    }
    if (n == 0) { strncpy(name,"noname",size-1);n = strlen(name); }
    name[n] = '\0';
    return true;
}

/**
 * @brief      Empty a tape (nothing in the deck).
 */
void TAPEmpty(TAPE *t) {
    free(t->data);
    memset(t,0,sizeof(TAPE));
    t->kind = DAI_TAPE_NONE;
}

/**
 * @brief      Add a record to the tape in memory (not to the storage).
 */
bool TAPAppend(TAPE *t,const uint8_t *record,uint32_t length) {
    if (t->count >= TAPE_MAX_RECORDS || t->size + length > TAPE_MAX_SIZE) return false;
    if (t->size + length > t->capacity) {
        uint32_t capacity = (t->size + length) * 2;
        if (capacity < 16384) capacity = 16384;
        uint8_t *data = realloc(t->data,capacity);
        if (data == NULL) return false;
        t->data = data;t->capacity = capacity;
    }
    memcpy(t->data + t->size,record,length);
    t->start[t->count] = t->size;t->length[t->count] = length;
    t->count++;t->size += length;
    return true;
}

/**
 * @brief      Read a whole file from the storage, into memory the caller frees.
 */
static uint8_t *_ReadFile(const char *name,uint32_t *size) {
    int32_t h = FSOpen((char *)name);
    if (h < 0) return NULL;
    uint32_t capacity = 16384,n = 0;
    uint8_t *data = malloc(capacity);
    int32_t got;
    while (data != NULL && (got = FSRead(h,data + n,capacity - n)) > 0) {
        n += got;
        if (n == capacity) {
            uint8_t *more = (capacity < TAPE_MAX_SIZE) ? realloc(data,capacity * 2) : NULL;
            if (more == NULL) { free(data);data = NULL;break; }
            data = more;capacity *= 2;
        }
    }
    FSClose(h);
    *size = n;
    return data;
}

/**
 * @brief      Add an image's records (a composite's header kept, if it is the first).
 */
static void _AddImage(TAPE *t,const char *name,const uint8_t *data,uint32_t size) {
    uint32_t at = 0;
    if (size >= 6 && memcmp(data,"DTP\x1A",4) == 0) {                               // A header : its text kept
        uint32_t n = data[4] | (data[5] << 8);
        if (6 + n > size) n = size - 6;
        if (t->header[0] == '\0') {
            uint32_t keep = (n < TAPE_HEADER_SIZE - 1) ? n : TAPE_HEADER_SIZE - 1;
            memcpy(t->header,data + 6,keep);
            t->header[keep] = '\0';
        }
        at = 6 + n;
    }
    while (at < size) {
        uint32_t n = TAPRecordLength(data + at,size - at);
        if (n == 0) {                                                               // Stop at the first bad record.
            LOG("%s : a bad record at byte %u, the rest ignored",name,(unsigned)at);
            break;
        }
        if (!TAPAppend(t,data + at,n)) { LOG("%s : the tape is full",name);break; }
        at += n;
    }
}

/**
 * @brief      True if a name ends in one of the extensions of a tape file.
 */
static bool _IsTapeFile(const char *name) {
    size_t n = strlen(name);
    for (int i = 0;tapeExtensions[i] != NULL;i++) {
        size_t e = strlen(tapeExtensions[i]);
        if (n > e && strcasecmp(name + n - e,tapeExtensions[i]) == 0) return true;
    }
    return false;
}

/**
 * @brief      Compare names without their extensions, runs of digits by their value (part-2
 *             before part-10), and a name before the same name with more on it (autoroute
 *             before autoroute-2) ; the extensions only if all that is the same.
 */
static int _NameCompare(const void *a,const void *b) {
    const char *p = *(const char **)a,*q = *(const char **)b;
    const char *pe = strrchr(p,'.'),*qe = strrchr(q,'.');
    if (pe == NULL) pe = p + strlen(p);
    if (qe == NULL) qe = q + strlen(q);
    while (p < pe && q < qe) {
        if (isdigit((unsigned char)*p) && isdigit((unsigned char)*q)) {
            unsigned long x = strtoul(p,(char **)&p,10),y = strtoul(q,(char **)&q,10);
            if (x != y) return (x < y) ? -1 : 1;
        } else {
            int c = tolower((unsigned char)*p) - tolower((unsigned char)*q);
            if (c != 0) return c;
            p++;q++;
        }
    }
    if (p < pe || q < qe) return (p < pe) ? 1 : -1;                                 // The shorter name first
    return strcasecmp(pe,qe);
}

/**
 * @brief      Load a directory's tape files, in name order.
 */
static bool _LoadDirectory(TAPE *t,const char *name,int32_t h) {
    char *names[TAPE_MAX_RECORDS];
    int count = 0;
    FSOBJECTINFO info;
    int32_t e;
    while ((e = FSReadDirectory(h,&info)) == 0 || e == FSERR_BADNAME) {
        if (e == 0 && !info.isDirectory && _IsTapeFile(info.name) && count < TAPE_MAX_RECORDS) {
            names[count] = strdup(info.name);
            if (names[count] != NULL) count++;
        }
    }
    FSCloseDirectory(h);
    qsort(names,count,sizeof(char *),_NameCompare);
    for (int i = 0;i < count;i++) {
        char path[FS_MAXFILENAMESIZE*2+2];
        snprintf(path,sizeof(path),"%s/%s",name,names[i]);
        uint32_t size;
        uint8_t *data = _ReadFile(path,&size);
        if (data != NULL) { _AddImage(t,path,data,size);free(data); }
        free(names[i]);
    }
    return true;
}

/**
 * @brief      Load a tape : a .dai (.bas, .bin, .tab), a composite, or a directory.
 *
 * @param      t     The tape, emptied first
 * @param      name  Its name in the storage
 *
 * @return     false if there is no such file or directory.
 */
bool TAPLoad(TAPE *t,const char *name) {
    TAPEmpty(t);
    if (strlen(name) > FS_MAXFILENAMESIZE) return false;
    int32_t h = FSOpenDirectory((char *)name);
    if (h >= 0) {
        t->kind = DAI_TAPE_DIRECTORY;
        strcpy(t->name,name);
        return _LoadDirectory(t,name,h);
    }
    uint32_t size;
    uint8_t *data = _ReadFile(name,&size);
    if (data == NULL) return false;
    size_t n = strlen(name);
    bool composite = (n > 4 && strcasecmp(name + n - 4,".dtp") == 0) || (size >= 4 && memcmp(data,"DTP\x1A",4) == 0);
    t->kind = composite ? DAI_TAPE_COMPOSITE : DAI_TAPE_RECORD;
    strcpy(t->name,name);
    _AddImage(t,name,data,size);
    free(data);
    return true;
}

/**
 * @brief      Add bytes to the end of a file in the storage, making it if there is none.
 */
static bool _AppendFile(const char *name,const uint8_t *data,uint32_t length) {
    int32_t h = FSOpen((char *)name);
    if (h < 0) {
        if (FSCreate((char *)name) < 0) return false;
        h = FSOpen((char *)name);
        if (h < 0) return false;
    }
    uint8_t buffer[512];                                                            // To its end (no size call)
    while (FSRead(h,buffer,sizeof(buffer)) > 0) {}
    bool ok = FSWrite(h,(void *)data,length) == (int32_t)length;
    FSClose(h);
    return ok;
}

/**
 * @brief      Store a record that has been saved : at the end of a composite, as a new
 *             file in a directory (NAME.dai, NAME-2.dai ...), else at the end of saves.dtp.
 *             A single .dai in the deck is never changed.
 */
bool TAPSaveRecord(TAPE *t,const uint8_t *record,uint32_t length) {
    if (t->kind == DAI_TAPE_COMPOSITE) return _AppendFile(t->name,record,length);
    if (t->kind == DAI_TAPE_DIRECTORY) {
        char base[48],path[FS_MAXFILENAMESIZE+64];
        TAPRecordName(record,length,base,sizeof(base));
        for (int n = 1;n < 1000;n++) {
            if (n == 1) snprintf(path,sizeof(path),"%s/%s.dai",t->name,base);
            else snprintf(path,sizeof(path),"%s/%s-%d.dai",t->name,base,n);
            if (strlen(path) > FS_MAXFILENAMESIZE) return false;
            int32_t h = FSOpen(path);
            if (h >= 0) { FSClose(h);continue; }                                    // There is one : the next name
            return _AppendFile(path,record,length);
        }
        return false;
    }
    return _AppendFile(DAI_TAPE_SAVES,record,length);
}
