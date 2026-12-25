#!/usr/bin/env python3
"""Convert DAI tape files to cassette recordings, and back.

    python3 daitape.py game.dai                 makes game.wav
    python3 daitape.py game.wav                 makes game.dai
    python3 daitape.py -o tape.wav a.dai b.dai  several files on one tape
    python3 daitape.py -o new.dai game.wav      choose the output name
    python3 daitape.py game.dtp                 a composite tape (.dtp) : all its records
    python3 daitape.py -o game.dtp game.wav     every program in the recording, as one composite

.bas, .bin and .tab files are the same as .dai and work too. A recording with several programs gives
name-1.dai, name-2.dai and so on. Only programs whose checksums are all right are written.
Existing files are not replaced unless -f is given.

See documents/development/dai-files.md for the file, and hardware.md beside it (Cassette) for the signal.
"""
import sys, wave, array, os

def checksum(data):
    c = 0x56
    for b in data:
        c ^= b
        c = ((c << 1) | (c >> 7)) & 255
    return c

# ---- .wav to .dai ----

def samples(path):
    with wave.open(path, 'rb') as w:
        width, chans, rate = w.getsampwidth(), w.getnchannels(), w.getframerate()
        raw = w.readframes(w.getnframes())
    if width == 1:
        a = array.array('h', (x - 128 for x in raw[::chans]))
    elif width == 2:
        a = array.array('h', raw[:len(raw) // (2 * chans) * 2 * chans])
        if sys.byteorder == 'big': a.byteswap()
        a = a[::chans]
    else:
        raise ValueError(f'{width * 8} bit samples not supported')
    return a, rate

def cycles(a, rate, invert, level):
    """Length of each cycle, between rising edges, and where it starts. Edge times are interpolated."""
    n = len(a)
    step = max(1, rate // 50)                       # follow the loudness in 20 ms pieces
    peak = [max(max(a[i:i + step]), -min(a[i:i + step])) for i in range(0, n, step)]
    loud = max(peak) or 1
    edges = []; state = 0; cross = 0.0; prev = 0
    for i, v in enumerate(a):
        if invert: v = -v
        k = i // step
        t = max(peak[k], peak[k - 1] if k else 0, loud * .05) * level
        if prev <= 0 < v: cross = i - v / (v - prev)
        if state <= 0 and v > t:
            if state < 0: edges.append(cross)
            state = 1
        elif state >= 0 and v < -t: state = -1
        prev = v
    return [edges[i + 1] - edges[i] for i in range(len(edges) - 1)], edges

class Lost(Exception): pass

def decode(c, rate):
    """Yield (start cycle, end cycle, bytes of a .dai file or None, message)."""
    i, n = 0, len(c)
    lo, hi = rate * .0002, rate * .0025
    while i < n - 40:
        # Leader: 60 cycles much the same
        if not (lo < c[i] < hi): i += 1; continue
        j = i + 1; m = c[i]
        while j < n and abs(c[j] - m) < .22 * m: m += (c[j] - m) / 16; j += 1
        if j - i < 60: i = max(i + 1, j - 1) if j - i > 1 else i + 1; continue
        start = i; best = None
        for p in (j, j - 1, j + 1):                 # the first long cycle is the start of the 1 bit
            if p + 2 < n and c[p] > c[p + 1] * 1.1:
                try: best = read(c, p + 2); break
                except Lost as e: best = best or (None, p, str(e))
        if best is None: i = j + 1; continue
        if best[0] is not None or best[2] != 'no flag': yield start, best[1], best[0], best[2]
        i = max(best[1], j + 1)

def read(c, p):
    def byte():
        nonlocal p
        v = 0
        for _ in range(8):
            if p + 1 >= len(c): raise Lost('tape ended')
            v = v * 2 + (c[p] > c[p + 1]); p += 2
        return v
    if byte() != 0x55: raise Lost('no flag')
    kind = byte()
    if kind not in (0x30, 0x31, 0x32): raise Lost(f'type {kind:02X}')
    out = bytearray([kind]); name = b''
    for k in range(3):
        head = bytes([byte(), byte()]); s = byte()
        if checksum(head) != s: return None, p, f'bad length in block {k + 1} of {name!r}'
        try: data = bytes(byte() for _ in range(head[0] << 8 | head[1])); s = byte()
        except (Lost, RuntimeError): return None, p, f'tape ended in block {k + 1} of {name!r}'
        if checksum(data) != s: return None, p, f'bad data in block {k + 1} of {name!r}'
        if k == 0: name = data
        out += head + bytes([checksum(head)]) + data + bytes([s])
    return bytes(out), p, ''

def convert(path):
    """Good recordings [(seconds, bytes)] and failures [(seconds, message)].

    Parts of one tape may differ in loudness and polarity, so every setting is tried and the results merged."""
    a, rate = samples(path)
    good = []; bad = []; spans = []
    for level in (.25, .1, .45):
        for invert in (False, True):
            c, e = cycles(a, rate, invert, level)
            for s, z, d, m in decode(c, rate):
                t = e[s] / rate
                if d is None: bad.append((t, m))
                else: spans.append((t - 2, e[min(z, len(e) - 1)] / rate + 1))
                if d and not any(abs(t - u) < 2 and d == g for u, g in good): good.append((t, d))
        left = [(t, m) for t, m in bad if not any(u < t < v for u, v in spans)]
        if good and not left: break
    good.sort(key=lambda x: x[0]); left.sort(); one = []
    for t, m in left:                               # report each place once
        if not one or t - one[-1][0] > 2: one.append((t, m))
    return good, one

# ---- .dai to .wav ----

RATE = 44100
LEVEL = 20000                                       # of 32767

# Length of each half cycle in microseconds: high, low, high, low. Counted from the ROM's TapeWriteBit
# at 2 MHz, with its default settings at $02E6-$02EB.
ONE = (463.5, 476, 283.5, 305)
ZERO = (283.5, 296, 463.5, 485)
LEADER = (283.5, 296, 283.5, 305)
TRAILER = (193.5, 206, 283.5, 305)
LEADER_BITS = 2024
TRAILER_BITS = 16

def check(data):
    """Raise ValueError unless data is a sound .dai file."""
    if not data or data[0] not in (0x30, 0x31, 0x32): raise ValueError('not a DAI tape file')
    p = 1
    for k in range(3):
        n = data[p] << 8 | data[p + 1] if p + 2 < len(data) else 0
        if p + n + 4 > len(data): raise ValueError('file is cut short')
        if checksum(data[p:p + 2]) != data[p + 2] or checksum(data[p + 3:p + 3 + n]) != data[p + 3 + n]:
            raise ValueError(f'bad checksum in block {k + 1}')
        p += n + 4
    if p != len(data): raise ValueError(f'{len(data) - p} bytes too many')

def encode(files):
    """Samples for a tape holding each of the files, with a second of silence round them."""
    out = array.array('h', bytes(2 * RATE)); now = float(RATE)
    def bit(halves):
        nonlocal now
        v = LEVEL
        for us in halves:
            now += us * RATE / 1e6
            out.extend([v] * (round(now) - len(out))); v = -v
    for data in files:
        check(data)
        for _ in range(LEADER_BITS): bit(LEADER)
        bit(ONE)
        for byte in b'\x55' + data:
            for k in range(7, -1, -1): bit(ONE if byte >> k & 1 else ZERO)
        for _ in range(TRAILER_BITS): bit(TRAILER)
        bit(ONE)
        out.extend([0] * RATE); now = float(len(out))
    return out

# ---- command ----

def save(path, data, force):
    if os.path.exists(path) and not force: print('exists, not written:', path); return False
    with open(path, 'wb') as f: f.write(data)
    return True

def name(data):
    return data[4:4 + (data[1] << 8 | data[2])].decode('latin-1')

def tape_files(path):
    """The records in a tape file : a .dai (.bas .bin .tab) is one, a composite (.dtp) any number."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))     # (maketape.py is beside this)
    import maketape
    if path.lower().endswith('.dtp') or open(path, 'rb').read(4) == maketape.MAGIC:
        try: return [r.bytes for r in maketape.ReadTape(path)[1]]
        except maketape.TapeError as e: raise ValueError(str(e))
    return [open(path, 'rb').read()]

def main():
    import argparse, io
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('files', nargs='+'); p.add_argument('-o', metavar='OUTPUT'); p.add_argument('-f', action='store_true', help='replace existing files')
    a = p.parse_args(); wavs = [f.lower().endswith('.wav') for f in a.files]; bad = False
    if a.o and (any(wavs) and len(wavs) > 1): p.error('-o takes one .wav, or any number of tape files')
    if a.o and not any(wavs): jobs = [(a.files, a.o)]
    else: jobs = [([f], a.o or os.path.splitext(f)[0] + ('.dai' if w else '.wav')) for f, w in zip(a.files, wavs)]
    for src, dst in jobs:
        try:
            if src[0].lower().endswith('.wav'):
                good, lost = convert(src[0]); stem, ext = os.path.splitext(dst)
                if ext.lower() == '.dtp' and good:                                  # One composite of them all
                    if save(dst, b''.join(d for t, d in good), a.f): print(f'{dst}: {len(good)} records')
                    good_written = True
                else: good_written = False
                for k, (t, d) in enumerate([] if good_written else good, 1):
                    f = stem + (f'-{k}' if len(good) > 1 else '') + ext
                    if save(f, d, a.f): print(f'{f}: {name(d)!r}, {len(d)} bytes')
                for t, m in lost: print(f'{src[0]} at {t:.1f} s: {m}')
                if not good: print(src[0] + ': nothing decoded')
                bad |= bool(lost) or not good
            else:
                s = encode([d for f in src for d in tape_files(f)]); b = io.BytesIO()
                if sys.byteorder == 'big': s.byteswap()
                with wave.open(b, 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE); w.writeframes(s.tobytes())
                if save(dst, b.getvalue(), a.f): print(f'{dst}: {len(s) / RATE:.0f} seconds')
        except (OSError, ValueError, wave.Error) as e: print(f'{src[0]}: {e}'); bad = True
    sys.exit(bad)

if __name__ == '__main__':
    main()
