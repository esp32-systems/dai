# Changes

Newest first.

## 26th December 2026 : since version 1.0

- **The board's green LED flashes while something loads.**
- **"Load and run the tape" in the menu** runs the one that is in, and only asks for one if there is none.
- **The menu doesn't flash** as the selection moves : only the rows that changed are drawn.
- **In a list of files, a letter goes to the first name that starts with it**, and again to the next.

## 25th December 2026 : version 1.0

- **Version 1.0 is released.**

## 25th December 2026 : the reference design

It now follows `common/reference.md`. No program's memory or sound changed (`../validation.md`).

- **The ROMs are files**, in `/roms/dai` on the SD card, and no longer built in or in the repository (`../roms.md`). The new start screen and the Carton font are made from them when it starts.
- **The ROMs' source, the manuals, SD-DOS and the games are out of the repository** too, as they aren't ours to publish. They are still in the owner's copy, in `documents/reference` and `disks/games`, and in older commits.
- **The display is 1280 x 720.** All 528 dots across are shown, where 8 were lost at each side.
- **Layout** : `source/dai` is the application, and `disks/` the PC's storage. What was in `resources/` is in `documents/development`.
- **The shared parts** (common, display, USB, HID, keyboard, sound, storage, ROMs, network, the build and the runtime) are the X16's.
- **The menu** is on Print Screen as well as F12, and looks like the others'. F8's list of tapes is in it, as "Tape".
- **The debugger** is on Scroll Lock, which was F10. Ctrl-F12 is turbo, instead of holding F11, and Ctrl-Escape resets.
- **Options** : `-speed` is now how many times, so 4MHz, `-speed 4`, is `-speed 2`, 16MHz is 8, and unlimited (and `-fast`) is 0. `-run <tape>` is `-load <tape> -run`. `-frames`, `-screenshot` and `-dump` are new.
- **The settings file** has a new form, and on the board is in `/dai`, so they need choosing again.
- **`control.py`** : `tape` alone takes the tape out, and `in` says which is in. `ready` is a command, not `-w`. `times` is `cores`. `key` takes names. New ones are `load`, `roms`, `menu`, `run`, `speed` and `bench`.
- **A frame is 19,968us**, 312 lines of 64us, not 20,000. One that is late is run but not drawn.
- **A reset stops a tape that is being started.**
