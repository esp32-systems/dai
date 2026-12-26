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
| `-load <tape>` | Put a tape in, press the space bar for you, and get to BASIC |
| `-run` | And start it, by typing what its header says, or `LOAD:RUN` |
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
| Print Screen, or F12 | The menu |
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

Print Screen opens it over the display, and the DAI stops until it is closed. Up and Down choose, Left and Right change, Return does it, and Print Screen or Escape closes it. In a list Page Up and Page Down move faster, and Escape goes back.

| Item | |
| --- | --- |
| Reset | It clears the memory |
| Load and run the tape | The one that is in, from its start, or if there is none it asks for one. The DAI is reset first |
| Tape | Only put one in, or take it out |
| Position | Where it is wound to. Left and Right wind it, and Return lists what is on it |
| Start screen | Dark blue, or the DAI's own. It is reset |
| Font | Carton, or the DAI's own |
| Speed | Normal, 2, 4 or 8 times, or Turbo |

Below them is what the tape says about itself. The settings, and which tape is in and where, are kept in `dai.cfg` (on the SD card, in `/dai`).

## Tapes

- **`.dtp`** is a whole tape, with what to type to start it (`tapes.md`). **`.dai`, `.bas`, `.bin` and `.tab`** are one recording each.
- **A directory** of those can be a tape too : choose "(this directory)" in it. They are in the order of their names.
- **They load at once**, and the DAI is run as fast as it will go while the tape's motor is on.
- **`LOAD` reads the next thing on the tape.** Wind it back with Position to load something again.
- **`SAVE`** adds to the end of a `.dtp`, or makes a file in a directory. With anything else in, or nothing, it goes to `saves.dtp`. Press the space bar when it asks.
- `source/scripts/maketape.py` makes a `.dtp`, and `daitape.py` changes them to and from sound.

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
| TAB (held) | Show the DAI's display |

## Controlling it from the PC

`source/scripts/control.py` controls the emulator, on the board over its USB-C cable or on the PC (`-r`, with the emulator started with `-control`). Run it alone for all the commands.

| Command | |
| --- | --- |
| `ls`, `get`, `put`, `rm`, `mv`, `mkdir` | Files on the SD card |
| `roms` | Put the ROMs on the SD card |
| `load <file>`, `tape [file]`, `in` | Load and run a tape, only put one in, and show which is in |
| `wind <record>`, `records` | Wind it, and list what is on it |
| `type <text>`, `ready`, `screen` | Type, wait for BASIC, and read the screen |
| `key <keys>`, `paddle <pot> <value>` | Press keys, or turn a paddle |
| `menu`, `shot [file]` | What the menu shows ; save the display, as a PNG file |
| `reset`, `pause`, `resume`, `run <frames>`, `speed [n]` | |
| `regs`, `peek`, `poke`, `sound` | The registers, memory, and what is sounding |
| `bench`, `cores` | How fast it goes, and what each core is doing |

```
python3 source/scripts/control.py put game.dtp games/
python3 source/scripts/control.py load /games/game.dtp
```
