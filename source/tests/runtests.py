#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      runtests.py
#       Purpose :   Run the DAI tests in source/tests, headless, checking the screen.
#       Date :      16th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 runtests.py [-e <emulator>] [-s <speed>] [-k] [test.txt ...]
#
#       Each test is a text file. A line is typed (with RETURN), and the DAI waited for
#       until it is ready again ; the lines after it starting "= " must then be on the
#       screen, in that order, below what was typed (trailing spaces ignored). "#" starts
#       a comment. "! command" runs control.py with that command (tape, wind, key ...),
#       "$ command" too, and the "= " lines after it must then be in what it printed,
#       "@ n" waits n seconds, "> text" types text without waiting for ready ("\n" is
#       RETURN, "> " alone a space). Every test starts from a reset, at BASIC's prompt,
#       with the deck empty.
#
#       The emulator runs in a new, empty directory : its storage, where saves.dtp goes.
#
#       The emulator (default build/dai) is started headless with -control, at -s's speed
#       (default 16 : MHz, or 2, 4, unlimited), and stopped at
#       the end, unless -k (keep) : then one already running is used. With no tests given,
#       all the .txt files here are run. The exit status is the number that failed.
#
# *******************************************************************************************
# *******************************************************************************************

import sys,os,subprocess,time,glob,tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
CONTROL = [sys.executable,"-I",os.path.join(ROOT,"source","scripts","control.py"),"-r"]

def Control(*args,check = True,timeout = 60):
    r = subprocess.run(CONTROL + list(args),capture_output = True,text = True,timeout = timeout)
    if check and r.returncode != 0:
        raise RuntimeError("control.py {0} : {1}".format(" ".join(args),(r.stderr or r.stdout).strip()))
    return r.stdout

def Screen():
    return [l.rstrip() for l in Control("screen").split("\n")]

def Start():                                                                       # Reset, past the banner, ready
    Control("reset")
    Control("tape","-")
    time.sleep(1.5)
    Control("type"," ","-w")

def RunTest(fileName):
    Start()
    failures = []
    pending = None                                                                  # The line typed, and the
    expected = []                                                                   # lines expected after it.
    output = None                                                                   # Or a "$" command's output
    def Check():
        if pending is None:
            return
        screen = Screen() if output is None else ["*" + pending] + [l.rstrip() for l in output.split("\n")]
        start = 0                                                                   # Below the line typed (its last
        for i,line in enumerate(screen):                                            # appearance), in order.
            if line.startswith("*" + pending[:30].rstrip()):
                start = i + 1
        for e in expected:
            for i in range(start,len(screen)):
                if screen[i] == e:
                    start = i + 1
                    break
            else:
                failures.append("after {0!r} : {1!r} not on the screen".format(pending,e))
    for raw in open(fileName,encoding = "utf-8"):
        line = raw.rstrip("\n")
        if line.strip() == "" or line.startswith("#"):
            continue
        if line.startswith("= "):
            expected.append(line[2:].rstrip())
            continue
        Check()
        pending,expected,output = None,[],None
        if line.startswith("! "):
            Control(*line[2:].split())
        elif line.startswith("$ "):
            output = Control(*line[2:].split())
            pending = line[2:]
        elif line.startswith(">"):
            Control("type",line[2:] if len(line) > 2 else " ")
            pending = line[2:].replace("\\n","") if len(line) > 2 else None
        elif line.startswith("@ "):
            time.sleep(float(line[2:]))
        else:
            Control("type",line + "\\n","-w","-t","60")
            pending = line
    Check()
    return failures

def main():
    args = sys.argv[1:]
    emulator,keep,tests,speed = os.path.join(ROOT,"build","dai"),False,[],"16"
    while args:
        a = args.pop(0)
        if a == "-e" and args:
            emulator = args.pop(0)
        elif a == "-s" and args:
            speed = args.pop(0)
        elif a == "-k":
            keep = True
        else:
            tests.append(a)
    if not tests:
        tests = sorted(glob.glob(os.path.join(HERE,"*.txt")))
    process = None
    if not keep:
        storage = tempfile.mkdtemp(prefix = "daitests")
        process = subprocess.Popen([emulator,"-headless","-control","-speed",speed],cwd = storage,stdout = subprocess.DEVNULL,stderr = subprocess.DEVNULL)
        time.sleep(3)
    failed = 0
    try:
        for t in tests:
            failures = RunTest(t)
            print("{0:<24} {1}".format(os.path.basename(t),"ok" if not failures else "FAILED"))
            for f in failures:
                print("    " + f)
            failed += 1 if failures else 0
    finally:
        if process is not None:
            process.terminate()
            process.wait()
    print("{0} of {1} passed".format(len(tests) - failed,len(tests)))
    sys.exit(failed)

if __name__ == "__main__":
    main()
