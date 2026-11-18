#!/usr/bin/env python3
"""tools/loaders/coverage.py -- coverage of the native resource loaders, by format and by resource.

  tools/loaders/coverage.py --sessions DIR --exhaustive FILE [--markdown]

DIR holds the *.nl logs of tools/loaders/run_sessions.py (the 22 sessions); FILE is one *.nl log of a run with
NL_EXHAUSTIVE=1 (the NLEXH lines: every resource, all 183). Prints, per format and per resource, how many
resources the sessions load, how many loads verified, the second-stage checks, the differential runs of the
exhaustive pass, and how the bytes of each file are held (typed struct fields, image data, display lists and vertex
pools, other opaque runs) and how many pointers are real pointers.
"""
import argparse, collections, glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))


def manifest_names():
    names = {}
    p = os.path.join(ROOT, 'Rush2049-Mac/Resources/data/MANIFEST.txt')
    for l in open(p):
        t = l.rstrip('\n').split('\t')
        if len(t) > 8 and t[1].isdigit() and t[0].startswith('res/'):
            names[int(t[1])] = re.sub(r'^\d+_|\.bin$', '', os.path.basename(t[0]))
    return names


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--sessions', required=True)
    ap.add_argument('--exhaustive', required=True)
    ap.add_argument('--markdown', action='store_true')
    a = ap.parse_args()
    names = manifest_names()
    loads = collections.defaultdict(lambda: [0, 0, set()])      # id -> loads, ok, sessions
    stage2 = collections.defaultdict(lambda: [0, 0])
    for f in glob.glob(os.path.join(a.sessions, '*.nl')):
        for l in open(f):
            t = l.rstrip('\n').split(' ')
            if t[0] == 'NLRES':
                r = loads[int(t[2])]
                r[0] += 1
                r[1] += t[11] == 'OK'
                r[2].add(t[1])
            elif t[0] == 'NLSTAGE2':
                s = stage2[t[2]]
                s[0] += 1
                s[1] += (' OK' in l and ' FAIL' not in l)
    rt, diff = {}, collections.defaultdict(list)
    for l in open(a.exhaustive):
        if not l.startswith('NLEXH '):
            continue
        t = l.rstrip('\n').split(' ')
        if not t[1].isdigit():
            continue
        i = int(t[1])
        if len(t) > 3 and t[3] == 'roundtrip':
            kv = dict(x.split('=') for x in t if '=' in x)
            rt[i] = dict(fmt=t[2], ok=t[4] == 'OK', size=int(kv['size']), typed=int(kv['typed']), image=int(kv['image']),
                         dl=int(kv['dl']), other=int(kv['other']), ptrs=int(kv['ptrs']))
        else:
            diff[i].append((t[3], t[4] == 'OK' if len(t) > 4 else False, l))
    fmts = collections.OrderedDict()
    for i in sorted(rt):
        f = fmts.setdefault(rt[i]['fmt'], dict(ids=[], size=0, typed=0, image=0, dl=0, other=0, ptrs=0, loaded=0, loads=0, ok=0, rt_ok=0, diff=[0, 0]))
        r = rt[i]
        f['ids'].append(i); f['size'] += r['size']; f['typed'] += r['typed']; f['image'] += r['image']; f['dl'] += r['dl']
        f['other'] += r['other']; f['ptrs'] += r['ptrs']; f['rt_ok'] += r['ok']
        if i in loads:
            f['loaded'] += 1; f['loads'] += loads[i][0]; f['ok'] += loads[i][1]
        for kind, ok, _ in diff.get(i, []):
            f['diff'][0] += 1; f['diff'][1] += ok
    pct = lambda n, d: '%5.1f%%' % (100.0 * n / d) if d else '   -  '
    if a.markdown:
        print('| format | resources | loaded in the sessions | session loads (verified) | file bytes | typed fields | image data | display lists, vertex pools | other byte runs | pointers | game-loader differentials (ok / run) |')
        print('|---|---|---|---|---|---|---|---|---|---|---|')
        for k, f in fmts.items():
            print('| %s | %d | %d | %d (%d) | %d | %d (%s) | %d | %d | %d | %d | %d / %d |' % (k, len(f['ids']), f['loaded'], f['loads'], f['ok'], f['size'],
                  f['typed'], pct(f['typed'], f['size']).strip(), f['image'], f['dl'], f['other'], f['ptrs'], f['diff'][1], f['diff'][0]))
    else:
        print('%-12s %5s %6s %7s %7s %10s %17s %10s %10s %9s %6s  %s' % ('format', 'ids', 'loaded', 'loads', 'ok', 'bytes', 'typed', 'image', 'dl+vtx', 'other', 'ptrs', 'differentials ok/run'))
        for k, f in fmts.items():
            print('%-12s %5d %6d %7d %7d %10d %9d (%s) %10d %10d %9d %6d  %d/%d' % (k, len(f['ids']), f['loaded'], f['loads'], f['ok'], f['size'],
                  f['typed'], pct(f['typed'], f['size']), f['image'], f['dl'], f['other'], f['ptrs'], f['diff'][1], f['diff'][0]))
    print()
    if a.markdown:
        print('| id | resource | format | bytes | typed | image | display lists | other | pointers | sessions: loads (sessions) | game-loader differentials |')
        print('|---|---|---|---|---|---|---|---|---|---|---|')
    else:
        print('%-4s %-24s %-12s %9s %8s %9s %9s %8s %5s  %s' % ('id', 'resource', 'format', 'bytes', 'typed', 'image', 'dl+vtx', 'other', 'ptrs', 'sessions / differentials'))
    for i in sorted(rt):
        r = rt[i]
        ld = loads.get(i)
        s = ('%d (%d)' % (ld[0], len(ld[2]))) if ld else '-'
        dfs = ','.join('%s %s' % (k, 'ok' if ok else 'FAIL') for k, ok, _ in diff.get(i, [])) or '-'
        if a.markdown:
            print('| %d | %s | %s | %d | %d | %d | %d | %d | %d | %s | %s |' % (i, names.get(i, '?'), r['fmt'], r['size'], r['typed'], r['image'], r['dl'], r['other'], r['ptrs'], s, dfs))
        else:
            print('%-4d %-24s %-12s %9d %8d %9d %9d %8d %5d  %s / %s' % (i, names.get(i, '?'), r['fmt'], r['size'], r['typed'], r['image'], r['dl'], r['other'], r['ptrs'], s, dfs))
    print()
    print('second-stage checks:', ', '.join('%s %d/%d' % (k, v[1], v[0]) for k, v in sorted(stage2.items())))
    nid = len(rt)
    print('resources %d, round trip ok %d, loaded in the sessions %d, session loads %d verified %d' % (
        nid, sum(1 for r in rt.values() if r['ok']), sum(1 for i in rt if i in loads), sum(v[0] for v in loads.values()), sum(v[1] for v in loads.values())))


if __name__ == '__main__':
    main()
