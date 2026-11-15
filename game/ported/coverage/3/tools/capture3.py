#!/usr/bin/env python3
"""capture3.py — coverage/3 real-state captures on the private emulator
(/tmp/m64-cov3, built by emu/build.sh; one emulator at a time).

  capture3.py go NAME BTN [BTN ...]   press buttons on the RUNNING emulator,
                                      dump + screenshot after each press:
                                      dumps/NAME_<i>.bin, shots/NAME_<i>.png
  capture3.py hold NAME BUTTONSHEX SECS [DUMPS] [STRIDE]
                                      hold a raw pad value, dump every STRIDE s
  capture3.py cmd LINE                one emulator command (load/save/poke/...)
  capture3.py start | quit | shot NAME | state

Button names: A B Z START DU DD DL DR R L (emu.RAW); 'w' = wait 1 s;
'w5' = wait 5 s; 'A@1' = press on controller port 1.
Every dump is a full 8 MB RDRAM image (word-swapped, de-swapped on load by
survey/oracle), i.e. a REAL game state.
"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import emu

CTL = emu.CTL
D = os.path.join(CTL, 'dumps')
S = os.path.join(CTL, 'shots')


def press(b):
    port = 0
    if '@' in b:
        b, port = b.split('@'); port = int(port)
    v = emu.RAW[b]
    emu._write(os.path.join(CTL, 'buttons.txt'), '%d 0x%08x\n' % (port, v))
    time.sleep(0.05)
    emu._write(os.path.join(CTL, 'buttons.txt'), '%d 0x00000000\n' % port)
    time.sleep(0.5)


def snap(name):
    emu.dump(os.path.join(D, name + '.bin'))
    emu.shot(os.path.join(S, name + '.png'))


def main():
    a = sys.argv[1:]
    op = a[0]
    if op == 'start':
        p = emu.start(fast=True)
        print('pid', p.pid)
    elif op == 'quit':
        emu.cmd('quit')
    elif op == 'cmd':
        emu.cmd(' '.join(a[1:]))
    elif op == 'state':
        print(emu.state())
    elif op == 'shot':
        emu.shot(os.path.join(S, a[1] + '.png'))
    elif op == 'go':
        name, i = a[1], 0
        for b in a[2:]:
            if b.startswith('w'):
                time.sleep(float(b[1:] or 1))
                continue
            press(b)
            time.sleep(0.6)
            snap('%s_%02d' % (name, i))
            print(name, i, b, emu.state())
            i += 1
    elif op == 'hold':
        name, v, secs = a[1], int(a[2], 16), float(a[3])
        n = int(a[4]) if len(a) > 4 else 1
        stride = float(a[5]) if len(a) > 5 else 0.5
        emu._write(os.path.join(CTL, 'buttons.txt'), '0 0x%08x\n' % v)
        time.sleep(secs)
        for i in range(n):
            snap('%s_%02d' % (name, i))
            print(name, i, emu.state())
            time.sleep(stride)
        emu._write(os.path.join(CTL, 'buttons.txt'), '0 0x00000000\n')


if __name__ == '__main__':
    main()
