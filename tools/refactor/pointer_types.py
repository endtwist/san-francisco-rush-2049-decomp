#!/usr/bin/env python3
"""tools/refactor/pointer_types.py -- first type inference for the raw pointer accesses (`pp_ld_u32(obj + 496)`).

Input:  data/site_trace.tsv.gz (site_trace.py: per source site the base values the 22 G-ram sessions saw and the
        record each base falls in: a heap allocation = allocating port + size, a curated array element, a state-map
        struct, a trace-found record), and the static scan (scan.py: every ld/st site with its address class).
Method: a pointer variable (a parameter or a local of one function; or a pointer loaded from a known address,
        *[0xADDR]) is the base of one or more access sites. Every site the trace reached votes, weighted by its
        access count, for the record its bases point into; the variable's record type is the top vote, its
        confidence the top vote's share. The scan's sites of the same (file, function, variable) that the trace did
        not reach take the variable's type: the type is a property of the variable, not of the site.
        A base on the shadow stack is a frame-local record, typed `stack` and not counted as a record type.
Output: data/pointer_types.tsv   function, variable, record type, confidence, + evidence counts
        data/record_layouts.tsv  record type, offset, width/kind, accessing sites (the layout the sites imply)
        Both are PROPOSALS from the recorded runs, not a state map: a type name is the container (an allocation site
        `heap_<allocating port>_<size>`, an array element type, a state struct), not a decided C struct.

  python3 tools/refactor/pointer_types.py [--trace FILE] [--scan FILE] [--min-conf 0.5]
"""
import argparse, collections, gzip, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, 'data')
PLACE = re.compile(r'^([a-z]+):([^+]*)(?:\+(\d+))?$')
ACCW = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'u64': 8, 's64': 8, 'f32': 4, 'f64': 8}
GLOB = re.compile(r'^\*\[(0x[0-9A-Fa-f]+)\]$')


def opener(p):
    return gzip.open(p, 'rt') if p.endswith('.gz') else open(p)


def scan_var(cls, terms):
    """the pointer a scan row's address is based on, spelled as site_trace.base_var does"""
    t = terms.split('+')[0].strip()
    m = GLOB.match(t)
    if cls == 'ptrglob':
        return '*[0x%08X]' % int(m.group(1), 16) if m and t == terms.strip() else ''
    t = t.lstrip('%')
    return t if re.match(r'^[A-Za-z_]\w*$', t) else ''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--trace', default=os.path.join(DATA, 'site_trace.tsv.gz'))
    ap.add_argument('--scan')
    ap.add_argument('--min-conf', type=float, default=0.5)
    o = ap.parse_args()
    scanf = o.scan
    if not scanf:
        scanf = os.path.join(os.environ.get('TMPDIR', '/tmp'), 'ptr_scan.tsv')
        subprocess.run([sys.executable, os.path.join(HERE, 'scan.py'), '--out', scanf], check=True, stdout=subprocess.DEVNULL)

    # --- static pointer sites: (file, func, var) -> [(line, offset, acc type, rw)]
    static = collections.defaultdict(list)
    n_static = 0
    for l in open(scanf):
        f = l.rstrip('\n').split('\t')
        if len(f) < 11 or f[4] not in ('ld', 'st') or f[5] not in ACCW or f[6] not in ('ptr', 'ptrglob'):
            continue
        n_static += 1
        ln = int(f[1].split('.')[0].split(':')[0])
        off = int(f[7]) if re.match(r'^-?\d+$', f[7]) else 0
        static[(f[0], f[2], scan_var(f[6], f[10]))].append((ln, off, f[5], 'R' if f[4] == 'ld' else 'W'))

    # --- votes of the reached sites: (file, func, var) -> {type: weight}; layout evidence per type
    votes = collections.defaultdict(collections.Counter)
    reached = collections.defaultdict(list)       # (file, func, var) -> [(line, off, width, kind, rw, count, top type)]
    n_reached = 0
    for l in opener(o.trace):
        if l.startswith('file\t'):
            continue
        f = l.rstrip('\n').split('\t')
        file, line, fn, txt, base, var, off, w, t, rw, cnt, nb, over, bases, where = f[:15]
        isidx = off.endswith('+idx')
        off = int(off.replace('+idx', ''))
        n_reached += 1
        for e in bases.split(',') if bases else []:
            b, c, pl = (e[5:].split(':', 2) if e.startswith('addr:') else e.split(':', 2))
            m = PLACE.match(pl)
            if not m or m.group(1) in ('stack', 'none') or not m.group(2):
                votes[(file, fn, var)]['stack' if m and m.group(1) == 'stack' else '-'] += int(c)
                continue
            votes[(file, fn, var)][m.group(2) + ('+%s' % m.group(3) if m.group(3) and m.group(3) != '0' else '')] += int(c)
        reached[(file, fn, var)].append((int(line), off, w, t, rw, int(cnt), isidx, bases))

    # --- the variable's type: the container it points into (votes ignore the interior offset); the interior offset is kept
    # in the type when one offset carries at least half of the container's votes, else `+*` (the pointer walks sub-records)
    proposals = {}
    for k, v in votes.items():
        if not k[2]:
            continue
        real = {t: c for t, c in v.items() if t not in ('-', 'stack')}
        tot = sum(v.values())
        if not real:
            if v.get('stack'):
                proposals[k] = ('stack', v['stack'] / tot, tot, 0)
            continue
        cont = collections.Counter()
        for t, c in real.items():
            cont[t.split('+')[0]] += c
        top, c = cont.most_common(1)[0]
        full = max(((t, n) for t, n in real.items() if t.split('+')[0] == top), key=lambda x: x[1])
        typ = full[0] if full[1] * 2 >= c else top + '+*'
        proposals[k] = (typ, c / sum(real.values()), tot, len(cont))

    with open(os.path.join(DATA, 'pointer_types.tsv'), 'w') as out:
        out.write('# GENERATED by tools/refactor/pointer_types.py from data/site_trace.tsv.gz: PROPOSED record type of each pointer variable.\n')
        out.write('# record type: heap_<allocating port ROM address>_<block size> (one allocation site), an array element type\n')
        out.write('# (Car, PlayerRec, ...), a state struct, recN / unk_<addr> (trace-found), +N = a base N bytes into the container,\n')
        out.write('# stack = a frame-local record on the shadow stack. confidence = share of the variable\'s recorded accesses on the top type.\n')
        out.write('function\tfile\tvariable\trecord_type\tconfidence\ttrace_accesses\tdistinct_types\tstatic_sites\n')
        for k in sorted(proposals):
            t, conf, tot, nt = proposals[k]
            out.write('%s\t%s\t%s\t%s\t%.2f\t%d\t%d\t%d\n' % (k[1], k[0], k[2], t, conf, tot, nt, len(static.get(k, []))))

    # --- layouts: every site of a typed variable (reached or static only) is a field of the variable's record type
    layout = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, set()]))   # type -> (off, wk) -> [n, sites]
    attributed = direct = 0
    seen = set()
    for k, (t, conf, tot, nt) in proposals.items():
        if conf < o.min_conf or t == 'stack':
            continue
        for (ln, off, w, ty, rw, cnt, isidx, bases) in reached.get(k, []):
            if isidx:
                continue
            e = layout[t][(off, '%s:%s' % (w, ty))]
            e[0] += cnt
            e[1].add('%s:%d' % (k[0], ln))
        for (ln, off, acc, rw) in static.get(k, []):
            attributed += 1
            seen.add((k[0], ln, off, acc, rw, k[1], k[2]))
    # sites the trace reached directly (counted separately): variable typed from its own accesses
    for k in reached:
        if k in proposals and proposals[k][1] >= o.min_conf and proposals[k][0] != 'stack':
            direct += 1
    with open(os.path.join(DATA, 'record_layouts.tsv'), 'w') as out:
        out.write('# GENERATED by tools/refactor/pointer_types.py: the fields each proposed record type is accessed through\n')
        out.write('# (offset = the site\'s constant offset from the typed pointer; width/kind = width in bytes and u/s/f; sites = file:line, up to 6).\n')
        out.write('record_type\toffset\twidth_kind\taccess_count\tsite_count\tsites\n')
        for t in sorted(layout):
            for (off, wk) in sorted(layout[t]):
                n, sites = layout[t][(off, wk)]
                out.write('%s\t%d\t%s\t%d\t%d\t%s\n' % (t, off, wk, n, len(sites), ','.join(sorted(sites)[:6])))

    # the same layouts with every site (record_layouts.tsv keeps six): read by record_names.py
    with gzip.open(os.path.join(DATA, 'record_layouts_sites.tsv.gz'), 'wt') as out:
        out.write('record_type\toffset\twidth_kind\taccess_count\tsite_count\tsites\n')
        for t in sorted(layout):
            for (off, wk) in sorted(layout[t]):
                n, sites = layout[t][(off, wk)]
                out.write('%s\t%d\t%s\t%d\t%d\t%s\n' % (t, off, wk, n, len(sites), ','.join(sorted(sites))))

    # --- report
    bysites = collections.Counter()
    for k, (t, conf, tot, nt) in proposals.items():
        if conf >= o.min_conf and t != 'stack':
            bysites[t] += len(static.get(k, []))
    stack_sites = sum(len(static.get(k, [])) for k, (t, c, _, _) in proposals.items() if t == 'stack')
    print('pointer sites in the scan (ld/st, class ptr/ptrglob): %d' % n_static)
    print('  attributed to a record type (conf >= %.2f): %d (%.1f%%)   frame-local (stack): %d (%.1f%%)' % (
        o.min_conf, attributed, 100.0 * attributed / n_static, stack_sites, 100.0 * stack_sites / n_static))
    print('trace-reached sites: %d, typed variables: %d, record types: %d, layouts rows: %d' % (
        n_reached, sum(1 for p in proposals.values() if p[1] >= o.min_conf and p[0] != 'stack'), len(bysites),
        sum(len(v) for v in layout.values())))
    print('top 20 record types by static sites:')
    for t, n in bysites.most_common(20):
        print('  %6d  %s' % (n, t))


if __name__ == '__main__':
    main()
