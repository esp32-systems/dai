#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      generate.py
#       Purpose :   Writes the 8080's instructions, and their names, from a description.
#       Date :      16th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 generate.py <include directory> <src directory>
#
#       Writes include/cpu_opcodes.h (the body of a switch : one case for each of the 256
#       opcodes, what it does in C and its cycles) and src/cpu_table.c (each opcode's
#       name, in Z80 mnemonics, and its length, for the disassembler ; and the S Z P flags of
#       each byte). Both are committed :
#       a build doesn't run this.
#
#       Every instruction is the 8080's, but named as the Z80 names it (ld a,(hl) not
#       MOV A,M), as everything in this project is. The cycles are the 8080's T-states
#       (Intel 8080 Microcomputer Systems User's Manual), not the Z80's : a conditional
#       call is 11 or 17, a conditional return 5 or 11, a conditional jump always 10.
#
#       The opcodes the 8080 doesn't document do what a real one does : $08 $10 $18 $20
#       $28 $30 $38 are nop, $CB is jp nn, $D9 is ret, $DD $ED $FD are call nn. Their names
#       have a * after them (nop*, jp* $1234), as a program using one is probably wrong.
#
#       The C uses the names in cpu_execute.h : _RD() _WR() read and write memory, _F8()
#       _F16() fetch from the instruction stream, CYC() adds cycles, and the _Add() _Sub()
#       ... functions there do the arithmetic and the flags.
#
# *******************************************************************************************
# *******************************************************************************************

import sys,os

REG = ["b","c","d","e","h","l","(hl)","a"]                                     # The 8080's register field
PAIR = ["bc","de","hl","sp"]                                                    # rp
PAIR2 = ["bc","de","hl","af"]                                                   # rp for push and pop
COND = ["nz","z","nc","c","po","pe","p","m"]
CONDC = ["!(cpu8080.f & CPU_F_Z)","(cpu8080.f & CPU_F_Z)","!(cpu8080.f & CPU_F_C)","(cpu8080.f & CPU_F_C)",
         "!(cpu8080.f & CPU_F_P)","(cpu8080.f & CPU_F_P)","!(cpu8080.f & CPU_F_S)","(cpu8080.f & CPU_F_S)"]
ALU = ["add a,{0}","adc a,{0}","sub {0}","sbc a,{0}","and {0}","xor {0}","or {0}","cp {0}"]
ALUC = ["_Add({0},0)","_Add({0},cpu8080.f & CPU_F_C)","_Sub({0},0)","_Sub({0},cpu8080.f & CPU_F_C)",
        "_And({0})","_Xor({0})","_Or({0})","_Compare({0})"]

def get8(r):                                                                    # Read register field r, in C
    return "_RD(_HL())" if r == 6 else "cpu8080." + REG[r]

def set8(r,value):                                                              # Write it
    return "_WR(_HL(),{0});".format(value) if r == 6 else "cpu8080.{0} = {1};".format(REG[r],value)

def getPair(p):
    return "cpu8080.sp" if p == 3 else "_{0}()".format(PAIR[p].upper())

def setPair(p,value):
    return "cpu8080.sp = {0};".format(value) if p == 3 else "_SET{0}({1});".format(PAIR[p].upper(),value)

# *******************************************************************************************
#
#                       Each opcode : (name, length, C code with its cycles)
#
# *******************************************************************************************

def describe(op):
    x,y,z = op >> 6,(op >> 3) & 7,op & 7
    p,q = y >> 1,y & 1
    if x == 0:
        if z == 0:
            return ("nop" if y == 0 else "nop*",1,"CYC(4);")
        if z == 1:
            if q == 0:
                return ("ld {0},{{nn}}".format(PAIR[p]),3,setPair(p,"_F16()") + "CYC(10);")
            return ("add hl,{0}".format(PAIR[p]),1,"_AddHL({0});CYC(10);".format(getPair(p)))
        if z == 2:
            table = [("ld (bc),a",1,"_WR(_BC(),cpu8080.a);CYC(7);"),
                     ("ld a,(bc)",1,"cpu8080.a = _RD(_BC());CYC(7);"),
                     ("ld (de),a",1,"_WR(_DE(),cpu8080.a);CYC(7);"),
                     ("ld a,(de)",1,"cpu8080.a = _RD(_DE());CYC(7);"),
                     ("ld ({nn}),hl",3,"{ uint16_t _a = _F16();_WR(_a,cpu8080.l);_WR((uint16_t)(_a + 1),cpu8080.h); } CYC(16);"),
                     ("ld hl,({nn})",3,"{ uint16_t _a = _F16();cpu8080.l = _RD(_a);cpu8080.h = _RD((uint16_t)(_a + 1)); } CYC(16);"),
                     ("ld ({nn}),a",3,"_WR(_F16(),cpu8080.a);CYC(13);"),
                     ("ld a,({nn})",3,"cpu8080.a = _RD(_F16());CYC(13);")]
            return table[p * 2 + q]
        if z == 3:
            if q == 0:
                return ("inc {0}".format(PAIR[p]),1,setPair(p,"(uint16_t)({0} + 1)".format(getPair(p))) + "CYC(5);")
            return ("dec {0}".format(PAIR[p]),1,setPair(p,"(uint16_t)({0} - 1)".format(getPair(p))) + "CYC(5);")
        if z == 4 or z == 5:
            name = ("inc " if z == 4 else "dec ") + REG[y]
            fn = "_Inc" if z == 4 else "_Dec"
            if y == 6:
                return (name,1,"{{ uint16_t _a = _HL();_WR(_a,{0}(_RD(_a))); }} CYC(10);".format(fn))
            return (name,1,"cpu8080.{0} = {1}(cpu8080.{0});CYC(5);".format(REG[y],fn))
        if z == 6:
            return ("ld {0},{{n}}".format(REG[y]),2,set8(y,"_F8()") + ("CYC(10);" if y == 6 else "CYC(7);"))
        table = [("rlca","_RotateLeftCircular();"),("rrca","_RotateRightCircular();"),
                 ("rla","_RotateLeft();"),("rra","_RotateRight();"),("daa","_DecimalAdjust();"),
                 ("cpl","cpu8080.a ^= 0xFF;"),("scf","cpu8080.f |= CPU_F_C;"),("ccf","cpu8080.f ^= CPU_F_C;")]
        return (table[y][0],1,table[y][1] + "CYC(4);")
    if x == 1:
        if op == 0x76:
            return ("halt",1,"cpu8080.halted = true;CYC(7);")
        cycles = 7 if (y == 6 or z == 6) else 5
        return ("ld {0},{1}".format(REG[y],REG[z]),1,set8(y,get8(z)) + "CYC({0});".format(cycles))
    if x == 2:
        return (ALU[y].format(REG[z]),1,ALUC[y].format(get8(z)) + ";CYC({0});".format(7 if z == 6 else 4))
    # x == 3
    if z == 0:
        return ("ret " + COND[y],1,"if ({0}) {{ cpu8080.pc = _Pop();CYC(11); }} else CYC(5);".format(CONDC[y]))
    if z == 1:
        if q == 0:
            if p == 3:
                return ("pop af",1,"{ uint16_t _v = _Pop();cpu8080.a = _v >> 8;cpu8080.f = (_v & 0xD5) | 0x02; } CYC(10);")
            return ("pop " + PAIR[p],1,setPair(p,"_Pop()") + "CYC(10);")
        table = [("ret","cpu8080.pc = _Pop();CYC(10);"),("ret*","cpu8080.pc = _Pop();CYC(10);"),
                 ("jp (hl)","cpu8080.pc = _HL();CYC(5);"),("ld sp,hl","cpu8080.sp = _HL();CYC(5);")]
        return (table[p][0],1,table[p][1])
    if z == 2:
        return ("jp {0},{{nn}}".format(COND[y]),3,"{{ uint16_t _a = _F16();if ({0}) cpu8080.pc = _a; }} CYC(10);".format(CONDC[y]))
    if z == 3:
        table = [("jp {nn}",3,"cpu8080.pc = _F16();CYC(10);"),
                 ("jp* {nn}",3,"cpu8080.pc = _F16();CYC(10);"),
                 ("out ({n}),a",2,"CPU_OUT(_F8(),cpu8080.a);CYC(10);"),
                 ("in a,({n})",2,"cpu8080.a = CPU_IN(_F8());CYC(10);"),
                 ("ex (sp),hl",1,"{ uint8_t _l = _RD(cpu8080.sp),_h = _RD((uint16_t)(cpu8080.sp + 1));"
                                 "_WR(cpu8080.sp,cpu8080.l);_WR((uint16_t)(cpu8080.sp + 1),cpu8080.h);"
                                 "cpu8080.l = _l;cpu8080.h = _h; } CYC(18);"),
                 ("ex de,hl",1,"{ uint8_t _t = cpu8080.d;cpu8080.d = cpu8080.h;cpu8080.h = _t;"
                               "_t = cpu8080.e;cpu8080.e = cpu8080.l;cpu8080.l = _t; } CYC(4);"),
                 ("di",1,"cpu8080.iff = false;CYC(4);"),
                 ("ei",1,"cpu8080.iff = true;cpu8080.eiPending = true;CYC(4);")]
        return table[y]
    if z == 4:
        return ("call {0},{{nn}}".format(COND[y]),3,
                "{{ uint16_t _a = _F16();if ({0}) {{ _Push(cpu8080.pc);cpu8080.pc = _a;CYC(17); }} else CYC(11); }}".format(CONDC[y]))
    if z == 5:
        if q == 0:
            if p == 3:
                return ("push af",1,"_Push((cpu8080.a << 8) | cpu8080.f);CYC(11);")
            return ("push " + PAIR[p],1,"_Push({0});CYC(11);".format(getPair(p)))
        return ("call {nn}" if p == 0 else "call* {nn}",3,"{ uint16_t _a = _F16();_Push(cpu8080.pc);cpu8080.pc = _a; } CYC(17);")
    if z == 6:
        return (ALU[y].format("{n}"),2,ALUC[y].format("_F8()") + ";CYC(7);")
    return ("rst ${0:02X}".format(y * 8),1,"_Push(cpu8080.pc);cpu8080.pc = 0x{0:02X};CYC(11);".format(y * 8))

# *******************************************************************************************
#
#                                       Writing them
#
# *******************************************************************************************

def header(name,purpose,comment):
    return ("{0}\n{0}\n{1}\n{1}      Name :      {2}\n{1}      Purpose :   {3}\n{1}      Date :      16th December 2026\n"
            "{1}      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai\n{1}\n{0}\n{0}\n{1}\n"
            "{1}      Made by scripts/generate.py : do not edit.\n{1}\n{0}\n{0}\n\n").format(comment + " " + "*" * 91,comment,name,purpose)

def main():
    if len(sys.argv) != 3:
        sys.exit("python3 generate.py <include directory> <src directory>")
    ops = [describe(op) for op in range(256)]
    with open(os.path.join(sys.argv[1],"cpu_opcodes.h"),"w") as f:
        f.write(header("cpu_opcodes.h","The 8080's opcodes, as the cases of a switch (cpu_execute.h).","//"))
        for op,(name,length,code) in enumerate(ops):
            f.write("case 0x{0:02X}:{1}// {2}\n    {3}\n    break;\n".format(op," " * 70,name.replace("{nn}","nn").replace("{n}","n"),code))
    with open(os.path.join(sys.argv[2],"cpu_table.c"),"w") as f:
        f.write(header("cpu_table.c","The 8080's opcodes : names (Z80 mnemonics) and lengths.","//"))
        f.write("#include \"cpu_module.h\"\n\n")
        f.write("//\n//      {n} is a byte, {nn} a word (low byte first), from the bytes after the opcode.\n//\n")
        f.write("const CPUOPCODEINFO cpuOpcodes[256] = {\n")
        for op,(name,length,code) in enumerate(ops):
            f.write("    {{ \"{0}\",{1} }},{2}// ${3:02X}\n".format(name,length," " * (24 - len(name)),op))
        f.write("};\n\n")
        f.write("//\n//      The S, Z and P flags (P set when the number of 1 bits is even) of each byte, with the 1.\n//\n")
        f.write("const uint8_t cpuFlagsSZP[256] = {\n")
        flags = [(b & 0x80) | (0x40 if b == 0 else 0) | (0x04 if bin(b).count("1") % 2 == 0 else 0) | 0x02 for b in range(256)]
        for i in range(0,256,16):
            f.write("    " + ",".join("0x{0:02X}".format(v) for v in flags[i:i+16]) + ",\n")
        f.write("};\n")

if __name__ == "__main__":
    main()
