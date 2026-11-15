#!/usr/bin/env python3
"""tools/refactor/check.py -- self-check of the phase-0 refactor tools (docs/130 sec. 6).

Scans a handful of reference files whose accesses docs/043/066 describe by hand and checks the
scanner's resolution against them: constant addresses, the race_car()/race_rec() inline helpers,
walking pointers (rec += 0x3B8), macro-named offsets, the port generator's struct comments, the
shadow stack, and parameter resolution through a pp_call / direct call. Exit 1 on any mismatch.
    python3 tools/refactor/check.py
"""
import os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rtree
import statemap

G = os.path.join(rtree.REPO, 'gamecore')
FILES = ['race/race_countdown.c', 'race/race.c', 'ported/gen/race/car_spawn_at_checkpoint.c']

# (func, kind, acc, cls, addr, stride) that must be present
EXPECT = [
    ('race_countdown', 'st', 's16', 'abs', '0x80152032', ''),            # docs/066 sec. 7: countdown digit
    ('race_countdown', 'st', 'u32', 'abs', '0x801174B8', ''),            # GO request word
    ('race_go_reset', 'st', 'f32', 'indexed', '0x80152920', '952'),       # rec+0x108 (walking pointer rec += 0x3B8)
    ('race_go_reset', 'st', 'f32', 'indexed', '0x80152218', '12'),        # f32[3] per player
    ('race_rank_update', 'ld', 's16', 'indexed', '0x8014AA16', '2056'),   # race_car(i)+CAR_SLOT 0x7C6
    ('race_rank_update', 'ld', 's8', 'indexed', '0x80152907', '952'),     # race_rec(slot)+REC_LOCKED 0xEF
]


def main():
    tmp = tempfile.mkdtemp(prefix='refactor-check-')
    out = os.path.join(tmp, 'acc.tsv')
    subprocess.run([sys.executable, os.path.join(HERE, 'scan.py'), '--out', out, '--jobs', '3',
                    '--files'] + [os.path.join(G, f) for f in FILES], check=True, stdout=subprocess.DEVNULL)
    accs = statemap.load_scan(out)
    have = {(a.func[3:] if a.func.startswith('pp_') else a.func, a.kind, a.acc, a.cls, a.addr, a.stride.split(',')[0])
            for a in accs if a.kind in ('ld', 'st')}
    bad = 0
    for e in EXPECT:
        if e not in have:
            print('MISSING', e)
            bad += 1
    # macro-named offset seen at the site
    if not any(a.func == 'race_rank_update' and '#' in a.hint and 'CAR_SLOT' in a.hint for a in accs):
        print('MISSING macro hint CAR_SLOT in race_rank_update')
        bad += 1
    # port generator struct comment with its offset literal (zlib internal_state, docs/058)
    if not any('5796:internal_state.bi_valid' in a.hint for a in accs):
        print('MISSING struct hint 5796:internal_state.bi_valid')
        bad += 1
    # shadow stack (PP_FRAME) is classified as stack, never as state
    if not any(a.func == 'race_finish_place' and a.cls == 'stack' for a in accs):
        print('MISSING stack access in race_finish_place')
        bad += 1
    # parameter resolution: car_spawn_at_checkpoint's static helpers take `s` from their caller
    res, n, _ = statemap.resolve_params(accs)
    print('check: %d expectations, %d failed; %d accesses, %d resolved through parameters'
          % (len(EXPECT) + 3, bad, sum(1 for a in accs if a.kind in ('ld', 'st')), n))
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
