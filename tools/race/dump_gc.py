"""Print fields of the 0x3B8-stride per-player record array at 0x80152818
that change across attract samples (one attract race)."""
from winlib import *
import sys
lo, hi = int(sys.argv[1]), int(sys.argv[2])
NC = int(sys.argv[3]) if len(sys.argv) > 3 else 8
BASE, ST = 0x80152818, 0x3B8
ws = [w for w in list_wins('/tmp/m64ctl/play') if lo <= w[0] <= hi]
ms = [(fr, load_win(p)) for fr, p in ws]
for off in range(0, ST, 2):
    series = [tuple(m.s16(BASE + ST*i + off) for i in range(NC)) for fr, m in ms]
    if len(set(series)) > 1 and all(all(-200 < x < 200 for x in s) for s in series):
        print('+0x%03X' % off, ' '.join(str(s) for s in series[::max(1,len(series)//8)]))
