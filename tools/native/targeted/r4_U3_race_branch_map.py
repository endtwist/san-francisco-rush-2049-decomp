"""Seeds for race_branch_map (0x800D2FA8): no session calls it directly (race_branch_remap does), so the seeds of race_branch_remap
(r4_U3_race_branch_remap.py: the linear and the general branch, the loop in the graph, the recursion, the four ways the two main-road positions combine) are
given to it with the depth argument (0 and, for a few, 1 and 3: the recursion of the original continues at depth + 1 and the first two stores of the output
words only happen at depth 0). Entry only; the reference records the result.
"""
import r4_U3_race_branch_remap as R

TEMPLATE = {'addr': 0x800D2FA8, 'sym': b'race_branch_map', 'ret': 'i', 'sp': R.sp()}   # the stack pointer of the race_branch_remap recordings: the frame addresses of the seeds follow it


def seeds(D):
    out = []
    base = R.seeds(D)
    for i, s in enumerate(base):
        s = dict(s)
        s['args'] = list(s['args']) + [0]
        out.append(s)
        if i % 5 == 0:
            for depth in (1, 3):
                t = dict(s)
                t['args'] = list(s['args'][:5]) + [depth]
                # the walkers of the general branch are called with depth 0 in the original whatever the depth of the map call
                out.append(t)
    return out
