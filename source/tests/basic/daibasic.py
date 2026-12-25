#!/usr/bin/env python3
"""Encode, list and run a DAI BASIC program using the real ROM code.

    python3 daibasic.py program.bas         show the code for each line, LIST and RUN it
    python3 daibasic.py -e '10 A%=2+3*4'    the same for lines given here

RUN is stopped after 20 million instructions, so INPUT or an endless loop ends with an error.
"""
import sys
from dai8080 import M, SYM


class Dai(M):
    def __init__(self):
        super().__init__()
        self.out = []
        flag = SYM['breakFlag']
        # The keyboard interrupt normally clears the break flag. There are no interrupts here.
        self.hooks = {SYM['PrintChar']: lambda m: self.out.append(m.r[7]),
                      SYM['NextStatement']: lambda m: m.m.__setitem__(flag, 0)}
        self.pc = SYM['ColdStart']
        wait = SYM['ResetMessages'] - 7             # "press a key" after the banner
        self.run({wait}, 4000000, self.hooks)
        self.pc = wait + 2
        self.run({SYM['InputLineNoPrompt']}, 4000000, self.hooks)

    def var(self, name):
        return self.w(SYM[name])

    def call(self, name, text, limit):
        """Make text the input line, and call a routine until it returns or BASIC wants input."""
        line = text.encode('ascii') + b'\r'
        self.m[0x9000:0x9000 + len(line)] = line
        p = SYM['encodeInputPointer']
        self.m[p], self.m[p + 1] = 0x00, 0x90
        self.m[SYM['encodeInputCount']] = len(text)
        self.m[SYM['encodeInputSwitch']] = 1        # read the line from memory
        self.m[SYM['errorEncodeFlag']] = 0
        self.m[SYM['breakFlag']] = 0
        self.r[1] = 0                               # C: position in the line
        self.srp(2, SYM['runFlag'])
        self.sp = SYM['stackTop']
        self.push(0)
        self.pc = SYM[name]
        self.out = []
        self.run({0, SYM['InputLineNoPrompt']}, limit, self.hooks)
        return ''.join('\n' if c == 13 else chr(c) for c in self.out if c == 13 or 32 <= c < 127)

    def line(self, text):
        return self.call('EncodeProgramLine', text, 4000000)

    def direct(self, text, limit=20000000):
        return self.call('_InterpreterInput20', text, limit)

    def program(self):
        a = self.var('programStart')
        while self.m[a]:
            n = self.m[a] + 1
            yield a, bytes(self.m[a:a + n])
            a += n


if __name__ == '__main__':
    args = sys.argv[1:]
    if not args:
        sys.exit(__doc__)
    lines = args[1:] if args[0] == '-e' else open(args[0]).read().split('\n')
    dai = Dai()
    for text in lines:
        if text.strip():
            error = dai.line(text.strip())
            if error:
                print(error.strip())
    for address, code in dai.program():
        print('$%04X  %s' % (address, code.hex(' ')))
    a, b = dai.var('symbolTableStart'), dai.var('symbolTableEnd')
    print('Symbols  ' + bytes(dai.m[a:b]).hex(' '))
    print('\n' + dai.direct('LIST').strip())
    print('\n' + dai.direct('RUN').strip())
