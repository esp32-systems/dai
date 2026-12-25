#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      romsymbols.py
#       Purpose :   The ROM's addresses the emulator uses, from the ROM source's symbols.
#       Date :      16th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 romsymbols.py <documents/reference/rom-source/build> <dai_symbols.h>
#
#       Reads the symbol files pasmo wrote when the ROMs were built (fixed.sym,
#       bank0-3.sym) and writes a header of the names below as DAI_SYM_<name>, and for
#       those in a bank, DAI_SYM_<name>_BANK. A change to the ROM source moves them with it.
#       The header is committed : a build doesn't run this.
#
# *******************************************************************************************
# *******************************************************************************************

import sys,os,re

#
#       The names : (symbol file, label, what it is used for)
#
NAMES = [
    ("fixed","_InputLine20","the line input's wait for a key : ready"),
    ("fixed","InputLine","the line input"),
    ("bank0","_RunEditAll10","the editor's wait for a key"),
    ("bank0","_RunEditGo10","the editor's wait for a key after BREAK"),
    ("fixed","WaitForSpace","the tape's wait for a space (SAVE, CHECK ...)"),
    ("fixed","ColdStart","the reset"),
    ("bank3","UtilityScanKeyboard","the monitor's wait for a key : ready"),
    ("fixed","TapeReadLeader","tape trap : find a leader"),
    ("fixed","TapeReadByte","tape trap : read a byte"),
    ("fixed","TapeWriteLeader","tape trap : write a leader"),
    ("fixed","TapeWriteByte","tape trap : write a byte"),
    ("fixed","TapeWriteTrailer","tape trap : write a trailer"),
    ("fixed","TapeMotorOn","the motor on, then a wait"),
    ("fixed","TapeMotorOff","the motor off"),
    ("fixed","Delay","the wait after the motor goes on"),
]

def main():
    if len(sys.argv) != 3:
        sys.exit("python3 romsymbols.py <documents/reference/rom-source/build> <dai_symbols.h>")
    tables = {}
    for name,label,use in NAMES:
        if name not in tables:
            tables[name] = {}
            for line in open(os.path.join(sys.argv[1],name + ".sym")):
                m = re.match(r"^(\S+)\s+EQU\s+([0-9A-F]+)H",line.strip())
                if m:
                    tables[name][m.group(1)] = int(m.group(2),16)
        if label not in tables[name]:
            sys.exit("{0} is not in {1}.sym".format(label,name))
    with open(sys.argv[2],"w") as f:
        f.write("//\n//      Made by source/scripts/romsymbols.py from documents/reference/rom-source/build/*.sym : do not edit.\n//\n\n#pragma once\n\n")
        for name,label,use in NAMES:
            f.write("#define DAI_SYM_{0:<28} (0x{1:04X})                                // {2} ({3})\n".format(
                label.lstrip("_"),tables[name][label],use,name))
            if name.startswith("bank"):
                f.write("#define DAI_SYM_{0:<28} ({1})\n".format(label.lstrip("_") + "_BANK",name[-1]))

if __name__ == "__main__":
    main()
