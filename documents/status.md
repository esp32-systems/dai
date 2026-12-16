# Status : where the work is, for resuming

Written 16th December 2026. The plan is `documents/plan.md` ; its order of work is section 5.

## Done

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

All of PRs #1-#5 are merged into `main` ; the branches are deleted. **Work goes on in branch `tape`** (from `main`), to be pushed as one PR per step and **merged into `main` after each step** (asked for : "do 9 10 11 12, merge to the repo after each").

## Where it stopped (16th December 2026, evening) : step 7 nearly done, step 8 begun

Committed on `tape` (not pushed) : `a5ffbcf` the deck, its images and the traps ; `8f643c3` the plan with real mode (old step 10) dropped ; then **a work in progress commit** ("Step 7 to finish, step 8 begun"), not all of it checked :

| File | What |
| --- | --- |
| `source/components/dai/src/dai_tapeimage.c` | Directory order : names compared without their extensions, so `autoroute.dai` comes before `autoroute-2.bin` |
| `source/components/dai/src/dai_tape.c`, `include/dai_module.h` | `DAITapeBootText` : a tape's `boot` (`\n` as RETURN), else `LOAD`/`RUN` if its first record is BASIC |
| `source/apps/dai/main.c`, `help.txt` | `-run <tape>` : the tape in, the start key, then its boot typed when ready ; flat out until then |
| `source/components/storage/src/fileio/changedir.c` | Paths up to 128 (were 64 for the directory, 32 for a name : the reader check failed on four game files with paths of 99-102 characters). **Not re-checked yet.** |
| `source/scripts/daitape.py` | Moved from `resources/` ; `.dtp` both ways (a composite in, all its records on the recording ; `-o x.dtp` out, one composite). Checked : two files to a `.wav` and back, the same records |
| `source/scripts/maketape.py` | `NameKey` : the emulator's directory order |
| `source/scripts/games.py` | A list of the 60 games (composites, and directories of parts with none) ; one chosen is run in a window by `-run`, on a copy in `source/runtime/storage/games` (so a SAVE never changes `resources/`). For the user to check games by hand ("i should check them manually locally") |
| `source/tests/runtests.py`, `tape.txt` | The emulator in a new empty directory, the deck emptied before each test, `> text` types without waiting. `tape.txt` : SAVE two, wind 0, LOAD "SECOND" past the first, RUN, CHECK. **Not run yet** : the one run had the connection closed in `arithmetic.txt` (not seen again by hand : probably another emulator on the port) |
| `.gitignore` | `source/runtime/storage/` |
| `resources/dai-files.md` | daitape's new place |

Checked by hand on the PC (fast mode) :

- `LOAD` (Barricade, BASIC), the monitor's `UT`/`R`/`G9C5` (Asteroids), `SAVE` (it asks for a space first, as a DAI does) into `saves.dtp` with no tape in, `LOAD "SECOND"` reading past `FIRST`, `CHECK` (both OK), `-run` (Asteroids).
- The multi-part games from their directories : **Space Invader** (the bootstrap loads the other two by itself, the game starts), **Aliens** (at its title, loads its code after SPACE), **Autoroute** (the BASIC loads, then says to type `UT`, `Z3`, `R` for part 2, then `R`, `B`, `RUN100` : a `boot` line for its composite).
- The monitor's wait for a key (`UtilityScanKeyboard`, bank 3) is now "ready" too : typing into the monitor lost characters before.
- Barricade also loaded and run on the board (asked for).

### To finish step 7

1. Run `python3 -I source/tests/runtests.py` (six tests with `tape.txt`). No other emulator may be using the control port.
2. The reader check : every tape file in `resources/games/` (171) put in the deck (`control.py -r tape <file>`), its record count against `maketape.py list` ; four had failed on the path length, fixed above. The script used was `allgames.py` in the session's scratchpad (gone) : the first half of it, without the boots (the boots, 15 seconds each at real speed, were too slow : don't).
3. Commit ; push `tape` ; PR ; merge into `main` ; mark step 7 done in `plan.md` (section 5) and here.

### Step 8, then

- The composites of the multi-part games, with `title`, `boot` and `part N` lines, by `maketape.py make` : the real multi-part ones are **Super Mystery House** (`-01` to `-06`, and the older Mystery House `-50-1` to `-50-4` : two tapes), **Transat 45** (code, BASIC, code), **Aliens**, **Autoroute** (boot `LOAD\nRUN\nUT\nZ3\nR\nR\nB\nRUN100\n`, to be tried), **Dairunner** and **dairunner_sd** (order and the level files in their notes), **Space Invader** (`LOAD\nRUN\n`), **Roulette Casino** (BASIC then two code parts), **Traqueur** (nine : code, two BASIC, code, four arrays). `files.md` gives each part's original name, with its BTA/STA/LAD. Not multi-part, only versions side by side (leave as they are, or one composite each) : Phoenix (five versions), Mastermind, mastermind_53, mastermind_fgt, Rubik's Cube (two), Envahisseurs (`.bas` and `.dai` the same), Pigeon Agile (one `.dai`).
- `documents/tapeformat.md` (the format for other tools : can be `resources/dai-files.md`'s composite section, moved and pointed to).
- Then steps 9-12 as the plan has them.

### Rules the user gave (see also the memory)

- Nothing on the board unless asked each time : no board build, no flash, no reading its screen afterwards. The user checks it.
- Keep checks short ; don't re-check what the user has already seen working.

## Step 1

- Copied from the QL emulator : the environment, the hardware layer (common display usb keyboard hid sound storage), the SDL3 runtime, control, `bin2c.py`, `control.py`, the top `Makefile` and `.gitignore`. `qlpc.h` is `daipc.h`, `qlpc_download` is `daipc_download`, the window is "DAI Runtime System". The QL's parts are gone from the part lists ; the debugger will be taken from `cpu8080/debugger`.
- `control` keeps the link, the file commands, SHOT, KEY, PAUSE and RESUME (HELLO answers DAICONTROL ; STATUS's typing and ready are 0 until step 6). `control.py` the same.
- `.gitignore` : `rom-source/build/` is kept (the symbols).
- `documents/character.bin` : the character ROM, copied in (from `nch.bin` ; renamed later). Built into the app by `bin2c.py`.
- `source/apps/dai` : a test pattern, the 16 colours (RGB values chosen from the manual's names) and the 256 characters. Shown right : the left dot is bit 0. The characters use the top 8 or so of their 16 rows.
- Checked : builds and runs on the PC (headless, `control.py -r shot` and `ls`) ; on the board (flashed, `control.py shot` the same picture as the PC's).

## Step 2

- `source/components/cpu8080` : `scripts/generate.py` writes `include/cpu_opcodes.h` and `src/cpu_table.c` from one table (Z80 mnemonics, 8080 cycles). The core is included by one C file after its memory macros, as the QL's 68000 is.
- `make -C source/components/cpu8080/test` downloads the test programs (github.com/superzazu/8080 at a fixed commit, only `cpu_tests/*.COM`) into `build/` and runs them under a CP/M stub. All pass : `8080PRE`, `TST8080` ("CPU IS OPERATIONAL"), `CPUTEST` ("CPU TESTS OK"), `8080EXM` (every test, about 40s on the PC). The cycle counts differ from the usually quoted ones by about 10 for each BDOS call : the reference harnesses' calls, not the CPU.
- There is no SingleStepTests 8080 set (the repository doesn't exist), so the plan's fallback stands.
- The disassembler's output checked against the ROM source ($C000, ColdStart).
- `source/scripts/check8080.py` : refuses Z80-only instructions in pasmo source (following include). The ROM's source passes ; a file of the Z80's extras is all refused. (pasmo's own `--w8080` warns too.)
- The CPU's speed on the board : 2.7ms of each 20ms frame for 2MHz, about 15MHz flat out.

## Steps 3 and 4

- `ticc` (TMS5501), `daivideo`, `dai` (machine, I/O, keyboard, typing, screen text), the app with the ROMs built in. Boots to the banner, then BASIC ; the same on the board.
- The video, found by running the ROM : a 176-dot text line has 23 pairs (one not shown), which the banner relies on ; 528 has 66. The field is 312 lines, 20 of blanking (IN7), the list from line 20, 288 shown from 24 ; on the display 3,3,2 rows each (768). The ROM's text screen is 292 lines.
- The 8255 (DCE bus) reads 0 : a 1 in port C bit 5 is a disc offering a bootstrap, which the ROM waits for.
- The keyboard : letters by position, everything else by the character (the SHIFT the DAI needs pressed for it). Esc is BREAK, Alt is REPT.
- control : TYPE, SCREEN, REGS, SETREG, PEEK, POKE, RESET, TIMES, and STATUS's typing and ready (BASIC's line input waiting, `_InputLine20` from `romsymbols.py`). Typing waits after RETURN or BREAK until the ROM waits for a key again (the line input or the editor) : a key pressed while it lists or runs stops it, as on a DAI. So step 6's control.py is mostly done : `type`, `screen`, `ready -w`, `regs`, `peek`, `poke`, `reset`, `times`.
- Speed on the board : copying all 768 rows each frame (2.4MB) took 46ms of the 20ms. The video now draws only lines whose mode, colour, registers, character row or data have changed (the frame buffer keeps the rest ; the same pictures, checked by comparing shots). A still screen is 4.7ms a frame, scrolling text 13.5ms. A BASIC loop takes 14.1s on the board and 14.2s on the PC. A 16-colour picture changed everywhere every frame would still be too slow (step 11, timing).
- **The patched ROM** (asked for) : `rom-source/fixed_patched.bin`, `BANNER_PATCH` in `fixed/interpreter.asm` : the start screen dark blue, "DAI Personal Computer" in mixed case, the first line centred, the second a column left of centre (the 35 bytes allow no more without the cursor showing). Only bytes change ; the Makefile checks its symbols are the original's. The app's default ; `-originalrom` for the real one. The original still matches its SHA-256.
- **Tapes** : `source/scripts/maketape.py` (make, list, split) ; the `.dtp` format written up in `resources/dai-files.md`. The 44 single-file games in `resources/games/` each have a `.dtp` beside them, headers from `readme.md` (plan, 3.7). Not loadable until step 7.

## What is here already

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

## To find out (before the step that needs it)

1. The bytes between the leader and the type byte (the $55 flag, a sync bit) : `TapeReadHeader` / `TapeWriteHeader` ($D3F4 / $D40C), before the tape traps (step 7).
2. The video : what a "scan" of the mode byte is, lines in a frame, where the picture starts, which rows of each character are shown, memory contention (steps 3 and 12).
3. ~~Whether there is a SingleStepTests 8080 set~~ : there isn't (step 2).
4. ~~Whether the ROMs and games are committed~~ : they are (plan, section 7). The character ROM's origin, for `documents/roms.md`.
5. What 88 and 352 dot text lines hold (taken as one pair more than shown, as 176 does).
6. ~~Start addresses of Acrobates, Bearing and Breakout~~ : Acrobates and Breakout are BASIC saved as machine code (`UT`, `R`, `B`, `RUN`), Bearing `G400`.

## Notes

- `resources/` documents still name older paths (`../misc/daitape.py`, `../info/`, `rom/`) from before the files were moved here.
- The test harness and tools used are kept in the session scratchpad, not the repository.
- `rom-source/Makefile`'s ORIGINALS defaults to `../../roms` ; here they are in `/aux/claude/old/daibasic/roms` (`make ORIGINALS=...`).
