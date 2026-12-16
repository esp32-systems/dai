#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      maketape.py
#       Purpose :   Make, list and take apart DAI composite tapes (.dtp).
#       Date :      16th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 maketape.py make <out.dtp> [-k key=value] ... <file or directory> ...
#       python3 maketape.py list <tape> ...
#       python3 maketape.py split <tape> <directory>
#       python3 maketape.py set <tape> key=value ...
#
#       A composite tape (documents/plan.md, 3.7) is an optional header, "DTP" $1A, a
#       length (2 bytes, low first) and UTF-8 "key: value" lines, then records, each exactly
#       the bytes of a .dai file. A .dai (.bas .bin .tab) file is itself a composite of one
#       record with no header, so list and split read those too.
#
#       make takes files, and directories (their tape files in name order), and checks every
#       record's checksums. -k sets a header key ; the value's \n is RETURN, kept as the two
#       characters \n in the file, so a value stays on one line. With no -k, there is no
#       header. set changes a tape's header keys (key= removes one), its records kept.
#
# *******************************************************************************************
# *******************************************************************************************

import sys,os,re

MAGIC = b"DTP\x1a"
TAPE_EXTENSIONS = (".dai",".bas",".bin",".tab")
TYPES = { 0x30:"BASIC",0x31:"machine code",0x32:"array" }

class TapeError(Exception):
    pass

def Checksum(data):
    c = 0x56
    for b in data:
        c ^= b
        c = ((c << 1) | (c >> 7)) & 255
    return c

# *******************************************************************************************
#
#                                       Records
#
# *******************************************************************************************

def ReadBlock(data,pos,where):                                                     # Returns (block, next position)
    if pos + 3 > len(data):
        raise TapeError("{0} : a block is cut short".format(where))
    length = (data[pos] << 8) | data[pos+1]
    if Checksum(data[pos:pos+2]) != data[pos+2]:
        raise TapeError("{0} : a block's length checksum is wrong".format(where))
    start = pos + 3
    if start + length + 1 > len(data):
        raise TapeError("{0} : a block is cut short".format(where))
    block = data[start:start+length]
    if Checksum(block) != data[start+length]:
        raise TapeError("{0} : a block's data checksum is wrong".format(where))
    return block,start + length + 1

class Record(object):
    def __init__(self,data,pos,where):
        self.start = pos
        self.type = data[pos]
        if self.type not in TYPES:
            raise TapeError("{0} : ${1:02X} is not a record's type".format(where,self.type))
        self.name,pos = ReadBlock(data,pos + 1,where)
        self.second,pos = ReadBlock(data,pos,where)
        self.third,pos = ReadBlock(data,pos,where)
        self.bytes = bytes(data[self.start:pos])

    def Name(self):
        return self.name.decode("latin-1")

    def Describe(self):
        text = "{0:<12} {1!r:<20} {2:>6} bytes".format(TYPES[self.type],self.Name(),len(self.bytes))
        if self.type == 0x31 and len(self.second) == 2:
            load = self.second[0] | (self.second[1] << 8)
            text += "  ${0:04X}-${1:04X}".format(load,load + len(self.third) - 1)
        return text

def Records(data,where):
    records,pos = [],0
    while pos < len(data):
        r = Record(data,pos,"{0}, record {1}".format(where,len(records) + 1))
        records.append(r)
        pos += len(r.bytes)
    return records

# *******************************************************************************************
#
#                                       Tapes
#
# *******************************************************************************************

def ReadTape(fileName):                                                            # Returns (header, records)
    data = open(fileName,"rb").read()
    header = []
    if data[:4] == MAGIC:
        if len(data) < 6:
            raise TapeError("{0} : the header is cut short".format(fileName))
        length = data[4] | (data[5] << 8)
        text = data[6:6+length].decode("utf-8")
        for line in text.split("\n"):
            if line.strip() != "":
                key,_,value = line.partition(":")
                header.append((key.strip(),value.strip()))
        data = data[6+length:]
    return header,Records(data,fileName)

def NameKey(name):                                                                 # The emulator's order (dai_tapeimage.c) :
    stem,ext = os.path.splitext(name)                                               # numbers by value, x before x-2.
    parts = re.findall(r"\d+|\D",stem.lower())
    return ([(0,int(p),"") if p.isdigit() else (1,0,p) for p in parts],ext.lower())

def TapeFiles(path):
    if os.path.isdir(path):
        names = sorted((n for n in os.listdir(path) if n.lower().endswith(TAPE_EXTENSIONS)),key = NameKey)
        if not names:
            raise TapeError("{0} : no tape files".format(path))
        return [os.path.join(path,n) for n in names]
    return [path]

def MakeTape(header,records):
    out = bytearray()
    if header:
        text = "".join("{0}: {1}\n".format(k,v) for k,v in header).encode("utf-8")
        if len(text) > 0xFFFF:
            raise TapeError("The header is too long")
        out += MAGIC + bytes([len(text) & 0xFF,len(text) >> 8]) + text
    for r in records:
        out += r.bytes
    return bytes(out)

# *******************************************************************************************
#
#                                       The commands
#
# *******************************************************************************************

def Make(args):
    if len(args) < 2:
        raise TapeError("usage : make <out.dtp> [-k key=value] ... <file or directory> ...")
    out,header,records = args[0],[],[]
    args = args[1:]
    while args:
        a = args.pop(0)
        if a == "-k" and args:
            key,eq,value = args.pop(0).partition("=")
            if not eq or key.strip() == "" or ":" in key or "\n" in value:
                raise TapeError("-k key=value")
            header.append((key.strip(),value.strip()))
        else:
            for f in TapeFiles(a):
                h,r = ReadTape(f)
                records += r
    if not records:
        raise TapeError("Nothing to put on the tape")
    open(out,"wb").write(MakeTape(header,records))

def List(args):
    for f in args:
        header,records = ReadTape(f)
        print(f)
        for k,v in header:
            print("    {0}: {1}".format(k,v))
        for i,r in enumerate(records):
            print("  {0:>3}  {1}".format(i + 1,r.Describe()))

def Split(args):
    if len(args) != 2:
        raise TapeError("usage : split <tape> <directory>")
    header,records = ReadTape(args[0])
    os.makedirs(args[1],exist_ok = True)
    base = os.path.splitext(os.path.basename(args[0]))[0]
    for i,r in enumerate(records):
        name = "{0}-{1}.dai".format(base,i + 1) if len(records) > 1 else base + ".dai"
        open(os.path.join(args[1],name),"wb").write(r.bytes)

def Set(args):
    if len(args) < 2:
        raise TapeError("usage : set <tape> key=value ... (key= removes it)")
    header,records = ReadTape(args[0])
    for a in args[1:]:
        key,eq,value = a.partition("=")
        key,value = key.strip(),value.strip()
        if not eq or key == "" or ":" in key or "\n" in value:
            raise TapeError("key=value")
        at = [i for i,(k,v) in enumerate(header) if k.lower() == key.lower()]
        if value == "":
            header = [h for i,h in enumerate(header) if i not in at]
        elif at:
            header[at[0]] = (key,value)
        else:
            header.append((key,value))
    open(args[0],"wb").write(MakeTape(header,records))

def main():
    commands = { "make":Make,"list":List,"split":Split,"set":Set }
    if len(sys.argv) < 2 or sys.argv[1] not in commands:
        sys.exit("python3 maketape.py make|list|split|set ...")
    try:
        commands[sys.argv[1]](sys.argv[2:])
    except (TapeError,OSError,UnicodeDecodeError) as e:
        sys.exit("Error : " + str(e))

if __name__ == "__main__":
    main()
