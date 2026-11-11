#!/usr/bin/env python3
"""tools/gate/rdram_diff.py A B [--lo ADDR --hi ADDR] [--gap N] [--max N] [--regions] [--mask FILE]
Byte-range diff of two 8 MB RDRAM dumps (big-endian N64 order; .gz ok; word-swapped
dumps are detected by the boot entry word and de-swapped). Development / validation
tool of the snapfree lane (docs/075).

Ranges closer than --gap bytes merge. --regions prints a per-region summary
(boot segment, game code / data / bss, overlay, heap / buffers). --mask FILE: lines
"LO HI LABEL" (hex) of explained ranges; diffs inside them are counted per label and
not listed."""
import gzip, sys

REGIONS = [
    (0x80000000, 0x80000400, 'low vectors / boot info'),
    (0x80000400, 0x800277D0, 'boot segment code+data (libultra, MusyX)'),
    (0x800277D0, 0x80086A50, 'boot data / bss / thread stacks'),
    (0x80086A50, 0x8010FD80, 'game image code'),
    (0x8010FD80, 0x801249F0, 'game image data'),
    (0x801249F0, 0x8017A640, 'game image bss'),
    (0x8017A640, 0x8038A400, 'heap / buffers (below overlay)'),
    (0x8038A400, 0x803BB380, 'overlay window'),
    (0x803BB380, 0x80800000, 'heap / framebuffers / audio'),
]


def load(p):
    d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
    w = d[0x400:0x404]
    if w[::-1] == bytes.fromhex('3C088003'):
        b = bytearray(d)
        for i in range(0, len(b) - 3, 4):
            b[i:i + 4] = b[i:i + 4][::-1]
        d = bytes(b)
    return d


def region(a):
    for lo, hi, n in REGIONS:
        if lo <= a < hi:
            return n
    return '?'


def ranges(a, b, lo, hi, gap):
    out = []
    i = lo - 0x80000000
    end = hi - 0x80000000
    cur = None
    # fast scan in 4 KB blocks
    while i < end:
        j = min(end, (i & ~0xFFF) + 0x1000)
        if a[i:j] == b[i:j]:
            i = j
            continue
        for k in range(i, j):
            if a[k] != b[k]:
                if cur and k - cur[1] <= gap:
                    cur[1] = k + 1
                else:
                    if cur:
                        out.append(tuple(cur))
                    cur = [k, k + 1]
        i = j
    if cur:
        out.append(tuple(cur))
    return [(s + 0x80000000, e + 0x80000000) for s, e in out]


def main():
    args = sys.argv[1:]
    opt = {'--lo': '80000000', '--hi': '80800000', '--gap': '16', '--max': '400'}
    flags = set()
    mask = []
    pos = []
    i = 0
    while i < len(args):
        if args[i] in opt:
            opt[args[i]] = args[i + 1]; i += 2
        elif args[i] == '--mask':
            for l in open(args[i + 1]):
                l = l.split('#')[0].split()
                if len(l) >= 2:
                    mask.append((int(l[0], 16), int(l[1], 16), ' '.join(l[2:]) or 'masked'))
            i += 2
        elif args[i].startswith('--'):
            flags.add(args[i]); i += 1
        else:
            pos.append(args[i]); i += 1
    a, b = load(pos[0]), load(pos[1])
    rs = ranges(a, b, int(opt['--lo'], 16), int(opt['--hi'], 16), int(opt['--gap'], 0))
    per = {}
    masked = {}
    shown = 0
    for s, e in rs:
        m = next((lab for lo, hi, lab in mask if lo <= s and e <= hi), None)
        if m:
            masked[m] = masked.get(m, 0) + (e - s)
            continue
        r = region(s)
        per[r] = per.get(r, 0) + (e - s)
        if shown < int(opt['--max']) and '--regions' not in flags:
            n = e - s
            ha = a[s - 0x80000000:min(e, s + 16) - 0x80000000].hex()
            hb = b[s - 0x80000000:min(e, s + 16) - 0x80000000].hex()
            print('%08X-%08X %6d  %-40s A=%s B=%s' % (s, e, n, r[:40], ha, hb))
            shown += 1
    print('# ranges=%d bytes=%d' % (len(rs), sum(e - s for s, e in rs)))
    for r, n in per.items():
        print('#  region %-45s %8d bytes' % (r, n))
    for m, n in masked.items():
        print('#  masked %-45s %8d bytes' % (m, n))


if __name__ == '__main__':
    main()
