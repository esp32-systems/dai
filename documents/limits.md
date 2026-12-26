# Limits

What isn't emulated, or isn't exactly.

## Not done

- **The AMD 9511 maths chip.** The ROM finds that there is none, and does the maths itself.
- **RS232**, the DCE bus, and SD-DOS (`development/sddos.md`).
- **Less than 48K** of memory, and a second cassette recorder.
- **The V1.0 ROMs.**

## Tapes

- **They load at once.** The ROM's tape routines are done by the emulator, so there is no sound, and a program with its own tape routines won't load.
- **A real cassette can't be used**, but a recording can be converted (`daitape.py`).

## The machine

- **The 8080's waits for the video are an average**, 2 cycles for each byte of RAM, not the exact wait each time. The figure comes from a magazine's benchmarks of 1981 (`development/hardware.md`), as there was no real DAI to time.
- **The colours** were chosen from their names in the manual.
- **Text of 88 and 352 dots** : how long its lines are is a guess. The ROM doesn't use them.
- **Reading a paddle stops oscillator 0's sound**, as on a DAI.
- **When it is late**, it doesn't draw every frame.
