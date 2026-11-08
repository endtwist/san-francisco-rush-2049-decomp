#!/usr/bin/env python3
"""Decode the 22 button sequences at 0x803B3460 (stride 0xA4) from ROM-inflated
ovl1 (doc 055). Entry 21 = main-menu CHEATS unlock; entries 0..20 are used by
the cheat menu (0x8039C910) with unlock flags at 0x8011648C[idx] (0x801164A1 =
entry 21). Record: u8 n; u32 held[20] @+4; u32 edge[20] @+0x54 (game bits)."""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dmdis import load_image
B = {0x1:'START',0x2:'A',0x4:'B',0x80:'Z',0x100:'L',0x200:'R',0x400:'DU',0x800:'DD',0x1000:'DL',
     0x2000:'DR',0x4000:'CU',0x8000:'CD',0x10000:'CL',0x20000:'CR'}
def nm(m): return '+'.join(v for k, v in B.items() if m & k) or '-'
img = load_image()
w = lambda a: struct.unpack('>I', img[a-0x80000000:a-0x7ffffffc])[0]
for k in range(22):
    b = 0x803B3460 + k * 0xA4
    n = img[b - 0x80000000]
    steps = ['%s%s' % ('hold ' + nm(w(b+4+4*i)) + ', ' if w(b+4+4*i) else '', 'press ' + nm(w(b+0x54+4*i))) for i in range(n)]
    print(f'{k:2d} 0x{b:08X} flag 0x{0x8011648C+k:08X} n={n}: ' + ' | '.join(steps))
