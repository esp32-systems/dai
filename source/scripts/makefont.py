#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      makefont.py
#       Purpose :   A character ROM with an 8x8 font from a C header in place of the DAI's
#                   letters, figures and signs.
#       Date :      16th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 makefont.py <character.bin> <font.h> <out.bin>
#
#       The header has the bytes of characters $20-$7E, eight rows each, the left dot in
#       bit 7 (as documents/carton.h, Damien Guard's Carton, from damieng.com/zx-origins).
#       The DAI's ROM has 16 rows a character, the left dot in bit 0 : each byte is
#       turned round and put in rows 0-7 (the capitals sit on row 6 in both), rows 8-15
#       cleared. Every other character ($00-$1F, $7F-$FF : the graphics) is the DAI's own,
#       and so is $60, the backtick (the ZX Spectrum's fonts have a pound sign there).
#
# *******************************************************************************************
# *******************************************************************************************

import sys,re

KEEP = [ 0x60 ]                                                                     # The DAI's own : a ZX font has
                                                                                    # its pound sign at $60, the DAI
                                                                                    # (ASCII) a backtick.

def main():
    if len(sys.argv) != 4:
        sys.exit("python3 makefont.py <character.bin> <font.h> <out.bin>")
    rom = bytearray(open(sys.argv[1],"rb").read())
    if len(rom) != 4096:
        sys.exit("{0} : not a 4K character ROM".format(sys.argv[1]))
    text = open(sys.argv[2],encoding = "utf-8").read()
    body = re.sub(r"//[^\n]*","",text)                                              # Without the comments (one
    body = body[body.index("{") + 1:body.index("}")]                                # is "}"), the array's contents.
    font = [int(v,16) for v in re.findall(r"0x([0-9A-Fa-f]{2})",body)]
    if len(font) != 95 * 8:
        sys.exit("{0} : {1} bytes, not 95 characters of 8".format(sys.argv[2],len(font)))
    for c in range(95):
        if 0x20 + c in KEEP:
            continue
        for row in range(16):
            b = font[c * 8 + row] if row < 8 else 0
            rom[(0x20 + c) * 16 + row] = int("{0:08b}".format(b)[::-1],2)          # Left dot to bit 0.
    open(sys.argv[3],"wb").write(rom)

if __name__ == "__main__":
    main()
