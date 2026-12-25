# DAI video

`source/components/daivideo`

The picture : the list of lines from $BFFF down, each with its own mode and colours. The top of `daivideo.c` has the modes.

## Usage

`DAIVideoInitialise(ram,characters)`, then each frame `DAIVideoStartFrame(draw)`, `DAIVideoLine(line)` for each of 312 as it ends, and `DAIVideoEndFrame()`. Without `draw` it only goes through the list. `DAIVideoRedraw()` draws everything again, after something else has been on the display.

## Details

- **The display** : 528 dots, each 2 pixels, so 1056 of the 1280. The 288 lines are 3 and 2 rows in turn.
- **Only lines that have changed are drawn.** What each was made from is kept, and compared. The board can't copy them all 50 times a second.
- **The colours** were chosen from their names in the manual.
