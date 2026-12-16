#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      gamereadmes.py
#       Purpose :   A readme.md for each game in resources/games : how to run its tapes.
#       Date :      16th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 gamereadmes.py
#
#       Writes readme.md in each directory of resources/games/<kind>/ that has .dtp tapes,
#       from their headers : the title, author, note, how to run each (games.py, -run, and
#       by hand, its boot line explained), what it needs, and its parts. Run it again after a
#       tape's header changes : the readmes are made, not edited.
#
# *******************************************************************************************
# *******************************************************************************************

import os,sys,glob
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0,HERE)
import maketape

GAMES = os.path.join(ROOT,"resources","games")
SAYS = {                                                                            # What a boot line's commands do
    "LOAD:RUN" : "`LOAD:RUN` reads the next BASIC program from the tape and runs it (on one line, as the games' notes give it : Pacman checks the cursor is where LOAD left it)",
    "LOAD" : "`LOAD` reads the next BASIC program from the tape",
    "RUN" : "`RUN` runs it",
    "UT" : "`UT` goes into the monitor (the utility program)",
    "R" : "`R` (in the monitor) reads the next machine code from the tape",
    "B" : "`B` (in the monitor) goes back to BASIC",
    "Z3" : "`Z3` (in the monitor), as the game says to",
}

def Says(line):
    if line in SAYS: return SAYS[line]
    if line.startswith("G"): return "`{0}` (in the monitor) runs the machine code at ${1}".format(line,line[1:])
    if line.startswith("LOAD "): return "`{0}` reads the BASIC program of that name, past the others".format(line)
    if line.startswith("RUN"): return "`{0}` runs it from line {1}".format(line,line[3:])
    return "`{0}`".format(line)

def Tape(path,rel):
    header,records = maketape.ReadTape(path)
    h = {}
    for k,v in header: h.setdefault(k.lower(),v)
    out = []
    boot = [l for l in h.get("boot","").split("\\n") if l != ""]
    out.append("To run it in a window : `python3 source/scripts/games.py \"{0}\"`, from the repository.".format(rel[:-4]))
    out.append("Or, with the emulator run in the runtime's storage : `dai -run \"games/{0}\"`.".format(rel))
    out.append("")
    if boot:
        out.append("Both type for you, once the DAI is ready, what starts it. By hand : put the tape in the deck "
                   "(`-load`, or F8), press SPACE at the start screen, then type, each followed by RETURN :")
        out.append("")
        for l in boot:
            out.append("- " + Says(l))
    else:
        out.append("It has no boot line : what starts it is not known.")
    extra = []
    if "paddle" in h.get("needs","").lower():
        extra.append("It needs a paddle, which the emulator doesn't have yet (step 10) : it starts, but can't be played.")
    if extra:
        out.append("")
        out += extra
    if len(records) > 1:
        out.append("")
        out.append("| Part | On the tape | |")
        out.append("|---|---|---|")
        for i,r in enumerate(records,1):
            out.append("| {0} | {1} | {2} |".format(i,r.Describe().replace("|","\\|").strip(),h.get("part {0}".format(i),"")))
    return h,out

def main():
    count = 0
    for d in sorted(glob.glob(os.path.join(GAMES,"*","*"))):
        tapes = sorted(glob.glob(os.path.join(d,"*.dtp")))
        if not tapes: continue
        lines,first = [],None
        for t in tapes:
            rel = os.path.relpath(t,GAMES)
            h,body = Tape(t,rel)
            if first is None:
                first = h
                lines.append("# " + h.get("title",os.path.basename(d)).title())
                lines.append("")
                who = ", ".join(x for x in (h.get("author"),h.get("year")) if x)
                if who: lines += ["By " + who + ".",""]
            if len(tapes) > 1:
                lines.append("## `{0}`".format(os.path.basename(t)))
                lines.append("")
            else:
                lines.append("The tape is `{0}`.".format(os.path.basename(t)))
                lines.append("")
            if h.get("note"):
                lines.append(h["note"].rstrip(".") + ".")
                lines.append("")
            lines += body
            lines.append("")
        open(os.path.join(d,"readme.md"),"w").write("\n".join(lines).rstrip() + "\n")
        count += 1
    print(count,"readmes")

if __name__ == "__main__":
    main()
