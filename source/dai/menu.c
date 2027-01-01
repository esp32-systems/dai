// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      menu.c
//      Purpose :   The menu : resetting, and the emulator's settings.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Print Screen opens it, over the DAI's display, and the DAI stops (and is
//      silent) while it is open.
//
//          Up, down                        Move
//          Return                          Do what is chosen, or change it
//          Left, right                     Change it
//          Print Screen, or Escape         Close it
//
//      Keys come from the keyboard's handler, and the DAI doesn't see one that closed it until it
//      has gone up. F12 is the same as Print Screen. Its font is common's.
//      The commit the emulator was built from (commit.cmake) is in the frame, bottom right.
//

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "menu.h"
#include "dai_module.h"
#include "daivideo_module.h"
#include "display_module.h"
#include "sound_module.h"
#include "storage_module.h"
#include "floppy_module.h"
#include "usb_keycodes.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define COLUMNS         (MEN_COLUMNS)                                               // Characters across
#define ROWS            (MEN_ROWS)                                                  // and down
#define FIRST_ROW       (2)                                                         // Of the items
#define VALUE_COLUMN    (22)                                                        // Where their values are
#define LIST_ROWS       (ROWS - FIRST_ROW - 2)                                      // Of the list of files
#define MAX_ENTRIES     (256)
#define SCALE           (3)                                                         // Pixel size
#define CELL_W          (6 * SCALE)                                                 // A character's size : 5 x 7, and gaps
#define CELL_H          (9 * SCALE)
#define BOX_WIDTH       ((COLUMNS + 2) * CELL_W)                                    // With a character's border
#define BOX_HEIGHT      ((ROWS + 2) * CELL_H)
#define BOX_X           ((DSP_WIDTH - BOX_WIDTH) / 2)
#define BOX_Y           ((DSP_HEIGHT - BOX_HEIGHT) / 2)

#define COLOUR_BORDER   (0x33BBCC)
#define COLOUR_PAPER    (0x222266)
#define COLOUR_INK      (0xFFFFFF)
#define COLOUR_TITLE    (0xFFFF11)
#define COLOUR_OTHER    (0x808080)

typedef struct {
    const char *name;                                                               // NULL for a gap
    void (*value)(char *buffer,int size);                                           // What it is now, or NULL
    void (*change)(int direction);                                                  // Left (-1) or right (1), or NULL
    void (*choose)(void);                                                           // Return, or NULL : the same as right
} ITEM;

typedef struct {
    char name[FS_MAXFILENAMESIZE+1];
    bool isDirectory;
    bool isOther;                                                                   // Not one that this can use
} ENTRY;

static bool open = false;
static bool changed = false;                                                        // It needs drawing.
static bool settingsChanged = false;                                                // They need saving.
static bool redraw = false;                                                         // The DAI's display does too.
static int selected = 0;
static bool browsing = false;                                                       // Choosing a file
static ENTRY *entries = NULL;                                                       // What is in the directory
static int entryCount,entry,top;                                                    // How many, the one chosen, the first shown
static char directory[FS_MAXFILENAMESIZE+1] = "/";
static char message[COLUMNS+1] = "";                                                // Said until the next key
static char text[ROWS][COLUMNS+1];                                                  // What is shown
static char shown[ROWS][COLUMNS];                                                   // What is on the display already
static uint8_t shownLit[ROWS];                                                         // and the row that is chosen
static bool drawBox = true;                                                         // None of it is

/**
 * @brief      A list that would start at the top of the storage starts in the computer's own directory, if there is one.
 */
static void _StartAtHome(void) {
    FSOBJECTINFO info;
    if (strcmp(directory,"/") == 0 && FSStatus("/software/dai",&info) >= 0 && info.isDirectory) strcpy(directory,"/software/dai");
}

// *******************************************************************************************
//
//                                      What it can do
//
// *******************************************************************************************

static void _Say(const char *format,...) {
    va_list args;
    va_start(args,format);
    vsnprintf(message,sizeof(message),format,args);
    va_end(args);
}

static void _Reset(void) { MENClose();DAIReset(); }

static void _Browse(int k);
static void _ResetAndRun(void) {                                                    // The tape that is in, or if there is none choose it
    if (DAITapeKind() == DAI_TAPE_NONE) { _Browse(0);return; }
    MENClose();
    DAITapeSetPosition(0);DAIReset();DAIBootStart(true,NULL);
}

/**
 * @return     The next of some values, round from the last to the first. (The command line can give others.)
 */
static int _Next(const int *values,int count,int now,int direction) {
    int n = 0;
    while (n < count && values[n] != now) n++;
    return values[(n >= count) ? 0 : (n + direction + count) % count];
}
#define NEXT(v,now,d)   _Next(v,(int)(sizeof(v) / sizeof(v[0])),now,d)

static void _Screen(char *buffer,int size) { snprintf(buffer,size,"%s",DAIHasOwnRom() ? "The DAI's own" : "Dark blue"); }

static void _ChangeScreen(int direction) {
    (void)direction;
    DAISetOwnRom(!DAIHasOwnRom());DAIReset();
    _Say("It has been reset");
}

static void _Font(char *buffer,int size) { snprintf(buffer,size,"%s",DAIHasOwnFont() ? "The DAI's own" : "Carton"); }
static void _ChangeFont(int direction) { (void)direction;DAISetOwnFont(!DAIHasOwnFont()); }

static void _Position(char *buffer,int size) {
    if (DAITapeKind() == DAI_TAPE_NONE) snprintf(buffer,size,"-");
    else if (DAITapePosition() >= DAITapeCount()) snprintf(buffer,size,"At the end");
    else snprintf(buffer,size,"%d of %d",DAITapePosition() + 1,DAITapeCount());
}

static void _ChangePosition(int direction) { DAITapeSetPosition(DAITapePosition() + direction); }

static void _Speed(char *buffer,int size) {
    if (DAIGetSpeed() == 0) snprintf(buffer,size,"Turbo"); else snprintf(buffer,size,"%d times",DAIGetSpeed());
    if (DAIGetSpeed() == 1) snprintf(buffer,size,"Normal");
}

static void _ChangeSpeed(int direction) {
    static const int speeds[] = { 1,2,4,8,0 };                                      // Times ; 0 is flat out
    DAISetSpeed(NEXT(speeds,DAIGetSpeed(),direction));
}

static const char *_Leaf(const char *name) {                                        // Without its directory
    if (name == NULL) return "None";
    const char *slash = strrchr(name,'/');
    return (slash == NULL) ? name : slash + 1;
}

//
//      What can be chosen from the storage. Each has a function to put a file in (NULL is none), which
//      returns false if it can't be used.
//
static bool _Load(const char *name) { return DAITapeStart(name,true); }

static bool _Insert(const char *name) { return DAITapeInsert(name); }              // (NULL takes it out.)

//
//      Which disk is in is only seen by the DAI's ROM when it is reset. (The card is there from the first one put in.)
//
static bool _InsertDisk(int drive,const char *name) {
    if (!FLPHasROM() && name != NULL) return false;
    return FLPInsert(drive,name);
}
static bool _Insert0(const char *name) { return _InsertDisk(0,name); }
static bool _Insert1(const char *name) { return _InsertDisk(1,name); }

#define TAPES           ".dtp.dai.bas.bin.tab."
#define THIS_DIRECTORY  "(this directory)"                                          // All the tapes in it, as one
#define KIND_RECORDS    (2)
#define KIND_DISKS      (3)                                                         // And after it
#define DISKS           ".dsk.hfe."
#define NEW_DISK        "(a new disk)"

static const struct {
    const char *title;
    const char *extensions;                                                         // Those listed
    const char *none;                                                               // To have none, or NULL
    bool (*insert)(const char *name);
} kinds[] = {
    { "Load and run",TAPES,NULL,_Load },
    { "Tape",TAPES,"(none)",_Insert },
    { "Wind it to before",NULL,NULL,NULL },                                         // (Lists its records.)
    { "Drive 0",DISKS,"(none)",_Insert0 },
    { "Drive 1",DISKS,"(none)",_Insert1 }
};
static int kind = 0;                                                                // The one being chosen
static int specials = 0;                                                            // How many of the list aren't files

static void _Browse(int k);
static void _BrowseTape(void) { _Browse(1); }
static void _BrowseRecords(void);
static void _TapeName(char *buffer,int size) { snprintf(buffer,size,"%s",_Leaf(DAITapeKind() == DAI_TAPE_NONE ? NULL : DAITapeName())); }

static void _BrowseDisk(int drive) {
    if (!FLPHasROM()) { _Say("It needs /systems/roms/dai/disk.rom");return; }
    _Browse(KIND_DISKS + drive);
}
static void _BrowseDisk0(void) { _BrowseDisk(0); }
static void _BrowseDisk1(void) { _BrowseDisk(1); }
static void _DiskName(int drive,char *buffer,int size) {
    snprintf(buffer,size,"%s%s",FLPIsProtected(drive) ? "(read only) " : "",FLPName(drive)[0] == '\0' ? "None" : _Leaf(FLPName(drive)));
}
static void _DiskName0(char *buffer,int size) { _DiskName(0,buffer,size); }
static void _DiskName1(char *buffer,int size) { _DiskName(1,buffer,size); }
static void _DiskSpeed(char *buffer,int size) { snprintf(buffer,size,"%s",DAIHasFastDisks() ? "Fast" : "Real"); }
static void _ChangeDiskSpeed(int direction) { (void)direction;DAISetFastDisks(!DAIHasFastDisks()); }

static const ITEM items[] = {
    { "Reset",NULL,NULL,_Reset },
    { NULL,NULL,NULL,NULL },
    { "Tape",_TapeName,NULL,_BrowseTape },
    { "Load and run the tape",NULL,NULL,_ResetAndRun },
    { "Position",_Position,_ChangePosition,_BrowseRecords },
    { "Drive 0",_DiskName0,NULL,_BrowseDisk0 },
    { "Drive 1",_DiskName1,NULL,_BrowseDisk1 },
    { "Disk speed",_DiskSpeed,_ChangeDiskSpeed,NULL },
    { "Start screen",_Screen,_ChangeScreen,NULL },
    { "Font",_Font,_ChangeFont,NULL },
    { "Speed",_Speed,_ChangeSpeed,NULL },
    { NULL,NULL,NULL,NULL },
    { "Close",NULL,NULL,MENClose }
};

#define ITEMS           ((int)(sizeof(items) / sizeof(ITEM)))

// *******************************************************************************************
//
//                                      Choosing a file
//
// *******************************************************************************************

//
//      It lists what isn't a file ("(none)", and the directory itself), the directories, then the files.
//
static int _Compare(const void *a,const void *b) {
    const ENTRY *ea = a,*eb = b;
    if (ea->isDirectory != eb->isDirectory) return ea->isDirectory ? -1 : 1;
    if (ea->isOther != eb->isOther) return ea->isOther ? 1 : -1;
    return strcasecmp(ea->name,eb->name);
}

static bool _IsListed(const char *name) {
    const char *dot = strrchr(name,'.');
    char extension[8];
    int n = 0;
    if (dot == NULL || strlen(dot) > sizeof(extension) - 2) return false;
    for (;*dot != '\0';dot++) extension[n++] = tolower((uint8_t)*dot);
    extension[n++] = '.';extension[n] = '\0';
    return strstr(kinds[kind].extensions,extension) != NULL;
}

static void _AddEntry(const char *name,bool isDirectory) {
    strcpy(entries[entryCount].name,name);
    entries[entryCount].isOther = false;entries[entryCount++].isDirectory = isDirectory;
}

/**
 * @brief      Add what is in the directory. All of it is shown, so that one with nothing for this in it doesn't look
 *             empty. What can't be used is grey, after the rest, and doesn't take the last quarter of the room.
 */
static void _AddFound(const char *name,bool isDirectory,bool isWanted) {
    if (!isDirectory && !isWanted && entryCount >= MAX_ENTRIES * 3 / 4) return;
    _AddEntry(name,isDirectory);
    entries[entryCount - 1].isOther = !isDirectory && !isWanted;
}

static void _ReadDirectory(void) {
    entryCount = entry = top = 0;
    if (kinds[kind].none != NULL) _AddEntry(kinds[kind].none,false);
    if (kind >= KIND_DISKS) _AddEntry(NEW_DISK,false);
    else if (strcmp(directory,"/") != 0) _AddEntry(THIS_DIRECTORY,false);
    specials = entryCount;
    if (strcmp(directory,"/") != 0) _AddEntry("..",true);
    int first = entryCount;
    int32_t h = FSOpenDirectory(directory);
    if (h < 0) return;
    FSOBJECTINFO info;
    int32_t e;
    while (entryCount < MAX_ENTRIES && ((e = FSReadDirectory(h,&info)) == 0 || e == FSERR_BADNAME)) {
        if (e != 0 || info.name[0] == '.' || info.isHidden) continue;
        _AddFound(info.name,info.isDirectory,_IsListed(info.name));
    }
    FSCloseDirectory(h);
    qsort(entries + first,entryCount - first,sizeof(ENTRY),_Compare);
}

/**
 * @brief      List what is on the tape : each record's number, kind, name and length.
 */
static void _ReadRecords(void) {
    for (entryCount = 0;entryCount < DAITapeCount() && entryCount < MAX_ENTRIES;entryCount++) {
        char name[24];
        uint8_t type;
        uint32_t length;
        DAITapeRecord(entryCount,name,sizeof(name),&type,&length);
        const char *what = (type == 0x30) ? "BASIC" : (type == 0x31) ? "code" : (type == 0x32) ? "array" : "?";
        snprintf(entries[entryCount].name,sizeof(entries[0].name),"%3d %-5s %-20.20s %6u",entryCount + 1,what,name,(unsigned)length);
        entries[entryCount].isOther = false;entries[entryCount].isDirectory = false;
    }
    entry = DAITapePosition();top = 0;
    if (entry >= entryCount) entry = 0;
}

static void _Browse(int k) {
    if (k == KIND_RECORDS && DAITapeCount() == 0) { _Say("There is no tape in");return; }
    if (!STGIsAvailable()) { _Say("There is no storage");return; }
    if (entries == NULL) entries = malloc(sizeof(ENTRY) * MAX_ENTRIES);
    if (entries == NULL) { _Say("There is no memory for it");return; }
    _StartAtHome();
    browsing = true;kind = k;
    if (k == KIND_RECORDS) _ReadRecords(); else _ReadDirectory();
}

static void _BrowseRecords(void) { _Browse(KIND_RECORDS); }

/**
 * @brief      Make an empty disk here, with the first name that isn't used, and put it in.
 */
static void _MakeDisk(void) {
    char name[FS_MAXFILENAMESIZE+1];
    FSOBJECTINFO info;
    for (int n = 1;n < 100;n++) {
        if (snprintf(name,sizeof(name),"%s/disk%02d.dsk",directory[1] == '\0' ? "" : directory,n) >= (int)sizeof(name)) break;
        if (FSStatus(name,&info) == 0) continue;
        if (!FLPNew(name) || !kinds[kind].insert(name)) break;
        settingsChanged = true;browsing = false;
        _Say("%s is empty. IDISK %d formats it",_Leaf(name),kind - KIND_DISKS);
        return;
    }
    _Say("It can't be made");
}

/**
 * @brief      Return, on the list.
 */
static void _ChooseEntry(void) {
    ENTRY *e = &entries[entry];
    if (e->isOther) { _Say("That file can't be used here");return; }
    char name[FS_MAXFILENAMESIZE+1];
    if (kind == KIND_RECORDS) { DAITapeSetPosition(entry);settingsChanged = true;browsing = false;return; }
    if (e->isDirectory && strcmp(e->name,"..") == 0) {                              // Up a directory
        char *slash = strrchr(directory,'/');
        slash[slash == directory ? 1 : 0] = '\0';
        _ReadDirectory();
        return;
    }
    if (strlen(directory) + strlen(e->name) + 1 > FS_MAXFILENAMESIZE) { _Say("The name is too long");return; }
    strcpy(name,directory);
    if (name[1] != '\0') strcat(name,"/");
    strcat(name,e->name);
    if (e->isDirectory) { strcpy(directory,name);_ReadDirectory();return; }         // Into one
    if (entry < specials && strcmp(e->name,NEW_DISK) == 0) { _MakeDisk();return; }
    const char *file = (entry >= specials) ? name : (strcmp(e->name,THIS_DIRECTORY) == 0) ? directory : NULL;
    if (!kinds[kind].insert(file)) { _Say("It can't be used");return; }
    settingsChanged = true;                                                         // (Which tape is in is one.)
    if (kind == KIND_DISKS && file != NULL) { browsing = false;_Say("Reset starts the DOS on it");return; }
    MENClose();
}

// *******************************************************************************************
//
//                                         Drawing
//
// *******************************************************************************************

static void _Print(int row,int column,const char *s) {
    for (;*s != '\0' && column < COLUMNS;column++) text[row][column] = *s++;
}

/**
 * @brief      Draw a character on the frame buffer.
 */
static void _DrawCharacter(uint8_t *fb,int column,int row,uint8_t c,uint32_t ink,uint32_t paper) {
    const uint8_t *glyph = commonFont + ((c < 0x20 || c > 0x7E) ? '?' - 0x20 : c - 0x20) * 5;
    uint8_t *start = fb + (BOX_Y + (row + 1) * CELL_H) * DSP_STRIDE + (BOX_X + (column + 1) * CELL_W) * DSP_BYTES_PER_PIXEL;
    for (int line = 0;line < CELL_H;line++) {
        const int y = line / SCALE - 1;                                             // (A gap above it)
        uint8_t *p = start + line * DSP_STRIDE;
        for (int i = 0;i < CELL_W;i++) {
            const int x = i / SCALE;
            const uint32_t colour = (y >= 0 && y < 7 && x < 5 && (glyph[x] & (1 << y))) ? ink : paper;
            *p++ = colour;*p++ = colour >> 8;*p++ = colour >> 16;
        }
    }
}

/**
 * @brief      What the tape says about itself, below the items.
 */
static void _AboutTape(void) {
    char value[COLUMNS+1],line[COLUMNS+8];
    int row = FIRST_ROW + ITEMS;
    if (DAITapeKey("title",value,sizeof(value))) _Print(++row,0,value);
    if (DAITapeKey("needs",value,sizeof(value))) { snprintf(line,sizeof(line),"Needs %s",value);_Print(++row,0,line); }
    char note[ROWS * COLUMNS];
    if (!DAITapeKey("note",note,sizeof(note))) return;
    for (char *p = note;*p != '\0' && row < ROWS - 3;) {                            // Over as many rows as there are
        int n = strlen(p);
        if (n > COLUMNS) { n = COLUMNS;while (n > 1 && p[n] != ' ') n--; }
        snprintf(line,sizeof(line),"%.*s",n,p);_Print(++row,0,line);
        for (p += n;*p == ' ';p++) {}
    }
}

/**
 * @brief      Is a row of the list a file that can't be used ?
 */
static bool _IsOther(int row) {
    const int i = top + row - FIRST_ROW;
    return browsing && row >= FIRST_ROW && row < FIRST_ROW + LIST_ROWS && i < entryCount && entries[i].isOther;
}

/**
 * @brief      Work out what is shown, and draw it.
 */
static void _Draw(void) {
    memset(text,' ',sizeof(text));
    for (int row = 0;row < ROWS;row++) text[row][COLUMNS] = '\0';
    if (browsing) {
        _Print(0,(COLUMNS - (int)strlen(kinds[kind].title)) / 2,kinds[kind].title);
        _Print(1,0,(kind == KIND_RECORDS) ? _Leaf(DAITapeName()) : directory);
        if (kind == KIND_RECORDS) {                                                 // What the tape says about it
            char key[24],value[COLUMNS+1];
            snprintf(key,sizeof(key),"part %d",entry + 1);
            if (DAITapeKey(key,value,sizeof(value))) _Say("%s",value);
        }
        if (entry < top) top = entry;
        if (entry >= top + LIST_ROWS) top = entry - LIST_ROWS + 1;
        for (int i = 0;i < LIST_ROWS && top + i < entryCount;i++) {
            _Print(FIRST_ROW + i,1,entries[top + i].name);
            int length = strlen(entries[top + i].name);
            if (entries[top + i].isDirectory) _Print(FIRST_ROW + i,length + 1,"/");
        }
    } else {
        _Print(0,(COLUMNS - 21) / 2,"DAI Personal Computer");
        _AboutTape();
    }
    for (int i = 0;i < ITEMS && !browsing;i++) {
        if (items[i].name == NULL) continue;
        _Print(FIRST_ROW + i,1,items[i].name);
        if (items[i].value != NULL) {
            char value[COLUMNS+1];
            items[i].value(value,sizeof(value));
            int column = COLUMNS - (int)strlen(value),first = strlen(items[i].name) + 2;
            if (column > VALUE_COLUMN) column = VALUE_COLUMN;                       // A long one starts further left
            _Print(FIRST_ROW + i,column < first ? first : column,value);
        }
    }
    _Print(ROWS - 2,(COLUMNS - (int)strlen(message)) / 2,message);
    _Print(ROWS - 1,0,browsing ? "RETURN chooses, ESC goes back" : "RETURN or arrows change, ESC closes");

    uint8_t *fb = DSPGetFrameBuffer();
    if (fb == NULL) return;
    if (drawBox) DSPFillRect(BOX_X,BOX_Y,BOX_WIDTH,BOX_HEIGHT,COLOUR_BORDER);
    for (int row = 0;row < ROWS;row++) {                                            // Only what has changed, or it flashes
        const bool lit = row == MENGetSelected();
        const bool isOther = _IsOther(row);
        const uint8_t look = lit | (isOther << 1);
        if (!drawBox && look == shownLit[row] && memcmp(shown[row],text[row],COLUMNS) == 0) continue;
        memcpy(shown[row],text[row],COLUMNS);shownLit[row] = look;
        const uint32_t colour = isOther ? COLOUR_OTHER : (row == 0) ? COLOUR_TITLE : COLOUR_INK,ink = lit ? COLOUR_PAPER : colour,paper = lit ? colour : COLOUR_PAPER;
        for (int column = 0;column < COLUMNS;column++) _DrawCharacter(fb,column,row,text[row][column],ink,paper);
        if (!drawBox) DSPFlush(BOX_Y + (row + 1) * CELL_H,CELL_H);
    }
    if (!drawBox) return;
    const char *commit = DAIBuildCommit();                                          // In the frame's bottom edge, on the right
    int start = COLUMNS + 1 - (int)strlen(commit);
    for (int i = 0;commit[i] != '\0';i++) _DrawCharacter(fb,start + i,ROWS,commit[i],COLOUR_PAPER,COLOUR_BORDER);
    DSPFlush(BOX_Y,BOX_HEIGHT);
    drawBox = false;
}

// *******************************************************************************************
//
//                              Opening, closing, and its keys
//
// *******************************************************************************************

bool MENIsOpen(void) { return open; }

/**
 * @brief      Open it, if the debugger isn't showing.
 */
void MENOpen(void) {
    #ifdef CPU_DEBUGGER
    if (DBGIsShowing()) return;
    #endif
    if (open) return;
    open = changed = drawBox = true;browsing = false;selected = 0;message[0] = '\0';
    SNDMute(true);
}

void MENClose(void) {
    if (!open) return;
    open = false;
    if (settingsChanged && !SETSave()) LOG("Can't save the settings");
    settingsChanged = false;
    DAIKeyboardWait();
    DAIStartClock();                                                               // (Which makes sound again.)
    DAIVideoRedraw();
    if (DSPGetFrameBuffer() != NULL) { DSPFillRect(BOX_X,BOX_Y,BOX_WIDTH,BOX_HEIGHT,0);DSPFlush(BOX_Y,BOX_HEIGHT); }
    if (DAIIsPaused()) DAIRunFrames(1);                                            // (Or it would stay black.)
}

/**
 * @brief      Draw it if it has changed. Call it all the time.
 *
 * @return     true if it is open, so the DAI is stopped.
 */
bool MENUpdate(void) {
    if (!open || !changed) return open;
    changed = false;
    _Draw();
    return true;
}

/**
 * @brief      What it is showing, for control.py.
 *
 * @return     A row of COLUMNS characters.
 */
const char *MENGetText(int row) {
    MENUpdate();
    return text[row];
}

int MENGetSelected(void) { return FIRST_ROW + (browsing ? entry - top : selected); }

/**
 * @brief      A key, when a list of files is shown.
 */
static void _BrowseKey(uint8_t code) {
    switch (code) {
        case KEY_UP:        entry--;break;
        case KEY_DOWN:      entry++;break;
        case KEY_PAGEUP:    entry -= LIST_ROWS;break;
        case KEY_PAGEDOWN:  entry += LIST_ROWS;break;
        case KEY_ENTER: case KEY_KPENTER: _ChooseEntry();break;
        case KEY_ESC:       browsing = false;break;
        default:
            if (code >= KEY_A && code <= KEY_Z) for (int i = 1;i <= entryCount;i++) { // The first name with that letter, or the next
                const int e = (entry + i) % entryCount;
                if ((entries[e].name[0] | 0x20) == code - KEY_A + 'a') { entry = e;break; }
            }
    }
    if (entry >= entryCount) entry = entryCount - 1;
    if (entry < 0) entry = 0;
}

/**
 * @brief      A key has been pressed.
 *
 * @param[in]  code  Its USB code
 *
 * @return     true if it was for the menu.
 */
bool MENKey(uint8_t code) {
    if (code == KEY_SYSRQ || code == KEY_F12) {
        if (open) MENClose(); else MENOpen();
        return true;
    }
    if (!open) return false;
    const ITEM *item = &items[selected];
    int direction = (code == KEY_LEFT) ? -1 : 1;
    changed = true;message[0] = '\0';
    if (browsing) { _BrowseKey(code);return true; }
    switch (code) {
        case KEY_UP: case KEY_DOWN:                                                 // Past any gap, and round
            direction = (code == KEY_UP) ? ITEMS - 1 : 1;
            do { selected = (selected + direction) % ITEMS; } while (items[selected].name == NULL);
            break;
        case KEY_ENTER: case KEY_KPENTER:
            if (item->choose != NULL) { item->choose();break; }
            // Fall through : the same as right
            __attribute__((fallthrough));
        case KEY_LEFT: case KEY_RIGHT:
            if (item->change != NULL) { item->change(direction);settingsChanged = true; }
            break;
        case KEY_ESC:
            MENClose();break;
    }
    return true;
}
