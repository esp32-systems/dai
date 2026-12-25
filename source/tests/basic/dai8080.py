"""A small 8080 and DAI memory map, enough to boot the V1.1 ROMs and call routines in them.

No video, sound, keyboard, interrupts or maths chip. Needs the ROMs and symbols that "make"
in documents/reference/rom-source produces (they are not in the repository : documents/roms.md).
"""
import os
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','..','documents','reference','rom-source','')
FIX=open(R+'fixed.bin','rb').read()
BK=[open(R+'bank%d.bin'%n,'rb').read() for n in range(4)]
PAR=[bin(i).count('1')%2==0 for i in range(256)]
class M:
    def __init__(s):
        s.m=bytearray(65536); s.bank=0; s.r=[0]*8; s.sp=0; s.pc=0; s.cf=s.zf=s.sf=s.pf=s.hf=0; s.log=[]; s.n=0; s.iolog={}; s.ie=0
    def rd(s,a):
        a&=0xFFFF
        if a<0xC000: return s.m[a]
        if a<0xE000: return FIX[a-0xC000]
        if a<0xF000: return BK[s.bank][a-0xE000]
        if 0xF800<=a<0xF900: return s.m[a]
        s.iolog[a]=s.iolog.get(a,0)+1
        if a>>8==0xFF and a&15==3: return 0x10            # TICC status: transmit buffer empty
        if a>>8==0xFF and a&15==1: return 0  # no keys
        if a==0xFD00: return 0x00|0x08       # serial ready
        return 0xFF if a<0xF800 or a>>8==0xFB else 0
    def wr(s,a,v):
        a&=0xFFFF
        if a<0xC000 or 0xF800<=a<0xF900: s.m[a]=v
        elif a==0xFD06: s.bank=v>>6
    def w(s,a): return s.rd(a)|s.rd(a+1)<<8
    def rp(s,i): return s.sp if i==3 else s.r[2*i]<<8|s.r[2*i+1]
    def srp(s,i,v):
        v&=0xFFFF
        if i==3: s.sp=v
        else: s.r[2*i]=v>>8; s.r[2*i+1]=v&255
    def g(s,i): return s.rd(s.rp(2)) if i==6 else s.r[i]
    def p(s,i,v):
        if i==6: s.wr(s.rp(2),v)
        else: s.r[i]=v
    def push(s,v): s.sp=(s.sp-2)&0xFFFF; s.wr(s.sp+1,v>>8); s.wr(s.sp,v&255)
    def pop(s): v=s.w(s.sp); s.sp=(s.sp+2)&0xFFFF; return v
    def szp(s,v): s.zf=v==0; s.sf=v>>7; s.pf=PAR[v]
    def alu(s,o,v):
        a=s.r[7]
        if o in(0,1): c=s.cf if o else 0; t=a+v+c; s.hf=(a&15)+(v&15)+c>15; s.cf=int(t>255); a=t&255
        elif o in(2,3,7): c=s.cf if o==3 else 0; t=a-v-c; s.hf=(a&15)-(v&15)-c>=0; s.cf=int(t<0); t&=255; s.szp(t); 
        elif o==4: s.hf=((a|v)>>3)&1; a&=v; s.cf=0
        elif o==5: a^=v; s.cf=0; s.hf=0
        elif o==6: a|=v; s.cf=0; s.hf=0
        if o in(2,3): a=t
        if o!=7: s.szp(a); s.r[7]=a
    def cc(s,i): return [not s.zf,s.zf,not s.cf,s.cf,not s.pf,s.pf,not s.sf,s.sf][i]
    def flags(s): return s.sf<<7|bool(s.zf)<<6|bool(s.hf)<<4|bool(s.pf)<<2|2|s.cf
    def step(s):
        r=s.r; o=s.rd(s.pc); s.pc=(s.pc+1)&0xFFFF; s.n+=1
        def imm(): v=s.rd(s.pc); s.pc=(s.pc+1)&0xFFFF; return v
        def imm2(): v=s.w(s.pc); s.pc=(s.pc+2)&0xFFFF; return v
        x=o>>6; y=o>>3&7; z=o&7
        if x==1:
            if o==0x76: raise Exception('halt %04x'%s.pc)
            s.p(y,s.g(z))
        elif x==2: s.alu(y,s.g(z))
        elif x==0:
            if z==0: pass
            elif z==1:
                if y&1: t=s.rp(2)+s.rp(y>>1); s.cf=int(t>65535); s.srp(2,t)
                else: s.srp(y>>1,imm2())
            elif z==2:
                if y==0: s.wr(s.rp(0),r[7])
                elif y==1: r[7]=s.rd(s.rp(0))
                elif y==2: s.wr(s.rp(1),r[7])
                elif y==3: r[7]=s.rd(s.rp(1))
                elif y==4: a=imm2(); s.wr(a,r[5]); s.wr(a+1,r[4])
                elif y==5: s.srp(2,s.w(imm2()))
                elif y==6: s.wr(imm2(),r[7])
                else: r[7]=s.rd(imm2())
            elif z==3: s.srp(y>>1,s.rp(y>>1)+(-1 if y&1 else 1))
            elif z==4: v=(s.g(y)+1)&255; s.hf=v&15==0; s.szp(v); s.p(y,v)
            elif z==5: v=(s.g(y)-1)&255; s.hf=v&15!=15; s.szp(v); s.p(y,v)
            elif z==6: s.p(y,imm())
            else:
                a=r[7]
                if y==0: s.cf=a>>7; a=(a<<1|s.cf)&255
                elif y==1: s.cf=a&1; a=a>>1|s.cf<<7
                elif y==2: c=a>>7; a=(a<<1|s.cf)&255; s.cf=c
                elif y==3: c=a&1; a=a>>1|s.cf<<7; s.cf=c
                elif y==4:
                    c=s.cf; k=0
                    if a&15>9 or s.hf: k=6
                    if a>>4>9 or c or (a>>4>=9 and a&15>9): k|=0x60; c=1
                    s.hf=(a&15)+(k&15)>15; a=(a+k)&255; s.szp(a); s.cf=c
                elif y==5: a^=255
                elif y==6: s.cf=1
                else: s.cf^=1
                r[7]=a
        else:
            if z==0:
                if s.cc(y): s.pc=s.pop()
            elif z==1:
                if y&1:
                    if y in(1,3): s.pc=s.pop()
                    elif y==5: s.pc=s.rp(2)
                    else: s.sp=s.rp(2)
                else:
                    v=s.pop()
                    if y==6: r[7]=v>>8; s.sf=v>>7&1; s.zf=v>>6&1; s.hf=v>>4&1; s.pf=v>>2&1; s.cf=v&1
                    else: s.srp(y>>1,v)
            elif z==2:
                a=imm2()
                if s.cc(y): s.pc=a
            elif z==3:
                if y in(0,1): s.pc=imm2()
                elif y in(2,3): imm()
                elif y==4: v=s.w(s.sp); s.wr(s.sp,r[5]); s.wr(s.sp+1,r[4]); s.srp(2,v)
                elif y==5: r[2],r[3],r[4],r[5]=r[4],r[5],r[2],r[3]
                else: s.ie=y&1
            elif z==4:
                a=imm2()
                if s.cc(y): s.push(s.pc); s.pc=a
            elif z==5:
                if y&1: a=imm2(); s.push(s.pc); s.pc=a
                else: s.push(s.rp(y>>1) if y<6 else r[7]<<8|s.flags())
            elif z==6: s.alu(y,imm())
            else: s.push(s.pc); s.pc=y*8
    # r order: B C D E H L M A
    def run(s,stop,limit=3000000,hook={}):
        e=s.n+limit
        while s.pc not in stop:
            h=hook.get(s.pc)
            if h: h(s)
            s.step()
            if s.n>e: raise Exception('limit pc=%04X bank=%d sp=%04X io=%s'%(s.pc,s.bank,s.sp,{hex(k):v for k,v in s.iolog.items() if v>50}))
SYM={}
for p in('fixed','bank0','bank1','bank2','bank3'):
    for l in open(R+f'build/{p}.sym'):
        w=l.split()
        if len(w)==3: SYM.setdefault(w[0],int(w[2].rstrip('H'),16))
