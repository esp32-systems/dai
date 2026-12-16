// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_opcodes.h
//      Purpose :   The 8080's opcodes, as the cases of a switch (cpu_execute.h).
//      Date :      16th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Made by scripts/generate.py : do not edit.
//
// *******************************************************************************************
// *******************************************************************************************

case 0x00:                                                                      // nop
    CYC(4);
    break;
case 0x01:                                                                      // ld bc,nn
    _SETBC(_F16());CYC(10);
    break;
case 0x02:                                                                      // ld (bc),a
    _WR(_BC(),cpu8080.a);CYC(7);
    break;
case 0x03:                                                                      // inc bc
    _SETBC((uint16_t)(_BC() + 1));CYC(5);
    break;
case 0x04:                                                                      // inc b
    cpu8080.b = _Inc(cpu8080.b);CYC(5);
    break;
case 0x05:                                                                      // dec b
    cpu8080.b = _Dec(cpu8080.b);CYC(5);
    break;
case 0x06:                                                                      // ld b,n
    cpu8080.b = _F8();CYC(7);
    break;
case 0x07:                                                                      // rlca
    _RotateLeftCircular();CYC(4);
    break;
case 0x08:                                                                      // nop*
    CYC(4);
    break;
case 0x09:                                                                      // add hl,bc
    _AddHL(_BC());CYC(10);
    break;
case 0x0A:                                                                      // ld a,(bc)
    cpu8080.a = _RD(_BC());CYC(7);
    break;
case 0x0B:                                                                      // dec bc
    _SETBC((uint16_t)(_BC() - 1));CYC(5);
    break;
case 0x0C:                                                                      // inc c
    cpu8080.c = _Inc(cpu8080.c);CYC(5);
    break;
case 0x0D:                                                                      // dec c
    cpu8080.c = _Dec(cpu8080.c);CYC(5);
    break;
case 0x0E:                                                                      // ld c,n
    cpu8080.c = _F8();CYC(7);
    break;
case 0x0F:                                                                      // rrca
    _RotateRightCircular();CYC(4);
    break;
case 0x10:                                                                      // nop*
    CYC(4);
    break;
case 0x11:                                                                      // ld de,nn
    _SETDE(_F16());CYC(10);
    break;
case 0x12:                                                                      // ld (de),a
    _WR(_DE(),cpu8080.a);CYC(7);
    break;
case 0x13:                                                                      // inc de
    _SETDE((uint16_t)(_DE() + 1));CYC(5);
    break;
case 0x14:                                                                      // inc d
    cpu8080.d = _Inc(cpu8080.d);CYC(5);
    break;
case 0x15:                                                                      // dec d
    cpu8080.d = _Dec(cpu8080.d);CYC(5);
    break;
case 0x16:                                                                      // ld d,n
    cpu8080.d = _F8();CYC(7);
    break;
case 0x17:                                                                      // rla
    _RotateLeft();CYC(4);
    break;
case 0x18:                                                                      // nop*
    CYC(4);
    break;
case 0x19:                                                                      // add hl,de
    _AddHL(_DE());CYC(10);
    break;
case 0x1A:                                                                      // ld a,(de)
    cpu8080.a = _RD(_DE());CYC(7);
    break;
case 0x1B:                                                                      // dec de
    _SETDE((uint16_t)(_DE() - 1));CYC(5);
    break;
case 0x1C:                                                                      // inc e
    cpu8080.e = _Inc(cpu8080.e);CYC(5);
    break;
case 0x1D:                                                                      // dec e
    cpu8080.e = _Dec(cpu8080.e);CYC(5);
    break;
case 0x1E:                                                                      // ld e,n
    cpu8080.e = _F8();CYC(7);
    break;
case 0x1F:                                                                      // rra
    _RotateRight();CYC(4);
    break;
case 0x20:                                                                      // nop*
    CYC(4);
    break;
case 0x21:                                                                      // ld hl,nn
    _SETHL(_F16());CYC(10);
    break;
case 0x22:                                                                      // ld (nn),hl
    { uint16_t _a = _F16();_WR(_a,cpu8080.l);_WR((uint16_t)(_a + 1),cpu8080.h); } CYC(16);
    break;
case 0x23:                                                                      // inc hl
    _SETHL((uint16_t)(_HL() + 1));CYC(5);
    break;
case 0x24:                                                                      // inc h
    cpu8080.h = _Inc(cpu8080.h);CYC(5);
    break;
case 0x25:                                                                      // dec h
    cpu8080.h = _Dec(cpu8080.h);CYC(5);
    break;
case 0x26:                                                                      // ld h,n
    cpu8080.h = _F8();CYC(7);
    break;
case 0x27:                                                                      // daa
    _DecimalAdjust();CYC(4);
    break;
case 0x28:                                                                      // nop*
    CYC(4);
    break;
case 0x29:                                                                      // add hl,hl
    _AddHL(_HL());CYC(10);
    break;
case 0x2A:                                                                      // ld hl,(nn)
    { uint16_t _a = _F16();cpu8080.l = _RD(_a);cpu8080.h = _RD((uint16_t)(_a + 1)); } CYC(16);
    break;
case 0x2B:                                                                      // dec hl
    _SETHL((uint16_t)(_HL() - 1));CYC(5);
    break;
case 0x2C:                                                                      // inc l
    cpu8080.l = _Inc(cpu8080.l);CYC(5);
    break;
case 0x2D:                                                                      // dec l
    cpu8080.l = _Dec(cpu8080.l);CYC(5);
    break;
case 0x2E:                                                                      // ld l,n
    cpu8080.l = _F8();CYC(7);
    break;
case 0x2F:                                                                      // cpl
    cpu8080.a ^= 0xFF;CYC(4);
    break;
case 0x30:                                                                      // nop*
    CYC(4);
    break;
case 0x31:                                                                      // ld sp,nn
    cpu8080.sp = _F16();CYC(10);
    break;
case 0x32:                                                                      // ld (nn),a
    _WR(_F16(),cpu8080.a);CYC(13);
    break;
case 0x33:                                                                      // inc sp
    cpu8080.sp = (uint16_t)(cpu8080.sp + 1);CYC(5);
    break;
case 0x34:                                                                      // inc (hl)
    { uint16_t _a = _HL();_WR(_a,_Inc(_RD(_a))); } CYC(10);
    break;
case 0x35:                                                                      // dec (hl)
    { uint16_t _a = _HL();_WR(_a,_Dec(_RD(_a))); } CYC(10);
    break;
case 0x36:                                                                      // ld (hl),n
    _WR(_HL(),_F8());CYC(10);
    break;
case 0x37:                                                                      // scf
    cpu8080.f |= CPU_F_C;CYC(4);
    break;
case 0x38:                                                                      // nop*
    CYC(4);
    break;
case 0x39:                                                                      // add hl,sp
    _AddHL(cpu8080.sp);CYC(10);
    break;
case 0x3A:                                                                      // ld a,(nn)
    cpu8080.a = _RD(_F16());CYC(13);
    break;
case 0x3B:                                                                      // dec sp
    cpu8080.sp = (uint16_t)(cpu8080.sp - 1);CYC(5);
    break;
case 0x3C:                                                                      // inc a
    cpu8080.a = _Inc(cpu8080.a);CYC(5);
    break;
case 0x3D:                                                                      // dec a
    cpu8080.a = _Dec(cpu8080.a);CYC(5);
    break;
case 0x3E:                                                                      // ld a,n
    cpu8080.a = _F8();CYC(7);
    break;
case 0x3F:                                                                      // ccf
    cpu8080.f ^= CPU_F_C;CYC(4);
    break;
case 0x40:                                                                      // ld b,b
    cpu8080.b = cpu8080.b;CYC(5);
    break;
case 0x41:                                                                      // ld b,c
    cpu8080.b = cpu8080.c;CYC(5);
    break;
case 0x42:                                                                      // ld b,d
    cpu8080.b = cpu8080.d;CYC(5);
    break;
case 0x43:                                                                      // ld b,e
    cpu8080.b = cpu8080.e;CYC(5);
    break;
case 0x44:                                                                      // ld b,h
    cpu8080.b = cpu8080.h;CYC(5);
    break;
case 0x45:                                                                      // ld b,l
    cpu8080.b = cpu8080.l;CYC(5);
    break;
case 0x46:                                                                      // ld b,(hl)
    cpu8080.b = _RD(_HL());CYC(7);
    break;
case 0x47:                                                                      // ld b,a
    cpu8080.b = cpu8080.a;CYC(5);
    break;
case 0x48:                                                                      // ld c,b
    cpu8080.c = cpu8080.b;CYC(5);
    break;
case 0x49:                                                                      // ld c,c
    cpu8080.c = cpu8080.c;CYC(5);
    break;
case 0x4A:                                                                      // ld c,d
    cpu8080.c = cpu8080.d;CYC(5);
    break;
case 0x4B:                                                                      // ld c,e
    cpu8080.c = cpu8080.e;CYC(5);
    break;
case 0x4C:                                                                      // ld c,h
    cpu8080.c = cpu8080.h;CYC(5);
    break;
case 0x4D:                                                                      // ld c,l
    cpu8080.c = cpu8080.l;CYC(5);
    break;
case 0x4E:                                                                      // ld c,(hl)
    cpu8080.c = _RD(_HL());CYC(7);
    break;
case 0x4F:                                                                      // ld c,a
    cpu8080.c = cpu8080.a;CYC(5);
    break;
case 0x50:                                                                      // ld d,b
    cpu8080.d = cpu8080.b;CYC(5);
    break;
case 0x51:                                                                      // ld d,c
    cpu8080.d = cpu8080.c;CYC(5);
    break;
case 0x52:                                                                      // ld d,d
    cpu8080.d = cpu8080.d;CYC(5);
    break;
case 0x53:                                                                      // ld d,e
    cpu8080.d = cpu8080.e;CYC(5);
    break;
case 0x54:                                                                      // ld d,h
    cpu8080.d = cpu8080.h;CYC(5);
    break;
case 0x55:                                                                      // ld d,l
    cpu8080.d = cpu8080.l;CYC(5);
    break;
case 0x56:                                                                      // ld d,(hl)
    cpu8080.d = _RD(_HL());CYC(7);
    break;
case 0x57:                                                                      // ld d,a
    cpu8080.d = cpu8080.a;CYC(5);
    break;
case 0x58:                                                                      // ld e,b
    cpu8080.e = cpu8080.b;CYC(5);
    break;
case 0x59:                                                                      // ld e,c
    cpu8080.e = cpu8080.c;CYC(5);
    break;
case 0x5A:                                                                      // ld e,d
    cpu8080.e = cpu8080.d;CYC(5);
    break;
case 0x5B:                                                                      // ld e,e
    cpu8080.e = cpu8080.e;CYC(5);
    break;
case 0x5C:                                                                      // ld e,h
    cpu8080.e = cpu8080.h;CYC(5);
    break;
case 0x5D:                                                                      // ld e,l
    cpu8080.e = cpu8080.l;CYC(5);
    break;
case 0x5E:                                                                      // ld e,(hl)
    cpu8080.e = _RD(_HL());CYC(7);
    break;
case 0x5F:                                                                      // ld e,a
    cpu8080.e = cpu8080.a;CYC(5);
    break;
case 0x60:                                                                      // ld h,b
    cpu8080.h = cpu8080.b;CYC(5);
    break;
case 0x61:                                                                      // ld h,c
    cpu8080.h = cpu8080.c;CYC(5);
    break;
case 0x62:                                                                      // ld h,d
    cpu8080.h = cpu8080.d;CYC(5);
    break;
case 0x63:                                                                      // ld h,e
    cpu8080.h = cpu8080.e;CYC(5);
    break;
case 0x64:                                                                      // ld h,h
    cpu8080.h = cpu8080.h;CYC(5);
    break;
case 0x65:                                                                      // ld h,l
    cpu8080.h = cpu8080.l;CYC(5);
    break;
case 0x66:                                                                      // ld h,(hl)
    cpu8080.h = _RD(_HL());CYC(7);
    break;
case 0x67:                                                                      // ld h,a
    cpu8080.h = cpu8080.a;CYC(5);
    break;
case 0x68:                                                                      // ld l,b
    cpu8080.l = cpu8080.b;CYC(5);
    break;
case 0x69:                                                                      // ld l,c
    cpu8080.l = cpu8080.c;CYC(5);
    break;
case 0x6A:                                                                      // ld l,d
    cpu8080.l = cpu8080.d;CYC(5);
    break;
case 0x6B:                                                                      // ld l,e
    cpu8080.l = cpu8080.e;CYC(5);
    break;
case 0x6C:                                                                      // ld l,h
    cpu8080.l = cpu8080.h;CYC(5);
    break;
case 0x6D:                                                                      // ld l,l
    cpu8080.l = cpu8080.l;CYC(5);
    break;
case 0x6E:                                                                      // ld l,(hl)
    cpu8080.l = _RD(_HL());CYC(7);
    break;
case 0x6F:                                                                      // ld l,a
    cpu8080.l = cpu8080.a;CYC(5);
    break;
case 0x70:                                                                      // ld (hl),b
    _WR(_HL(),cpu8080.b);CYC(7);
    break;
case 0x71:                                                                      // ld (hl),c
    _WR(_HL(),cpu8080.c);CYC(7);
    break;
case 0x72:                                                                      // ld (hl),d
    _WR(_HL(),cpu8080.d);CYC(7);
    break;
case 0x73:                                                                      // ld (hl),e
    _WR(_HL(),cpu8080.e);CYC(7);
    break;
case 0x74:                                                                      // ld (hl),h
    _WR(_HL(),cpu8080.h);CYC(7);
    break;
case 0x75:                                                                      // ld (hl),l
    _WR(_HL(),cpu8080.l);CYC(7);
    break;
case 0x76:                                                                      // halt
    cpu8080.halted = true;CYC(7);
    break;
case 0x77:                                                                      // ld (hl),a
    _WR(_HL(),cpu8080.a);CYC(7);
    break;
case 0x78:                                                                      // ld a,b
    cpu8080.a = cpu8080.b;CYC(5);
    break;
case 0x79:                                                                      // ld a,c
    cpu8080.a = cpu8080.c;CYC(5);
    break;
case 0x7A:                                                                      // ld a,d
    cpu8080.a = cpu8080.d;CYC(5);
    break;
case 0x7B:                                                                      // ld a,e
    cpu8080.a = cpu8080.e;CYC(5);
    break;
case 0x7C:                                                                      // ld a,h
    cpu8080.a = cpu8080.h;CYC(5);
    break;
case 0x7D:                                                                      // ld a,l
    cpu8080.a = cpu8080.l;CYC(5);
    break;
case 0x7E:                                                                      // ld a,(hl)
    cpu8080.a = _RD(_HL());CYC(7);
    break;
case 0x7F:                                                                      // ld a,a
    cpu8080.a = cpu8080.a;CYC(5);
    break;
case 0x80:                                                                      // add a,b
    _Add(cpu8080.b,0);CYC(4);
    break;
case 0x81:                                                                      // add a,c
    _Add(cpu8080.c,0);CYC(4);
    break;
case 0x82:                                                                      // add a,d
    _Add(cpu8080.d,0);CYC(4);
    break;
case 0x83:                                                                      // add a,e
    _Add(cpu8080.e,0);CYC(4);
    break;
case 0x84:                                                                      // add a,h
    _Add(cpu8080.h,0);CYC(4);
    break;
case 0x85:                                                                      // add a,l
    _Add(cpu8080.l,0);CYC(4);
    break;
case 0x86:                                                                      // add a,(hl)
    _Add(_RD(_HL()),0);CYC(7);
    break;
case 0x87:                                                                      // add a,a
    _Add(cpu8080.a,0);CYC(4);
    break;
case 0x88:                                                                      // adc a,b
    _Add(cpu8080.b,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x89:                                                                      // adc a,c
    _Add(cpu8080.c,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x8A:                                                                      // adc a,d
    _Add(cpu8080.d,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x8B:                                                                      // adc a,e
    _Add(cpu8080.e,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x8C:                                                                      // adc a,h
    _Add(cpu8080.h,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x8D:                                                                      // adc a,l
    _Add(cpu8080.l,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x8E:                                                                      // adc a,(hl)
    _Add(_RD(_HL()),cpu8080.f & CPU_F_C);CYC(7);
    break;
case 0x8F:                                                                      // adc a,a
    _Add(cpu8080.a,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x90:                                                                      // sub b
    _Sub(cpu8080.b,0);CYC(4);
    break;
case 0x91:                                                                      // sub c
    _Sub(cpu8080.c,0);CYC(4);
    break;
case 0x92:                                                                      // sub d
    _Sub(cpu8080.d,0);CYC(4);
    break;
case 0x93:                                                                      // sub e
    _Sub(cpu8080.e,0);CYC(4);
    break;
case 0x94:                                                                      // sub h
    _Sub(cpu8080.h,0);CYC(4);
    break;
case 0x95:                                                                      // sub l
    _Sub(cpu8080.l,0);CYC(4);
    break;
case 0x96:                                                                      // sub (hl)
    _Sub(_RD(_HL()),0);CYC(7);
    break;
case 0x97:                                                                      // sub a
    _Sub(cpu8080.a,0);CYC(4);
    break;
case 0x98:                                                                      // sbc a,b
    _Sub(cpu8080.b,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x99:                                                                      // sbc a,c
    _Sub(cpu8080.c,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x9A:                                                                      // sbc a,d
    _Sub(cpu8080.d,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x9B:                                                                      // sbc a,e
    _Sub(cpu8080.e,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x9C:                                                                      // sbc a,h
    _Sub(cpu8080.h,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x9D:                                                                      // sbc a,l
    _Sub(cpu8080.l,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0x9E:                                                                      // sbc a,(hl)
    _Sub(_RD(_HL()),cpu8080.f & CPU_F_C);CYC(7);
    break;
case 0x9F:                                                                      // sbc a,a
    _Sub(cpu8080.a,cpu8080.f & CPU_F_C);CYC(4);
    break;
case 0xA0:                                                                      // and b
    _And(cpu8080.b);CYC(4);
    break;
case 0xA1:                                                                      // and c
    _And(cpu8080.c);CYC(4);
    break;
case 0xA2:                                                                      // and d
    _And(cpu8080.d);CYC(4);
    break;
case 0xA3:                                                                      // and e
    _And(cpu8080.e);CYC(4);
    break;
case 0xA4:                                                                      // and h
    _And(cpu8080.h);CYC(4);
    break;
case 0xA5:                                                                      // and l
    _And(cpu8080.l);CYC(4);
    break;
case 0xA6:                                                                      // and (hl)
    _And(_RD(_HL()));CYC(7);
    break;
case 0xA7:                                                                      // and a
    _And(cpu8080.a);CYC(4);
    break;
case 0xA8:                                                                      // xor b
    _Xor(cpu8080.b);CYC(4);
    break;
case 0xA9:                                                                      // xor c
    _Xor(cpu8080.c);CYC(4);
    break;
case 0xAA:                                                                      // xor d
    _Xor(cpu8080.d);CYC(4);
    break;
case 0xAB:                                                                      // xor e
    _Xor(cpu8080.e);CYC(4);
    break;
case 0xAC:                                                                      // xor h
    _Xor(cpu8080.h);CYC(4);
    break;
case 0xAD:                                                                      // xor l
    _Xor(cpu8080.l);CYC(4);
    break;
case 0xAE:                                                                      // xor (hl)
    _Xor(_RD(_HL()));CYC(7);
    break;
case 0xAF:                                                                      // xor a
    _Xor(cpu8080.a);CYC(4);
    break;
case 0xB0:                                                                      // or b
    _Or(cpu8080.b);CYC(4);
    break;
case 0xB1:                                                                      // or c
    _Or(cpu8080.c);CYC(4);
    break;
case 0xB2:                                                                      // or d
    _Or(cpu8080.d);CYC(4);
    break;
case 0xB3:                                                                      // or e
    _Or(cpu8080.e);CYC(4);
    break;
case 0xB4:                                                                      // or h
    _Or(cpu8080.h);CYC(4);
    break;
case 0xB5:                                                                      // or l
    _Or(cpu8080.l);CYC(4);
    break;
case 0xB6:                                                                      // or (hl)
    _Or(_RD(_HL()));CYC(7);
    break;
case 0xB7:                                                                      // or a
    _Or(cpu8080.a);CYC(4);
    break;
case 0xB8:                                                                      // cp b
    _Compare(cpu8080.b);CYC(4);
    break;
case 0xB9:                                                                      // cp c
    _Compare(cpu8080.c);CYC(4);
    break;
case 0xBA:                                                                      // cp d
    _Compare(cpu8080.d);CYC(4);
    break;
case 0xBB:                                                                      // cp e
    _Compare(cpu8080.e);CYC(4);
    break;
case 0xBC:                                                                      // cp h
    _Compare(cpu8080.h);CYC(4);
    break;
case 0xBD:                                                                      // cp l
    _Compare(cpu8080.l);CYC(4);
    break;
case 0xBE:                                                                      // cp (hl)
    _Compare(_RD(_HL()));CYC(7);
    break;
case 0xBF:                                                                      // cp a
    _Compare(cpu8080.a);CYC(4);
    break;
case 0xC0:                                                                      // ret nz
    if (!(cpu8080.f & CPU_F_Z)) { cpu8080.pc = _Pop();CYC(11); } else CYC(5);
    break;
case 0xC1:                                                                      // pop bc
    _SETBC(_Pop());CYC(10);
    break;
case 0xC2:                                                                      // jp nz,nn
    { uint16_t _a = _F16();if (!(cpu8080.f & CPU_F_Z)) cpu8080.pc = _a; } CYC(10);
    break;
case 0xC3:                                                                      // jp nn
    cpu8080.pc = _F16();CYC(10);
    break;
case 0xC4:                                                                      // call nz,nn
    { uint16_t _a = _F16();if (!(cpu8080.f & CPU_F_Z)) { _Push(cpu8080.pc);cpu8080.pc = _a;CYC(17); } else CYC(11); }
    break;
case 0xC5:                                                                      // push bc
    _Push(_BC());CYC(11);
    break;
case 0xC6:                                                                      // add a,n
    _Add(_F8(),0);CYC(7);
    break;
case 0xC7:                                                                      // rst $00
    _Push(cpu8080.pc);cpu8080.pc = 0x00;CYC(11);
    break;
case 0xC8:                                                                      // ret z
    if ((cpu8080.f & CPU_F_Z)) { cpu8080.pc = _Pop();CYC(11); } else CYC(5);
    break;
case 0xC9:                                                                      // ret
    cpu8080.pc = _Pop();CYC(10);
    break;
case 0xCA:                                                                      // jp z,nn
    { uint16_t _a = _F16();if ((cpu8080.f & CPU_F_Z)) cpu8080.pc = _a; } CYC(10);
    break;
case 0xCB:                                                                      // jp* nn
    cpu8080.pc = _F16();CYC(10);
    break;
case 0xCC:                                                                      // call z,nn
    { uint16_t _a = _F16();if ((cpu8080.f & CPU_F_Z)) { _Push(cpu8080.pc);cpu8080.pc = _a;CYC(17); } else CYC(11); }
    break;
case 0xCD:                                                                      // call nn
    { uint16_t _a = _F16();_Push(cpu8080.pc);cpu8080.pc = _a; } CYC(17);
    break;
case 0xCE:                                                                      // adc a,n
    _Add(_F8(),cpu8080.f & CPU_F_C);CYC(7);
    break;
case 0xCF:                                                                      // rst $08
    _Push(cpu8080.pc);cpu8080.pc = 0x08;CYC(11);
    break;
case 0xD0:                                                                      // ret nc
    if (!(cpu8080.f & CPU_F_C)) { cpu8080.pc = _Pop();CYC(11); } else CYC(5);
    break;
case 0xD1:                                                                      // pop de
    _SETDE(_Pop());CYC(10);
    break;
case 0xD2:                                                                      // jp nc,nn
    { uint16_t _a = _F16();if (!(cpu8080.f & CPU_F_C)) cpu8080.pc = _a; } CYC(10);
    break;
case 0xD3:                                                                      // out (n),a
    CPU_OUT(_F8(),cpu8080.a);CYC(10);
    break;
case 0xD4:                                                                      // call nc,nn
    { uint16_t _a = _F16();if (!(cpu8080.f & CPU_F_C)) { _Push(cpu8080.pc);cpu8080.pc = _a;CYC(17); } else CYC(11); }
    break;
case 0xD5:                                                                      // push de
    _Push(_DE());CYC(11);
    break;
case 0xD6:                                                                      // sub n
    _Sub(_F8(),0);CYC(7);
    break;
case 0xD7:                                                                      // rst $10
    _Push(cpu8080.pc);cpu8080.pc = 0x10;CYC(11);
    break;
case 0xD8:                                                                      // ret c
    if ((cpu8080.f & CPU_F_C)) { cpu8080.pc = _Pop();CYC(11); } else CYC(5);
    break;
case 0xD9:                                                                      // ret*
    cpu8080.pc = _Pop();CYC(10);
    break;
case 0xDA:                                                                      // jp c,nn
    { uint16_t _a = _F16();if ((cpu8080.f & CPU_F_C)) cpu8080.pc = _a; } CYC(10);
    break;
case 0xDB:                                                                      // in a,(n)
    cpu8080.a = CPU_IN(_F8());CYC(10);
    break;
case 0xDC:                                                                      // call c,nn
    { uint16_t _a = _F16();if ((cpu8080.f & CPU_F_C)) { _Push(cpu8080.pc);cpu8080.pc = _a;CYC(17); } else CYC(11); }
    break;
case 0xDD:                                                                      // call* nn
    { uint16_t _a = _F16();_Push(cpu8080.pc);cpu8080.pc = _a; } CYC(17);
    break;
case 0xDE:                                                                      // sbc a,n
    _Sub(_F8(),cpu8080.f & CPU_F_C);CYC(7);
    break;
case 0xDF:                                                                      // rst $18
    _Push(cpu8080.pc);cpu8080.pc = 0x18;CYC(11);
    break;
case 0xE0:                                                                      // ret po
    if (!(cpu8080.f & CPU_F_P)) { cpu8080.pc = _Pop();CYC(11); } else CYC(5);
    break;
case 0xE1:                                                                      // pop hl
    _SETHL(_Pop());CYC(10);
    break;
case 0xE2:                                                                      // jp po,nn
    { uint16_t _a = _F16();if (!(cpu8080.f & CPU_F_P)) cpu8080.pc = _a; } CYC(10);
    break;
case 0xE3:                                                                      // ex (sp),hl
    { uint8_t _l = _RD(cpu8080.sp),_h = _RD((uint16_t)(cpu8080.sp + 1));_WR(cpu8080.sp,cpu8080.l);_WR((uint16_t)(cpu8080.sp + 1),cpu8080.h);cpu8080.l = _l;cpu8080.h = _h; } CYC(18);
    break;
case 0xE4:                                                                      // call po,nn
    { uint16_t _a = _F16();if (!(cpu8080.f & CPU_F_P)) { _Push(cpu8080.pc);cpu8080.pc = _a;CYC(17); } else CYC(11); }
    break;
case 0xE5:                                                                      // push hl
    _Push(_HL());CYC(11);
    break;
case 0xE6:                                                                      // and n
    _And(_F8());CYC(7);
    break;
case 0xE7:                                                                      // rst $20
    _Push(cpu8080.pc);cpu8080.pc = 0x20;CYC(11);
    break;
case 0xE8:                                                                      // ret pe
    if ((cpu8080.f & CPU_F_P)) { cpu8080.pc = _Pop();CYC(11); } else CYC(5);
    break;
case 0xE9:                                                                      // jp (hl)
    cpu8080.pc = _HL();CYC(5);
    break;
case 0xEA:                                                                      // jp pe,nn
    { uint16_t _a = _F16();if ((cpu8080.f & CPU_F_P)) cpu8080.pc = _a; } CYC(10);
    break;
case 0xEB:                                                                      // ex de,hl
    { uint8_t _t = cpu8080.d;cpu8080.d = cpu8080.h;cpu8080.h = _t;_t = cpu8080.e;cpu8080.e = cpu8080.l;cpu8080.l = _t; } CYC(4);
    break;
case 0xEC:                                                                      // call pe,nn
    { uint16_t _a = _F16();if ((cpu8080.f & CPU_F_P)) { _Push(cpu8080.pc);cpu8080.pc = _a;CYC(17); } else CYC(11); }
    break;
case 0xED:                                                                      // call* nn
    { uint16_t _a = _F16();_Push(cpu8080.pc);cpu8080.pc = _a; } CYC(17);
    break;
case 0xEE:                                                                      // xor n
    _Xor(_F8());CYC(7);
    break;
case 0xEF:                                                                      // rst $28
    _Push(cpu8080.pc);cpu8080.pc = 0x28;CYC(11);
    break;
case 0xF0:                                                                      // ret p
    if (!(cpu8080.f & CPU_F_S)) { cpu8080.pc = _Pop();CYC(11); } else CYC(5);
    break;
case 0xF1:                                                                      // pop af
    { uint16_t _v = _Pop();cpu8080.a = _v >> 8;cpu8080.f = (_v & 0xD5) | 0x02; } CYC(10);
    break;
case 0xF2:                                                                      // jp p,nn
    { uint16_t _a = _F16();if (!(cpu8080.f & CPU_F_S)) cpu8080.pc = _a; } CYC(10);
    break;
case 0xF3:                                                                      // di
    cpu8080.iff = false;CYC(4);
    break;
case 0xF4:                                                                      // call p,nn
    { uint16_t _a = _F16();if (!(cpu8080.f & CPU_F_S)) { _Push(cpu8080.pc);cpu8080.pc = _a;CYC(17); } else CYC(11); }
    break;
case 0xF5:                                                                      // push af
    _Push((cpu8080.a << 8) | cpu8080.f);CYC(11);
    break;
case 0xF6:                                                                      // or n
    _Or(_F8());CYC(7);
    break;
case 0xF7:                                                                      // rst $30
    _Push(cpu8080.pc);cpu8080.pc = 0x30;CYC(11);
    break;
case 0xF8:                                                                      // ret m
    if ((cpu8080.f & CPU_F_S)) { cpu8080.pc = _Pop();CYC(11); } else CYC(5);
    break;
case 0xF9:                                                                      // ld sp,hl
    cpu8080.sp = _HL();CYC(5);
    break;
case 0xFA:                                                                      // jp m,nn
    { uint16_t _a = _F16();if ((cpu8080.f & CPU_F_S)) cpu8080.pc = _a; } CYC(10);
    break;
case 0xFB:                                                                      // ei
    cpu8080.iff = true;cpu8080.eiPending = true;CYC(4);
    break;
case 0xFC:                                                                      // call m,nn
    { uint16_t _a = _F16();if ((cpu8080.f & CPU_F_S)) { _Push(cpu8080.pc);cpu8080.pc = _a;CYC(17); } else CYC(11); }
    break;
case 0xFD:                                                                      // call* nn
    { uint16_t _a = _F16();_Push(cpu8080.pc);cpu8080.pc = _a; } CYC(17);
    break;
case 0xFE:                                                                      // cp n
    _Compare(_F8());CYC(7);
    break;
case 0xFF:                                                                      // rst $38
    _Push(cpu8080.pc);cpu8080.pc = 0x38;CYC(11);
    break;
