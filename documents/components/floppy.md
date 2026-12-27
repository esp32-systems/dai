# Floppy

`source/components/floppy`

The DAI Floppy Disk Drive : its controller card, and its disks. The card is a computer of its own, and runs its own ROM. The DAI sends it commands over the DCE bus.

| File | |
| --- | --- |
| `floppy_card.c` | The card : an 8085, a WD2797, an 8255 and 4K of RAM |
| `floppy_disk.c` | The disks : `.dsk` files, and what is written to them |
| `floppy_hfe.c` | Gets the sectors from a `.hfe`, and converts the older disks |

## Usage

`FLPSetROM()` gives it its ROM, and `FLPInsert()` puts a disk in. `FLPReset()` is called when the DAI is reset. The card is on if it has its ROM and a disk is in either drive then, or when the first is put in. It stays on until the next reset.

`FLPRead()` and `FLPWrite()` are the DAI's 8255, at $FE00. They run the card up to that time first, and `FLPRunTo()` does at the end of each line. When the card only waits for the DAI, it isn't run.

`FLPUpdate()` is called each frame, and saves what was written once the disk has been quiet for 50.

## The card

Worked out from its ROM, and a photograph.

| Address | |
| --- | --- |
| $0000 | ROM, 4K |
| $8000, $A000 | RAM, 2K each |
| $C000-$C003 | The 8255. Its ports are joined to the DAI's, A to A, B to B and C to C |
| $D000 | Written : bit 0 the motor, 2 MFM, 3 FM, 5 drive 1, 6 drive 0 |
| $E000-$E003 | The WD2797 |
| $F000-$F003 | The same, but the 8085 is held until it wants a byte, or has finished |

RST 5.5 is the WD2797's interrupt, and RST 7.5 a clock, whose speed isn't known (`limits.md`).

The 8085 is the 8080's emulator, compiled again in `floppy_card.c` with its own state. RIM, SIM and the interrupts are there.

## The disks

80 tracks, 16 sectors of 256 bytes, MFM, one side. The directory is `$DKDIR`, track 0. It has 6 entries of 21 bytes in each sector, and the rest is 0. `floppy_hfe.c` has what is in one. The DOS is `$MSTRDOS`, and `$DKBOOTS` is what the DAI loads to $F800 to start it.

The 80K ones have 35 tracks of 18 sectors of 128 bytes, in FM. Their sectors' IDs have only a track, a number and a CRC, so they were for another controller. They have the same directory.
