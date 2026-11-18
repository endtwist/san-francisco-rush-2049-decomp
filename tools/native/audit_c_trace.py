#!/usr/bin/env python3
"""tools/native/audit_c_trace.py -- trace-derived facts for lane S1-audit-c (slice physics cars ai camera render track).

Inputs (committed): tools/refactor/data/{access_trace,site_trace_raw,site_trace,record_layouts_sites}.tsv.gz,
record_strides.tsv. Nothing reads the ROM.

  site_executed(file, line)   -> access count of the recorded accessor sites at that line (22 sessions), None if no site
  func_executed(file, func)   -> total count of the function's recorded sites
  never_written(...)          -> per ROM function: addresses it reads that no traced store (any function) ever wrote
  oor_sites()                 -> sites whose recorded base placement puts base+offset+width outside the container

CLI: python3 tools/native/audit_c_trace.py --unwritten OUT.json   (writes the never-written table)
"""
import argparse, collections, glob, gzip, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
DATA = os.path.join(ROOT, 'tools', 'refactor', 'data')
SLICE = ('physics', 'cars', 'ai', 'camera', 'render', 'track')

# memory map from the resource manifest (section kinds and vram; the manifest is generated data, sections are public facts of the link layout)
REGIONS = [
    (0x80000000, 0x80000400, 'os-low'),
    (0x80000400, 0x8002AF80, 'boot-code'),
    (0x8002AF80, 0x8002E8E0, 'boot-data'),
    (0x8002E8E0, 0x80086A50, 'boot-bss'),
    (0x80086A50, 0x8010FD80, 'game-code'),
    (0x8010FD80, 0x801249F0, 'game-data'),
    (0x801249F0, 0x8017A640, 'game-bss'),
    (0x8017A640, 0x8038A400, 'heap'),
    (0x8038A400, 0x803BB380, 'overlay'),
    (0x803BB380, 0x80800000, 'heap'),
]


def region(a):
    for lo, hi, n in REGIONS:
        if lo <= a < hi:
            return n
    return 'outside'


def rel(p):
    i = p.rfind('/game/')
    return p[i + 6:] if i >= 0 else p


def in_slice(r):
    return r.startswith(tuple(d + '/' for d in SLICE))


_raw = None


def raw_rows():
    """site_trace_raw rows of the slice: (file, line, func, width, kind, rw, count, over, entries)"""
    global _raw
    if _raw is None:
        _raw = []
        with gzip.open(os.path.join(DATA, 'site_trace_raw.tsv.gz'), 'rt') as f:
            next(f)
            for l in f:
                x = l.rstrip('\n').split('\t')
                if len(x) < 9:
                    continue
                r = rel(x[0])
                if not in_slice(r):
                    continue
                _raw.append((r, int(x[1]), x[3], int(x[4]), x[5], x[6], int(x[7]), int(x[8]), x[9] if len(x) > 9 else ''))
    return _raw


_by_line = None


def _index():
    global _by_line
    if _by_line is None:
        _by_line = collections.defaultdict(int)
        _by_func = collections.defaultdict(int)
        for r in raw_rows():
            _by_line[(r[0], r[1])] += r[6]
    return _by_line


def site_executed(file, line, slack=0):
    ix = _index()
    tot = 0
    seen = False
    for d in range(-slack, slack + 1):
        v = ix.get((file, line + d))
        if v is not None:
            seen = True
            tot += v
    return tot if seen else None


def func_sites(file, a, b):
    """(sites, total count) of recorded sites with a <= line <= b"""
    ix = _index()
    n = tot = 0
    for (f, l), v in ix.items():
        if f == file and a <= l <= b:
            n += 1
            tot += v
    return n, tot


def rom_map():
    m = {}
    for d in SLICE:
        for p in glob.glob(os.path.join(ROOT, 'game', d, '*.c')):
            txt = open(p, errors='replace').read()
            for mm in re.finditer(r'ROM:\s*(0x[0-9A-Fa-f]{8})\s*\((\d+) bytes\)\s*(\w*)', txt):
                m.setdefault(int(mm.group(1), 16), set()).add((os.path.relpath(p, os.path.join(ROOT, 'game')), mm.group(3)))
            for mm in re.finditer(r'PPPortInfo\s+pp_info_(\w+)\s*=\s*\{\s*"[^"]*",\s*(0x[0-9A-Fa-f]{8})', txt):
                m.setdefault(int(mm.group(2), 16), set()).add((os.path.relpath(p, os.path.join(ROOT, 'game')), mm.group(1)))
    return m


def never_written(rom2):
    """-> {(file, rom): {'reads': n, 'count': c, 'addrs': [..], 'regions': Counter}} of reads with no traced writer (any function, any session)"""
    W = bytearray(0x800000)
    reads = []
    with gzip.open(os.path.join(DATA, 'access_trace.tsv.gz'), 'rt') as f:
        next(f)
        for l in f:
            fn, addr, w, t, rw, c, s = l.rstrip('\n').split('\t')
            a = int(addr, 16)
            if a == 0xFFFFFFFF:
                continue
            o = a - 0x80000000
            if o < 0 or o >= 0x800000:
                continue
            w = int(w)
            if rw == 'W':
                W[o:o + w] = b'\x01' * w
            else:
                fnn = int(fn, 16)
                if fnn in rom2:
                    reads.append((fnn, o, w, t, int(c), int(s)))
    out = {}
    for fn, o, w, t, c, s in reads:
        if all(W[o + i] == 0 for i in range(w)):
            for fl, nm in rom2[fn]:
                e = out.setdefault((fl, fn), dict(reads=0, count=0, addrs=set(), width={}))
                e['reads'] += 1
                e['count'] += c
                e['addrs'].add(o + 0x80000000)
                e['width'][o + 0x80000000] = (w, t)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--unwritten')
    a = ap.parse_args()
    if a.unwritten:
        rm = rom_map()
        nw = never_written(rm)
        res = {}
        for (fl, fn), e in nw.items():
            rc = collections.Counter(region(x) for x in e['addrs'])
            res['%s|%08X' % (fl, fn)] = dict(reads=e['reads'], count=e['count'], regions=dict(rc), addrs=sorted(e['addrs']))
        json.dump(res, open(a.unwritten, 'w'))
        print(len(res), 'function entries')


if __name__ == '__main__':
    main()
