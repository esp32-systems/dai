#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      runtests.py
#       Purpose :   Run the DAI tests in source/tests/screen, headless, checking the screen.
#       Date :      16th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 runtests.py [-e <emulator>] [-s <speed>] [test.txt ...]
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
#       The emulator's storage is a new, empty directory, where saves.dtp goes. Its ROMs are from build/roms/dai.
#
#       Each test has an emulator of its own (default build/dai), headless, at -s's speed (default 8
#       times, 0 flat out), and they all run at once. With no tests given, all the .txt files here
#       are run. The exit status is the number that failed.
#
# *******************************************************************************************
# *******************************************************************************************

import sys,os,subprocess,time,glob,tempfile,threading
from concurrent.futures import ThreadPoolExecutor

PORT = 6571                                                                     # Not the one that a person's would use
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
CONTROL = [sys.executable,os.path.join(ROOT,"source","scripts","control.py"),"--port"]
mine = threading.local()                                                        # The port of this test's emulator

def Control(*args,check = True,timeout = 60):
    r = subprocess.run(CONTROL + ["tcp:localhost:{0}".format(mine.port)] + list(args),capture_output = True,text = True,timeout = timeout)
    if check and r.returncode != 0:
        raise RuntimeError("control.py {0} : {1}".format(" ".join(args),(r.stderr or r.stdout).strip()))
    return r.stdout

def Screen():
    return [l.rstrip() for l in Control("screen").split("\n")]

def Start():                                                                       # Reset, past the banner, ready
    Control("reset")
    Control("tape","-")
    time.sleep(1.5)
    Control("type"," ");Control("ready")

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
            Control("-t","60","type",line + "\\n");Control("-t","60","ready")
            pending = line
    Check()
    return failures

def RunAlone(fileName,number,emulator,speed):                                   # With an emulator and storage of its own
    mine.port = PORT + number
    with tempfile.TemporaryDirectory(prefix = "daitests") as storage:
        process = subprocess.Popen([emulator,"-headless","-storage",storage,"-control",str(mine.port),"-speed",speed],
                                   stdout = subprocess.DEVNULL,stderr = subprocess.DEVNULL)
        try:
            time.sleep(1)
            if process.poll() is not None: return ["the emulator didn't start"]
            return RunTest(fileName)
        except (RuntimeError,subprocess.TimeoutExpired) as e:
            return [str(e)]
        finally:
            process.terminate()
            process.wait()

def main():
    args = sys.argv[1:]
    emulator,tests,speed = os.path.join(ROOT,"build","dai"),[],"8"
    while args:
        a = args.pop(0)
        if a == "-e" and args:
            emulator = args.pop(0)
        elif a == "-s" and args:
            speed = args.pop(0)
        else:
            tests.append(a)
    if not tests:
        tests = sorted(glob.glob(os.path.join(HERE,"*.txt")))
    failed = 0
    with ThreadPoolExecutor(8) as pool:
        for t,failures in zip(tests,pool.map(lambda job: RunAlone(job[1],job[0],emulator,speed),enumerate(tests))):
            print("{0:<24} {1}".format(os.path.basename(t),"ok" if not failures else "FAILED"))
            for f in failures:
                print("    " + f)
            failed += 1 if failures else 0
    print("{0} of {1} passed".format(len(tests) - failed,len(tests)))
    sys.exit(failed)

if __name__ == "__main__":
    main()
