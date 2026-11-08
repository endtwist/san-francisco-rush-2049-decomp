#!/usr/bin/env python3
"""gen_script.py — build the m64ul input script that exercises the cheat system.

Reads the cheat-code records straight from an RDRAM image (ovl1 data at
0x803B3460, 0xA4 bytes each: u8 len, u32 hold[20] @+4, u32 press[20] @+0x54,
game button bits) and converts each step to mupen64plus BUTTONS bits.
usage: gen_script.py RDRAM_DUMP > script.txt"""
import struct, sys

GAME2MUPEN = {0x1: 0x10, 0x2: 0x80, 0x4: 0x40, 0x80: 0x20, 0x100: 0x2000, 0x200: 0x1000,
              0x400: 0x8, 0x800: 0x4, 0x1000: 0x2, 0x2000: 0x1, 0x4000: 0x800,
              0x8000: 0x400, 0x10000: 0x200, 0x20000: 0x100}
def mup(g):
    m = 0
    for b, v in GAME2MUPEN.items():
        if g & b: m |= v
    assert g & ~sum(GAME2MUPEN) == 0, hex(g)
    return m

d = open(sys.argv[1], 'rb').read()
if struct.unpack('>I', d[0x400:0x404])[0] != 0x3C088003:
    raise SystemExit('need a de-swapped dump')
R = lambda a: struct.unpack('>I', d[a & 0x7FFFFF:(a & 0x7FFFFF) + 4])[0]
def code(k):
    b = 0x803B3460 + 0xA4 * k
    return [(R(b + 4 + 4 * i), R(b + 0x54 + 4 * i)) for i in range(d[b & 0x7FFFFF])]

out = []
f = [0]
def at(btn):
    out.append(f"{f[0]} btn {btn:x}")
def wait(n): f[0] += n
def tap(btn, hold=6, gap=12):
    at(btn); wait(hold); at(0); wait(gap)
def enter(steps):
    for hold, press in steps:
        h, p = mup(hold), mup(press)
        if h: at(h); wait(4)
        at(h | p); wait(6)
        at(0); wait(8)
def shot(name, dump=True):
    out.append(f"{f[0]} shot {name}")
    if dump: out.append(f"{f[0]} dump {name}")

f[0] = 880; shot('s00_title', False)
f[0] = 900; tap(0x10)                       # START -> MAIN MENU
f[0] = 1150; shot('s01_main_before')
f[0] = 1200; enter(code(21))                # CHEATS-menu code (record 21)
wait(30); shot('s02_main_after')
wait(2)
for _ in range(5): tap(0x4)                 # down x5: PLAYERS..VIDEO, skip WEB SITE -> CHEATS
wait(20); shot('s03_main_on_cheats')
tap(0x80); wait(60)                         # A -> CHEATS screen
shot('s04_cheats_enter')
sel = 0
for k, toggles in ((0, 1), (6, 1), (14, 1), (20, 2)):
    while sel < k: tap(0x4); sel += 1       # down
    wait(10)
    enter(code(k))
    wait(10)
    for _ in range(toggles): tap(0x1)       # D-right: toggle / step
    wait(10)
wait(20); shot('s05_cheats_after')
tap(0x40); wait(60)                         # B -> back to MAIN MENU
shot('s06_back_main')
wait(10); out.append(f"{f[0]} quit")
print('\n'.join(out))
