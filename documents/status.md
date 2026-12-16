# Status : where the work is, for resuming

Written 16th December 2026. The plan is `documents/plan.md` ; its order of work is section 5.

## Done

| Step | | Where |
| --- | --- | --- |
| - | The plan and this file | PR #1 |
| 1 | The skeleton : hardware layer, runtime, control ; a test pattern, on the PC and the board | PR #1 |

## Step 1

- Copied from the QL emulator : the environment, the hardware layer (common display usb keyboard hid sound storage), the SDL3 runtime, control, `bin2c.py`, `control.py`, the top `Makefile` and `.gitignore`. `qlpc.h` is `daipc.h`, `qlpc_download` is `daipc_download`, the window is "DAI Runtime System". The QL's parts are gone from the part lists ; the debugger will be taken from `cpu8080/debugger`.
- `control` keeps the link, the file commands, SHOT, KEY, PAUSE and RESUME (HELLO answers DAICONTROL ; STATUS's typing and ready are 0 until step 6). `control.py` the same.
- `.gitignore` : `rom-source/build/` is kept (the symbols).
- `documents/nch.bin` : the character ROM, copied in. Built into the app by `bin2c.py`.
- `source/apps/dai` : a test pattern, the 16 colours (RGB values chosen from the manual's names) and the 256 characters. Shown right : the left dot is bit 0. The characters use the top 8 or so of their 16 rows.
- Checked : builds and runs on the PC (headless, `control.py -r shot` and `ls`) ; on the board (flashed, `control.py shot` the same picture as the PC's).

## What is here already

| Where | What |
| --- | --- |
| `rom-source/` | The V1.1 firmware as source (pasmo, Z80 mnemonics) : `make` rebuilds `fixed.bin`, `bank1.bin`, `bank2.bin` and checks them against the originals (in `/aux/claude/old/daibasic/roms/`, the Makefile's `../../roms`). `build/*.sym` has every label. |
| `resources/hardware.md` | The hardware, from the manual, the firmware and the schematics. The plan relies on it. |
| `resources/dai-files.md` | The `.dai` / `.bas` / `.bin` / `.tab` file layout and its checksum. |
| `resources/daitape.py` | `.dai` to `.wav` and back, several programs to one recording. To move to `source/scripts/`. |
| `resources/emulator/` | A small 8080 in Python (no video, keyboard or interrupts) and `daibasic.py`, which encode, LIST and RUN BASIC with the real ROM. A cross-check for the CPU. |
| `resources/sddos.md`, `sddos/` | SD-DOS, its ROM source : for after the base machine. |
| `resources/semicompiler.md`, `findings.md` | How BASIC encodes lines ; what was learned rebuilding the ROMs (and a V1.1 bug). |
| `resources/games/` | 60 games, `.dai` and others, `wav.zip`, notes. Several are in parts (plan, section 3.7). |
| `documents/` | The reference manual, the handbook, the manual's listings (zip). |
| `/aux/claude/old/daibasic/roms/nch.bin` | The character ROM (checked : 256 characters of 16 rows, left dot in bit 0). To copy into `documents/`. |
| `/aux/claude/sinclair-ql` | The emulator this one is built like : its environment, hardware layer, runtime, control, debugger and scripts are copied in step 1. |

## To find out (before the step that needs it)

1. The bytes between the leader and the type byte (the $55 flag, a sync bit) : `TapeReadHeader` / `TapeWriteHeader` ($D3F4 / $D40C), before the tape traps (step 7).
2. The video : what a "scan" of the mode byte is, lines in a frame, where the picture starts, which rows of each character are shown, memory contention (steps 3 and 12).
3. Whether there is a SingleStepTests 8080 set (step 2).
4. The ROMs' terms ; whether the games are committed (plan, section 7).

## Notes

- `resources/` documents still name older paths (`../misc/daitape.py`, `../info/`, `rom/`) from before the files were moved here.
- The test harness and tools used are kept in the session scratchpad, not the repository.
