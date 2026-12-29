# ROMs

The DAI needs six files : its firmware, V1.1, in five, and its characters. None is in the repository, or built in.

## Where they go

**`/systems/roms/dai/` on the SD card**, each as a file of its own, with the name it has below. Make the two directories, and put them there.

- If any is missing, or is the wrong size, the display lists it. It starts by itself when they are all there.
- Or send them from the PC to a board that is running, even one that is waiting for them : `python3 source/scripts/control.py roms`.
- **On the PC** the "SD card" is the `-storage` directory, so it is `systems/roms/dai/` in that. If they aren't there, `build/roms/dai/`, beside the program, is looked in. That is where `getroms.py` puts them.

## What is needed

| File | Bytes | What it is | MAME's name (`dai`) | SHA-256 |
| --- | --- | --- | --- | --- |
| `fixed.rom` | 8192 | $C000-$DFFF, always there | `dai.bin` | `5b170d908b158c1ba879afc239fc7bca2356b2c0a0e67bb7aba7f47de5a1678d` |
| `bank0.rom` | 4096 | Bank 0 at $E000 | `dai00.bin` | `44bb621a24dc24e3e57a02f685eaeaecf87901370746c2cc56b07d469aa17ba3` |
| `bank1.rom` | 4096 | Bank 1 | `dai01.bin` | `b73dece88b47e79c00deb4e91ad9d02e3c67209b99f5398294387a56086e242f` |
| `bank2.rom` | 4096 | Bank 2 | `dai02.bin` | `896e4e6fc37221b7cc36bc815589f37619c0b038efb143945652fee0d8a99024` |
| `bank3.rom` | 4096 | Bank 3 | `dai03.bin` | `7fe96aca336213306bdfbc7f70d84dadbf9f1e9b4485e8664f0e61e5bfbba9b9` |
| `character.rom` | 4096 | The characters, which the 8080 can't see | Not checked (`nch.bin`) | `65ff275ade3e76b805bd3e00b326b916717e298b8f8a119fb3f91422d0ecce04` |

V1.0 won't do : the tape and typing depend on where things are in V1.1.

The emulator changes a copy of two of them, for its start screen and its font. The menu can turn both off (`enhancements.md`).

## The disk drives' ROM

It is only needed for disks (`usage.md`). Without it the DAI has no disk drives, and it isn't asked for.

| File | Bytes | What it is | SHA-256 |
| --- | --- | --- | --- |
| `disk.rom` | 4096 | The DAI Floppy Disk Drive's own ROM, a 2732 with the label "SDOS/80 290783" | `4b6b230b18484e750603f0986bf5e458abba374fe0fc2919ad1c70d3ac6437df` |

It goes in `/systems/roms/dai/` with the others. One of another size isn't used. The PARADAI archive has a dump by Kris Garrein : https://filedn.eu/l8fxcG16N8iQwXfMASdK9c4/DAI, in `doctechnique/ContenuProms/DAI-DOS-Double-lecteur-de-disquettes.zip`. The disk to start with, "DAI-DOS2-bootable.hfe", is in it too. Its 8K ROM, SDOS 3.0, looks for a DOS that none of the disks found have, so it isn't used.

## Getting them

- **From your own DAI.**
- No place was found that is known to be allowed to give them away.

If you have them under other names, or in a zip file, this finds them by their SHA-256, and puts them in `build/roms/dai` with the right names :

```
python3 source/scripts/getroms.py <directory or .zip>
```

## May they be published?

Nothing was found that says so. The same goes for the source made from them, the manuals and the games.

**Older commits of this repository have all of those.** They were taken out on 25th December 2026.
