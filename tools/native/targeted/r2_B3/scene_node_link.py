"""Seeds for scene_node_link (0x8008E19C): appends `node` to the chain of `parent` (as the parent's first child, or after the last sibling of
its child chain), or to the root chain (scene root at 0x8015B254, the high half of the word) when parent is negative. The sessions never
link under parent 0 (the test is `parent < 0`). The seeds use parents -1, 0, 1, 7 with an empty chain (-1) or a chain whose last sibling is
node 0, 2 or 9 (the callee scene_node_last_sibling, declared with that answer). Entry only; the reference records the result (seed_cases.py)."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _nodes as N

TEMPLATE = {'addr': 0x8008E19C, 'sym': b'', 'ret': 'v'}
LAST = 0x8008E144


def seeds(D):
    out = []
    for node in (3, 12):
        for parent in (-1, 0, 1, 7):
            for head in (-1, 0, 2, 5):
                for last in ((0, 2, 9) if head != -1 else (0,)):
                    words = {}
                    kids = []
                    if parent < 0:
                        words[N.ROOT] = (N.h16(head) << 16) | 0x1234
                    else:
                        N.put_node(words, parent, child=head, node_id=parent, sibling=-1)
                    if head != -1:
                        kids.append(D.kid(LAST, [head], last))
                    out.append({'args': [node, parent], 'words': words, 'kids': kids})
    return out
