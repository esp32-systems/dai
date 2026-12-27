# dai

### DAI Personal Computer emulation on the ESP32-P4-PC board

This is an emulator for the DAI Personal Computer, a Belgian home computer of 1980 with an 8080, 48K and 16 colours. It runs on the Olimex ESP32-P4-PC (HDMI, USB keyboard, mouse and gamepads, SD card) and, with the same code, on a PC. Its ROMs aren't here : `documents/roms.md` says which they are, and where they go. `documents/limits.md` says how close it is to a real DAI.

| | |
| :-: | --- |
| **Tapes** | They load at once. A `.dtp` holds a whole tape, and how to start it. |
| **The picture** | All of its modes, which can be mixed on the screen. |
| **Sound** | Three oscillators and the noise, in stereo. |
| **Paddles** | The mouse, or gamepads. |
| **Disks** | Two drives of 320K : the DAI Floppy Disk Drive's own card and ROM. It reads `.hfe`, and reads and writes `.dsk`. |
| **The menu (Print Screen)** | Tapes, disks, the start screen, the font and the speed. |
| **The debugger (Scroll Lock)** | The registers, code disassembled, the stack and memory. Step, step over, run to a breakpoint, reset. |

```
make -C source/dai run         on the PC
make -C source/dai upload      on the board
```

## Documents

| In `documents/` | |
| --- | --- |
| `install.md` | Putting a ready made version on the board, or on Windows |
| `roms.md` | The ROMs it needs, and where they go |
| `usage.md` | How to build it and use it, the options, tapes, disks, the keys, and `control.py` |
| `tapes.md` | What is in a `.dtp` file |
| `limits.md` | What isn't emulated, or isn't exactly |
| `enhancements.md` | What it has that a real one doesn't |
| `validation.md` | Programs that were tried |
| `todo.md` | What is left to do |
| `components/` | A page for each part |
| `development/` | For working on it. Start with `aistatus.md` |

It is under the MIT licence (`LICENSE`), with some parts by others (`NOTICE`).
