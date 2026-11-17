#!/usr/bin/env python3
"""worklist.py — harvest10 worklist and shard definitions.

  worklist.py            -> tools/harvest/data/worklist.tsv + tools/harvest/shards/<shard>.tsv

Input: tools/coverage/data/gaps.tsv (entered functions below V3, ranked by
score = impact x severity x (1 + log10(1 + calls))), joined with
tools/coverage/data/evidence.tsv (oracle part, registry name, verdict note) and the per-session
reach tables tools/coverage/data/reach/<session>.tsv (where the function runs).
Kept: class VACUOUS first, then V1, each ranked by the gap score (call count x feature impact).
Dropped (tools/harvest/data/exclude.tsv): functions owned by running lanes (fe10 / load10 /
crash10), the ovl1 menu overlay (fe10), lane-level rows with no registry oracle to feed.

Shard = a function subset with its own emulator copy, dumps and case files (run.sh --shard):
  walls   track collision / scene walk, physics, input -> physics, AI, camera, race
  musyx   the MusyX voice engine and the game-side audio (wave2/musyx, audio subsystem)
  render  particle / track geometry, render, effects, objects, HUD
  misc    everything else: text_font_tables_refresh, name lookup / bsearch, UI, options, pak, loop
Explicit pins in PIN override the subsystem rule."""
import csv, glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
COV = os.path.join(ROOT, 'tools/coverage/data')

PIN = {
    # walls + input -> physics (coordinator list,  items 2 and 8)
    '0x8009DD18': 'walls', '0x8009DC50': 'walls', '0x8009D45C': 'walls', '0x800C3AD0': 'walls',
    '0x80094DB0': 'walls', '0x8010C6C8': 'walls', '0x800D1248': 'walls', '0x8008B964': 'walls',
    '0x800D52CC': 'walls',
    # render + fx (item 7)
    '0x8009C8F0': 'render', '0x80087110': 'render', '0x8008705C': 'render',
    # misc (items 7, 9)
    '0x800B3D18': 'misc', '0x8009508C': 'misc', '0x80092C58': 'misc',
}
SUB = {
    'track': 'walls', 'physics': 'walls', 'input': 'walls', 'ai': 'walls', 'camera': 'walls',
    'race': 'walls', 'math': 'walls',
    'audio': 'musyx', 'libultra': 'musyx',
    'render': 'render', 'effects': 'render', 'objects': 'render', 'hud': 'render',
}


def read_tsv(path):
    rows = []
    with open(path) as f:
        hdr = None
        for l in f:
            if l.startswith('#'):
                continue
            c = l.rstrip('\n').split('\t')
            if hdr is None:
                hdr = c
                continue
            rows.append(dict(zip(hdr, c)))
    return rows


def excluded():
    ex = {}
    p = os.path.join(HERE, 'data/exclude.tsv')
    for r in read_tsv(p):
        ex[r['addr'].upper().replace('0X', '0x')] = r['reason']
    return ex


def reach():
    """addr -> {session: calls} over all phases"""
    out = {}
    for p in sorted(glob.glob(os.path.join(COV, 'reach/*.tsv'))):
        s = os.path.basename(p)[:-4]
        for r in read_tsv(p):
            a = r['addr'].upper().replace('0X', '0x')
            n = int(r['calls']) + int(r['tails'])
            if n:
                d = out.setdefault(a, {})
                d[s] = d.get(s, 0) + n
    return out


def dead():
    """tools/coverage/data/dead.tsv: references/hidden-and-cut-content.md class a/b/e, never a worklist item"""
    p = os.path.join(COV, 'dead.tsv')
    return {r['addr'].upper().replace('0X', '0x'): r['docs083_class'] for r in read_tsv(p)} if os.path.exists(p) else {}


def main():
    gaps = read_tsv(os.path.join(COV, 'gaps.tsv'))
    dd = dead()
    ev = {}
    for r in read_tsv(os.path.join(COV, 'evidence.tsv')):
        ev.setdefault(r['addr'].upper().replace('0X', '0x'), r)
    ex = excluded()
    rch = reach()
    rows, dropped = [], []
    for g in gaps:
        if g['class'] not in ('VACUOUS', 'V1'):
            continue
        a = g['addr'].upper().replace('0X', '0x')
        why = ex.get(a)
        if not why and a in dd:
            why = 'dead code (references/hidden-and-cut-content.md class %s, tools/coverage/data/dead.tsv)' % dd[a]
        if not why and g.get('entered_by', 'counter') != 'counter':
            why = 'counter blind spot (references/hidden-and-cut-content.md class f): entered only by thread start / eret / branch, no capture hook'
        if not why and g['image'] == 'ovl1':
            why = 'fe10: ovl1 menu overlay'
        if not why and g['level_source'].startswith('lane:'):
            why = 'lane-level row (%s): no registry port for the shared oracle' % g['level_source']
        e = ev.get(a)
        if not why and not e:
            why = 'no oracle row in evidence.tsv'
        if why:
            dropped.append((g, why))
            continue
        part = e['part']
        shard = PIN.get(a)
        if not shard:
            if part == 'wave2/musyx':
                shard = 'musyx'
            else:
                shard = SUB.get(g['subsystem'], 'misc')
        sess = sorted(rch.get(a, {}).items(), key=lambda kv: -kv[1])
        rows.append(dict(cls=g['class'], score=float(g['score']), part=part, name=e['name'], addr=a,
                         calls=g['calls'], feature=g['feature'], subsystem=g['subsystem'], shard=shard,
                         br_cov=e.get('br_cov', ''), contexts=e.get('contexts', ''), note=e.get('note', ''),
                         sessions=','.join('%s:%d' % kv for kv in sess)))
    rows.sort(key=lambda r: (r['cls'] != 'VACUOUS', -r['score']))
    cols = ['rank', 'cls', 'score', 'shard', 'part', 'name', 'addr', 'calls', 'feature', 'subsystem',
            'contexts', 'br_cov', 'sessions', 'note']
    os.makedirs(os.path.join(HERE, 'data'), exist_ok=True)
    with open(os.path.join(HERE, 'data/worklist.tsv'), 'w') as f:
        f.write('# GENERATED by tools/harvest/worklist.py from tools/coverage/data/{gaps,evidence}.tsv + reach/\n')
        f.write('\t'.join(cols) + '\n')
        for i, r in enumerate(rows, 1):
            r['rank'] = i
            f.write('\t'.join(str(r[c]) if c != 'score' else '%.2f' % r[c] for c in cols) + '\n')
    with open(os.path.join(HERE, 'data/worklist_dropped.tsv'), 'w') as f:
        f.write('# functions VACUOUS/V1 in gaps.tsv left out of the harvest worklist, and why\n')
        f.write('class\taddr\tname\tcalls\treason\n')
        for g, why in dropped:
            f.write('\t'.join([g['class'], g['addr'], g['name'], g['calls'], why]) + '\n')
    os.makedirs(os.path.join(HERE, 'shards'), exist_ok=True)
    count = {}
    for sh in ('walls', 'musyx', 'render', 'misc'):
        sub = [r for r in rows if r['shard'] == sh]
        count[sh] = (len(sub), sum(r['cls'] == 'VACUOUS' for r in sub))
        with open(os.path.join(HERE, 'shards/%s.tsv' % sh), 'w') as f:
            f.write('# GENERATED by tools/harvest/worklist.py: shard %s. Edit PIN/SUB there, not this file.\n' % sh)
            f.write('\t'.join(cols) + '\n')
            for r in sub:
                f.write('\t'.join(str(r[c]) if c != 'score' else '%.2f' % r[c] for c in cols) + '\n')
    print('worklist: %d functions (%d VACUOUS, %d V1), %d dropped' % (
        len(rows), sum(r['cls'] == 'VACUOUS' for r in rows), sum(r['cls'] == 'V1' for r in rows), len(dropped)))
    for sh, (n, v) in count.items():
        print('  shard %-7s %3d functions (%d VACUOUS, %d V1)' % (sh, n, v, n - v))


if __name__ == '__main__':
    main()
