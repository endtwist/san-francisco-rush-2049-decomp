"""Seeds for scene_node_find_prev (0x8008FFD0): the first live node (index below the count at 0x80156990) whose sibling link is `node`, else -1.
The sessions never put the wanted link in the record at index `count` (one past the scan), and rarely test a match at the first record with
`node` 0. The seeds vary the count (0, 1, 2, 7, 40), the node (-1, 0, 1, 5) and where the link is: nowhere, in the record at the count only,
in one of the first three live records, in the last live one, in the last live one and at the count. Entry only; the reference records the
result (seed_cases.py)."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _nodes as N

TEMPLATE = {'addr': 0x8008FFD0, 'sym': b'', 'ret': 'i'}


def seeds(D):
    out = []
    for n in (0, 1, 2, 7, 40):
        for node in (-1, 0, 1, 5):
            for where in ['none', 'beyond'] + list(range(min(n, 3))) + (['last'] if n else []) + (['last+beyond'] if n else []):
                words = {N.COUNT: n}
                for i in range(n + 1):
                    sib = 0x7000 + i                  # a link that is no node of the tests
                    if where == 'beyond' and i == n:
                        sib = node
                    elif where == 'last' and i == n - 1:
                        sib = node
                    elif where == 'last+beyond' and i in (n - 1, n):
                        sib = node
                    elif isinstance(where, int) and i == where:
                        sib = node
                    N.put_node(words, i, sibling=sib)
                out.append({'args': [node], 'words': words, 'kids': []})
    return out
