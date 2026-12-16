# The DAI composite tape (`.dtp`)

A `.dtp` file holds a whole DAI cassette : its recordings in the order they are on the tape, and what to type to
start them. It is for programs that load in parts, where the DAI (or the program) stops the motor after each part and
the next load carries on from there : an emulator keeps a position in the tape that moves on only as records are read
or written. It is what this emulator loads, and every game in `resources/games/` is one. Written for other emulators
and tools.

## Layout

    4 bytes   "DTP" $1A                     optional header: the bytes that mark it
    2 bytes   length of the text, LOW byte first
    n bytes   text: UTF-8 lines, "key: value", each ending in $0A
    record                                  each exactly the bytes of a .dai file, below
    record
    ...

- There is no separator or count: a record's first byte is its type and its three blocks give their own lengths, so
  the next record starts where one ends.
- **A `.dai` file is a `.dtp`** with one record and no header, and `cat a.dai b.dai > game.dtp` makes a composite
  with no header. The header's first byte, $44 (`D`), is not a record type, so a reader can tell which it has.
- A reader checks each record's checksums and stops at the first that is wrong, keeping those before it.
- The tape's position is not stored; reading a tape doesn't change the file.

## The header's keys

All are optional. Unknown keys are kept and ignored, so the format can grow.

| Key | What it is |
|---|---|
| `title` | The program's name |
| `author`, `year` | Who wrote it, and when |
| `boot` | What to type to start it once BASIC is ready. `\n` (the two characters) is RETURN: `LOAD\nRUN\n` for BASIC, `UT\nR\nG1700\n` for machine code, whose records have no start address |
| `needs` | `paddle`, or another tape to load first |
| `note` | A line about the program |
| `part N` | A line about record N, counting from 1 |

Example : `resources/games/skill/asteroids/asteroids.dtp`

    title: ASTEROIDS
    boot: UT\nR\nG9C5\n
    note: Cross both ways avoiding the asteroids

then one record, the bytes of `asteroids.bin`.

## A record (a `.dai` file)

    1 byte    type
    block     name
    block     second block
    block     third block

| Type | Extension | Second block | Third block |
|---|---|---|---|
| $30 BASIC program | `.bas` | Encoded program, see `resources/semicompiler.md` | Symbol table |
| $31 machine code | `.bin` | Load address, two bytes, low first | The code |
| $32 array | `.tab` | One byte, element type. $10 integer, $20 string | The elements |

Each block is:

    2 bytes   length, HIGH byte first
    1 byte    checksum of the two length bytes
    n bytes   data
    1 byte    checksum of the data

A checksum starts at $56. For each byte: exclusive OR it in, then rotate left one bit, bit 7 going to bit 0.

    def checksum(data):
        c = 0x56
        for b in data:
            c ^= b
            c = ((c << 1) | (c >> 7)) & 255
        return c


The leader, the $55 flag byte and the trailer exist only on tape, so are in neither.

## Tools

`source/scripts/maketape.py` makes a `.dtp` from tape files and directories (their tape files in name order), with
`-k key=value` for the header ; `list` shows a tape's header and records ; `split` takes it apart into `.dai`
files. `source/scripts/daitape.py` turns a `.dtp` into a `.wav` (all its records, one after another, to play into a
real DAI) and a `.wav` into a `.dtp` (`-o x.dtp`).

Not representable: programs with their own tape format (turbo loaders, a different block layout). Those stay `.wav`.
