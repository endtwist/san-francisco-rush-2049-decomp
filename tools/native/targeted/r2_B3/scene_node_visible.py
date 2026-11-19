"""Seeds for scene_node_visible (0x8009DD18): 1 when the node is not hidden in `view` (bit 256 << view of its flags clear), else 1 when
scene_chain_visible answers non-zero for its child chain, else 0. The sessions never meet a child link naming node 0 (`child >= 0`) and the
chain call answering anything but 0 or 1. The seeds give a hidden or visible node, child links -1, 0, 1, 40, views 0, 2, 9, and the chain
answers 0, 1 and 2 (declared as the one callee call). Entry only; the reference records the result (seed_cases.py)."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _nodes as N

TEMPLATE = {'addr': 0x8009DD18, 'sym': b'', 'ret': 'i'}
CHAIN = 0x8009DC50


def seeds(D):
    out = []
    for view in (0, 2, 9):
        hid = 256 << view
        for node in (0, 3):
            for hidden in (0, 1):
                for child in (-1, 0, 1, 40):
                    for answer in (0, 1, 2):
                        if not (hidden and child >= 0) and answer:
                            continue
                        words = {}
                        N.put_node(words, node, flags=hid if hidden else 0, node_id=node, child=child, sibling=-1)
                        kids = []
                        if hidden and child >= 0:
                            kids.append(D.kid(CHAIN, [N.node_addr(child), view], answer))
                        out.append({'args': [N.node_addr(node), view], 'words': words, 'kids': kids})
    return out
