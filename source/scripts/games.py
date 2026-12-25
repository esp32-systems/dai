#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      games.py
#       Purpose :   Choose a game from disks/games and run it in the emulator's window.
#       Date :      16th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 games.py [-originalfont] [-originalrom] [number|name ...]
#
#       With nothing else, lists the games in disks/games (each composite tape, and each directory of
#       parts with no composite) and asks for a number. A number, or a name (or part of one), runs
#       that one, with build/dai and disks/ as its storage. Close the window to finish, and the list
#       comes back. The games are not in the repository (documents/development/sources.md).
#
# *******************************************************************************************
# *******************************************************************************************

import sys,os,subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
STORAGE = os.path.join(ROOT,"disks")
GAMES = os.path.join(STORAGE,"games")
EMULATOR = os.path.join(ROOT,"build","dai")
TAPES = (".dai",".bas",".bin",".tab")

def Games():                                                                        # (name shown, path in the storage)
    found = []
    for top,dirs,files in os.walk(GAMES):
        dirs.sort()
        dtp = sorted(f for f in files if f.lower().endswith(".dtp"))
        parts = [f for f in files if f.lower().endswith(TAPES)]
        rel = os.path.relpath(top,GAMES)
        for f in dtp:
            found.append((os.path.join(rel,f[:-4]),os.path.join("games",rel,f)))
        if not dtp and len(parts) > 1:
            found.append((rel + "/ (parts)",os.path.join("games",rel)))
    return sorted(found,key = lambda g: g[0].lower())

def Run(game,options):
    print("Running {0} : close the window to finish".format(game[0]))
    subprocess.run([EMULATOR,"-storage",STORAGE] + options + ["-load",game[1],"-run"])

def main():
    options = [a for a in sys.argv[1:] if a.startswith("-")]
    chosen = [a for a in sys.argv[1:] if not a.startswith("-")]
    if not os.path.exists(EMULATOR):
        sys.exit("No {0} : make -C source/dai emulator".format(EMULATOR))
    games = Games()
    def Find(text):
        if text.isdigit() and 1 <= int(text) <= len(games):
            return games[int(text) - 1]
        exact = [g for g in games if text.lower() in (g[0].lower(),os.path.basename(g[0]).lower())]
        match = exact or [g for g in games if text.lower() in g[0].lower()]
        return match[0] if match else None
    for text in chosen:
        game = Find(text)
        if game is None: print("No game {0}".format(text))
        else: Run(game,options)
    if chosen:
        return
    while True:
        for i,(name,path) in enumerate(games,1):
            print("{0:>3}  {1}".format(i,name))
        try:
            text = input("Game (number or name, RETURN to stop) : ").strip()
        except EOFError:
            break
        if text == "":
            break
        game = Find(text)
        if game is None: print("No game {0}".format(text))
        else: Run(game,options)

if __name__ == "__main__":
    main()
