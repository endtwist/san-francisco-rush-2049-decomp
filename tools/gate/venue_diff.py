#!/usr/bin/env python3
"""tools/gate/venue_diff.py EMU OURS [--venue N] [--list CLASS] [--max N]
DEVELOPMENT / validation tool (docs/075 sec. 4): the first-race-frame RDRAM of the
game's own start (tools/gate/standalone_app --dump) against the emulator's first
race frame after the same menu choices (tools/gate/emu/capture_venue.py,
dumps/standalone/emu/vNN_grid.bin.gz). Every differing byte range (gap 16) is put
in exactly one class of tools/gate/venue_diff_classes.txt (first match wins:
"LO HI CLASS" lines, hex, '#' comments; the class names are explained in
docs/075 sec. 4); ranges in no class are UNEXPLAINED. Prints bytes / ranges per
class and lists the ranges of --list CLASS (default UNEXPLAINED)."""
import gzip, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))


def load(p):
    d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
    return d


def code_ranges(venue):
    """manifest text / ucode sections (vram, size, image): no code bytes are in the mirror"""
    m = os.path.join(ROOT, 'Rush2049-Mac/Resources/data/MANIFEST.txt')
    out = []
    for l in open(m):
        if l.startswith('#'):
            continue
        c = l.rstrip('\n').split('\t')
        if len(c) < 8 or c[3] not in ('text', 'ucode'):
            continue
        vram, size, img = int(c[6], 16), int(c[4], 16), c[7]
        # the overlay window holds the battle-HUD overlay in battle (venues 6-13), the front end otherwise
        if img == ('ovl_a' if 6 <= venue <= 13 else 'ovl_b'):
            continue
        out.append((vram, vram + size, 'CODE:' + img))
    return out


def classes(venue):
    out = code_ranges(venue)
    for l in open(os.path.join(HERE, 'venue_diff_classes.txt')):
        l = l.split('#')[0].split()
        if len(l) >= 3:
            lo, hi = int(l[0], 16), int(l[1], 16)
            out.append((lo, hi, l[2]))
    return out


def ranges(a, b, gap=16):
    out, cur = [], None
    i, n = 0, min(len(a), len(b))
    while i < n:
        j = min(n, (i & ~0xFFF) + 0x1000)
        if a[i:j] == b[i:j]:
            i = j; continue
        for k in range(i, j):
            if a[k] != b[k]:
                if cur and k - cur[1] <= gap: cur[1] = k + 1
                else:
                    if cur: out.append(tuple(cur))
                    cur = [k, k + 1]
        i = j
    if cur: out.append(tuple(cur))
    return [(s + 0x80000000, e + 0x80000000) for s, e in out]


def main():
    a = sys.argv[1:]
    pos = [x for x in a if not x.startswith('--') and (a.index(x) == 0 or not a[a.index(x) - 1].startswith('--'))]
    opt = {a[i]: a[i + 1] for i in range(len(a) - 1) if a[i].startswith('--')}
    emu, ours = load(pos[0]), load(pos[1])
    venue = int(opt.get('--venue', '0'))
    cl = classes(venue)
    per, cnt, listed = {}, {}, []
    want = opt.get('--list', 'UNEXPLAINED')
    for s, e in ranges(emu, ours):
        # split a range at class borders so that every byte gets its own class
        p = s
        while p < e:
            c = next(((lo, hi, n) for lo, hi, n in cl if lo <= p < hi), None)
            q = min(e, c[1]) if c else min([e] + [lo for lo, hi, n in cl if p < lo < e])
            n = c[2] if c else 'UNEXPLAINED'
            if n == 'UNEXPLAINED':
                # content class: the ROM's freed heap blocks hold the free-fill word 0x7FFF0BAD
                # (dead memory); the standalone start never allocated / freed the same blocks
                seg = emu[(p & ~3) - 0x80000000:((q + 3) & ~3) - 0x80000000]
                if len(seg) >= 8 and seg.count(bytes.fromhex('7fff0bad')) * 4 >= len(seg) - 8:
                    n = 'HEAP_FREE_FILL'
            per[n] = per.get(n, 0) + (q - p); cnt[n] = cnt.get(n, 0) + 1
            if n == want or want == 'ALL': listed.append((p, q, n))
            p = q
    tot = sum(per.values())
    print('# %d differing bytes in %d ranges' % (tot, sum(cnt.values())))
    for n in sorted(per, key=lambda k: -per[k]):
        print('%-28s %9d bytes %6d ranges' % (n, per[n], cnt[n]))
    mx = int(opt.get('--max', '60'))
    for s, e, n in listed[:mx]:
        print('%08X-%08X %6d %-20s EMU=%s OURS=%s' % (s, e, e - s, n, emu[s - 0x80000000:min(e, s + 12) - 0x80000000].hex(),
                                                   ours[s - 0x80000000:min(e, s + 12) - 0x80000000].hex()))


if __name__ == '__main__':
    main()
