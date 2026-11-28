#!/usr/bin/env python3
"""tools/native/rest_plan.py -- measure what still reaches game state by N64 address (outside game/tests, game/runtime,
game/native) and group the files into lanes of whole files for the rest of the native conversion.

Uses counted per file (comments and string literals stripped first):
  pp_ld_* / pp_st_* / pp_copy / pp_zero / pp_p / pp_call_i / pp_call_v   calls
  CI( / CV(   uses of the local wrappers over pp_call_i / pp_call_v
  F(          uses of the local frame-address macro (#define F(off) N64_FRAME_ADDR(...)), counted in files that define it
  (A( is the argument wrapper pp_ai of a call already counted by its CI/CV/pp_call: not counted; nested test/ rftest/ fixtures/ dirs are test code: skipped)
  0x80...     #define'd state addresses (one per define line): listed per file as `defs`, not in `uses` (the names are used
              through pp_ld/pp_st calls that are already counted); a file with defs and no uses still belongs to a lane
Writes tools/native/rest_plan.json.   python3 tools/native/rest_plan.py [--lanes 16]"""
import argparse, collections, csv, gzip, json, os, re

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
SKIP = ('game/tests/', 'game/runtime/', 'game/native/')

CALL = re.compile(r'\b(pp_ld_\w+|pp_st_\w+|pp_copy|pp_zero|pp_p|pp_call_i|pp_call_v)\s*\(')
WRAP = re.compile(r'(?<![\w#])(CI|CV)\s*\(')
MAC = re.compile(r'(?<![\w#.>])(F)\s*\(')
DEF = re.compile(r'^\s*#\s*define\s+\w+\s+\(?\s*\(?(?:\w+\s*\))?\s*0x80[0-9A-Fa-f]{6}[uUlL]*\b')
DEFMAC = re.compile(r'^\s*#\s*define\s+(A|F|CI|CV)\b')


def strip(t):
    t = re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m.group(0)), t, flags=re.S)
    t = re.sub(r'//[^\n]*', '', t)
    t = re.sub(r'"(\\.|[^"\\\n])*"', '""', t)
    return t


def measure():
    rows = {}
    for dp, dn, fn in os.walk(os.path.join(ROOT, 'game')):
        for f in fn:
            if not f.endswith(('.c', '.h')):
                continue
            p = os.path.relpath(os.path.join(dp, f), ROOT)
            if any(p.startswith(s) for s in SKIP) or set(p.split('/')[1:-1]) & {'test', 'tests', 'rftest', 'fixtures'}:
                continue
            t = strip(open(os.path.join(ROOT, p), errors='replace').read())
            c = collections.Counter()
            hasF = bool(re.search(r'^\s*#\s*define\s+F\b', t, re.M))
            for line in t.split('\n'):
                if DEFMAC.match(line):
                    continue
                if DEF.match(line):
                    c['defs'] += 1
                    continue
                for m in CALL.finditer(line):
                    k = m.group(1)
                    c['pp_ld' if k.startswith('pp_ld_') else 'pp_st' if k.startswith('pp_st_') else k] += 1
                for m in WRAP.finditer(line):
                    c[m.group(1)] += 1
                for m in (MAC.finditer(line) if hasF else ()):
                    c[m.group(1)] += 1
            n = sum(v for k, v in c.items() if k != 'defs')
            if n or c['defs']:
                rows[p] = (n, dict(c))
    return rows


def scheduled():
    s = set()
    for r in csv.DictReader(open(os.path.join(HERE, 'schedule.tsv')), delimiter='\t'):
        s.add('game/' + r['file'])
    return s


def rec_types():
    m = collections.defaultdict(collections.Counter)
    with gzip.open(os.path.join(ROOT, 'tools/refactor/data/record_layouts_sites.tsv.gz'), 'rt') as fh:
        next(fh)
        for l in fh:
            f = l.rstrip('\n').split('\t')
            if len(f) < 6:
                continue
            for s in f[5].split(','):
                fl = s.rsplit(':', 1)[0]
                m['game/' + fl][f[0]] += 1
    return m


def group(rows, nl):
    """Related files (same directory, fe10_* together) form clusters; big clusters split, then LPT by use count."""
    def key(p):
        d, b = os.path.split(p)
        if d == 'game/frontend' and b.startswith('fe10_'):
            return 'game/frontend/fe10'
        return d
    cl = collections.defaultdict(list)
    for p in rows:
        cl[key(p)].append(p)
    total = sum(v[0] for v in rows.values())
    target = total / nl
    units = []
    for k, ps in cl.items():
        ps.sort(key=lambda p: -rows[p][0])
        w = sum(rows[p][0] for p in ps)
        if w <= target * 1.15:
            units.append((w, k, ps))
        else:
            nparts = max(2, round(w / target))
            bins = [[0, []] for _ in range(nparts)]
            for p in ps:
                b = min(bins, key=lambda x: x[0])
                b[0] += rows[p][0]
                b[1].append(p)
            for i, (bw, bp) in enumerate(bins):
                if bp:
                    units.append((bw, k + '#%d' % (i + 1), bp))
    units.sort(key=lambda u: -u[0])
    lanes = [[0, []] for _ in range(nl)]
    for w, k, ps in units:
        l = min(lanes, key=lambda x: x[0])
        l[0] += w
        l[1].append((k, ps))
    return [l for l in lanes if l[1]]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--lanes', type=int, default=16)
    a = ap.parse_args()
    rows = measure()
    sch = scheduled()
    rt = rec_types()
    lanes = group(rows, a.lanes)
    lanes.sort(key=lambda l: -l[0])
    out = {'scope': 'game/** minus game/tests, game/runtime, game/native',
           'counted': 'pp_ld_*, pp_st_*, pp_copy, pp_zero, pp_p, pp_call_i, pp_call_v, CI(, CV(, F(, #define of 0x80xxxxxx addresses',
           'files': len(rows), 'defs': sum(v[1].get('defs', 0) for v in rows.values()), 'uses': sum(v[0] for v in rows.values()),
           'files_in_schedule': sum(1 for p in rows if p in sch), 'uses_in_schedule': sum(v[0] for p, v in rows.items() if p in sch),
           'files_outside_schedule': sum(1 for p in rows if p not in sch),
           'uses_outside_schedule': sum(v[0] for p, v in rows.items() if p not in sch),
           'lanes': []}
    for i, (w, parts) in enumerate(lanes, 1):
        files = [p for k, ps in parts for p in sorted(ps)]
        types = collections.Counter()
        for p in files:
            types.update(rt.get(p, {}))
        out['lanes'].append({'id': 'L%02d' % i, 'uses': w, 'groups': sorted(k for k, _ in parts),
                             'files': [{'file': p, 'uses': rows[p][0], 'defs': rows[p][1].get('defs', 0), 'kinds': rows[p][1], 'scheduled': p in sch} for p in files],
                             'record_types': [t for t, _ in types.most_common()]})
    json.dump(out, open(os.path.join(HERE, 'rest_plan.json'), 'w'), indent=1)
    print(out['files'], out['uses'], out['files_outside_schedule'], out['uses_outside_schedule'], out['files_in_schedule'], out['uses_in_schedule'])
    for l in out['lanes']:
        print(l['id'], l['uses'], len(l['files']), l['groups'], len(l['record_types']))


main()
