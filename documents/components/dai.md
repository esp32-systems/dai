# DAI

`source/components/dai`

The machine : memory, the ports, sound, paddles, keyboard, tapes, and running at the right speed.

## Usage

```c
DAISetROMs(fixed,banks,characters); // Before :
DAIInitialise();
DAITapeStart(name,true);            // Put a tape in, reset, and start it
bool ran = DAIUpdate();             // Call it all the time : it runs a frame when one is due
if (DAIIsReady()) DAITypeText((const uint8_t *)"PRINT 6*7\n",10);
```

`dai_module.h` has the rest.

## Details

- **A frame is 312 lines of 128 cycles.** The picture is drawn a line at a time, after the line's cycles.
- **Reset** : the 8080 starts at 0, but the top two address lines are turned over until it gives an address of $8000 or more. That is done as the hardware does it.
- **The tape** : when the 8080 fetches the first instruction of one of the ROM's five lowest tape routines, or its wait for the motor, that is done here and a `ret` is run instead. All above them is the ROM's own.
- **Ready** is when the ROM's line input has been waiting for a key in the last two frames.
- **The ROMs** are kept as they came. The start screen and font are changed in a copy.

## Files

| File in `src/` | |
| --- | --- |
| `dai_machine.c` | Memory, the 8080, a frame |
| `dai_run.c` | Frames at the right speed, pausing |
| `dai_roms.c`, `carton.h` | The ROMs, and the changes to them |
| `dai_io.c` | $F000-$FFFF |
| `dai_sound.c` | The 8253, the noise and the paddles |
| `dai_keyboard.c`, `dai_type.c` | The matrix, and typing |
| `dai_boot.c` | Past the start screen, then what starts a tape |
| `dai_tape.c`, `dai_tapeimage.c` | The recorder, and its files |
| `dai_screen.c` | The text on the screen |
