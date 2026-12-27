# Validation

Programs from outside that were tried, and what was seen.

On 16th December 2026 the 8080 passed `8080PRE`, `TST8080`, `CPUTEST` and `8080EXM`. Pacman, Aliens, Breakout, Acrobates and Bearing started.

On 25th December 2026, when the shared parts were replaced, 78 programs were run for 3,000 frames (a minute) before and after : 72 tapes, and BASIC with each start screen and font, graphics, `SOUND` and `SAVE`. **All the memory, the registers, the number of cycles run, what the sound chip was doing, the tape saved, and the picture were the same in every one.** The picture is now 720 lines and not 768, so each of the DAI's 288 lines was compared. The games were left at their first screens, so they weren't played.

The Windows version, run under Wine with Phoenix, was the same as the Linux one.

On 26th December 2026 all 72 tapes of Vivien's games were run with version 1.2, for two minutes each, and the 28 with the most parts were taken past their start screens. All start. `dairunner_sd` needs SD-DOS, and wasn't tried. The benchmarks of 1981 are in `development/hardware.md`.

On 27th December 2026, for version 1.3, the disk drives passed their 14 tests, with the card's own ROM and a real DOS : starting, IDISK, SAVE, LOAD, COPY and DELETE among them (`development/tests.md`).
