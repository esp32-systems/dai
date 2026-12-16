// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      dai_tapemenu.c
//      Purpose :   The tape menu (F12), and the tape popup (F8).
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      F12 opens the tape menu over the DAI's screen, and the DAI stops (and is silent)
//      while it is open :
//
//          Tape            What is in the deck. ENTER chooses, DELETE empties it.
//          Position        The record the tape is before. LEFT, RIGHT wind it ; ENTER
//                          lists the records to choose from.
//          Speed           2MHz (the DAI's own), 4MHz, 16MHz or unlimited (flat out).
//          ROM             Patched (the start screen dark blue) or the DAI's own : if
//                          changed, the DAI is reset with it when the menu closes.
//          Font            Carton or the DAI's own characters, at once.
//          Reset           Reset the DAI.
//          Reset and run   Reset it, and type the tape's boot line once BASIC is ready.
//
//          Up, down        Move
//          Left, right     Change the setting (position, speed, ROM, font)
//          ENTER           Choose
//          R               Reset
//          ESC, F12        Close it
//
//      Below them, the tape's title and note, from its header. Choosing a tape lists the
//      directories and tape files on the storage (.dai .bas .bin .tab .dtp), from where
//      the deck's tape is : "(empty)" empties the deck, "(this directory)" puts the
//      directory shown in it, as one tape. Up, down, Page Up, Page Down move, ENTER
//      chooses (or goes into a directory), ESC goes back. A tape of more than one record
//      then lists its records, to choose where it is wound to : ESC leaves it at the start.
//
//      F8 opens the list of tapes alone (and then the records) : ESC closes it.
//
//      Each change is kept in dai.cfg (dai_config.c). It is drawn with the DAI's own
//      characters (the font in use). The commit the emulator was built from is in the
//      frame, bottom right.
//

#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <stdio.h>
#include "dai_module.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"
#include "display_module.h"
#include "sound_module.h"
#include "storage_module.h"
#include "daivideo_module.h"
#include "commit.h"                                                                 // BUILD_COMMIT (made by the build)
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define COLUMNS         (40)                                                        // Characters across
#define ROWS            (22)                                                        // and down
#define LIST_TOP        (3)                                                         // The list : its rows
#define LIST_ROWS       (16)
#define CHAR_W          (8)                                                         // A character, 8 dots by the top
#define CHAR_H          (10)                                                        // 9 of its rows, below a blank one
#define SCALE           (3)                                                         // Pixel size
#define BOX_WIDTH       ((COLUMNS + 2) * CHAR_W * SCALE)                            // With a character's border
#define BOX_HEIGHT      ((ROWS + 2) * CHAR_H * SCALE)
#define BOX_X           ((DSP_WIDTH - BOX_WIDTH) / 2)
#define BOX_Y           ((DSP_HEIGHT - BOX_HEIGHT) / 2)
#define MAX_ENTRIES     (256)

#define COLOUR_BORDER   (0x2040C0)                                                  // (Blue,
#define COLOUR_PAPER    (0x000000)                                                  // black,
#define COLOUR_INK      (0xFFFFFF)                                                  // white,
#define COLOUR_TITLE    (0xFFE040)                                                  // and yellow.)

enum { ITEM_TAPE,ITEM_POSITION,ITEM_SPEED,ITEM_ROM,ITEM_FONT,ITEM_RESET,ITEM_RUN,ITEMS };

typedef struct {
    char name[FS_MAXFILENAMESIZE+1];
    bool isDirectory;
} ENTRY;

enum { CLOSED,MENU,FILES,RECORDS };

static int page = CLOSED;                                                           // What is shown
static bool popup = false;                                                          // From F8
static bool romChanged = false;                                                     // Another ROM chosen : at closing
static bool releasing = false;                                                      // Closed : waiting for the keys to go up
static int item = 0;                                                                // The menu's item
static char directory[FS_MAXFILENAMESIZE+1];                                        // The directory shown ("/..." )
static ENTRY *entries = NULL;
static int entryCount,selected,top;
static bool wasDown[256];
static bool dirty;                                                                  // A key pressed : draw it again
static char text[ROWS][COLUMNS+1];                                                  // What is shown
static uint8_t inverse[ROWS];                                                       // Rows shown reversed
static const uint8_t *fixedRoms[2],*charRoms[2];                                    // Patched, original ; Carton, original
static const char *speedNames[DAI_SPEEDS] = { "2MHz (the DAI's)","4MHz","16MHz","unlimited (flat out)" };

/**
 * @brief      The ROMs the menu chooses between.
 */
void DAITapeMenuSetRoms(const uint8_t *fixedOriginal,const uint8_t *fixedPatched,const uint8_t *charOriginal,const uint8_t *charCarton) {
    fixedRoms[0] = fixedPatched;fixedRoms[1] = fixedOriginal;
    charRoms[0] = charCarton;charRoms[1] = charOriginal;
}

// *******************************************************************************************
//
//                                      The directory
//
// *******************************************************************************************

static int _Compare(const void *a,const void *b) {
    const ENTRY *ea = a,*eb = b;
    if (ea->isDirectory != eb->isDirectory) return ea->isDirectory ? -1 : 1;
    return strcasecmp(ea->name,eb->name);
}

static bool _IsTape(const char *name) {
    static const char *extensions[] = { ".dai",".bas",".bin",".tab",".dtp",NULL };
    int n = strlen(name);
    for (int i = 0;extensions[i] != NULL;i++) if (n > 4 && strcasecmp(name + n - 4,extensions[i]) == 0) return true;
    return false;
}

static void _Add(const char *name,bool isDirectory) {
    strncpy(entries[entryCount].name,name,FS_MAXFILENAMESIZE);
    entries[entryCount].name[FS_MAXFILENAMESIZE] = '\0';
    entries[entryCount++].isDirectory = isDirectory;
}

//
//      Read the directory : "(empty)", "(this directory)", then ".." and the directories,
//      then the tapes.
//
#define ENTRY_EMPTY     (0)
#define ENTRY_THIS      (1)

static void _ReadDirectory(void) {
    entryCount = 0;
    _Add("(empty)",false);
    _Add("(this directory)",false);
    if (strcmp(directory,"/") != 0) _Add("..",true);
    int first = entryCount;
    int32_t h = FSOpenDirectory(directory);
    if (h >= 0) {
        FSOBJECTINFO info;
        int32_t e;
        while (entryCount < MAX_ENTRIES && ((e = FSReadDirectory(h,&info)) == 0 || e == FSERR_BADNAME)) {
            if (e != 0 || info.name[0] == '.') continue;
            if (!info.isDirectory && !_IsTape(info.name)) continue;
            _Add(info.name,info.isDirectory);
        }
        FSCloseDirectory(h);
    }
    qsort(entries + first,entryCount - first,sizeof(ENTRY),_Compare);
    selected = top = 0;
}

//
//      The full name of an entry, without the leading "/" (as the deck is given it) :
//      false if it is too long.
//
static bool _FullName(char *buffer,const char *name) {
    const char *d = directory + 1;                                                  // (Past the "/".)
    if (strlen(d) + strlen(name) + 2 > FS_MAXFILENAMESIZE) return false;
    strcpy(buffer,d);
    if (buffer[0] != '\0') strcat(buffer,"/");
    strcat(buffer,name);
    return true;
}

//
//      Start where the deck's tape is : in the directory holding it, with it selected.
//
static void _StartAt(void) {
    const char *name = (DAITapeKind() == DAI_TAPE_NONE) ? "" : DAITapeName();
    if (*name == '/') name++;
    const char *slash = strrchr(name,'/');
    int n = (slash == NULL) ? 0 : slash - name;
    if (n == 0 || n + 2 > FS_MAXFILENAMESIZE) strcpy(directory,"/");
    else { directory[0] = '/';memcpy(directory + 1,name,n);directory[n + 1] = '\0'; }
    _ReadDirectory();
    const char *last = (slash == NULL) ? name : slash + 1;
    if (last[0] == '\0') return;
    for (int i = ENTRY_THIS + 1;i < entryCount;i++) {
        if (strcasecmp(entries[i].name,last) == 0) selected = i;
    }
}

// *******************************************************************************************
//
//                                          Drawing
//
// *******************************************************************************************

static void _Print(int row,const char *s) {
    memset(text[row],' ',COLUMNS);text[row][COLUMNS] = '\0';
    int n = strlen(s);
    memcpy(text[row],s,n > COLUMNS ? COLUMNS : n);
}

//
//      A character, from the character ROM in use : 16 rows, the left dot bit 0, of which
//      the top 9 are drawn, below a blank line. col and row count from inside the border
//      (-1 is the border).
//
static void _DrawCharacter(uint8_t *fb,int col,int row,char c,uint32_t ink,uint32_t paper) {
    const uint8_t *font = DAIGetCharRom();
    if (c < 0x20 || c > 0x7E) c = '?';
    const uint8_t *glyph = font + (uint8_t)c * 16;
    int x = BOX_X + (col + 1) * CHAR_W * SCALE,y = BOX_Y + (row + 1) * CHAR_H * SCALE;
    uint8_t inkBytes[3] = { ink & 0xFF,(ink >> 8) & 0xFF,ink >> 16 };
    uint8_t paperBytes[3] = { paper & 0xFF,(paper >> 8) & 0xFF,paper >> 16 };
    for (int line = 0;line < CHAR_H * SCALE;line++) {
        int r = line / SCALE;
        uint8_t bits = (r > 0) ? glyph[r - 1] : 0;                                  // (The blank line is at the top.)
        uint8_t *p = fb + (y + line) * DSP_STRIDE + x * DSP_BYTES_PER_PIXEL;
        for (int i = 0;i < CHAR_W * SCALE;i++) {
            const uint8_t *b = (bits & (1 << (i / SCALE))) ? inkBytes : paperBytes;
            *p++ = b[0];*p++ = b[1];*p++ = b[2];
        }
    }
}

static const char *_TapeName(void) {
    return (DAITapeKind() == DAI_TAPE_NONE) ? "-" : DAITapeName();
}

//
//      A record, for a list : its number, type, name and length.
//
static void _RecordLine(char *line,int size,int n) {
    char name[40];
    uint8_t type;
    uint32_t length;
    if (!DAITapeRecord(n,name,sizeof(name),&type,&length)) { line[0] = '\0';return; }
    const char *kind = (type == 0x30) ? "BASIC" : (type == 0x31) ? "code" : (type == 0x32) ? "array" : "?";
    snprintf(line,size," %3d %-5s %-20.20s %6u",n + 1,kind,name,(unsigned)length);
}

static void _MenuText(void) {
    char line[FS_MAXFILENAMESIZE + 48];                                             // (_Print() cuts it to fit.)
    char name[40];
    uint8_t type;
    uint32_t length;
    _Print(0,"DAI : the tape and settings");
    _Print(1,"");
    for (int i = 0;i < ITEMS;i++) {
        int row = 2 + i + (i >= ITEM_SPEED ? 1 : 0) + (i >= ITEM_RESET ? 1 : 0);    // (Lines between.)
        if (i == ITEM_TAPE) snprintf(line,sizeof(line)," Tape     %s",_TapeName());
        if (i == ITEM_POSITION) {
            int p = DAITapePosition(),n = DAITapeCount();
            if (p < n && DAITapeRecord(p,name,sizeof(name),&type,&length)) snprintf(line,sizeof(line)," Position %d of %d : %s",p + 1,n,name);
            else snprintf(line,sizeof(line)," Position the end (%d)",n);
        }
        if (i == ITEM_SPEED) snprintf(line,sizeof(line)," Speed    %s",speedNames[daiConfig.speed]);
        if (i == ITEM_ROM) snprintf(line,sizeof(line)," ROM      %s",daiConfig.originalRom ? "the DAI's own" : "patched");
        if (i == ITEM_FONT) snprintf(line,sizeof(line)," Font     %s",daiConfig.originalFont ? "the DAI's own" : "Carton");
        if (i == ITEM_RESET) snprintf(line,sizeof(line)," Reset");
        if (i == ITEM_RUN) snprintf(line,sizeof(line)," Reset and run the tape");
        _Print(row,line);
        inverse[row] = (i == item);
    }
    _Print(4,"");_Print(8,"");
    int row = 11;
    for (;row < 14;row++) _Print(row,"");
    char value[120];
    row = 12;
    if (DAITapeKey("title",value,sizeof(value))) _Print(row++,value);
    if (DAITapeKey("note",value,COLUMNS + 1)) _Print(row++,value);
    if (DAITapeKey("needs",value,sizeof(value))) { snprintf(line,sizeof(line),"Needs %s",value);_Print(row++,line); }
    for (;row < ROWS - 4;row++) _Print(row,"");
    _Print(ROWS - 4,"LEFT RIGHT change, wind the tape");
    _Print(ROWS - 3,"ENTER choose  DELETE empty the deck");
    _Print(ROWS - 2,"R reset");
    _Print(ROWS - 1,"ESC or F12 close");
}

static void _Scroll(void) {
    if (selected < top) top = selected;
    if (selected >= top + LIST_ROWS) top = selected - LIST_ROWS + 1;
}

static void _FilesText(void) {
    char line[FS_MAXFILENAMESIZE + 32];
    snprintf(line,sizeof(line),"Tape : %s",_TapeName());
    _Print(0,line);
    _Print(1,directory);
    _Print(2,"");
    _Scroll();
    for (int i = 0;i < LIST_ROWS;i++) {
        int n = top + i;
        line[0] = '\0';
        if (n < entryCount) snprintf(line,sizeof(line)," %s%s",entries[n].name,entries[n].isDirectory ? "/" : "");
        _Print(LIST_TOP + i,line);
        inverse[LIST_TOP + i] = (n == selected && n < entryCount);
    }
    _Print(ROWS - 3,"");
    _Print(ROWS - 2,"ENTER choose (or go into a directory)");
    _Print(ROWS - 1,popup ? "ESC close" : "ESC back");
}

static void _RecordsText(void) {
    char line[FS_MAXFILENAMESIZE + 48];
    snprintf(line,sizeof(line),"Tape : %s",_TapeName());
    _Print(0,line);
    _Print(1,"Wind it to before :");
    _Print(2,"");
    _Scroll();
    for (int i = 0;i < LIST_ROWS;i++) {
        int n = top + i;
        line[0] = '\0';
        if (n < entryCount) _RecordLine(line,sizeof(line),n);
        _Print(LIST_TOP + i,line);
        inverse[LIST_TOP + i] = (n == selected && n < entryCount);
    }
    char key[24],value[120];
    snprintf(key,sizeof(key),"part %d",selected + 1);                               // The header's line about it
    _Print(ROWS - 3,DAITapeKey(key,value,sizeof(value)) ? value : "");
    _Print(ROWS - 2,"ENTER wind the tape to it");
    _Print(ROWS - 1,"ESC at the start");
}

//
//      The frame, with the commit the emulator was built from in its bottom edge, right
//      justified : drawn when it is opened, and then all the rows are.
//
static void _DrawFrame(uint8_t *fb) {
    DSPFillRect(BOX_X,BOX_Y,BOX_WIDTH,BOX_HEIGHT,COLOUR_BORDER);
    const char *commit = BUILD_COMMIT;
    int start = COLUMNS + 1 - (int)strlen(commit);
    for (int i = 0;commit[i] != '\0';i++) _DrawCharacter(fb,start + i,ROWS,commit[i],COLOUR_INK,COLOUR_BORDER);
    DSPFlush(BOX_Y,BOX_HEIGHT);
}

//
//      Draw what has changed : only the rows that are different, each over the old one
//      (nothing is cleared first, which would flash).
//
static void _Draw(bool all) {
    static char shownText[ROWS][COLUMNS+1];                                         // What is on the display
    static uint8_t shownInverse[ROWS];
    memset(inverse,0,sizeof(inverse));
    if (page == MENU) _MenuText(); else if (page == FILES) _FilesText(); else _RecordsText();
    uint8_t *fb = DSPGetFrameBuffer();
    if (fb == NULL) return;
    if (all) _DrawFrame(fb);
    for (int row = 0;row < ROWS;row++) {
        if (!all && inverse[row] == shownInverse[row] && strcmp(text[row],shownText[row]) == 0) continue;
        uint32_t ink = (row == 0) ? COLOUR_TITLE : COLOUR_INK,paper = COLOUR_PAPER;
        if (inverse[row]) { uint32_t t = ink;ink = paper;paper = t; }
        for (int col = 0;col < COLUMNS;col++) _DrawCharacter(fb,col,row,text[row][col],ink,paper);
        DSPFlush(BOX_Y + (row + 1) * CHAR_H * SCALE,CHAR_H * SCALE);
        strcpy(shownText[row],text[row]);shownInverse[row] = inverse[row];
    }
}

// *******************************************************************************************
//
//                                      Keys and choosing
//
// *******************************************************************************************

static bool _Pressed(uint8_t key) {                                                 // Newly down
    bool down = KBDIsUSBKeyDown(key);
    bool pressed = down && !wasDown[key];
    wasDown[key] = down;
    dirty |= pressed;
    return pressed;
}

static bool _AnyKeyDown(void) {
    for (int i = 4;i < 256;i++) if (KBDIsUSBKeyDown(i)) return true;                // (0-3 : none, errors.)
    return false;
}

static void _Close(void) {
    page = CLOSED;releasing = true;
    if (romChanged) {                                                               // Another ROM : the DAI reset with it
        DAISetFixedRom(fixedRoms[daiConfig.originalRom ? 1 : 0]);
        DAIReset();
    }
    romChanged = false;
    SNDMute(false);
    DAIVideoRedraw();                                                               // The whole DAI screen again.
}

static void _Open(int what) {
    page = what;popup = (what == FILES);
    SNDMute(true);
    for (int i = 0;i < 256;i++) wasDown[i] = KBDIsUSBKeyDown(i);                    // Only keys pressed from now.
    if (what == FILES) _StartAt();
    _Draw(true);
}

static void _Records(void) {                                                        // The records, to wind to one
    entryCount = DAITapeCount();
    selected = (DAITapePosition() < entryCount) ? DAITapePosition() : 0;
    top = 0;
    page = RECORDS;
}

static void _Done(void) {                                                           // A tape chosen, wound : back or closed
    DAIConfigSave();
    if (popup) _Close(); else { page = MENU;_Draw(true); }
}

static void _Put(const char *path) {                                                // Into the deck, kept in dai.cfg.
    if (!DAITapeInsert(path)) return;
    if (DAITapeCount() > 1) { _Records();return; }
    _Done();
}

static void _ChooseFile(void) {
    ENTRY *e = &entries[selected];
    char name[FS_MAXFILENAMESIZE+1];
    if (selected == ENTRY_EMPTY) {
        DAITapeInsert("");
        _Done();
    } else if (selected == ENTRY_THIS) {
        _Put(directory + 1);
    } else if (strcmp(e->name,"..") == 0) {                                         // Up a directory
        char *slash = strrchr(directory,'/');
        if (slash == directory) slash[1] = '\0'; else *slash = '\0';
        _ReadDirectory();
    } else if (_FullName(name,e->name)) {
        if (e->isDirectory) {                                                       // Into a directory
            directory[0] = '/';strcpy(directory + 1,name);
            _ReadDirectory();
        } else {                                                                    // A tape
            _Put(name);
        }
    }
}

static void _ChooseItem(void) {
    if (item == ITEM_TAPE) {
        page = FILES;
        _StartAt();
    } else if (item == ITEM_POSITION) {
        if (DAITapeCount() > 0) _Records();
    } else if (item == ITEM_RESET) {
        DAIReset();
        _Close();
    } else if (item == ITEM_RUN) {
        DAITapeSetPosition(0);
        DAIReset();
        DAIBootStart(true,NULL);
        _Close();
    }
}

//
//      Change the setting selected, to the one before (-1) or after (1).
//
static void _ChangeItem(int step) {
    if (item == ITEM_POSITION) {
        DAITapeSetPosition(DAITapePosition() + step);
    } else if (item == ITEM_SPEED) {
        daiConfig.speed = (daiConfig.speed + DAI_SPEEDS + step) % DAI_SPEEDS;
    } else if (item == ITEM_ROM) {                                                  // Used when the menu closes
        daiConfig.originalRom = !daiConfig.originalRom;
        romChanged = !romChanged;
    } else if (item == ITEM_FONT) {
        daiConfig.originalFont = !daiConfig.originalFont;
        DAISetCharRom(charRoms[daiConfig.originalFont ? 1 : 0]);
        _Draw(true);                                                                // (In the new font.)
    } else {
        return;
    }
    DAIConfigSave();
}

static void _MenuKeys(void) {
    if (_Pressed(KEY_UP) && item > 0) item--;
    if (_Pressed(KEY_DOWN) && item < ITEMS - 1) item++;
    if (_Pressed(KEY_DELETE) && item == ITEM_TAPE) { DAITapeInsert("");DAIConfigSave(); }
    if (_Pressed(KEY_LEFT)) _ChangeItem(-1);
    if (_Pressed(KEY_RIGHT)) _ChangeItem(1);
    if (_Pressed(KEY_ENTER) || _Pressed(KEY_KPENTER)) _ChooseItem();
    if (page == MENU && _Pressed(KEY_R)) { DAIReset();_Close(); }
    if (page == MENU && (_Pressed(KEY_ESC) || _Pressed(KEY_F12))) _Close();
}

static void _ListKeys(void) {
    if (_Pressed(KEY_UP) && selected > 0) selected--;
    if (_Pressed(KEY_DOWN) && selected < entryCount - 1) selected++;
    if (_Pressed(KEY_PAGEUP)) selected = (selected > LIST_ROWS) ? selected - LIST_ROWS : 0;
    if (_Pressed(KEY_PAGEDOWN)) selected = (selected + LIST_ROWS < entryCount) ? selected + LIST_ROWS : entryCount - 1;
    bool enter = _Pressed(KEY_ENTER) || _Pressed(KEY_KPENTER);
    bool esc = _Pressed(KEY_ESC) || (popup && _Pressed(KEY_F8));
    if (page == FILES) {
        if (enter) _ChooseFile();
        else if (esc) { if (popup) _Close(); else page = MENU; }
    } else {                                                                        // The records
        if (enter) { DAITapeSetPosition(selected);_Done(); }
        else if (esc) { DAITapeSetPosition(0);_Done(); }
    }
}

/**
 * @brief      The tape menu (F12) and the tape popup (F8). Call it each time round the
 *             main loop.
 *
 * @return     true if one is open : the DAI should not run.
 */
bool DAITapeMenuUpdate(void) {
    if (releasing) {                                                                // So the DAI doesn't get them.
        releasing = _AnyKeyDown();
        if (releasing) return true;
        for (int i = 0;i < 256;i++) wasDown[i] = false;
    }
    if (page == CLOSED) {
        bool f12 = _Pressed(KEY_F12),f8 = _Pressed(KEY_F8);
        #ifdef CPU_DEBUGGER
        if (DBGIsShowing()) return false;                                           // (F8 is its own there.)
        #endif
        if (!(f12 || f8) || !STGIsAvailable()) return false;
        if (entries == NULL) entries = malloc(sizeof(ENTRY) * MAX_ENTRIES);
        if (entries == NULL) return false;
        _Open(f12 ? MENU : FILES);
        return true;
    }
    dirty = false;
    int was = page;
    if (page == MENU) _MenuKeys(); else _ListKeys();
    if (page != CLOSED && (dirty || page != was)) _Draw(page != was);
    return true;
}
