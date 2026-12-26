# Plans

## Following the reference design (25th December 2026)

The owner asked for each system to be brought up to `common/reference.md`.

- [x] The layout, the build, and the shared parts
- [x] The ROMs as files on the SD card
- [x] The 1280 x 720 display
- [x] Print Screen, Scroll Lock, Ctrl-F12 and Ctrl-Escape
- [x] The menu, settings and options
- [x] `control.py`, and the screen tests on it
- [x] The documents, `NOTICE`, and GitHub's build
- [x] 78 programs compared, before and after, on the PC
- [x] Built for the board
- [x] Tried on the board, and its speed measured

### Put off till later

- **The ROMs, their source, the manuals and the games** came out of the whole history on 25th December 2026. Nothing else is put off.
- **May the ROMs' source be published ?** It is new names and comments, but assembles to the DAI's ROMs. It was taken out to be safe.

---

What follows is the first plan, from 16th December 2026. Its steps 1 to 10 are done. Names of files and keys in it are those of the time, and section 4 (the ROMs built in) and the 1024 x 768 display have been changed since.

## DAI Personal Computer Emulator : the plan

Written 16th December 2026. A plan for an emulator of the DAI Personal Computer (Indata, 1980) on the Olimex ESP32-P4-PC board, with the same code on a PC (SDL3), built the way `/aux/claude/sinclair-ql` is built (which was built the way `/aux/claude/c65-emulator` is).

The first goal is **the base machine with tape only** : the 8080, 48K, the ROMs, the video, the keyboard, the TICC's timers and interrupts, sound, and the cassette. The maths chip, RS232, the DCE bus and SD-DOS come later (section 3.10).

### 0. Conventions

- **Z80 mnemonics throughout**, although the DAI has an 8080A. The disassembler, the debugger, the instruction table the CPU is generated from, comments in C, the documents and any assembler written here (test programs) all say `ld a,(hl)`, `ld hl,(nn)`, `ex de,hl`, `jp nz,nn`, `push af`, never `MOV A,M`, `LHLD`, `XCHG`, `JNZ`, `PUSH PSW`. The ROM source in `rom-source/` already does this (pasmo). Register pairs are AF, BC, DE, HL, SP ; the flags are shown as S Z H P C (the 8080's AC is H, and P is always parity : the 8080 has no overflow flag, so `jp pe` / `jp po` test parity after arithmetic too).
- Only the 8080's instructions exist. Z80-only instructions (`jr`, `djnz`, `ex af,af'`, `exx`, IX / IY, the CB / DD / ED / FD prefixes) are not in the table : those opcodes are the 8080's undocumented aliases (below).
- **No code is copied from outside `/aux/claude`.** MAME, and anything else outside, may be read for behaviour, never copied. Code from `/aux/claude` (the QL and C65 emulators, `resources/`, `rom-source/`) may be copied and adapted. So, unlike the QL, there is no licence to match.
- The QL's working rules : every change through a pull request on Codeberg (`codeberg.org/paulscottrobson/dai-computer`), the file header style, the commit message style, documents updated when what the user sees changes.

### 1. What it is

The DAI : an Intel 8080A at 2MHz, 48K of dynamic RAM, 256 bytes of static RAM for the stack, 24K of ROM (8K fixed, 16K in four switched 4K banks), its own video logic reading the top of RAM as a list of lines each with its own mode, a TMS 5501 (TICC : timers, interrupts, keyboard, serial), an 8253 for sound with a noise generator, an 8255 (the DCE bus), two cassette interfaces, two paddles, and a socket for an AMD 9511. All its I/O is memory mapped. The hardware is described in `resources/hardware.md`, which this plan relies on.

The goals, as for the QL :

- One library of parts. Only the hardware layer differs between the board and the PC.
- Boots the V1.1 ROM to BASIC, on the board's HDMI, with a USB keyboard.
- Programs from the SD card as tapes, without real cassette hardware, including programs that load in several parts.
- The debugger, the tape menu, flat out, `control.py`, `-headless`.
- Its documents, in the same places and the same style.

### 2. What is taken from the QL emulator

| QL emulator | DAI | |
| --- | --- | --- |
| `source/environment/` | Copied | Makefiles, PlatformIO project, sdkconfig, `commit.cmake`, `download.cmake`. Names changed (`qlpc` → `daipc`). |
| `components/common display usb keyboard hid sound storage` | Copied | The hardware layer, board and PC (RUNTIME) versions. Unchanged but for names. |
| `source/runtime/` | Copied | SDL3 runtime. |
| `components/control` | Adapted | The protocol is kept. Registers, memory and screen commands for the 8080 and the DAI. |
| `cpu68k/debugger` | Adapted | Same screen, keys and fonts. Register display AF BC DE HL SP PC, the flags, the ROM bank ; a Z80-mnemonic disassembler of the 8080. |
| `cpu68k/scripts/generate.py` | Adapted | The idea : the CPU generated from a table. A new table and generator for the 8080. |
| `ql_drivemenu.c`, the F7 / F8 popups | Adapted | The tape menu (F12) and the tape popup (F8). |
| `ql_config.c` | Adapted | `dai.cfg`. |
| `ql_type.c`, `ql_screen.c` | Adapted | Typing, "ready", the screen as text (simpler : text lines hold character codes). |
| `ql_device.c` (the trap idea) | Rewritten | The tape traps on the ROM's byte-level routines (section 3.6). |
| `scripts/control.py`, `bin2c.py` | Copied, adapted | |
| `scripts/makemdv.py` | Replaced | `maketape.py` (files to a composite tape, section 3.7). `resources/daitape.py` moves to `source/scripts/`. |
| `cpu68k`, `zx8301`, `zx8302`, `ipc`, `ql` | Replaced | By `cpu8080`, `daivideo`, `ticc`, `daisound`, `dai` (below). |

The QL has no source of its ROM ; the DAI has : `rom-source/` rebuilds all 24K exactly, with symbols. So the addresses the emulator needs in the ROM (the tape routines, "ready", the keyboard buffer) come from `rom-source/build/*.sym` through a generated header, not from numbers typed in.

### 3. The parts

```
source/components/
    common display usb keyboard hid sound storage     (from the QL emulator)
    control         control.py's server                (adapted)
    cpu8080         The 8080, its disassembler (Z80 mnemonics), debugger/
    daivideo        The line list from the top of RAM, the four modes, the character ROM
    ticc            TMS 5501 : the five timers, interrupts as RST, keyboard row / column,
                    serial (stubbed in the base machine)
    daisound        8253 (three oscillators), the noise, the four volumes, stereo
    dai             The machine :
                      dai_machine.c    memory map, banks, reset, the scanline loop
                      dai_io.c         $FB00-$FFFF to the parts, with their mirrors ; $FD00-$FD06
                      dai_keyboard.c   PC keys to the 8 x 7 matrix ; gamepads to paddles (later)
                      dai_tape.c       the tape deck : motor, position, the ROM traps (fast mode)
                      dai_tapeimage.c  .dai / .bas / .bin / .tab, composite .dtp, a directory
                      dai_screen.c     the screen as text (control.py screen, "ready")
                      dai_type.c       typing into the keyboard, "ready"
                      dai_tapemenu.c   the F12 menu, the F8 tape popup
                      dai_config.c     dai.cfg
source/apps/dai/    The emulator. The ROMs from rom-source/*.bin and the character ROM, by bin2c.py
source/scripts/     control.py, bin2c.py, daitape.py, maketape.py, romsymbols.py, check8080.py
rom-source/         Stays where it is : the ROM source, and the three ROM images built from it
documents/          system.info, specification.md, limits.md, gettingstarted.md, install.md,
                    library/*.md, scripts/*.md, tapeformat.md, roms.md, the manuals (already here)
resources/          Stays : the research (hardware.md, dai-files.md ...), the games, the Python 8080
```

#### 3.1 The CPU (cpu8080)

Our own 8080 core, in the house style, as the 68000 and 4510 are.

- **Generated** : `cpu8080/scripts/generate.py` reads a table of the 256 opcodes (Z80 mnemonic, operands, 8080 T-states taken and not taken, flags affected) and writes the C : a `switch`, or a table of 256 functions, whichever is faster on the board (to be measured). The generated C is committed. The same table makes the disassembler.
- **The interface** as the 68000's : `CPUReset`, `CPUExecute(cycles)`, `CPUInterrupt(rstByte)`, `CPUStopExecution`, and a state struct (A, F, BC, DE, HL, SP, PC, the interrupt enable, the halt state, cycles run, the debugger's break addresses).
- **The 8080's own ways**, not the Z80's :
  - T-states are the 8080's (`ld r,r'` 5, `ld r,(hl)` 7, `call` 17, `call cc` 11 / 17, `ret cc` 5 / 11, `push` 11, `ex (sp),hl` 18 ...).
  - F is S Z 0 H 0 P 1 C. P is parity after arithmetic too. H after `and` is the OR of bit 3 of the two operands ; `xor`, `or` clear H ; `sub` / `cp` set H from the 8080's borrow rule (not the Z80's). `daa` the 8080's. `cpl`, `scf`, `ccf` leave H as the 8080 does.
  - The undocumented opcodes do what a real 8080 does : $08 $10 $18 $20 $28 $30 $38 are `nop`, $CB is `jp nn`, $D9 is `ret`, $DD $ED $FD are `call nn`. The disassembler shows them with a mark (`nop*`, `jp* nn`), as a program using one is probably wrong.
  - Interrupts : the TICC puts an RST instruction on the bus. `ei` takes effect after the next instruction. `halt` waits for an interrupt. No NMI, no interrupt modes.
- **Breakpoints** : the PC tested against the break addresses, always in the `dai` app (the debugger is always there, as in the QL).

Testing :

- The usual 8080 test programs, run under a tiny CP/M stub (BDOS calls 2 and 9 printed, the program loaded at $0100) : `8080PRE`, `TST8080`, `CPUTEST` (SuperSoft) and `8080EXM` (the 8080 port of zexall, which checks flags against a real 8080's CRCs). `make -C source/components/cpu8080/test` downloads them at fixed versions and runs them : they are run, not copied into the repository.
- The SingleStepTests 8080 JSON set if there is one at the time (to check), as the 68000's was ; otherwise random instruction sequences against `resources/emulator/dai8080.py` (ours, in `/aux/claude`) for what the programs above don't cover.
- Then the ROM itself : booting, and `resources/emulator/daibasic.py`'s encode / LIST / RUN checks repeated in the emulator.

#### 3.2 The memory map (dai_machine.c)

| Address | |
| --- | --- |
| $0000-$BFFF | RAM, 48K. The screen at the top, from $BFFF down |
| $C000-$DFFF | Fixed ROM (`rom-source/fixed.bin`) |
| $E000-$EFFF | ROM bank 0-3, chosen by bits 6-7 of $FD06 (bit 7 the chip, bit 6 its half) |
| $F000-$F7FF | Nothing : reads $FF. **A write raises the external interrupt** (STACK OVERFLOW). Later, the X-bus ROM (SD-DOS) |
| $F800-$F8FF | Static RAM (the stack) |
| $F900-$FAFF | Nothing |
| $FB00-$FFFF | Devices, a page each, decoded on the top byte and a few low bits, so mirrored ($FFF3 is $FF03) as the ROM relies on |

- **Reset** : the 8080 starts at 0, but the hardware turns the top two address lines over until the first address of $8000 or more, so it fetches from $C000. Emulated exactly (it is two lines of code), not by starting at $C000.
- 48K only in the base machine. 8K / 12K / 32K / 36K change where the screen is ; later, if wanted.
- The whole 64K is internal memory on the board : no PSRAM question this time.

#### 3.3 Video (daivideo)

The hardware is in `resources/hardware.md` (Display). In short :

- A frame walks the line list from the top of RAM down. Each line : a mode byte (height (n+1) x 2 scans, 88 / 176 / 352 / 528 dots, 4 or 16 colour, graphics or text) and a colour byte (load one of the four colour registers ; *unit colour*, one data word repeated), then data in pairs of bytes, eight dots a pair.
- 4 colour graphics, 16 colour graphics (with the background that changes only when its foreground is first used), 4 and 16 colour text.
- Text from the character ROM, which the processor cannot see : `nch.bin` (4K, 256 characters of 16 rows) from `/aux/claude/old/daibasic/roms/`, copied into `documents/` as `character.bin`. Checked here : it is the character set, with the left dot in bit 0 (read with bit 7 on the left, B comes out mirrored). Which rows of the 16 are shown, and the cell width, to be settled against the ROM's screen and the manual's pictures.
- The 16 colours from their names in the manual (`resources/hardware.md`, Colours) ; the RGB values chosen here and listed in `documents/library/daivideo.md`.
- **Output** : the widest line is 528 dots, the ROM's text keeps 3 blank characters each side, so the middle 512 dots are shown, doubled across to 1024 ; the picture's lines are scaled down to 768. What one "scan" of the mode byte is on the television (a line of one field, or of the interlaced frame), how many the frame has, and where the picture starts, are to be found first (the schematics' video timing sheets, not yet compared, and the ROM's mode tables) and noted in `daivideo.md`. If the picture is 256 field lines, it is 3 high, as the QL is.
- Drawn a line at a time at the end of each scanline's CPU time, so a program changing the line list or a colour mid-frame is seen where it would be. Only redraw what changed, as the QL does, once it works.
- Does the video logic take memory cycles from the 8080 ? Yes : it waits 2 cycles, on average, for each byte of RAM (`hardware.md`).

#### 3.4 The TICC (ticc) and the discrete I/O

- **Timers 1-5** ($FF09-$FF0D) : count down in 64µs units, interrupt when they reach 0. Timer 3 is the sound envelopes (5.12ms), timer 4 the keyboard (16.32ms).
- **Interrupts** : eight sources, the mask ($FF08), the pending one read at $FF02 as an RST byte, status bit 5. RST 7 is IN7 (bit 2 of the command register) or timer 5 ; IN7 is the 20ms page blanking signal, from the video's frame. RST 2 is the external interrupt (stack overflow, from a write to $F000-$F7FF).
- **Keyboard** : rows written at $FF07, columns read at $FF01 bits 0-6 ; bit 7 is IN7.
- **Serial** : the status bits the ROM tests read as "nothing received, ready to send", so it never waits ; nothing sent anywhere in the base machine (later : TCP / UEXT, as the QL's SER1).
- **$FD00** read : page signal, serial ready, paddle buttons, the noise bit (random), the cassette input (bit 7). **$FD01** : starts the paddle timer. **$FD04 / $FD05** : the volumes. **$FD06** : cassette output (bit 0), paddle select, the two motors (bits 4, 5, 0 = run), the ROM bank (bits 6, 7).

#### 3.5 The keyboard (dai_keyboard.c)

- 56 keys, 8 rows of 7 columns (`resources/hardware.md`). Mapped from the PC by what the key says, not where it is, as far as the DAI's layout allows, since the DAI's shifted symbols differ from a PC's : a table, with SHIFT pressed or released on the DAI side as needed. The DAI's own keys : REPT, CHAR DEL, BREAK, CTRL (a lock), TAB, the four arrows.
- The DAI has no function keys, so every PC function key is free : F8 the tape popup, F10 the debugger, F12 the menu (as the QL). The DAI never sees them.
- Typing (`-type`, `control.py type`) presses keys in the matrix, held long enough for the ROM's scan (every second timer 4, about 33ms), so it goes through the ROM's own keyboard code.
- **Start up** : the ROM shows its banner and waits for a key ; the first key from the keyboard or RS232 chooses the input. `-load`, `-type`, `-run` press one (SPACE) for it ; otherwise the user does.

#### 3.6 The tape deck (dai_tape.c)

One deck. The ROM switches both motors together, so in the base machine both are the one deck ; cassette 2 as a second deck, later, if anything needs it.

A tape is a stream of **records**, each the bytes of one recording : what a `.dai` file holds (type byte, then three blocks : name, then two more ; `resources/dai-files.md`). The deck has a **position** (which record, how far into it) that moves only while the motor runs, exactly as a tape does. That is what makes programs that load in parts work : the ROM, or the program, stops the motor after each part, and the next `LOAD` (or the program's own call) carries on from there. A `LOAD "NAME"` that meets other recordings first reads through them as the ROM does (it compares names), so it ends past the one it wanted.

Two ways of playing it :

**Fast mode (the default) : traps on the ROM's byte-level routines.** The cassette code in the fixed ROM is in layers : the BASIC commands and the monitor's R / W call `vectorReadOpen` ... through $02C5, those call `TapeReadHeader`, `TapeReadBlock`, `TapeCheckBlock`, and everything ends in a few routines that touch the hardware. The emulator traps those, when the PC reaches them and a tape is in :

| Routine | Address | Trapped as |
| --- | --- | --- |
| `TapeReadLeader` | $D480 | the deck moves to the start of the next record ; return, interrupts off |
| `TapeReadByte` | $D4D4 | the next byte of the record (the $55 flag first, then the record's bytes) in A, CY=0 ; CY=1 past its end |
| `TapeWriteLeader` | $D4ED | start a new record being written |
| `TapeWriteByte` | $D509 | add A to it |
| `TapeWriteTrailer` | $D550 | end it, and store it (below) |
| `TapeMotorOn` | $D42E | as the ROM, but the 665ms wait run flat out |

(The addresses are from `rom-source/build/fixed.sym`, made into a header by `romsymbols.py`. The exact byte sequence between the leader and the type byte, the $55 and the sync bit, is to be checked against `TapeReadHeader` and `TapeWriteHeader` before the traps are written.) Everything above these, the checksums, the name compare, the messages, the type shown while loading, the error numbers, stays the ROM's own, so `LOAD`, `SAVE`, `LOADA`, `SAVEA`, `CHECK` and the monitor's R / W work without being known about, and so does a program in RAM that calls the ROM's tape routines itself. A trap returns as a `ret` would, registers as the ROM's comments say. At the end of the tape the leader trap does nothing : the ROM's own leader search waits, on a silent input, as a real DAI with a finished tape does, until BREAK.

**No real mode** (dropped 16th December 2026, asked for) : the tape is fast mode only. There is no cassette signal in or out, no `.wav` deck, no `-realtape`, so programs with their own loaders, which read bit 7 of $FD00 themselves, do not load.

**Where saving goes** : a record written by `SAVE` is added to the end of the tape in the deck if that is a composite (`.dtp`) or a directory (as `NAME.dai`, or `NAME-2.dai` if there is one) ; a single `.dai` in the deck is not changed, the record goes to `saves.dtp` in the storage instead. (Confirmed : section 7.)

#### 3.7 Tape images and the composite tape (dai_tapeimage.c)

What can be in the deck :

| | |
| --- | --- |
| `.dai` `.bas` `.bin` `.tab` | One record, as the files in `resources/games/` |
| `.dtp` | A **composite tape** : several records, in order, and what to type to start them (below) |
| a directory | Its tape files in name order, as one tape. `resources/games/*/` already have their parts numbered `-1`, `-2` ... |

**The composite tape (`.dtp`).** The format is written up in `documents/tapeformat.md`, with the `.dai` layout. Several of the games here are in parts (`resources/games/`) : `arcade/dairunner` (ten files, loaded in an order its notes give, the motor stopped twice between them, the level file chosen from five), `space invader (c) codifor` (a bootstrap that loads the next two by itself), `aliens` and `autoroute` (BASIC and machine code), `traqueur` (nine), `super_mystery_house`, `roulette_casino`, `transat45`, the Mastermind sets ... Bruno Vivien's site gives them as `.wav` files joined end to end for MAME, which only works with a deck whose motor the DAI controls. A composite tape is that, without the sound :

```
"DTP" $1A           4 bytes   optional header : the bytes that mark it
length              2 bytes   low byte first : the length of the text
text                          UTF-8 lines "key: value"
record              ...       each exactly the bytes of a .dai file
record
...
```

- A record's first byte is its type ($30-$32 in every file here), and its three blocks give their own lengths, so records need no separator, and **a composite is a `.dai` file followed by more** : `cat a.dai b.dai > game.dtp` makes one, with no header. A reader checks each record's checksums and stops (with a message) at the first that is wrong, keeping those before it. The header's first byte, $44, cannot be a record's.
- The header's keys, all optional : `title`, `author`, `year`, `boot` (what to type to start it, after "ready", `\n` for RETURN : `LOAD\nRUN\n`, or `UT\nR\nG7000\n` for machine code, whose files have no start address), `needs` (`paddle`, or another tape to load first, as `katz und maus` needs FGT), `note`, and `part N` (a line about record N, shown in the tape popup). Unknown keys are kept and ignored, so the format can grow.
- **Every game here is a composite** (decided 16th December 2026) : each single-file game in `resources/games/` has a `.dtp` beside its `.dai` (`.bas`, `.bin`, `.tab`), made by `maketape.py`, with the title, author, year and note from `resources/games/readme.md` and a `boot` line : `LOAD\nRUN\n` for BASIC, and for machine code the start address from `files.md` (`STA=`) or the notes. Acrobates and Breakout are BASIC programs saved as machine code at $029B (with BASIC's pointers) : `UT`, `R`, `B`, `RUN`. Bearing starts at $0400. The record in each is the original's bytes exactly. The multi-part games are composites too (step 8), each version of a game its own. The files they were made from are in `resources/games/original.zip` (asked for, 16th December 2026), and gone from the directories.
- The deck's position is not stored in the file ; the file isn't changed by reading it. (`dai.cfg` may keep the position of the tape last in the deck.)
- `maketape.py` (and `documents/scripts/maketape.md`) : make a composite from files, directories or `.wav` (through `daitape.py`) ; list it (records, names, types, sizes, load addresses, the header) ; take it apart into `.dai` files ; set header keys. `daitape.py` learns `.dtp` both ways, so a composite can be played into a real DAI.
- `documents/tapeformat.md` : the format, for other emulators and tools.

Not representable : programs with their own tape format (turbo loaders, a different block layout). With no real mode, they cannot be loaded.

#### 3.8 Start up, "ready", the screen as text

- "Ready" : BASIC waiting for a line from the keyboard (the PC in the ROM's line input, from `fixed.sym`), nothing being typed, the motor off. `control.py ready -w` also waits for the screen to stop changing. `-load`, `-type`, `-run` wait for it, flat out until then.
- `-load file` puts a tape in the deck ; `-run file` puts it in and types its `boot` (or `LOAD\nRUN\n` for a BASIC record, the monitor's R and G for machine code when the header gives the address).
- The screen as text : text lines hold character codes, so `dai_screen.c` walks the line list and reads them, no font matching (the QL needed it). Graphics lines are skipped, so in a graphics mode it is the four text lines at the foot.

#### 3.9 Sound (daisound)

- The 8253's three oscillators in mode 3 (square wave) from 2MHz, counted from what the ROM writes ($36 / $76 / $B6, then two bytes) ; the noise ; four 4-bit volumes ($FD04, $FD05). The envelopes and glissando are the ROM's own (the timer 3 interrupt rewriting them), so they come free.
- Stereo as the schematics have it : oscillator 0 left, 2 right, 1 and the noise in both at a lower level (`resources/hardware.md`, Sound and stereo).
- Oscillator 0 is also the paddle timer : reading a paddle disturbs its sound, as on the DAI.
- Made in blocks into the sound part, as the QL's beeper and the C65's SIDs are.

#### 3.10 The rest

- **The tape menu** (F12, a popup) : the deck (a file or a directory from the storage), its records and position, rewind, wind to a record, the speed, reset, reset and run (`boot`). Over the DAI's screen, the DAI stopped while it is open, the commit bottom right. Choices kept in `dai.cfg`.
- **The tape popup** (F8) : choose what is in the deck, and the position, without the whole menu.
- **The debugger** (F10, always) : registers (AF BC DE HL SP PC, flags, interrupt enable, ROM bank), Z80-mnemonic disassembly, memory, step, step over, breakpoint, reset, Tab for the DAI's screen.
- **Speed** : the 8080 at **2MHz (the default)**, 4MHz, 16MHz (asked for, for testing : the tests run at it) or **unlimited**. `-speed 2|4|16|unlimited` (`-fast`), the menu, `dai.cfg`. The frame stays 50Hz. Flat out while the motor runs in fast mode, until "ready" for `-load`, and through the ROM's RAM test. **F11, held, is warp** (flat out), asked for.
- **Paddles** : gamepads and the mouse as the pots (the mouse is paddle 1 : across, down, the wheel, the left button), timed through oscillator 0 as `RunPdl` expects ; the buttons on $FD00 bits 4, 5. In the base machine because some games need one (ACROBATE, BEARING, BREAKOUT, BOMBARDIER), but after the tape.
- **Later, not the base machine** (in `limits.md` until done) : the AMD 9511 (the ROM finds none and uses its software maths, so nothing needs it), RS232 (TCP / UEXT, as the QL's SER1), the 8255 and the DCE bus, the X-bus ROM at $F000 and **SD-DOS** (`resources/sddos.md` : its ROM source is here, and its Arduino half could be emulated on the 8255 as a directory, which would be the DAI's disk), memory sizes under 48K, a second deck.

### 4. The ROMs

- **Firmware V1.1**, built from `rom-source/` (`make` there rebuilds the five images and checks their SHA-256 against the originals). The app uses the committed `rom-source/fixed.bin`, `fixed_patched.bin`, `bank0.bin` to `bank3.bin` through `bin2c.py`, so building the emulator needs neither pasmo nor the originals.
- **The four banks, one each** (changed 16th December 2026, asked for) : `rom-source/bank0/` to `bank3/` and `bank0.bin` to `bank3.bin`, 4K each, as MAME's `dai00` to `dai03`. On the board two banks share an 8K chip. The emulator joins them into one 16K array in which bank n starts at n x $1000, so the bank at $E000 is `banks + (fd06 >> 6) * 0x1000` : one pointer, changed when $FD06 is written.
- **The character ROM** `nch.bin`, copied from `/aux/claude/old/daibasic/roms/` into `documents/` as `character.bin`.
- `romsymbols.py` makes `dai_symbols.h` from `rom-source/build/*.sym` : the names the emulator uses (the tape routines, the line input, the keyboard buffer, `screenBottom`, `programStart` ...). A change to the ROM source moves them with it.
- `dai.rom` / `-rom` on the storage replacing them, as `ql.rom` does : later, if a V1.0 or patched ROM is wanted (the traps would then be found by pattern, not symbols).
- `documents/roms.md` : where the ROMs came from and what is known of their terms (still to find out, as JS's was for the QL).

### 5. The order of work

Each step ends with something that can be seen and checked, and goes in as its own pull request. When a step is finished, its name is put in italics instead of bold : `1. *The skeleton* : ...`. The date and the pull request go in `documents/status.md`.

1. *The skeleton* : the environment, hardware layer, runtime and `control` copied from the QL, renamed, building for the board and the PC ; an empty `dai` app showing a test pattern on both.
2. *The CPU* : the table (Z80 mnemonics, 8080 timings), the generator, `cpu8080` ; `8080PRE`, `TST8080`, `CPUTEST`, `8080EXM` passing ; the disassembler ; `check8080.py` (Z80-only instructions in pasmo source refused, for test programs) ; the CPU's speed on the board.
3. *The machine, booting* : the memory map, the reset trick, the banks, the TICC's timers and interrupts, IN7, the video's line list with the character ROM, the frame. The banner appears. The display's geometry settled (section 3.3).
4. *The keyboard* : the matrix, the PC keys, the start key. `PRINT 1+1` typed on the PC's keyboard works. All four ROM banks exercised : `MODE 6`, `DRAW`, `LIST`, an `EDIT`.
5. *The debugger* on F10, in every build. `-headless`, `-debug`.
6. *control.py* : type, screen, ready, peek, poke, regs, reset, pause, key, shot. The headless test of section 6.
7. *The tape, fast mode* : records, the deck and its position, the motor, the traps ; single `.dai` files and directories. `LOAD`, `SAVE`, `LOADA`, `SAVEA`, `CHECK`, the monitor's R / W, `LOAD "NAME"` searching. BASIC games from `resources/games/` load and run ; then the multi-part ones from directories : `space invader` (a bootstrap loading the rest), `aliens`, `autoroute`, `dairunner`.
8. *The composite tape* : `.dtp` read and written, `maketape.py`, `daitape.py` learning `.dtp`, `documents/tapeformat.md`. The multi-part games made into composites with their `boot` lines, and run by `-run`.
9. *The tape menu* (F12), the tape popup (F8), `dai.cfg`, `-load`, `-run`, `-type`.
10. *Sound* : the 8253, the noise, the volumes, stereo. `SOUND`, `NOISE`, `ENVELOPE` checked by ear and by a test harness. *Paddles.*
11. **Timing** : the 8080's cycles at 2MHz checked against the DAI (a BASIC loop timed against a figure from the manual : there is no real machine to compare with), video memory contention if there is any, the speeds, flat out measured on the board and the PC.
12. **The documents** : README table, system.info, gettingstarted, limits, install, library/*.md, scripts/*.md, tapeformat.md.

After the base machine, each as its own step, in an order to be chosen then : RS232, SD-DOS, the 9511, other memory sizes.

### 6. Testing

As the QL's :

```
(timeout 60 build/dai -headless -control > log 2>&1 &)
C="python3 source/scripts/control.py -r"
$C key space ; $C ready -w
$C type 'print 1+1\n' -w ; $C screen
pkill -x dai
```

- The CPU against the 8080 test programs, after any change to it.
- Boot to BASIC headless before each pull request.
- A set of BASIC programs in `source/tests` (arithmetic, strings, graphics modes, `SAVE` then `LOAD` on a tape, a machine code record run by the monitor), run by a script, checking the screen.
- Tape : every file in `resources/games/` read by the image reader with its checksums ; the multi-part games run from composites.
- Anything touching start up or memory : flashed to the board, checked it boots.

### 7. Decisions

Made (by the request, 16th December 2026) :

1. **Z80 mnemonics** throughout, for an 8080 (section 0).
2. **The base machine first, tape only** : no SD-DOS, RS232, DCE bus or maths chip until it is done (section 3.10).
3. **No code from outside `/aux/claude`.** References outside are read for behaviour only. So there is no licence question from code, unlike the QL's GPL question.
4. **Built like the QL emulator** : its hardware layer, runtime, control, debugger, tools and documents copied and adapted (section 2).

Proposed here, and confirmed by the owner on 25th December 2026 :

5. **Our own 8080 core**, generated from a table, as the QL's 68000 is.
6. **Tape by traps on the byte-level ROM routines** (fast mode) only : real mode (the signal, `.wav`, own loaders) dropped (section 3.6).
7. **The composite tape `.dtp`** : `.dai` records end to end, with an optional text header (section 3.7).
8. **Saving** : appended to the deck's composite or directory ; a lone `.dai` is not changed, the record goes to `saves.dtp` (section 3.6).
9. **48K only** in the base machine.

Made later (16th December 2026) :

10. **The ROMs and the games are committed** : `rom-source/` (the source and the three images, and the patched fixed ROM) and `resources/` (the research, the games and their `.dtp` tapes), by the request. The character ROM's origin is still to be written up (`documents/roms.md`).

Also confirmed by the owner on 25th December 2026 :

12. **The video's timing** (what a scan is, lines in a frame, memory contention) : from the schematics' timing sheets, in step 3 and step 11.
13. **The keyboard mapping** : done as letters by position, everything else by character (step 4).
