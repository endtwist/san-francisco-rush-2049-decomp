"""Seeds for scene_node_free (0x80090088) without the recursion (children and siblings flags 0): the node is unlinked from its parent (the
callee scene_node_find_parent answers a node, 0 included: the test is `link >= 0`), the root (0x8015B254) or the previous sibling (the callee
scene_node_find_prev), its id becomes 0xFFFF and its links -1, and the live count (0x80156990) shrinks past trailing free records when the node
was the last. The sessions never see find_parent answer 0 nor the node being the last record with free ones below it. Entry only; the reference
records the result (seed_cases.py)."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _nodes as N

TEMPLATE = {'addr': 0x80090088, 'sym': b'', 'ret': 'v'}
PARENT = 0x8009002C
PREV = 0x8008FFD0


def seeds(D):
    out = []
    for index in (0, 5, 9):
        for count in (index + 1, index + 4):
            for parent in (-1, 0, 3):
                for root in (index, 1):
                    for prev in (-1, 0, 4):
                        if parent >= 0 and (root != index or prev != -1):
                            continue            # the root and previous-sibling paths are only taken when there is no parent
                        if parent < 0 and root == index and prev != -1:
                            continue
                        for freebelow in (False, True):
                            words = {N.COUNT: count, N.ROOT: (N.h16(root) << 16) | 0x4321}
                            N.put_node(words, index, node_id=index, child=-1, sibling=7)
                            for k in range(index + 1, count):
                                N.put_node(words, k, node_id=0xFFFF if freebelow else k)
                            for k in range(max(0, index - 2), index):
                                N.put_node(words, k, node_id=0xFFFF if freebelow else k)
                            for t in (parent, prev):
                                if t >= 0:
                                    N.put_node(words, t, node_id=t, child=index, sibling=index)
                            kids = [D.kid(PARENT, [index], parent)]
                            if parent < 0 and root != index:
                                kids.append(D.kid(PREV, [index], prev))
                            out.append({'args': [index, 0, 0], 'words': words, 'kids': kids})
    return out
