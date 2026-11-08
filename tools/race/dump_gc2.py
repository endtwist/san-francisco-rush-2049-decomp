"""Per-field time series of record i of the 0x80152818/0x3B8 array (bytes as
s8, words as s32 and f32) for one attract race window range."""
from winlib import *
import sys, math
lo, hi, idx = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3])
BASE, ST = 0x80152818, 0x3B8
ws = [w for w in list_wins(sys.argv[4] if len(sys.argv) > 4 else '/tmp/m64ctl/play') if lo <= w[0] <= hi]
ms = [(fr, load_win(p)) for fr, p in ws]
a0 = BASE + ST * idx
for off in range(0, ST, 4):
    ws_ = [m.u32(a0 + off) for fr, m in ms]
    if len(set(ws_)) <= 1: continue
    fs = [m.f32(a0 + off) for fr, m in ms]
    bs = [tuple(m.s8(a0 + off + k) for k in range(4)) for fr, m in ms]
    step = max(1, len(ms) // 10)
    if all(math.isfinite(f) and (f == 0 or 1e-4 < abs(f) < 1e7) for f in fs):
        print('+0x%03X f32 ' % off + ' '.join('%.2f' % f for f in fs[::step]))
    else:
        print('+0x%03X b   ' % off + ' '.join('%d.%d.%d.%d' % b for b in bs[::step]))
