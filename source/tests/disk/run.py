#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      run.py
#       Purpose :   Test the DAI's disk drives, headless : the card's own ROM, and a real DOS.
#       Date :      27th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 run.py [-e <emulator>] [-r]
#
#       It needs build/roms/dai/disk.rom and disks/dos/dos2.hfe, which aren't in git : see
#       documents/roms.md. Without them nothing is tested, which it says. It works on copies,
#       in a new directory. It runs at four times the speed ; -r is at the real one, and the disks too.
#
#       The exit status is the number that failed.
#
# *******************************************************************************************
# *******************************************************************************************

import sys,os,shutil,subprocess,tempfile,time

PORT = "6601"
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
CONTROL = [ sys.executable,os.path.join(ROOT,"source","scripts","control.py"),"--port","tcp:localhost:" + PORT,"-t","60" ]
DISK_SIZE = 80 * 16 * 256
failed = count = 0
bootTime = 1

def Control(*words,ok = True):
    r = subprocess.run(CONTROL + list(words),capture_output = True,text = True,timeout = 90)
    if ok and r.returncode != 0: raise RuntimeError("{0} : {1}".format(" ".join(words),r.stderr.strip()))
    return r.stdout if r.returncode == 0 else None

def Check(name,ok,shown = ""):
    global failed,count
    count += 1
    print("{0:<56} {1}".format(name,"ok" if ok else "FAILED"))
    if not ok:
        failed += 1
        print("    " + str(shown).strip().replace("\n","\n    "))

def Start(emulator,storage,*options):
    process = subprocess.Popen([ emulator,"-headless","-storage",storage,"-control",PORT,*options ],stdout = subprocess.DEVNULL,stderr = subprocess.DEVNULL)
    time.sleep(1)
    return process

def Stop(process):
    process.terminate()
    process.wait()

def Boot():                                                                     # From its reset to BASIC. (A space would be
    time.sleep(bootTime)                                                        # left for whatever is run.)
    Control("type","\\n");Control("ready")

def Type(*lines):                                                               # And the screen after
    for l in lines:
        Control("type",l + "\\n");time.sleep(0.15);Control("ready")
    return Control("screen")

def Files(path):                                                                # What the directory in a .dsk has
    data,files = open(path,"rb").read(),{}
    for n in range(16 * 6):
        e = data[n // 6 * 256 + n % 6 * 21:][:21]
        if e[16] == 0xFF: return files
        if e[16] not in (0,0xF0): files[e[:11].decode("latin-1").strip()] = data[(e[17] * 16 + e[18] - 1) * 256:][:(e[19] * 256 + e[20]) * 256]
    return None

def Tests(emulator,storage,options):
    path = lambda name : os.path.join(storage,name)
    original = open(path("dos2.hfe"),"rb").read()
    process = Start(emulator,storage,"-disk","/dos2.hfe",*options)
    try:
        Boot()
        s = Type("DIR 0")
        Check("the DOS starts from a .hfe","$MSTRDOS" in s and "REMAINING = 1230" in s,s)
        Check("a .dsk was made from it",os.path.getsize(path("dos2.dsk")) == DISK_SIZE)
        Control("newdisk","/new.dsk")
        Check("a new disk doesn't replace one",Control("newdisk","/new.dsk",ok = False) is None)
        Check("the same disk can't be in both",Control("disk","1","/dos2.dsk",ok = False) is None)
        Control("disk","1","/new.dsk")
        s = Type("IDISK 1","DIR 1")
        Check("IDISK formats a new disk, in drive 1","$DKDIR" in s and "REMAINING = 1264" in s,s)
        Type("NEW",'10 PRINT "KEPT"','SAVE "ONE:1"','SAVE "TWO"',"NEW")
        s = Type('LOAD "ONE:1"',"RUN")
        Check("SAVE and LOAD, on drive 1","\nKEPT" in s,s)
        Type("COPY TWO.BAS THREE.BAS:1","DELETE ONE.BAS:1")
        s = Type("PRINT CHR$(12)","DIR 1")
        Check("COPY to the other drive, and DELETE","THREE" in s and "ONE" not in s,s)
        for i in range(8): Type('SAVE "F{0}:1"'.format(i))
        s = Type("PRINT CHR$(12)","DIR 1")
        Check("a directory of more than a sector",all("F{0} ".format(i) in s for i in range(8)),s)
        Control("reset");Boot()
        s = Type('LOAD "TWO"',"RUN")
        Check("and after a reset","\nKEPT" in s,s)
        time.sleep(1.5)
    finally: Stop(process)
    Check("the .hfe wasn't changed",open(path("dos2.hfe"),"rb").read() == original)
    files = Files(path("new.dsk"))
    Check("the file has them",files is not None and sorted(files) == [ "$DKDIR" ] + [ "F{0}      BAS".format(i) for i in range(8) ] + [ "THREE   BAS" ] and b"KEPT" in files["THREE   BAS"],files)
    os.chmod(path("new.dsk"),0o444)
    process = Start(emulator,storage,"-disk","/dos2.hfe","-disk1","/new.dsk",*options)
    try:
        Boot()
        before = open(path("new.dsk"),"rb").read()
        s = Type('LOAD "THREE:1"',"RUN")
        Check("they are there the next time","\nKEPT" in s,s)
        s = Type("PRINT CHR$(12)",'SAVE "NO:1"')
        Check("a file that can't be written is a protected disk",open(path("new.dsk"),"rb").read() == before and "NOT OPENED" in s,s)
        Control("disk","0","-");Control("disk","1","-");Control("reset");Boot()
        s = Control("card")
        Check("with no disk in, it starts without the card",s.startswith("off"),s)
    finally: Stop(process)

def main():
    global bootTime
    args,emulator,options = sys.argv[1:],os.path.join(ROOT,"build","dai"),[]
    while args:
        a = args.pop(0)
        if a == "-e" and args: emulator = args.pop(0)
        elif a == "-r": options,bootTime = [ "-realdisks" ],10
        else: sys.exit("run.py [-e <emulator>] [-r]")
    rom,dos = os.path.join(os.path.dirname(emulator),"roms","dai","disk.rom"),os.path.join(ROOT,"disks","dos","dos2.hfe")
    for f in (rom,dos):
        if not os.path.exists(f):
            print("Not tested : there is no",f)
            return 0
    with tempfile.TemporaryDirectory(prefix = "daidisks") as storage:
        shutil.copy(dos,storage)
        try: Tests(emulator,storage,options)
        except (RuntimeError,subprocess.TimeoutExpired) as e: Check("all of them",False,e)
    print("{0} of {1} passed".format(count - failed,count))
    return failed

if __name__ == "__main__":
    sys.exit(main())
