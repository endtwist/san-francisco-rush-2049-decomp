"""Seeds for scene_node_create (0x8008E26C): the first record of the pool (68 bytes at 0x8012E700) whose id is 0xFFFF below the live count
(0x80156990) is taken, else the pool grows by one (the record at the count; its old id is stale data and may be anything), the high-water mark
(0x801569A8) follows, the record is filled and scene_node_link(i, parent) is called. The sessions never leave a record other than 0xFFFF at the
count, so the scan's last step is untested. The seeds use counts 0, 1, 4, with every live record in use, with a gap at the front, in the middle,
and with a stale id (0xFFFF, 0, 0x1234) in the record at the count; high-water marks below, equal to and above the grown count. Entry only; the
reference records the result (seed_cases.py)."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _nodes as N

TEMPLATE = {'addr': 0x8008E26C, 'sym': b'', 'ret': 'i'}
LINK = 0x8008E19C
MAXCOUNT = 0x801569A8


def seeds(D):
    out = []
    for n in (0, 1, 4):
        for gap in [None] + ([0] if n else []) + ([n // 2] if n > 2 else []):
            for stale in (0xFFFF, 0, 0x1234):
                for hw in (n, n + 1, n + 7):
                    words = {N.COUNT: n, MAXCOUNT: hw}
                    for k in range(n):
                        N.put_node(words, k, node_id=0xFFFF if k == gap else 0x0100 + k)
                    N.put_node(words, n, node_id=stale)
                    i = gap if gap is not None else n
                    out.append({'args': [0x0200 + n, 0x80123450, 2, 0x00010203], 'words': words,
                                'kids': [D.kid(LINK, [i, 2], 0)]})
    return out
