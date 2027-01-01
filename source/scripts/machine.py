#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the DAI in control.py.
#       Date :      27th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#
# *******************************************************************************************
# *******************************************************************************************

import time
from control import *

NAME = "the DAI"
GREETING = "DAICONTROL"
ROMS = "dai"
HAS = "try sound regs load type screen menu"
FRAME_RATE = 50
PARTS = [("8080","the 8080, and the TICC"),("Video","making the picture"),("Others","the keyboard, typing and paddles")]
REGISTERS = ["AF","BC","DE","HL","SP","PC","IFF","Bank"]
FLAGS = ("AF","SZ-A-P-C")
START_DIRECTORY = "/software/dai"
LOAD_AT = None
DRIVES = { "0":"0","1":"1" }
TYPING = None

ALIASES.update({ "in":"tape" }) # Old words for them

def WaitReady(link,timeout = 60):                                               # Until all is typed, and BASIC waits for a line
    end = time.time() + timeout
    while link.Command("STATUS").split()[4:] != ["1"]:                          # (It has fewer while it waits for its ROMs.)
        if time.time() > end:
            raise ControlError("BASIC isn't ready")
        time.sleep(0.05)

@Command("tape [name | -]","what tape is in and where it is wound to, or change it","media",(0,1))
def Tape(link,storage,words,args):
    if words: link.Command("PUT",*[ Name(w) for w in words if not TakenOut(w) ])
    fields = (link.Command("IN") + " ").split(" ")
    if fields[0] == "0": print("nothing")
    else: print("{0} : before record {1} of {2}{3}".format(Text(fields[4]),int(fields[1],16),int(fields[2],16),", the motor on" if fields[3] == "1" else ""))

@Command("start <file>","put in a tape that is on the storage, and load it\nor a disk, in drive 0, and reset the DAI","media",(1,1))
def Start(link,storage,words,args):
    if words[0].lower().endswith((".dsk",".hfe")):
        link.Command("DISK","0",Name(words[0]),timeout = 60)
        link.Command("RESET")
        return
    link.Command("TAPE",Name(words[0]),"1",timeout = 60)

@Command("newdisk <file>","make an empty disk (.dsk), for IDISK to format","media",(1,1))
def NewDisk(link,storage,words,args):
    link.Command("NEWDISK",Name(words[0]))

@Command("card","what the disk drives' card is doing")
def Card(link,storage,words,args):
    f = link.Command("CARD").split()
    print("off" if f[0] == "0" else "{0}, at ${1}, latch ${2}, the heads at tracks {3} and {4}".format("stuck" if f[1] == "1" else "running",*f[2:6]))
    print("ports ABC : the card reads ${0}, the DAI has put out ${1}".format(*f[6:8]))

@Command("voices","what the sound chip is playing")
def Voices(link,storage,words,args):
    v = [ int(x) for x in link.Command("VOICES").split() ]
    for i in range(3):
        print("oscillator {0} : {1}, volume {2}".format(i,"{0}Hz".format(v[i]) if v[i] else "silent",v[3 + i]))
    print("noise : volume {0}".format(v[6]))

def ScreenLines(link):
    return bytes.fromhex(link.Command("SCREEN")).decode("latin-1").split("\n")

@Command("wind <record>","wind it to before a record, from 0","media",words = (1,1))
def WindCommand(link,storage,words,args):
    link.Command("WIND","{0:X}".format(int(words[0])))

@Command("records","list what is on it","media")
def RecordsCommand(link,storage,words,args):
    reply = link.Command("RECORDS")
    for i,item in enumerate(reply.split(",") if reply != "" else []):
        kind,length,name = item.split(":")
        print("{0:>3}  {1:<6}{2:>7}  {3}".format(i,{ "30":"BASIC","31":"code","32":"array" }.get(kind,kind),int(length,16),
                                                bytes.fromhex(name).decode("latin-1")))

@Command("ready","wait until all is typed, and BASIC is at its prompt")
def ReadyCommand(link,storage,words,args):
    WaitReady(link,args.timeout)

@Command("paddle <pot> <value>\npaddle buttons <bits>","turn a paddle's pot (0-5) to 0-255\npress the paddles' buttons (1, 2 or 3), or let them go (0)","input",words = (2,2))
def PaddleCommand(link,storage,words,args):
    link.Command("PADDLE","6" if words[0] == "buttons" else "{0:X}".format(int(words[0])),"{0:X}".format(int(words[1])))
