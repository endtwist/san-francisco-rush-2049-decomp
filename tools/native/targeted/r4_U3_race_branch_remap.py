"""Seeds for race_branch_remap (0x800D3430) and through it race_branch_map (0x800D2FA8): the 22 sessions only call it for the linear branch (a node that
leaves and rejoins the same node) with the remap done in place. Stated here: the type test of the entry (stop_typed with a typed node), the linear remap
with both orders of the two positions, the wrap across the start line, the leave node being typed (return with stop_typed), the recursion into the next
node, the loop in the graph, and the general branch (next != prev) with its three road walkers (path_walk_next, path_walk_prev, path_walk_next,
path_pos_retreat) and the four ways the two main-road positions combine. Entry only: the road table (16-byte records at a base the table word names),
map_net, the loop checkpoint's node and the arguments; the reference records the result. For the general branch the callee log is declared (the walkers
always succeed on the graphs stated here, so the four calls are always made; the frame words of the original are the stack addresses of the log).
"""
import glob
import os
import dcc_lib as D

TEMPLATE = {'addr': 0x800D3430, 'sym': b'race_branch_remap', 'ret': 'i'}
ADDR = 0x800D3430
TABLE = 0x801407FC       # road_graph.branches
MAP_NET = 0x801407F0     # u16 in the high half
CP_HDR = 0x80151CE8      # loop_checkpoint s16 in the high half
CP_NODE = 0x80151D16     # checkpoints[0].node (s16): the low half of the word at 0x80151D14, + 0x50 per checkpoint
BASE = 0x80354000
WALK_NEXT, WALK_PREV, RETREAT = 0x800D2DCC, 0x800D2E94, 0x800D2CDC


def sp():
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '%08X.dcc' % ADDR))):
        if '/perturbed/' in f or '/targeted/' in f:
            continue
        r = D.read(f)
        if r:
            return r[0]['sp']
    return 0x8081A000


def record(words, k, typ, nxt, nxt_pos, prv, prv_pos, num, section=0):
    a = BASE + 16 * k
    words[a] = (typ << 24) | ((nxt & 0xFF) << 16) | (nxt_pos & 0xFFFF)
    words[a + 4] = ((prv & 0xFF) << 24) | (prv_pos & 0xFFFF)
    words[a + 8] = ((section & 0xFF) << 24) | (num & 0xFFFF)


def base_words(map_net, lc, lc_node):
    w = {TABLE: BASE, MAP_NET: map_net << 16, CP_HDR: (lc & 0xFFFF) << 16}
    w[CP_NODE - 2 + 0x50 * lc] = lc_node & 0xFFFF
    return w


def seeds(D):
    out = []
    SP = sp()
    OUTN, OUTP = SP + 0x40, SP + 0x44

    # the entry test and the linear remap (next == prev)
    for stop in (0, 1):
        for typ in (0, 1):
            w = base_words(1000, 2, 10)
            record(w, 5, typ, -1, 100, -1, 160, 20)          # next == prev == -1: a < b
            out.append({'args': [5, 7, OUTN, OUTP, stop], 'words': w, 'kids': []})
    for a_pos, b_pos, nxt in ((100, 160, -1), (160, 100, -1), (100, 100, -1), (160, 100, 3), (900, 20, -1), (990, 5, -1)):
        for pos in (0, 7, 19):
            for stop in (0, 1):
                w = base_words(1000, 1, 12)
                record(w, 5, 0, nxt, a_pos, nxt, b_pos, 20)
                if nxt >= 0:
                    record(w, nxt, 0, -1, 40, -1, 50, 30)
                out.append({'args': [5, pos, OUTN, OUTP, stop], 'words': w, 'kids': []})
    # the linear remap into a following typed node, and the recursion across two nodes
    for typ3 in (0, 1, 2):
        for stop in (0, 1):
            w = base_words(1000, 1, 12)
            record(w, 5, 0, 6, 100, 6, 160, 20)
            record(w, 6, typ3, 6, 30, 6, 90, 15)
            out.append({'args': [5, 4, OUTN, OUTP, stop], 'words': w, 'kids': []})
    # a loop in the graph
    w = base_words(1000, 1, 12)
    record(w, 5, 0, 6, 100, 6, 160, 20)
    record(w, 6, 0, 5, 30, 5, 90, 15)
    out.append({'args': [5, 4, OUTN, OUTP, 0], 'words': w, 'kids': []})

    # the general branch: node 7 leaves the main road (prev = -1 at position p2) and rejoins it through node 8 (next = -1 at position q1)
    F = ((SP - 0x20) & ~7)
    for pa, pb, lc_node in ((500, 100, 10), (990, 5, 10), (100, 900, 10), (100, 300, 10), (300, 300, 10), (100, 999, 20)):
        for pos in (5, 30):
            for stop in (0, 1):
                w = base_words(1000, 3, lc_node)
                record(w, 7, 0, 8, 40, -1, pb, 60)
                record(w, 8, 0, -1, pa, 7, 20, 40)
                al, bl, atot = pos + 40, 0, 60 - pos
                if pb < pa:
                    wrap = pb + 1000 - pa - lc_node
                    if pa - pb < wrap:
                        al += pa - pb
                    else:
                        bl += wrap
                elif pb - pa > pa + 1000 - pb:
                    al += pa + 1000 - pb
                else:
                    bl += pb - pa
                tot = atot + al
                amount = bl - int(al * bl / tot)       # C division, truncating
                kids = [D.kid(WALK_NEXT, [7, pos, F + 0xC, F + 0x0, 0], 1, [(F + 0xC, pa), (F + 0x0, pos + 40)]),
                        D.kid(WALK_PREV, [7, pos, F + 0x10, F + 0x14, F + 0x4, stop, 0], 1, [(F + 0x10, -1), (F + 0x14, pb), (F + 0x4, atot)]),
                        D.kid(WALK_NEXT, [(-1) & 0xFFFFFFFF, pb, F + 0x18, F + 0x8, 0], 1, [(F + 0x18, pb), (F + 0x8, 0)]),
                        D.kid(RETREAT, [(-1) & 0xFFFFFFFF, pb, amount, OUTN, OUTP], 0, [(OUTN, -1), (OUTP, 500 + amount)])]
                out.append({'args': [7, pos, OUTN, OUTP, stop], 'words': w, 'kids': kids})
    return out
