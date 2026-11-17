#!/usr/bin/env python3
"""tools/refactor/trace_layout.py -- fold the memory-access trace into the state map.

Input:  data/access_trace.tsv[.gz] (tools/refactor/record_access.sh: per running port, RDRAM address, width, type,
        r/w, count over the 22 G-ram sessions), the static scan (scan.py, params resolved as in statemap.py),
        data/address_inventory.tsv + state_map.tsv (the static map).
Output: state_map.tsv gets rows with name_source=trace (rows of an earlier run are replaced), data/trace_records.tsv
        (one row per record/array found), data/trace_layout.json (the counts).

Placing addresses. A trace address the static map already covers (a scalar, or a field of a known array element)
is known. The rest is residual. Per (port, width/type/r-w) the residual addresses are sorted and walked for
arithmetic chains (consecutive accesses one stride apart; a stride of the access width is a flat buffer, a bigger
one is a record array); chains of every port that overlap with the same stride are one group: the group's lowest
address is its base, a member's field offset is (address - base) mod stride. A group with two or more field offsets is
a record (rec<id>.unk_<off>), one with a single offset an array (unk_<base>[]). Residual addresses on no chain are
scalars (unk_<addr>) below the heap start, and heap blocks (address clusters, one row each) above it. The pointer value
(base register) is not recorded: a record's base is the lowest address its chains touched, so field offsets are
relative to the first element seen, not necessarily to field 0.

Access sites. A static ld/st site was placed before when its class is abs, indexed, stack, or resolved through a
parameter. An unplaced site (ptr, ptrglob, opaque) of a function the trace reached (scan `rom` == running port) is
placed now when the trace shows that port doing an access of the site's width/type/direction that no resolved site of
the function explains; at most as many sites as there are distinct field classes (group+offset, or address) seen.
Sites of functions with no ROM address (host code, hand-port helpers called from another port) stay unplaced.

  python3 tools/refactor/trace_layout.py [--trace FILE] [--scan FILE] [--map FILE] [--dry]
"""
import argparse, bisect, collections, gzip, json, math, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import statemap as sm

DATA = os.path.join(HERE, 'data')
HEAP = 0x80200000          # trace: static data/bss ends well below, the allocator's heap is above
MAXSTRIDE = 0x4000
ARRAY_N = 256              # element bound of a known array whose count the static map does not know


def opener(p):
    return gzip.open(p, 'rt') if p.endswith('.gz') else open(p)


def load_trace(path):
    """-> {fn: {(acc, rw): {addr: count}}}, stack rows per fn"""
    t = collections.defaultdict(lambda: collections.defaultdict(dict))
    with opener(path) as f:
        next(f)
        for l in f:
            fn, addr, w, ty, rw, c, _ = l.split('\t')
            a = int(addr, 16)
            if a == 0xFFFFFFFF:
                continue
            t[int(fn, 16)][(ty + str(int(w) * 8), rw)][a] = int(c)
    return t


def static_cover(addrs):
    """set of trace addresses the static map covers: scalars exact, array fields up to the known/assumed count"""
    _, rows = sm.tsv(os.path.join(DATA, 'address_inventory.tsv'))
    _, arows = sm.tsv(os.path.join(DATA, 'arrays.tsv'))
    count = {int(r[0], 16): int(r[2]) for r in arows if r[2]}
    sa = sorted(addrs)
    cov = set()
    def mark(lo, hi):
        for i in range(bisect.bisect_left(sa, lo), bisect.bisect_left(sa, hi)):
            cov.add(sa[i])
    seen = set()
    for r in rows:
        region, base, stride, off, size = r[1], r[2], r[3], r[4], max(int(r[6] or 0), 1)
        if region == 'array' and stride:
            b, s, o = int(base, 16), int(stride, 16), int(off, 16)
            for k in range(count.get(b, ARRAY_N)):
                lo = b + k * s + o
                mark(lo, lo + size)
        else:
            a = int(r[0].split('+')[0], 16)
            mark(a, a + size)
    return cov


def chains(addrs, width):
    """arithmetic chains in a sorted list of distinct addresses: [(base, stride, n)], leftover addresses"""
    left = list(addrs)
    out = []
    for _ in range(4):
        if len(left) < 3:
            break
        c = collections.Counter(b - a for a, b in zip(left, left[1:]) if width <= b - a <= MAXSTRIDE)
        if not c:
            break
        d, n = c.most_common(1)[0]
        if n < 2:
            break
        keep, run = [], [left[0]]
        def flush():
            if len(run) >= 3:
                out.append((run[0], d, len(run)))
            else:
                keep.extend(run)
        for a in left[1:]:
            if a - run[-1] == d:
                run.append(a)
            else:
                flush()
                run = [a]
        flush()
        if len(keep) == len(left):
            break
        left = keep
    return out, left


def build(trace, scan, mapf, dry):
    # ---- static side: placed before
    accs = sm.load_scan(scan)
    raw = [a for a in accs if a.kind in ('ld', 'st')]
    cls0 = collections.Counter(a.cls for a in raw)
    res, nres, _ = sm.resolve_params(accs)
    placed_before = cls0['abs'] + cls0['indexed'] + cls0['stack'] + nres
    resolved_keys = {(a.file, a.line, a.func, a.acc, a.kind, a.terms) for a in res if a.via}
    unplaced = [a for a in raw if a.cls in ('ptr', 'ptrglob', 'opaque')
                and (a.file, a.line, a.func, a.acc, a.kind, a.terms) not in resolved_keys]
    unpl_by = collections.defaultdict(int)         # (rom, acc, rw) -> sites
    for a in unplaced:
        if a.rom:
            unpl_by[(int(a.rom, 16), a.acc, 'R' if a.kind == 'ld' else 'W')] += 1
    own_abs = collections.defaultdict(set)         # (rom, acc, rw) -> addresses of the function's own resolved abs sites
    for a in res:
        if a.kind in ('ld', 'st') and a.cls == 'abs' and a.rom:
            try:
                own_abs[(int(a.rom, 16), a.acc, 'R' if a.kind == 'ld' else 'W')].add(int(a.addr, 16))
            except ValueError:
                pass

    # ---- trace
    t = load_trace(trace)
    alladdr = set()
    for fn in t:
        for d in t[fn].values():
            alladdr.update(d)
    cov = static_cover(alladdr)
    resid = {fn: {k: sorted(a for a in d if a not in cov) for k, d in t[fn].items()} for fn in t}

    # ---- chains per (fn, key), then groups by stride + overlap
    arrs = []   # dict(base, stride, n, width, key, fn)
    leftover = collections.defaultdict(lambda: collections.defaultdict(set))   # fn -> key -> addrs
    for fn, ks in resid.items():
        for key, ad in ks.items():
            w = int(key[0][1:]) // 8
            cs, lf = chains(ad, w)
            for b, s, n in cs:
                arrs.append(dict(base=b, stride=s, n=n, width=w, key=key, fn=fn))
            leftover[fn][key].update(lf)
    groups = []   # dict(stride, lo, hi, members)
    for s in sorted({a['stride'] for a in arrs}):
        cur = None
        for a in sorted((a for a in arrs if a['stride'] == s), key=lambda a: a['base']):
            hi = a['base'] + a['n'] * s
            if cur and a['base'] < cur['hi']:
                cur['hi'] = max(cur['hi'], hi)
                cur['members'].append(a)
            else:
                cur = dict(stride=s, lo=a['base'], hi=hi, members=[a])
                groups.append(cur)
    groups.sort(key=lambda g: g['lo'])
    # flat buffers (every member's stride is its width) that touch or sit within 0x40 bytes of each other are one
    # buffer: its stride is the smallest width, so it stays one row
    flat, other, merged = [g for g in groups if all(m['stride'] == m['width'] for m in g['members'])], [], []
    other = [g for g in groups if not all(m['stride'] == m['width'] for m in g['members'])]
    for g in flat:
        if merged and g['lo'] <= merged[-1]['hi'] + 0x40:
            c = merged[-1]
            c['hi'] = max(c['hi'], g['hi']); c['members'] += g['members']; c['stride'] = min(c['stride'], g['stride'])
        else:
            merged.append(g)
    groups = sorted(other + merged, key=lambda g: g['lo'])
    # a flat buffer (stride == width) swallowed by a record group of the same span is not split: members keep their offsets
    cls_of = {}     # (fn, key, addr) -> class id, for placing sites
    rows, recs = [], []
    nrec = narr = nbuf = 0
    covered = {}    # (fn,key) -> set of addrs on chains
    for gi, g in enumerate(groups):
        S, base = g['stride'], g['lo']
        offs = collections.defaultdict(lambda: dict(types=collections.Counter(), rw=set(), fns=set(), n=0))
        for m in g['members']:
            o = (m['base'] - base) % S
            f = offs[(o, m['width'])]
            f['types'][m['key'][0]] += m['n']
            f['rw'].add(m['key'][1])
            f['fns'].add(m['fn'])
            f['n'] += m['n']
            for i in range(m['n']):
                covered.setdefault((m['fn'], m['key']), set()).add(m['base'] + i * m['stride'])
            cls_of[(m['fn'], m['key'], 'chain', gi, o)] = 1
        count = max(1, (g['hi'] - base) // S)
        fl = sorted(offs)
        nfields = len({o for o, _ in fl})
        flat = all(m['stride'] == m['width'] for m in g['members'])
        if nfields >= 2:
            nrec += 1; kind = 'record'; name = 'rec%d' % nrec
        else:
            narr += 1; nbuf += flat; kind = 'array'; name = 'unk_%08X' % base
        fns = sorted({m['fn'] for m in g['members']})
        recs.append((name, kind, base, S, count, ','.join('0x%X' % o for o in sorted({o for o, _ in fl})), len(fns)))
        for (o, w) in fl:
            f = offs[(o, w)]
            tys = '/'.join('%s:%d' % kv for kv in sorted(f['types'].items()))
            ty = max(f['types'], key=f['types'].get)
            path = ('%s[i].unk_%X' % (name, o)) if kind == 'record' else '%s[i]' % name
            rows.append(dict(addr='0x%08X+0x%X' % (base, o), size=w, ctype=ty, types=tys, rw=''.join(sorted(f['rw'])),
                             path=path, name=('unk_%X' % o) if kind == 'record' else name,
                             evidence='%d ports (%s) | %s stride 0x%X x%d from trace' % (
                                 len(f['fns']), ';'.join('0x%08X' % x for x in sorted(f['fns'])[:4]), kind, S, count),
                             flags='trace %s' % ('flat buffer' if flat else kind)))
    # ---- leftovers: scalars below the heap, heap blocks above
    scal = collections.defaultdict(lambda: dict(types=collections.Counter(), rw=set(), fns=set()))
    heap = []
    for fn, ks in leftover.items():
        for key, ad in ks.items():
            w = int(key[0][1:]) // 8
            for a in ad:
                if a < HEAP:
                    f = scal[(a, w)]
                    f['types'][key[0]] += 1
                    f['rw'].add(key[1]); f['fns'].add(fn)
                else:
                    heap.append((a, w, fn, key))
    nscal = 0
    for (a, w), f in sorted(scal.items()):
        nscal += 1
        ty = max(f['types'], key=f['types'].get)
        rows.append(dict(addr='0x%08X' % a, size=w, ctype=ty, types='/'.join('%s:%d' % kv for kv in sorted(f['types'].items())),
                         rw=''.join(sorted(f['rw'])), path='unk_%08X' % a, name='unk_%08X' % a,
                         evidence='%d ports (%s) | scalar from trace' % (len(f['fns']), ';'.join('0x%08X' % x for x in sorted(f['fns'])[:4])),
                         flags='trace scalar'))
    heap.sort()
    blocks = []
    for a, w, fn, key in heap:
        if blocks and a < blocks[-1]['hi'] + 0x40:
            b = blocks[-1]; b['hi'] = max(b['hi'], a + w)
        else:
            b = dict(lo=a, hi=a + w, fns=set(), types=collections.Counter(), rw=set(), n=0); blocks.append(b)
        b['fns'].add(fn); b['types'][key[0]] += 1; b['rw'].update(key[1]); b['n'] += 1
    for i, b in enumerate(blocks):
        rows.append(dict(addr='0x%08X' % b['lo'], size=b['hi'] - b['lo'], ctype='(heap block)',
                         types='/'.join('%s:%d' % kv for kv in sorted(b['types'].items())), rw=''.join(sorted(b['rw'])),
                         path='heap_blk_%08X' % b['lo'], name='heap_blk_%08X' % b['lo'],
                         evidence='%d ports (%s) | %d scattered heap accesses with no stride pattern' % (
                             len(b['fns']), ';'.join('0x%08X' % x for x in sorted(b['fns'])[:4]), b['n']),
                         flags='trace heap block'))

    # ---- sites placed now
    placed_now = 0
    cls_count = collections.defaultdict(set)    # (fn, acc, rw) -> classes
    for fn, ks in t.items():
        for key, d in ks.items():
            k3 = (fn, key[0], key[1])
            own = own_abs.get(k3, ())
            for a in d:
                if a in own:
                    continue
                cls_count[k3].add(('a', a))
    # collapse chain members: per (fn,key) classes = leftover/covered-static addresses + one per chain group/offset
    for (fn, key), onchain in covered.items():
        k3 = (fn, key[0], key[1])
        cls_count[k3] -= {('a', a) for a in onchain}
    for c in cls_of:
        fn, key, _, gi, o = c
        cls_count[(fn, key[0], key[1])].add(('g', gi, o))
    for k3, nsites in unpl_by.items():
        placed_now += min(nsites, len(cls_count.get(k3, ())))

    total = len(raw)
    summary = dict(
        access_sites=total, placed_before=placed_before, placed_before_share=round(placed_before / total, 4),
        placed_now=placed_before + placed_now, placed_new_sites=placed_now,
        placed_now_share=round((placed_before + placed_now) / total, 4),
        unplaced_ptr_sites=len(unplaced), unplaced_sites_with_rom=sum(unpl_by.values()),
        trace_ports=len(t), trace_addresses=len(alladdr), covered_by_static=len(cov), residual_addresses=len(alladdr) - len(cov),
        new_records=nrec, new_arrays=narr, new_flat_buffers=nbuf, new_scalars=nscal, new_heap_blocks=len(blocks),
        new_rows=len(rows), chains=len(arrs), groups=len(groups))
    if dry:
        return summary
    # ---- write state_map.tsv
    lines = open(mapf).read().split('\n')
    keep = [l for l in lines if not (l and not l.startswith('#') and l.split('\t')[7:8] == ['trace'])]
    while keep and keep[-1] == '':
        keep.pop()
    new = []
    for r in rows:
        new.append('\t'.join(str(x).replace('\t', ' ') for x in (
            r['addr'], r['size'], r['ctype'], r['types'], r['rw'], r['path'], r['name'], 'trace', '', r['evidence'], r['flags'])))
    open(mapf, 'w').write('\n'.join(keep + new) + '\n')
    with open(os.path.join(DATA, 'trace_records.tsv'), 'w') as o:
        o.write('# GENERATED by tools/refactor/trace_layout.py: records and arrays found in the access trace\n')
        o.write('name\tkind\tbase\tstride\tcount\tfield_offsets\tports\n')
        for n, k, b, s, c, f, p in recs:
            o.write('%s\t%s\t0x%08X\t0x%X\t%d\t%s\t%d\n' % (n, k, b, s, c, f, p))
    json.dump(summary, open(os.path.join(DATA, 'trace_layout.json'), 'w'), indent=1, sort_keys=True)
    return summary


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--trace')
    ap.add_argument('--scan', help='scan.py output (default: run scan.py into --work)')
    ap.add_argument('--map', default=os.path.join(HERE, 'state_map.tsv'))
    ap.add_argument('--work', default=os.path.join(os.environ.get('TMPDIR', '/tmp'), 'refactor-work'))
    ap.add_argument('--dry', action='store_true')
    o = ap.parse_args()
    tr = o.trace
    if not tr:
        tr = os.path.join(DATA, 'access_trace.tsv')
        if not os.path.exists(tr):
            tr += '.gz'
    scan = o.scan
    if not scan:
        os.makedirs(o.work, exist_ok=True)
        scan = os.path.join(o.work, 'accesses.tsv')
        subprocess.run([sys.executable, os.path.join(HERE, 'scan.py'), '--out', scan], check=True)
    print(json.dumps(build(tr, scan, o.map, o.dry), indent=1, sort_keys=True))


if __name__ == '__main__':
    main()
