# Tests

| Test | |
| --- | --- |
| `source/tests/screen/runtests.py` | BASIC, graphics, machine code, sound, paddles and tapes : types each `.txt` file's lines, and checks the screen. 15 seconds |
| `make -C source/components/cpu8080/test` | The 8080's test programs, which it downloads. 40 seconds |
| `source/scripts/check8080.py` | Finds Z80 instructions in the source of a program that is for an 8080 |
| `source/tests/basic/daibasic.py` | A small 8080 in Python, which runs the real ROM's BASIC. A second opinion. It needs `documents/reference/rom-source` |

The first needs the ROMs in `build/roms/dai` (`getroms.py`).

To see that a change has altered nothing, run every tape before and after, and compare the files :

```
build/dai -headless -storage disks -load <tape> -run -speed 0 -frames 3000 -screenshot 1.ppm -dump 1.mem
```

It is the same every time. Eight can be run at once, and all of them take 10 seconds.
