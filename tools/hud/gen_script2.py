#!/usr/bin/env python3
"""Generates the input-validation script (m64p BUTTONS values per VI frame) for m64hi.
Covers: every button bit, stick ramps on X/Y (steering curve + calibration), port-1 activity,
gear up/down edges (R / C-down), C-left (reverse, in the sweep), A/B pedals, reserved 0x8000 bit (calib reset)."""
import sys
ev = []
def at(f, port, v): ev.append((f, port, v & 0xFFFFFFFF))
def st(x, y): return ((x & 0xFF) << 16) | ((y & 0xFF) << 24)
f = 20
at(0,0,0); at(0,1,0)
for b in [0x0001,0x0002,0x0004,0x0008,0x0020,0x0040,0x0080,0x0100,0x0200,0x0400,0x0800,0x1000,0x2000,0x4000]:
    at(f,0,b); f += 4; at(f,0,0); f += 4
# hold A, steer ramp
for x in range(-128, 128, 6):
    at(f,0,0x80|st(x, 0)); f += 3
at(f,0,0x80); f += 10
# gear shifts while driving: R (0x1000 m64p = R trig) edges, C-down (0x0400 m64p) edges
for i in range(5): at(f,0,0x80|0x1000); f += 3; at(f,0,0x80); f += 5
for i in range(5): at(f,0,0x80|0x0400); f += 3; at(f,0,0x80); f += 5
# L (0x2000 m64p) hold/release (L is not bound in rec0; reverse = C-left, exercised by the sweep above)
at(f,0,0x2000); f += 20; at(f,0,0x0); f += 10
# brake + gas
at(f,0,0xC0); f += 15; at(f,0,0x40); f += 15; at(f,0,0); f += 5
# Y ramp + port 1 activity
for y in range(-128, 128, 10):
    at(f,0,st(20, y)); at(f,1,0x80|st(-y, y)); f += 2
at(f,0,0); at(f,1,0); f += 5
at(f,0,0x8000); f += 6; at(f,0,0); f += 6
# diagonal + fast toggles
for i in range(20):
    at(f,0,(0x80 if i&1 else 0x40)|st(90 if i&2 else -90, 0)); f += 1
at(f,0,0); f += 30
print("# END", f, file=sys.stderr)
for e in sorted(ev): print(*[e[0], e[1], "0x%08X" % e[2]])
