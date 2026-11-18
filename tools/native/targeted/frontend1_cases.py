#!/usr/bin/env python3
"""tools/native/targeted/frontend1_cases.py CASES_DIR -- targeted cases of lane S2-frontend-1 for the branches the 22 sessions never reach.

  attract_slots_setup (0x800EC190)  the demo track number reaching 5 (wraps to 0), a negative owner, the s16 wrap of the counter
  attract_demo_race   (0x800FCDF8)  the first call of the demo (slot setup), the race starting (race_prepare_step true), the race
                                    running (race_frame_update), and the clean-up at the end (start = 0), with and without the
                                    track data release, with zero, one and several cars and effect nodes

Reads one recording of each function from CASES_DIR/*/<addr>.dcc (record_calls.py) for the record header and writes
CASES_DIR/targeted/<addr>.dcc. The expectations (exit words, calls) are written here by hand from the unconverted port;
`diffcheck --cases CASES_DIR --tree REFTREE FUNCTION` without --state runs them against the unconverted port, which has to
pass every one before the native code is checked or mutated against them.
"""
import glob
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D  # noqa: E402

CARS = 0x14A250          # physical base of cars[], stride 0x808, slot (s16) at +0x7C6: the low half of the word at +0x7C4
CARSTRIDE = 0x808


def template(cases, addr):
    for f in sorted(glob.glob(os.path.join(cases, '*', '%08X.dcc' % addr))):
        r = D.read(f)
        if r:
            return r[0]
    sys.exit('frontend1_cases: no recording of 0x%08X under %s' % (addr, cases))


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def slots_setup(t):
    out = []
    base = {w[0]: w[1] for w in t['w']}
    seq = 100
    for owner, v0 in ((5, 4), (-1, 5), (2, 0xFFFF), (127, 0x7FFF), (3, 3)):
        v = s16(v0 + 1)
        if v >= 6:
            v = 0
        words = {}
        for a, e in base.items():
            words[a] = (e, e)
        def put(a, entry, exit_):
            words[a] = (entry, exit_)
        put(0x14978C, 0x00A5A5A5, ((owner & 0xFF) << 24) | 0xA5A5A5)
        put(0x1543C8, 0x01000007, 0x01000006)
        for i in range(6):
            put(0x153E88 + 8 * i, 0x11223344, ((owner & 0xFF) << 24) | 0x223344)
            put(0x153E8C + 8 * i, 0x99887766, 0x99000000 | (i << 16) | (0xB0 << 8) | 0x00)
        put(0x1163F4, ((v0 & 0xFFFF) << 16) | 0x1234, ((v & 0xFFFF) << 16) | 0x1234)
        put(0x14A118, 0x7F050000, ((v & 0xFF) << 24) | 0x050000)
        put(0x150C04, 0x7E000000, ((v & 0xFF) << 24))
        put(0x150F14, 0x00000000, 0x02000000)
        out.append(D.case(t, [owner], words, [], seq))
        seq += 1
    return out


def demo_race(t):
    out = []
    seq = 200
    POOL = 0x800D5828
    F = dict(slot_reset=0x800D5828, frames=0x800D5798, listeners=0x800D5374, hud=0x800D58CC, node_free=0x8009079C,
             poly=0x800B0580, hide=0x800B1F30, track_rel=0x800B912C, slots=0x800EC190, prep=0x800FB2C8,
             cam=0x800F8D9C, players=0x800EC0DC, go=0x800FBE60, update=0x800FA9B4)

    def end_case(ncars, slots, nodes, gstate):
        """start = 0: the clean-up"""
        w = {}
        w[0x11415C] = (0x01000000, 0x00000000)
        w[0x114154] = (0x01000000, 0x00000000)
        w[0x152744] = (ncars << 24, ncars << 24)
        for i, sl in enumerate(slots):
            w[CARS + CARSTRIDE * i + 0x7C4] = (sl & 0xFFFF, sl & 0xFFFF)
        w[0x1174B4] = (gstate, gstate)
        w[0x14978C] = (0x04000000, 0x04000000)
        w[0x14A118] = (0x77AA0000, 0x00AA0000)
        w[0x14A164] = (0x78BB0000, 0x01BB0000)
        w[0x14A1B0] = (0x79CC0000, 0x02CC0000)
        w[0x14A1FC] = (0x7ADD0000, 0x03DD0000)
        kids = [D.kid(F['slot_reset'], [s16(sl)]) for sl in slots[:ncars]]
        kids += [D.kid(F['frames']), D.kid(F['listeners']), D.kid(F['hud'])]
        w[0x1391F0] = (nodes[0] if nodes else 0, 0)
        for j, n in enumerate(nodes):
            nxt = nodes[j + 1] if j + 1 < len(nodes) else 0
            kids.append(D.kid(F['node_free'], [n, 1], chg=[(0x1391F0, nxt)]))
        kids.append(D.kid(F['poly']))
        kids += [D.kid(F['hide'], [i]) for i in range(ncars)]
        if not (gstate & 0x2000000):
            kids.append(D.kid(F['track_rel'], [4]))
        return D.case(t, [0], w, kids, 0)

    cases = [
        end_case(2, [3, 5], [0x8013A000, 0x8013A100], 0),
        end_case(0, [], [], 0x2000000),
        end_case(1, [9], [0x8013A040], 0x02000008),
        end_case(6, [0, 1, 2, 3, 4, 5], [], 8),
        end_case(3, [7, 0xFFFF, 2], [0x8013A000, 0x8013A100, 0x8013A200], 0),
    ]

    def run_case(first, gstate, prepared, prep_ret, step=3):
        """start = 1"""
        w = {}
        w[0x11415C] = (0 if first else 0x01000000, 0x01000000)
        w[0x114154] = (0x01000000 if prepared else 0, 0x01000000 if (prepared or (prep_ret and not prepared)) else 0)
        w[0x1174B4] = (gstate, gstate)
        kids = []
        if first:
            w[0x151AD0] = (0x00060000, 0x00010000)
            if not (gstate & 0x2000000):
                w[0x14A110] = (0x00000007, 0)
                w[0x114158] = (step << 16, step << 16)
                kids.append(D.kid(F['slots'], [step]))
            else:
                w[0x14A110] = (0x00000007, 0x00000007)
        if not prepared:
            kids.append(D.kid(F['prep'], [gstate & 8, 0], ret=prep_ret))
            if prep_ret:
                kids += [D.kid(F['cam']), D.kid(F['players']), D.kid(F['go'])]
        else:
            kids.append(D.kid(F['update']))
        return D.case(t, [1], w, kids, 0)

    cases += [
        run_case(True, 8, False, 0),
        run_case(True, 8, False, 1),
        run_case(True, 0x2000008, False, 1),
        run_case(True, 0x2000000, False, 0),
        run_case(False, 8, False, 1, ),
        run_case(False, 0, False, 0),
        run_case(False, 8, True, 0),
    ]
    for c in cases:
        c['seq'] = seq
        seq += 1
    return cases


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    cases = sys.argv[1]
    out = os.path.join(cases, 'targeted')
    os.makedirs(out, exist_ok=True)
    for addr, fn in ((0x800EC190, slots_setup), (0x800FCDF8, demo_race)):
        cs = fn(template(cases, addr))
        D.write(os.path.join(out, '%08X.dcc' % addr), cs)
        print('0x%08X: %d targeted cases' % (addr, len(cs)))


if __name__ == '__main__':
    main()
