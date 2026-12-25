// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_tape.c
//      Purpose :   The tape deck : the tape, its position, the motor, and the fast mode's
//                  traps on the ROM's byte-level cassette routines.
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A tape is records, one after another (dai_tapeimage.c). The deck's position is the
//      next record to be read ; it moves on only when one is read or written, as a tape
//      moves only while its motor runs, so programs loading in parts carry on where the
//      last part ended.
//
//      Fast mode traps the routines at the bottom of the ROM's cassette code, when the CPU
//      fetches their first instruction : the trap does what the routine would, and the
//      CPU then runs a ret (dai_machine.c). Everything above them is the ROM's own, so
//      LOAD, SAVE, CHECK, the monitor's R and W, the names, checksums and messages all
//      work as they do on a real DAI :
//
//          TapeReadLeader      the next record : $55 then its bytes follow ; interrupts off
//          TapeReadByte        the next of those bytes in A, CY=0 ; CY=1 past the end
//          TapeWriteLeader     a record begins (the $55 written after it is dropped)
//          TapeWriteByte       A added to it
//          TapeWriteTrailer    it ends : added to the tape and stored (TAPSaveRecord)
//          Delay               skipped when TapeMotorOn calls it (the motor's 665ms)
//
//      With no record left, the leader trap does nothing : the ROM's own search waits on a
//      silent input, as a real DAI does at the end of a tape, until BREAK.
//

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "dai_tape_local.h"
#include "cpu_module.h"
#include "common_module.h"
#include "storage_module.h"
#include "dai_symbols.h"

static TAPE tape;
static int position = 0;                                                            // The next record to be read
static int reading = -1;                                                            // The record being read, -1 none
static uint32_t readOffset = 0;                                                     // In it : 0 is the $55 flag
static bool motor = false;
static bool writing = false;                                                        // A record being written
static bool writeFirst = false;                                                     // The next byte is the $55 flag
static uint8_t *writeData = NULL;
static uint32_t writeSize = 0,writeCapacity = 0;

/**
 * @brief      Put a tape in the deck, at its start.
 *
 * @param      name  A file or directory in the storage ; NULL or "" to empty the deck
 *
 * @return     false if it could not be read (the deck is then empty).
 */
bool DAITapeInsert(const char *name) {
    position = 0;reading = -1;writing = false;
    if (name == NULL || *name == '\0') { TAPEmpty(&tape);return true; }
    if (!TAPLoad(&tape,name)) { TAPEmpty(&tape);return false; }
    LOG("Tape %s : %d records",name,tape.count);
    return true;
}

/**
 * @brief      Put a tape in the deck, and if it is to be run, reset the DAI and start it.
 *
 * @return     false if it could not be read.
 */
bool DAITapeStart(const char *name,bool run) {
    if (!DAITapeInsert(name)) return false;
    if (run) { DAIReset();DAIBootStart(true,NULL); }
    return true;
}

DAITAPEKIND DAITapeKind(void) {
    return tape.kind;
}

const char *DAITapeName(void) {
    return tape.name;
}

int DAITapeCount(void) {
    return tape.count;
}

int DAITapePosition(void) {
    return position;
}

/**
 * @brief      Wind the tape to before record n (0 is the start).
 */
void DAITapeSetPosition(int n) {
    position = (n < 0) ? 0 : (n > tape.count) ? tape.count : n;
    reading = -1;
}

/**
 * @brief      About a record : its name, its type byte and its length.
 */
bool DAITapeRecord(int n,char *name,int size,uint8_t *type,uint32_t *length) {
    if (n < 0 || n >= tape.count) return false;
    const uint8_t *r = tape.data + tape.start[n];
    uint32_t count = (r[1] << 8) | r[2];
    int i;
    for (i = 0;i < (int)count && i < size - 1;i++) name[i] = (r[4+i] >= ' ' && r[4+i] < 0x7F) ? r[4+i] : '?';
    name[i] = '\0';
    *type = r[0];*length = tape.length[n];
    return true;
}

/**
 * @brief      A key of a composite's header ("boot", "title" ...), false if it has none.
 */
bool DAITapeKey(const char *key,char *value,int size) {
    size_t n = strlen(key);
    for (const char *p = tape.header;*p != '\0';) {
        const char *end = strchr(p,'\n');
        if (end == NULL) end = p + strlen(p);
        if ((size_t)(end - p) > n && strncasecmp(p,key,n) == 0 && p[n] == ':') {
            const char *v = p + n + 1;
            while (v < end && *v == ' ') v++;
            int len = (int)(end - v);
            while (len > 0 && (v[len-1] == '\r' || v[len-1] == ' ')) len--;
            if (len > size - 1) len = size - 1;
            memcpy(value,v,len);value[len] = '\0';
            return true;
        }
        p = (*end == '\0') ? end : end + 1;
    }
    return false;
}

/**
 * @brief      What to type to start the tape : its "boot" (with "\n" as RETURN), else
 *             LOAD:RUN if the first record is BASIC (one line : some games check the cursor
 *             is where LOAD left it).
 *
 * @return     false if there is nothing known to type.
 */
bool DAITapeBootText(char *text,int size) {
    char boot[256];
    if (DAITapeKey("boot",boot,sizeof(boot))) {
        int n = 0;
        for (const char *p = boot;*p != '\0' && n < size - 1;p++) {
            if (p[0] == '\\' && p[1] == 'n') { text[n++] = '\n';p++; }
            else text[n++] = *p;
        }
        text[n] = '\0';
        return n > 0;
    }
    if (tape.count > 0 && tape.data[tape.start[0]] == 0x30) {
        snprintf(text,size,"LOAD:RUN\n");
        return true;
    }
    return false;
}

/**
 * @brief      The motor, from $FD06 (bits 4 and 5, either low runs it).
 */
void DAITapeSetMotor(bool on) {
    motor = on;
}

bool DAITapeMotor(void) {
    return motor;
}

/**
 * @brief      A trap's results : A, and the carry.
 */
static void _SetCarry(bool carry) {
    cpu8080.f = carry ? (cpu8080.f | CPU_F_C) : (cpu8080.f & ~CPU_F_C);
}

/**
 * @brief      A record written has ended : onto the tape, into the storage.
 */
static void _EndWrite(void) {
    writing = false;
    if (TAPRecordLength(writeData,writeSize) != writeSize) {                        // (Not a record : a program's
        LOG("Tape : %u bytes written, not a record",(unsigned)writeSize);         // own writing.)
        return;
    }
    #ifndef RUNTIME
    FSCreateDirectory("/dai");                                                      // (There may be one.)
    #endif
    if (tape.kind == DAI_TAPE_NONE) {                                               // Nothing in the deck :
        if (!TAPLoad(&tape,DAI_TAPE_SAVES)) {                                       // saves.dtp, made if need be.
            TAPEmpty(&tape);
            tape.kind = DAI_TAPE_COMPOSITE;
            strcpy(tape.name,DAI_TAPE_SAVES);
        }
    }
    if (!TAPSaveRecord(&tape,writeData,writeSize)) LOG("Tape : the record could not be stored");
    TAPAppend(&tape,writeData,writeSize);
    position = tape.count;                                                          // The tape is past it.
    reading = -1;
}

/**
 * @brief      The fast mode's traps : called when the CPU fetches an instruction in the
 *             fixed ROM's cassette code.
 *
 * @param      pc    Where the instruction is
 *
 * @return     true if it has been done here : the CPU is to run a ret instead.
 */
bool DAITapeTrap(uint16_t pc) {
    switch (pc) {
        case DAI_SYM_TapeReadLeader:
            if (position >= tape.count) return false;                               // The end : the ROM waits.
            reading = position++;readOffset = 0;
            cpu8080.iff = cpu8080.eiPending = false;
            return true;

        case DAI_SYM_TapeReadByte:
            if (reading < 0) return false;
            if (readOffset == 0) {
                cpu8080.a = 0x55;_SetCarry(false);
            } else if (readOffset - 1 < tape.length[reading]) {
                cpu8080.a = tape.data[tape.start[reading] + readOffset - 1];_SetCarry(false);
            } else {
                _SetCarry(true);                                                    // Past its end : as a trailer
                return true;
            }
            readOffset++;
            return true;

        case DAI_SYM_TapeWriteLeader:
            writing = writeFirst = true;writeSize = 0;
            cpu8080.a = 0;
            return true;

        case DAI_SYM_TapeWriteByte:
            if (!writing) return false;
            if (writeFirst) {
                writeFirst = false;
                if (cpu8080.a == 0x55) return true;                                 // The flag : not the record's
            }
            if (writeSize == writeCapacity) {
                uint32_t capacity = writeCapacity ? writeCapacity * 2 : 16384;
                uint8_t *more = (capacity <= TAPE_MAX_SIZE) ? realloc(writeData,capacity) : NULL;
                if (more == NULL) return true;                                      // (Lost : too long.)
                writeData = more;writeCapacity = capacity;
            }
            writeData[writeSize++] = cpu8080.a;
            return true;

        case DAI_SYM_TapeWriteTrailer:
            if (!writing) return false;
            _EndWrite();
            cpu8080.a = 0;
            return true;

        case DAI_SYM_Delay: {                                                       // From TapeMotorOn only
            uint16_t back = DAIRead(cpu8080.sp) | (DAIRead(cpu8080.sp + 1) << 8);
            if (back <= DAI_SYM_TapeMotorOn || back >= DAI_SYM_TapeMotorOff) return false;
            _SetCarry(false);
            return true;
        }
    }
    return false;
}
