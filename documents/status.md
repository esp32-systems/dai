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
| `resources/daitape.py` | `.dai` to `.wav` and back, several programs to one recording. To move to `source/scripts/`. |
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
6. Start addresses of Acrobates, Bearing and Breakout (machine code).

## Notes

- `resources/` documents still name older paths (`../misc/daitape.py`, `../info/`, `rom/`) from before the files were moved here.
- The test harness and tools used are kept in the session scratchpad, not the repository.
- `rom-source/Makefile`'s ORIGINALS defaults to `../../roms` ; here they are in `/aux/claude/old/daibasic/roms` (`make ORIGINALS=...`).
