# Sources

No code was copied from another emulator.

## The framework

| Source | Used for |
| --- | --- |
| commander-x16, `2750120` (the owner's) | common, display, usb, hid, keyboard, sound, storage, roms, network, the build and the runtime |
| aquarius-plus, `9bd64d0` (the owner's) | The menu, settings and much of `control` and `control.py`, by way of the Lynx |
| x1, `3929e91` (the owner's) | wd1793, the disk controller, and how `floppy_disk.c` makes tracks |
| sinclair-ql (the owner's) | The debugger's first version |

The other systems have Z80s but no 8080, so there was none to compare this one with.

## Others' work

| Source | Used for |
| --- | --- |
| Carton, from ZX Origins by Damien Guard, https://damieng.com/zx-origins | `carton.h`. Its page says its fonts may be used in games in exchange for a mention in the credits. `NOTICE` has it |
| github.com/superzazu/8080, `cpu_tests` | The 8080's test programs. Downloaded when they are run, and not in the repository |

## The licence, and what may be published

- **MIT** (`LICENSE`), with the parts by others in `NOTICE`.
- **These aren't ours to publish**, so they aren't in the repository. The owner's copy has them :

| In | What |
| --- | --- |
| `documents/reference/rom-source` | The V1.1 firmware's source, which was worked out from the ROMs, and assembles to them |
| `documents/reference/character.bin` | The character ROM |
| `documents/reference/DAI_*` | The handbook, the reference manual and its listings |
| `documents/reference/sddos` | SD-DOS 1.0's ROM source, by Pierre Durant |
| `documents/reference/floppy` | The disk drives' ROMs and manual, from the PARADAI archive (`../roms.md`). Dumped by Kris Garrein |
| `disks/dos` | The DOS 2 disk, and in `old` the 27 of 80K, from there too (`programmes/KrisGarrein/DAI-320K.zip`) |
| `disks/games` | 60 games, from Bruno Vivien's DAI site (its `readme.md` has the address) |
