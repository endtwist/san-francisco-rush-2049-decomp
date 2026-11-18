#!/usr/bin/env python3
"""tools/refactor/field_accessors.py -- for every state_map row the FULL list of accessing functions.

Input:  state_map.tsv, data/address_inventory.tsv (static accessors per row, scan.py), data/access_trace.tsv.gz
        (per running port: address, width, count over the 22 G-ram sessions), data/arrays.tsv (element counts),
        a scan.py table (function names and files; run into a scratch file when --scan is not given).
Output: data/field_accessors.tsv, one row per state_map row:
          key struct_path name source static_sites trace_ports trace_count accessors
        accessors = ';'-joined  ROM:current_name:file  (ROM blank for functions without a ROM address, such as host
        helpers; a trace-only port the source tree has no function for gets name '?' and no file). No truncation.
        static = the inventory's function list of the row; trace = every port that touched an address inside the
        row (a scalar's bytes, or a byte of a field of an array element below the array's count).

Library use: load_rows(), accessor_table() (see field_coverage.py).

  python3 tools/refactor/field_accessors.py [--scan FILE]
"""
import argparse, collections, gzip, heapq, os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import statemap as sm
import fieldlib as fl

DATA = os.path.join(HERE, 'data')
ARRAY_N = 256


def load_rows(path=None):
    """state_map rows as lists of 11 strings"""
    rows = []
    for l in open(path or os.path.join(HERE, 'state_map.tsv')):
        if l.startswith('#') or l.startswith('addr\t') or not l.strip():
            continue
        rows.append((l.rstrip('\n').split('\t') + [''] * 11)[:11])
    return rows


def func_table(scan):
    """rom -> [(name, file)], and (file, name) -> rom, from the scan's sig rows"""
    byrom = collections.defaultdict(list)
    for l in open(scan):
        t = l.rstrip('\n').split('\t')
        if len(t) > 4 and t[4] == 'sig':
            if t[3]:
                byrom[int(t[3], 16)].append((t[2], t[0]))
    return byrom


def build_extents(rows, inv, counts, real):
    """-> scalars [(lo, hi, key)], arrays {(base, stride, count): {byte offset in record: key}}"""
    scal, arrs = [], collections.defaultdict(dict)
    seen = set()
    for r in rows:
        key = r[0]
        if key in seen:
            continue
        seen.add(key)
        size = max(int(r[1]) if r[1].isdigit() else 1, 1)
        if '+' not in key:
            a = int(key, 16)
            scal.append((a, a + size, key))
            continue
        b, o = (int(x, 16) for x in key.split('+'))
        iv = inv.get(key)
        if iv is not None:
            S = int(iv[3], 16) if iv[3] else 0
            n = real.get((b, S), counts.get(b, ARRAY_N))
        else:
            m = re.search(r'stride 0x([0-9A-F]+) x(\d+)', r[9])
            if not m:
                a = b + o
                scal.append((a, a + size, key))
                continue
            S, n = int(m.group(1), 16), int(m.group(2))
        if S <= 0 or o >= S:
            a = b + o
            scal.append((a, a + size, key))
            continue
        rm = arrs[(b, S, n)]
        for x in range(o, min(o + size, S)):
            rm.setdefault(x, key)
    return scal, arrs


def trace_hits(trace, scal, arrs):
    """-> {key: {fn: count}} over the access trace"""
    per = collections.defaultdict(dict)                # addr -> {fn: count}
    with gzip.open(trace, 'rt') as f:
        next(f)
        for l in f:
            fn, addr, w, ty, rw, c, _ = l.split('\t')
            a = int(addr, 16)
            if a == 0xFFFFFFFF:
                continue
            d = per[a]
            fi = int(fn, 16)
            d[fi] = d.get(fi, 0) + int(c)
    items = [(lo, hi, 's', k, None) for lo, hi, k in scal]
    items += [(b, b + (n - 1) * S + max(rm) + 1, 'a', (b, S, n), rm) for (b, S, n), rm in arrs.items()]
    items.sort(key=lambda x: x[0])
    out = collections.defaultdict(lambda: collections.defaultdict(int))
    act, ii = [], 0                                    # heap of (hi, id, item)
    for a in sorted(per):
        while ii < len(items) and items[ii][0] <= a:
            heapq.heappush(act, (items[ii][1], ii, items[ii]))
            ii += 1
        while act and act[0][0] <= a:
            heapq.heappop(act)
        for _, _, it in act:
            if it[2] == 's':
                key = it[3]
            else:
                b, S, n = it[3]
                d = a - b
                if d < 0 or d // S >= n:
                    continue
                key = it[4].get(d % S)
                if key is None:
                    continue
            for fn, c in per[a].items():
                out[key][fn] += c
    return out


def accessor_table(scan, rows=None):
    """-> (rows, {key: [(rom, name, file)]}, {key: (static_sites, trace_ports, trace_count)})"""
    rows = rows or load_rows()
    hdr, irows = sm.tsv(os.path.join(DATA, 'address_inventory.tsv'))
    inv = {r[0]: r for r in irows}
    _, arows = sm.tsv(os.path.join(DATA, 'arrays.tsv'))
    counts = {int(r[0], 16): int(r[2]) for r in arows if len(r) > 2 and r[2]}
    byrom = func_table(scan)
    real = fl.load_array_counts()
    scal, arrs = build_extents(rows, inv, counts, real)
    drops, adds = collections.defaultdict(set), collections.defaultdict(set)     # data/field_splits.tsv (field_groupings.py)
    sp = os.path.join(DATA, 'field_splits.tsv')
    if os.path.exists(sp):
        for l in open(sp):
            t = l.rstrip('\n').split('\t')
            if l.startswith('#') or t[0] == 'kind' or len(t) < 8:
                continue
            for fe in t[7].split(';'):
                if fe:
                    rom, name, file = (fe.split(':', 2) + ['', ''])[:3]
                    if t[0] == 'drop':
                        drops[t[1]].add((rom, name))
                    else:
                        adds[t[1]].add((rom, name, file))
    tr = trace_hits(os.path.join(DATA, 'access_trace.tsv.gz'), scal, arrs)
    acc, stat = {}, {}
    for key in {r[0] for r in rows}:
        s = set()
        iv = inv.get(key)
        sites = int(iv[9]) if iv and iv[9].isdigit() else 0
        if iv:
            for fe in iv[12].split(';'):
                if not fe:
                    continue
                name, _, where = fe.rpartition('@')
                if where.startswith('0x'):
                    rom = int(where, 16)
                    ffs = [f for n, f in byrom.get(rom, []) if n == name] or [f for n, f in byrom.get(rom, [])]
                    s.add(('0x%08X' % rom, name, ffs[0] if ffs else ''))
                else:
                    s.add(('', name, where))
        s = {x for x in s if (x[0], x[1]) not in drops.get(key, ())} | adds.get(key, set())
        n_ports = 0
        cnt = 0
        for fn, c in tr.get(key, {}).items():
            n_ports += 1
            cnt += c
            names = byrom.get(fn)
            if names:
                for n, f in names:
                    s.add(('0x%08X' % fn, n, f))
            else:
                s.add(('0x%08X' % fn, '?', ''))
        # a ROM function seen by both the scan and the trace appears once per (rom, name)
        acc[key] = sorted(s, key=lambda x: (x[0] == '', x[0], x[1], x[2]))
        stat[key] = (sites, n_ports, cnt)
    return rows, acc, stat


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--scan')
    ap.add_argument('--out', default=os.path.join(DATA, 'field_accessors.tsv'))
    o = ap.parse_args()
    scan = o.scan
    if not scan:
        scan = os.path.join(tempfile.mkdtemp(prefix='fieldacc-'), 'accesses.tsv')
        subprocess.run([sys.executable, os.path.join(HERE, 'scan.py'), '--out', scan], check=True)
    rows, acc, stat = accessor_table(scan)
    with open(o.out, 'w') as w:
        w.write('# GENERATED by tools/refactor/field_accessors.py: every state_map row with all accessing functions '
                '(ROM:name:file, static scan + access trace, no truncation)\n')
        w.write('key\tstruct_path\tname\tsource\tstatic_sites\ttrace_ports\ttrace_count\taccessors\n')
        for r in rows:
            sites, ports, cnt = stat[r[0]]
            w.write('\t'.join([r[0], r[5], r[6], r[7], str(sites), str(ports), str(cnt),
                               ';'.join('%s:%s:%s' % x for x in acc[r[0]])]) + '\n')
    n0 = sum(1 for r in rows if not acc[r[0]])
    print('%d rows; %d without any accessor; %d accessor entries' % (len(rows), n0, sum(len(v) for v in acc.values())))


if __name__ == '__main__':
    main()
