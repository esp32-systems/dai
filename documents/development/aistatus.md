# AI status

**Version 1.2 is released**, and its own files were tried on Linux, Windows (Wine) and the board, where it keeps to full speed (26th December 2026).

Read this first. It is for whoever picks the project up.

## What it is

An emulator of the DAI Personal Computer, 48K, for the Olimex ESP32-P4-PC and for the PC with SDL3. Everything planned for the base machine is done but the timing (`plans.md`, step 11).

It follows the reference design, `/aux/systems/common/reference.md`.

## Where things are

| | |
| --- | --- |
| `source/dai` | The application : options, ROMs, keys, menu, settings |
| `source/components/dai` | The machine : `components/dai.md` has its files |
| `source/components/cpu8080`, `ticc`, `daivideo` | The 8080, the TMS5501, the picture |
| The other components | The X16's |
| `hardware.md`, `findings.md`, `semicompiler.md` | How the DAI, its ROMs and its BASIC work |
| `documents/reference`, `disks/games` | The ROMs and their source, the manuals, SD-DOS and the games. Not committed |

## Working rules

- **The board is shared.** Use it only when the owner says so for that time. `make compile` is always all right.
- Build for the PC and the board, and run `tests.md`, before each commit.
- **Commit at the end of each stage, and push it.** It is https://github.com/esp32-systems/dai. GitHub builds each push, and makes the releases : `github.md`, which says what to check first.
- Change a document in the same commit as what it describes. Take things out of `todo.md` when they are done.
- **Z80 names for the 8080's instructions**, everywhere (the owner).
- No code is copied from other emulators.

## Known traps

- `dai_symbols.h` has the addresses in the V1.1 ROM that the tape, typing and "ready" depend on. `romsymbols.py` made it.
- Pacman checks that the cursor is where `LOAD` left it, so BASIC games are started with `LOAD:RUN` on one line.
- A key is pressed after RETURN only when the ROM waits for one, as it stops a program or a listing.
- A paddle's pulse is only 49 to 304 counts, so the 8253 counts by `DAICycles()`, which is exact within a line.

## History

What follows was written as it was done, from 16th December 2026. Names of files and keys in it are those of the time.

### Done

| Step | | Where |
| --- | --- | --- |
| - | The plan and this file | PR #1 |
| 1 | The skeleton : hardware layer, runtime, control ; a test pattern, on the PC and the board | PR #1 |
| 2 | The CPU : generated 8080 (Z80 mnemonics), the four test programs passing, the disassembler, `check8080.py` | PR #2 |
| 3 | The machine booting : memory map, reset trick, banks, TICC, IN7, the video's line list, the frame | PR #3 |
| 4 | The keyboard : the matrix, the PC's keys, typing ; `PRINT`, `RUN`, `LIST`, `EDIT`, `MODE 3`, `MODE 5`, `MODE 6`, `DRAW`, `FILL` | PR #3 |
| 5 | The debugger on F10 : registers, flags, step, step over, breakpoints, the stack, the ROM bank ; control works while stopped | PR #4 |
| 6 | `control.py` type, screen, ready, regs, peek, poke, reset ; `source/tests/runtests.py`, 5 BASIC tests passing headless. The ROM source split into `bank0` to `bank3` | PR #4 |
| - | The Carton font (`documents/carton.h`, `scripts/makefont.py`) the default character ROM, `-originalfont` ; the debugger's memory as single bytes, the stack as a column growing down | PR #5 |
| 7 | The tape, fast mode : the deck, its position, the motor, the traps ; `LOAD`, `SAVE`, `CHECK`, the monitor's R / W ; `tape.txt` passing | PR #6 |
| 8 | The composite tape : every game one `.dtp` (or one per version), the originals in `resources/games/original.zip` ; `maketape.py set`, `daitape.py` and `.dtp` ; `documents/tapeformat.md` ; a `readme.md` for each game (`gamereadmes.py`), `testgames.sh` | PR #6 |
| 9 | The tape menu (F12), the tape popup (F8), `dai.cfg`, `-speed` (2, 4, 16, unlimited), `-load`, `-run`, `-type` ; the tests at 16MHz | PR #6 |
| 10 | Sound : the 8253, the noise, the volumes, stereo (heard right on the PC and the board) ; paddles from the mouse and gamepads ; F11 warp ; `control.py sound`, `paddle` ; `sound.txt` | PR #8 |

All of PRs #1-#8 are merged into `main` (steps 7-9 in #6, 10 in #8). Work goes on in a branch from `main`, pushed as a PR and merged into `main` when done ("upload when handy").

### Where it stopped (16th December 2026, night) : steps 7 to 10 done

Next is step 11, timing. Notes from 10 : the 8253 counts by `DAICycles()` (exact, mid line), as a paddle's pulse is only 49-304 counts ; the ROM's volume under `ENVELOPE 0 15` is 14 (15 x 15 / 16). The mouse, gamepads as paddles and F11 are not yet tried by hand. Notes from 7-9 :

- **Boot lines** : BASIC games are started with `LOAD:RUN` on one line, as their notes give it. Pacman checks the cursor is where LOAD left it (the distance from the cursor to its line's mode byte, $029A) and crashes if not, so `LOAD` then `RUN` on two lines fails.
- Aliens' BASIC calls its code at $8800 without loading it : its boot reads it from the monitor first (`LOAD`, `UT`, `R`, `B`, `RUN`). Breakout and Acrobates are BASIC saved as machine code at $029B (`UT`, `R`, `B`, `RUN`), Bearing `G400`. The other multi-part boots are untried : the user tries them with `resources/games/testgames.sh`.
- `dairunner_sd` keeps its loose files : that version loads from SD-DOS.
- Typing : the ROM's wait for a space (SAVE, CHECK) counts as a wait for a key, so the space isn't held back ten seconds.
- `dai.cfg` keeps the command line's options too, once the menu changes anything (as `ql.cfg` does).
- Breakout, Acrobates and Bearing need a paddle : the mouse, since step 10.

#### Rules the user gave (see also the memory)

- Nothing on the board unless asked each time : no board build, no flash, no reading its screen afterwards. The user checks it.
- Keep checks short ; don't re-check what the user has already seen working.

### Step 1

- Copied from the QL emulator : the environment, the hardware layer (common display usb keyboard hid sound storage), the SDL3 runtime, control, `bin2c.py`, `control.py`, the top `Makefile` and `.gitignore`. `qlpc.h` is `daipc.h`, `qlpc_download` is `daipc_download`, the window is "DAI Runtime System". The QL's parts are gone from the part lists ; the debugger will be taken from `cpu8080/debugger`.
- `control` keeps the link, the file commands, SHOT, KEY, PAUSE and RESUME (HELLO answers DAICONTROL ; STATUS's typing and ready are 0 until step 6). `control.py` the same.
- `.gitignore` : `rom-source/build/` is kept (the symbols).
- `documents/character.bin` : the character ROM, copied in (from `nch.bin` ; renamed later). Built into the app by `bin2c.py`.
- `source/apps/dai` : a test pattern, the 16 colours (RGB values chosen from the manual's names) and the 256 characters. Shown right : the left dot is bit 0. The characters use the top 8 or so of their 16 rows.
- Checked : builds and runs on the PC (headless, `control.py -r shot` and `ls`) ; on the board (flashed, `control.py shot` the same picture as the PC's).

### Step 2

- `source/components/cpu8080` : `scripts/generate.py` writes `include/cpu_opcodes.h` and `src/cpu_table.c` from one table (Z80 mnemonics, 8080 cycles). The core is included by one C file after its memory macros, as the QL's 68000 is.
- `make -C source/components/cpu8080/test` downloads the test programs (github.com/superzazu/8080 at a fixed commit, only `cpu_tests/*.COM`) into `build/` and runs them under a CP/M stub. All pass : `8080PRE`, `TST8080` ("CPU IS OPERATIONAL"), `CPUTEST` ("CPU TESTS OK"), `8080EXM` (every test, about 40s on the PC). The cycle counts differ from the usually quoted ones by about 10 for each BDOS call : the reference harnesses' calls, not the CPU.
- There is no SingleStepTests 8080 set (the repository doesn't exist), so the plan's fallback stands.
- The disassembler's output checked against the ROM source ($C000, ColdStart).
- `source/scripts/check8080.py` : refuses Z80-only instructions in pasmo source (following include). The ROM's source passes ; a file of the Z80's extras is all refused. (pasmo's own `--w8080` warns too.)
- The CPU's speed on the board : 2.7ms of each 20ms frame for 2MHz, about 15MHz flat out.

### Steps 3 and 4

- `ticc` (TMS5501), `daivideo`, `dai` (machine, I/O, keyboard, typing, screen text), the app with the ROMs built in. Boots to the banner, then BASIC ; the same on the board.
- The video, found by running the ROM : a 176-dot text line has 23 pairs (one not shown), which the banner relies on ; 528 has 66. The field is 312 lines, 20 of blanking (IN7), the list from line 20, 288 shown from 24 ; on the display 3,3,2 rows each (768). The ROM's text screen is 292 lines.
- The 8255 (DCE bus) reads 0 without the disk drives : a 1 in port C bit 5 is a disc offering a bootstrap, which the ROM waits for.
- The keyboard : letters by position, everything else by the character (the SHIFT the DAI needs pressed for it). Esc is BREAK, Alt is REPT.
- control : TYPE, SCREEN, REGS, SETREG, PEEK, POKE, RESET, TIMES, and STATUS's typing and ready (BASIC's line input waiting, `_InputLine20` from `romsymbols.py`). Typing waits after RETURN or BREAK until the ROM waits for a key again (the line input or the editor) : a key pressed while it lists or runs stops it, as on a DAI. So step 6's control.py is mostly done : `type`, `screen`, `ready -w`, `regs`, `peek`, `poke`, `reset`, `times`.
- Speed on the board : copying all 768 rows each frame (2.4MB) took 46ms of the 20ms. The video now draws only lines whose mode, colour, registers, character row or data have changed (the frame buffer keeps the rest ; the same pictures, checked by comparing shots). A still screen is 4.7ms a frame, scrolling text 13.5ms. A BASIC loop takes 14.1s on the board and 14.2s on the PC. A 16-colour picture changed everywhere every frame would still be too slow (step 11, timing).
- **The patched ROM** (asked for) : `rom-source/fixed_patched.bin`, `BANNER_PATCH` in `fixed/interpreter.asm` : the start screen dark blue, "DAI Personal Computer" in mixed case, the first line centred, the second a column left of centre (the 35 bytes allow no more without the cursor showing). Only bytes change ; the Makefile checks its symbols are the original's. The app's default ; `-originalrom` for the real one. The original still matches its SHA-256.
- **Tapes** : `source/scripts/maketape.py` (make, list, split) ; the `.dtp` format written up in `resources/dai-files.md`. The 44 single-file games in `resources/games/` each have a `.dtp` beside them, headers from `readme.md` (plan, 3.7). Not loadable until step 7.

### What is here already

| Where | What |
| --- | --- |
| `rom-source/` | The V1.1 firmware as source (pasmo, Z80 mnemonics) : `make` rebuilds `fixed.bin`, `bank0.bin` to `bank3.bin` (and `fixed_patched.bin`) and checks them against the originals (in `/aux/claude/old/daibasic/roms/`, the Makefile's `../../roms`). `build/*.sym` has every label. |
| `resources/hardware.md` | The hardware, from the manual, the firmware and the schematics. The plan relies on it. |
| `resources/dai-files.md` | The `.dai` / `.bas` / `.bin` / `.tab` file layout and its checksum. |
| `source/scripts/daitape.py` | `.dai` / `.dtp` to `.wav` and back, several programs to one recording (moved from `resources/` in step 8). |
| `resources/emulator/` | A small 8080 in Python (no video, keyboard or interrupts) and `daibasic.py`, which encode, LIST and RUN BASIC with the real ROM. A cross-check for the CPU. |
| `resources/sddos.md`, `sddos/` | SD-DOS, its ROM source : for after the base machine. |
| `resources/semicompiler.md`, `findings.md` | How BASIC encodes lines ; what was learned rebuilding the ROMs (and a V1.1 bug). |
| `resources/games/` | 60 games, `.dai` and others, `wav.zip`, notes. Several are in parts (plan, section 3.7). |
| `documents/` | The reference manual, the handbook, the manual's listings (zip). |
| `/aux/claude/old/daibasic/roms/nch.bin` | The character ROM (checked : 256 characters of 16 rows, left dot in bit 0). Copied in as `documents/character.bin`. |
| `/aux/claude/sinclair-ql` | The emulator this one is built like : its environment, hardware layer, runtime, control, debugger and scripts are copied in step 1. |

### To find out (before the step that needs it)

1. The bytes between the leader and the type byte (the $55 flag, a sync bit) : `TapeReadHeader` / `TapeWriteHeader` ($D3F4 / $D40C), before the tape traps (step 7).
2. The video : what a "scan" of the mode byte is, lines in a frame, where the picture starts, which rows of each character are shown, memory contention (steps 3 and 12).
3. ~~Whether there is a SingleStepTests 8080 set~~ : there isn't (step 2).
4. ~~Whether the ROMs and games are committed~~ : they are (plan, section 7). The character ROM's origin, for `documents/roms.md`.
5. What 88 and 352 dot text lines hold (taken as one pair more than shown, as 176 does).
6. ~~Start addresses of Acrobates, Bearing and Breakout~~ : Acrobates and Breakout are BASIC saved as machine code (`UT`, `R`, `B`, `RUN`), Bearing `G400`.

### Notes

- `resources/` documents still name older paths (`../misc/daitape.py`, `../info/`, `rom/`) from before the files were moved here.
- The test harness and tools used are kept in the session scratchpad, not the repository.
- `rom-source/Makefile`'s ORIGINALS defaults to `../../roms` ; here they are in `/aux/claude/old/daibasic/roms` (`make ORIGINALS=...`).
