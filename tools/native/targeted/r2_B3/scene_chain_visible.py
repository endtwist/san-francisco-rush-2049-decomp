"""Seeds for scene_chain_visible (0x8009DC50): 1 when a node of the chain (the node, its later siblings, recursively their children) is not
hidden in `view`, i.e. has bit (256 << view) of its flags clear. The sessions never meet a child link naming node 0 (the test is `child >= 0`)
or a view above 0. The seeds build small chains of nodes 0..3 (node 0 has no links; later nodes link forward or, as a child, to node 0), with
every combination of hidden flags, views 0, 1, 7, 23 and 31, and every start node. Entry only; the reference records the result
(seed_cases.py)."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _nodes as N

TEMPLATE = {'addr': 0x8009DC50, 'sym': b'', 'ret': 'i'}


def seeds(D):
    out = []
    lcg = N.Lcg(7)
    for view in (0, 1, 7, 23, 31):
        hid = 256 << view if view < 24 else (256 << view) & 0xFFFFFFFF
        for hidden_mask in range(16):
            for variant in range(3):
                words = {}
                for i in range(4):
                    flags = hid if hidden_mask >> i & 1 else 0
                    if i == 0:
                        child, sib = -1, -1
                    elif i == 3:
                        child, sib = (0, -1) if lcg.next(2) else (-1, -1)
                    else:
                        child = (0, -1, i + 1)[lcg.next(3) if variant else (i % 3)]
                        sib = (-1, i + 1)[lcg.next(2) if variant else 1]
                    N.put_node(words, i, flags=flags, node_id=i, child=child, sibling=sib)
                for start in range(4):
                    out.append({'args': [N.node_addr(start), view], 'words': words, 'kids': []})
    return out
