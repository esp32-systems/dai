# Findings

Things learned that are not obvious from the source. Details are in `semicompiler.md`, `hardware.md` and `sddos.md`.

## The ROMs

| Built here | Hex file | MAME ROM | Address | Contents |
|---|---|---|---|---|
| `fixed.bin` | DAI511.HEX | dai.bin | $C000-$DFFF | Always present |
| `bank0.bin` | DAI514.HEX, first half | dai00.bin | $E000-$EFFF | Switched bank 0 |
| `bank1.bin` | DAI514.HEX, second half | dai01.bin | $E000-$EFFF | Switched bank 1 |
| `bank2.bin` | DAI512.HEX, first half | dai02.bin | $E000-$EFFF | Switched bank 2 |
| `bank3.bin` | DAI512.HEX, second half | dai03.bin | $E000-$EFFF | Switched bank 3 |

- The hex file numbers are not in address order: 514 comes before 512.
- One image for each of the four 4K banks, numbered 0-3. On the board, banks 0 and 1 are one 8K chip (DAI514), 2 and 3 another (DAI512).
- `roms/nch.bin` (4K) matches none of these. It is probably the character generator, not confirmed.

## The listings in `fws/`

- The 59 files reproduce all 24K exactly, so although unverified they are right.
- One listing, FM-20, runs past $DFFF into bank 0. The code really does this, so bank 0 must be selected there.
- 26 labels are used for different addresses in different files.
- `]` in a comment appears to mark what changed from V1.0 to V1.1.

## How the source is arranged

- pasmo 0.5.3 has no `phase`, so four pieces of code at $E000 cannot be assembled together. Each is assembled
  separately and the pairs are joined.
- Labels in another ROM come from `include/*_externals.inc`. `checkexternals.py` compares each with the
  real symbol after assembly.
- Names are new and descriptive. The original is in square brackets after each label, for use with the Firmware Manual.

## A bug in the V1.1 ROM

`EmergencyStop` has a `call $DEB1` at $CA25. The routine begins at $DEB0:

    $DEB0  21 00 01    ld  hl,$0100
    $DEB3  22 9D 02    ld  (heapSize),hl
    $DEB6              RunNew

Entered one byte late the processor sees something else:

    $DEB1  00          nop
    $DEB2  01 22 9D    ld  bc,$9D22
    $DEB5  02          ld  (bc),a

So the heap is not reset to its default size, and the byte at $9D22 is overwritten. It happens only when BASIC runs out
of room for the screen and abandons the program, so it would rarely be noticed. The source keeps it, as `_MultiplyHLByA50 + 1`.

## Errors in the original documents

- The keyword table comment has bits 6 and 7 of the type byte reversed. See `semicompiler.md`.
- The reference manual has several contradictions about hardware. They are noted in `hardware.md`, most of them settled from the
  schematics.

- Reference manual, errors kept as printed and marked with notes in `DAI_Reference_Manual.pdf`:
  - Printed page 23: the worked sum for the address of line 5 is wrong (the result given is right).
  - Printed page 26: the Video RAM table gives the wrong colour address for line 7 and numbers its last line 14.
  - Printed page 104: 16 is called binary 1000 (it is 10000).
  - Printed page 118: the ASCII table shows codes 034 and 044 both as `'`.
  - Printed page 140: in the SUM routine dump the byte at 0563 is F5. Only E5 (PUSH H) works; this was confirmed by running the routine in the emulator.
  - Printed page 57: the character printed on BREAK and the dummy command put in a line with an error are left blank. The ROM prints `!` on BREAK.
  - The alphabetic index of statements gives wrong section numbers for REM, INPUT, TRON, TROFF and TALK.

## Other points

- Messages are compressed. A byte of $80 or more starts a two byte reference, high byte first: with bit 14 set, to another
  message; clear, to a keyword or counted string at that address plus $4000.
- `DAI_D-BASIC_handleiding.pdf` is not the manual for the BASIC in these ROMs. It is the English manual of D-BASIC V2.1, an extension
  by the DAInamic user group. The standard BASIC is described in the reference manual, PCRM.pdf.

## How it was checked

| Check | Result |
|---|---|
| Checksums in the hex files | valid |
| Hex files against `roms/` | identical |
| `make` in `documents/reference/rom-source/`: SHA-256 of all three ROMs against `roms/` | identical |
| References between ROMs | 377, none wrong |
| `make` with one byte of source changed | fails, as it should |
| ROMs in the emulator: start up, encode, LIST and RUN programs | work |
| `sddos.bin` against the published image | identical |
| Real hardware, or MAME | not tried |

The comments come from the listings and were not proofread one by one against the scans.
