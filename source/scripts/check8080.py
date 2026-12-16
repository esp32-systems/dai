#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      check8080.py
#       Purpose :   Refuse Z80 instructions the 8080 doesn't have, in assembler source.
#       Date :      16th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 check8080.py [-I <directory>] ... <file.asm> ...
#
#       The DAI's code is written in Z80 mnemonics and assembled by pasmo, which takes the
#       whole Z80 set. This reads the source (following include, from the including file's
#       directory, the directories given with -I, then the current one) and checks each
#       instruction against what the 8080 has, in Z80 mnemonics :
#
#           ld r,r' ld r,n ld rp,nn ld a,(bc)/(de) ld (bc)/(de),a ld a,(nn) ld (nn),a
#           ld hl,(nn) ld (nn),hl ld sp,hl
#           add adc sub sbc and xor or cp, with a register, (hl) or a number ; add hl,rp
#           inc dec, of a register, (hl) or a pair ; push pop bc de hl af
#           jp call (cc and not) jp (hl) ret (cc and not) rst ; ex de,hl ex (sp),hl
#           in a,(n) out (n),a ; nop halt di ei rlca rrca rla rra daa cpl scf ccf
#
#       So jr, djnz, ix and iy, the $CB and $ED instructions, exx and ex af,af' are refused.
#       Each is reported as file:line : the line. The exit status is 1 if any was found.
#
#       Conditional assembly is not followed : both sides are checked.
#
# *******************************************************************************************
# *******************************************************************************************

import sys,os,re

REG8 = { "a","b","c","d","e","h","l" }
PAIRS = { "bc","de","hl","sp" }
STACK_PAIRS = { "bc","de","hl","af" }
CONDITIONS = { "nz","z","nc","c","po","pe","p","m" }
NO_OPERANDS = { "nop","halt","di","ei","ret","rlca","rrca","rla","rra","daa","cpl","scf","ccf" }
ARITHMETIC = { "add","adc","sub","sbc","and","xor","or","cp" }
DIRECTIVES = { "db","dw","ds","defb","defw","defs","defm","org","equ","end","if","else","endif",
               "macro","endm","local","rept","endp","proc","public","defl","align","incbin" }
Z80_NAMES = { "ix","iy","ixh","ixl","iyh","iyl","i","r","af'" }

# *******************************************************************************************
#
#                       An operand's kind : r8 (hl) pair (bc) (de) (n) n
#
# *******************************************************************************************

def Kind(operand):
    o = operand.strip().lower()
    if o in REG8:
        return "r8"
    if o in PAIRS or o == "af":
        return o
    if o in Z80_NAMES:
        return "z80"
    m = re.match(r"^\((.*)\)$",o)
    if m:
        inside = m.group(1).strip()
        if inside in ("hl","bc","de","sp","c"):
            return "(" + inside + ")"
        if re.match(r"^i[xy]\b",inside):
            return "z80"
        return "(n)"
    return "n"

def Operands(text):                                                                # Split at commas outside quotes
    parts,current,quote,depth = [],"",None,0
    for ch in text:
        if quote:
            current += ch
            if ch == quote:
                quote = None
        elif ch in "\"'":
            quote = ch;current += ch
        elif ch == "(":
            depth += 1;current += ch
        elif ch == ")":
            depth -= 1;current += ch
        elif ch == "," and depth == 0:
            parts.append(current.strip());current = ""
        else:
            current += ch
    if current.strip() != "":
        parts.append(current.strip())
    return parts

def Is8080(mnemonic,operands):
    ops = [o.lower() for o in operands]
    kinds = [Kind(o) for o in operands]
    if "z80" in kinds:
        return False
    n = len(ops)
    r8 = lambda k : k in ("r8","(hl)")
    if mnemonic in NO_OPERANDS:
        if n == 0:
            return True
        return mnemonic == "ret" and n == 1 and ops[0] in CONDITIONS
    if mnemonic == "ld" and n == 2:
        a,b = kinds
        if r8(a) and r8(b):
            return not (a == "(hl)" and b == "(hl)")
        if r8(a) and b == "n":
            return True
        if a in PAIRS and b == "n":
            return True
        if ops[0] == "a" and b in ("(bc)","(de)","(n)"):
            return True
        if a in ("(bc)","(de)","(n)") and ops[1] == "a":
            return True
        if ops[0] == "hl" and b == "(n)":
            return True
        if a == "(n)" and ops[1] == "hl":
            return True
        return ops[0] == "sp" and ops[1] == "hl"
    if mnemonic in ARITHMETIC:
        if n == 2 and ops[0] == "a":
            ops,kinds,n = ops[1:],kinds[1:],1
        elif n == 2 and mnemonic == "add" and ops[0] == "hl":
            return kinds[1] in PAIRS
        if n == 1:
            return r8(kinds[0]) or kinds[0] == "n"
        return False
    if mnemonic in ("inc","dec"):
        return n == 1 and (r8(kinds[0]) or kinds[0] in PAIRS)
    if mnemonic in ("push","pop"):
        return n == 1 and ops[0] in STACK_PAIRS
    if mnemonic in ("jp","call"):
        if n == 1:
            return kinds[0] == "n" or (mnemonic == "jp" and kinds[0] == "(hl)")
        return n == 2 and ops[0] in CONDITIONS and kinds[1] == "n"
    if mnemonic == "rst":
        return n == 1 and kinds[0] == "n"
    if mnemonic == "ex":
        return n == 2 and ((ops[0] == "de" and ops[1] == "hl") or (ops[0] == "(sp)" and ops[1] == "hl"))
    if mnemonic == "in":
        return n == 2 and ops[0] == "a" and kinds[1] == "(n)"
    if mnemonic == "out":
        return n == 2 and kinds[0] == "(n)" and ops[1] == "a"
    return False

# *******************************************************************************************
#
#                                       Reading the source
#
# *******************************************************************************************

def StripComment(line):
    quote = None
    for i,ch in enumerate(line):
        if quote:
            if ch == quote:
                quote = None
        elif ch in "\"'":
            if ch == "'" and line[max(0,i-2):i+1].lower() == "af'":             # ex af,af'
                continue
            quote = ch
        elif ch == ";":
            return line[:i]
    return line

class Checker(object):
    def __init__(self,includes):
        self.includes = includes
        self.errors = 0
        self.seen = set()

    def Find(self,name,fromFile):
        for d in [os.path.dirname(fromFile)] + self.includes + ["."]:
            path = os.path.join(d,name)
            if os.path.isfile(path):
                return path
        return None

    def Check(self,fileName):
        real = os.path.realpath(fileName)
        if real in self.seen:
            return
        self.seen.add(real)
        for number,line in enumerate(open(fileName,encoding = "latin-1"),1):
            text = StripComment(line.rstrip("\r\n"))
            if text.strip() == "":
                continue
            if not text[0].isspace():                                           # A label first
                parts = text.split(None,1)
                text = parts[1] if len(parts) > 1 else ""
            text = text.strip()
            m = re.match(r"^[A-Za-z_.][\w.]*:\s*(.*)$",text)                    # label: instruction
            if m:
                text = m.group(1)
            if text == "":
                continue
            parts = text.split(None,1)
            mnemonic = parts[0].lower()
            rest = parts[1] if len(parts) > 1 else ""
            if mnemonic == "include":
                name = rest.strip().strip("\"'")
                path = self.Find(name,fileName)
                if path is None:
                    self.Report(fileName,number,line,"can't find " + name)
                else:
                    self.Check(path)
                continue
            if mnemonic in DIRECTIVES or rest.lower().split(None,1)[:1] in (["equ"],["defl"],["macro"]):
                continue
            if not Is8080(mnemonic,Operands(rest)):
                self.Report(fileName,number,line,"not an 8080 instruction")

    def Report(self,fileName,number,line,why):
        print("{0}:{1} : {2} : {3}".format(fileName,number,why,line.strip()))
        self.errors += 1

def main():
    args = sys.argv[1:]
    includes,files = [],[]
    while args:
        a = args.pop(0)
        if a == "-I" and args:
            includes.append(args.pop(0))
        elif a.startswith("-I") and len(a) > 2:
            includes.append(a[2:])
        else:
            files.append(a)
    if not files:
        sys.exit("python3 check8080.py [-I <directory>] ... <file.asm> ...")
    checker = Checker(includes)
    for f in files:
        checker.Check(f)
    sys.exit(1 if checker.errors else 0)

if __name__ == "__main__":
    main()
