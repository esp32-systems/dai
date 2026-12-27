# Limits

What isn't emulated, or isn't exactly.

## Not done

- **The AMD 9511 maths chip.** The ROM finds that there is none, and does the maths itself.
- **RS232**, SD-DOS (`development/sddos.md`), and anything on the DCE bus but the disk drives.
- **Less than 48K** of memory, and a second cassette recorder.
- **The V1.0 ROMs.**

## Tapes

- **They load at once.** The ROM's tape routines are done by the emulator, so there is no sound, and a program with its own tape routines won't load.
- **A real cassette can't be used**, but a recording can be converted (`daitape.py`).

## Disks

- **How fast the card's clock ticks is a guess**, 20ms, from what its ROM counts with it. It only times the motor.
- **Lines of the DCE bus that nothing drives read 0.** That is a guess too, but the DAI wouldn't start otherwise.
- **The card's 8085 is timed as an 8080**, a cycle or two out in a few instructions, and has only the flags and instructions of an 8080, and RIM and SIM.
- **Only 320K disks**, one side of 80 tracks, can be used. Those of 80K are converted, as the card can't read them, and its ROM has a second format whose code isn't in it.
- **`J1-DOS-Complet-Data-Solar`, `Unnamed-0` and `DEMO-1B-Autostart`** of the PARADAI disks don't start : the first two have nothing but $55 where the DOS should be, and the third has none. A few sectors in some of the others were damaged when they were read.
- **On the board** the DOS started, and a disk was formatted, written and read (27th December 2026). Its speed there was not measured.

## The machine

- **The 8080's waits for the video are an average**, 2 cycles for each byte of RAM, not the exact wait each time. The figure comes from a magazine's benchmarks of 1981 (`development/hardware.md`), as there was no real DAI to time.
- **The colours** were chosen from their names in the manual.
- **Text of 88 and 352 dots** : how long its lines are is a guess. The ROM doesn't use them.
- **Reading a paddle stops oscillator 0's sound**, as on a DAI.
- **When it is late**, it doesn't draw every frame.
