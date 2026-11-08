"""Byte fields of the 0x80152818 records that take only small values and
change during a race window: candidate counters (checkpoint/lap/place)."""
from winlib import *
import sys
lo, hi, NC = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3])
BASE, ST = 0x8014A250, 0x808
ws = [w for w in list_wins('/tmp/m64ctl/play') if lo <= w[0] <= hi]
ms = [(fr, load_win(p)) for fr, p in ws]
for off in range(ST):
    ser = [tuple(m.s8(BASE + ST*i + off) for i in range(NC)) for fr, m in ms]
    if len(set(ser)) > 2 and all(all(-1 <= x <= 40 for x in s) for s in ser):
        ch = [(ms[k][0], ser[k]) for k in range(len(ser)) if k == 0 or ser[k] != ser[k-1]]
        print('+0x%03X' % off, ' '.join('%d:%s' % (f, ','.join(map(str, v))) for f, v in ch[:14]))
