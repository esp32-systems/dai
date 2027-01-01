# Using the DAI Personal Computer emulator

This emulates a 48K DAI. It runs on the Olimex ESP32-P4-PC board, and on a PC with Linux or Windows.

`install.md` has how to install a ready made version. `roms.md` has the ROMs it needs.

## Building it

For the PC it needs CMake, a C compiler, SDL3 and libcurl. For the board it needs PlatformIO.

```
make -C source/dai run          build it for the PC, and run it with disks/ as its storage
make -C source/dai emulator     only build it : build/dai
make -C source/dai upload       build it for the board, and send it over USB-C
make -C source/dai compile      only build that
```

Options go after `ARGS=`, in quotes : `make -C source/dai run ARGS="-speed 2"`.

## Starting

The DAI shows its start screen, and waits for a key. **Press the space bar**, and BASIC starts.

## Options

| Option | Does |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-start <file>` | Start one that is on the storage |
| `-load <tape>` | Put a tape in, press the space bar for you, and get to BASIC |
| `-run` | And start it, by typing what its header says, or `LOAD:RUN` |
| `-disk <file>` | Put a disk in drive 0. `-` is none |
| `-disk1 <file>` | And in drive 1 |
| `-realdisks` | Disks at their real speed |
| `-type <text>` | Type this, when BASIC is ready. `\n` is RETURN |
| `-speed <n>` | Run at n times the speed, 1 to 16. 0 or `max` is as fast as it will go |
| `-originalrom` | The DAI's own start screen |
| `-originalfont` | The DAI's own characters |
| `-frames <n>` | Close after n frames (a 50th of a second each) |
| `-screenshot <file>` | Save the display, as a PPM file, when it closes |
| `-dump <file>` | Save the memory, the registers and the sound's settings, when it closes |
| `-control [port]` | Listen for `control.py` on TCP port 6565, or another |
| `-debug` | Start in the debugger, stopped |
| `-headless` | No window or sound |
| `-storage <dir>` | The storage directory, instead of the current one |

`build/dai --help` lists them all.

```
build/dai -storage disks -load games/skill/asteroids/asteroids.dtp -run
build/dai -headless -type 'PRINT 6*7\n' -speed 0 -frames 500 -screenshot out.ppm
```

## Keys

| Key | Does |
| --- | --- |
| Ctrl-F11 | The menu |
| Scroll Lock | The debugger : stop, and run again |
| Ctrl-F12 | Turbo : as fast as it will go, and back to normal |
| Ctrl-Escape | Reset the DAI, clearing the memory |
| Escape | BREAK |
| Backspace, or Delete | CHAR DEL |
| Alt | REPT |
| Ctrl | CTRL, which on a DAI changes between capitals and small letters |

Letters are capitals, and small with SHIFT, as on a DAI. The other keys give what is printed on them (on a US keyboard).

## Paddles

The mouse is paddle 1 : across, down and the wheel turn its three knobs, and its left button is the paddle's. Gamepads 1 and 2 are paddles 1 and 2 : left and right turn the first knob, up and down the second, and A or B is the button.

## The menu

Ctrl-F11 opens it over the display, and the DAI stops until it is closed. Up and Down choose, Left and Right change, Return does it, and Ctrl-F11 or Escape closes it. In a list Page Up and Page Down move faster, and Escape goes back.

| Item | |
| --- | --- |
| Reset | It clears the memory |
| Load and run the tape | The one that is in, from its start, or if there is none it asks for one. The DAI is reset first |
| Tape | Only put one in, or take it out |
| Position | Where it is wound to. Left and Right wind it, and Return lists what is on it |
| Drive 0, Drive 1 | Put a disk in, make a new one, or take it out |
| Disk speed | Fast (as fast as it will go while a disk is used), or Real |
| Start screen | Dark blue, or the DAI's own. It is reset |
| Font | Carton, or the DAI's own |
| Speed | Normal, 2, 4 or 8 times, or Turbo |

Below them is what the tape says about itself. The settings, which tape is in and where, and which disks, are kept in `dai.cfg` (on the SD card, in `/software/dai`).

## Tapes

- **`.dtp`** is a whole tape, with what to type to start it (`tapes.md`). **`.dai`, `.bas`, `.bin` and `.tab`** are one recording each.
- **A directory** of those can be a tape too : choose "(this directory)" in it. They are in the order of their names.
- **They load at once**, and the DAI is run as fast as it will go while the tape's motor is on.
- **`LOAD` reads the next thing on the tape.** Wind it back with Position to load something again.
- **`SAVE`** adds to the end of a `.dtp`, or makes a file in a directory. With anything else in, or nothing, it goes to `saves.dtp`. Press the space bar when it asks.
- `source/scripts/maketape.py` makes a `.dtp`, and `daitape.py` changes them to and from sound.

## Disks

These are the DAI Floppy Disk Drive's : two drives of 320K. The computer in its controller is emulated too, and runs its own ROM.

### What it needs

| File | On the board's SD card | On the PC, in the storage directory (`disks/`) |
| --- | --- | --- |
| The drives' ROM, `disk.rom` (`roms.md` says where it is from) | `/systems/roms/dai/disk.rom` | `build/roms/dai/disk.rom` is found by itself |
| A disk with the DOS on it, such as `dos2.hfe` | Anywhere, such as `/software/dai/disks` | Anywhere |

Copy them with the card in a PC, or over USB-C :

```
python3 source/scripts/control.py put disk.rom /systems/roms/dai/disk.rom
python3 source/scripts/control.py mkdir /software/dai/disks
python3 source/scripts/control.py put dos2.hfe /software/dai/disks/dos2.hfe
```

**Then turn the board off and on**, as the ROM is only looked for when the emulator starts. Without it, putting a disk in says that `disk.rom` is needed.

### Starting the DOS

1. Ctrl-F11 opens the menu. Choose **Drive 0**, and the DOS disk.
2. Choose **Reset**, and close the menu.
3. At the start screen **press RETURN, not the space bar**. A disk that starts with a menu takes a space as the first letter of the name you type.
4. When there is a `*`, type `DIR 0`. It lists what is on the disk, and how many sectors are left.

The disk stays in, so the DOS starts each time that the emulator does.

### A disk of your own

1. In the menu, choose **Drive 1**, and "(a new disk)" in the list.
2. Type `IDISK 1`. It formats the disk in drive 1, **and everything that was on it is lost**. "DISK ERROR" usually means that there is no disk in the drive : look at Drive 1 in the menu.
3. Save something, and get it back :

```
10 PRINT "HELLO"
SAVE "HELLO:1"
NEW
LOAD "HELLO:1"
RUN
DIR 1
```

A disk made like this has no DOS. Keep the DOS disk in drive 0, and yours in drive 1.

### The DOS's commands

| Type | For |
| --- | --- |
| `DIR 0`, `DIR 1` | What is on drive 0, or drive 1. It needs the number |
| `LOAD "NAME"`, `SAVE "NAME:1"` | A BASIC program. `:1` is drive 1 |
| `COPY NAME.BAS NEW.BAS:1` | Copy a file |
| `RENAME NAME.BAS NEW.BAS`, `DELETE NAME.BAS`, `RECOVER NAME.BAS` | RECOVER gets a deleted one back, or ends PROTECT |
| `PROTECT NAME.BAS` | It can't be written |
| `IDISK 1` | Format the disk in drive 1. **Everything on it is lost** |

### Disk files

- **`.dsk`** is only the sectors, 327680 bytes. What the DAI writes is saved in it, a second after the drive has stopped.
- **`.hfe`** is how real disks are read. It is never changed : the first time one is put in, a `.dsk` with the same name is made beside it, and used from then on. To start again from the `.hfe`, delete the `.dsk`.
- **A file that is read only** is a protected disk. SAVE then says "FILE IS NOT OPENED FOR ACCESS".
- **A new disk** : choose "(a new disk)" in the list, or `control.py newdisk`. It is empty until IDISK has formatted it.
- **The DAI's older disks**, of 80K, have their files copied to a 320K one when the `.dsk` is made. The DOS on them still says how much of 80K is left.
- **A disk with no DOS** in drive 0 leaves the DAI at its start screen. Put it in drive 1.
- **With no disk in** when the DAI is reset, it starts as it does without the drives.
- With the DOS running, `LOAD` and `SAVE` are for disks, not tapes.

## The debugger

Scroll Lock stops the 8080 and shows the debugger : the code around PC, the registers, the stack, the ROM bank and memory. Instructions have the Z80's names.

| Key | |
| --- | --- |
| F5, Escape, Scroll Lock | Run (until Scroll Lock or a breakpoint) |
| F7 | Step one instruction |
| F8 | Step over |
| F9 | Set a breakpoint at the code address |
| F2 | Code address back to PC |
| F1 | Reset |
| 0-9, A-F | Type a code address ; with SHIFT or CTRL, the memory address |
| Up, Down | The memory, a screenful back or on |
| TAB (held) | Show the DAI's display |

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts programs, presses keys, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

```
control.py try game.dtp         copy a tape to the SD card, and load it
control.py type 'PRINT 6*7\n'   type
control.py shot                 save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
