# Changes

Newest first.

## 1st January 2027 : version 1.7

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## 1st January 2027 : version 1.6

- **On the SD card, everything but the ROMs is in `/software/dai`**, which was `/dai`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/dai`.
- **The function keys are the computer's own again** : of those that controlled the emulator only Ctrl-F12 (turbo) is left, and the rest is in the menu (Print Screen).
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 29th December 2026 : version 1.5

- **On the SD card, the ROMs go in `/systems/roms/dai`**, which were in `/roms`. **Everything else is in `/dai`**. Move yours, or it won't find them.
- **A quick tap of Scroll Lock always stops it for the debugger**, and quick taps of the debugger's own keys work too. One that was let go before the debugger looked was missed.
- **The menu's lists start in `/dai`**, if it is there and nothing has been chosen yet, and not at the top of the card.
- **The lists of files show everything.** What can't be used here is grey, after the rest.

## 28th December 2026 : version 1.4

- **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift, on a board that has the launcher.

## 27th December 2026 : version 1.3

- **Disk drives.** The DAI Floppy Disk Drive's controller card is emulated, running its own ROM, with two drives of 320K. It reads `.hfe` files, and reads and writes `.dsk`. The DAI's older 80K disks are converted. It needs `disk.rom` (`../roms.md`), and without it, or with no disk in, the DAI is as it was : all 72 tapes give the same memory and picture.
- **The debugger's ROM bank** is in its colours, and in line with the rest.
- **`control.py` is the same in every one of these emulators.** What is only for this one is in `machine.py`, beside it. All the commands are in `documents/control.md`. Some have changed : `load <file>`, for one on the storage, is `start`, `tape` says which is in, and `tape -` takes it out ; `sound` is `voices`, `run` takes its frames in decimal. It can `try` a file from the PC, and `shot` takes PNG or PPM.
- **The debugger's keys are the same in every one of these emulators.** Up and Down move its memory, and Escape runs it. They are all in `documents/usage.md`.
- **The debugger's cycles are those since the frame began**, in decimal.
- **The debugger's names are green and its values cyan**, in columns.

## 26th December 2026 : version 1.2

- **The 8080 waits for the video when it uses RAM**, as the two share it : 2 cycles for each byte, on average. BASIC is 5% or 6% slower than it was, as a magazine's benchmarks of 1981 show a real one is, and programs in RAM up to a third. `hardware.md` has how it was worked out.
- **Text at 352 dots across is right.** Its lines have 44 pairs of bytes, not 45. Phoenix's page of keys was nonsense, and Super Mystery House, Driver, Centipedes and Left Right had stray lines.
- **The RAM isn't all 0 at power on**, but in stripes of 0 and $FF, about as the real chips are. Dairunner, Asteroids and Bearing use RAM that nothing has written to, and stopped.
- All of the 72 tapes start. Four were being started the wrong way (Apple, Mensch aergere dich nicht, Mastermind 2 and Transat45), and Traqueur's parts were in the wrong order : that is in the tapes, which aren't in the repository.

## 26th December 2026 : version 1.1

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
