#!/usr/bin/env python3
"""tools/gate/venue_diff.py EMU OURS [--venue N] [--list CLASS|ALL|OPEN] [--max N]
DEVELOPMENT / validation tool (docs/075 sec. 4, docs/077 sec. 4): the first-race-frame RDRAM of
the game's own start (tools/gate/standalone_app --dump) against the emulator's first race frame
after the same menu choices, made with controller input only (tools/gate/emu/capture_load10.py,
dumps/load10/emu/NAME_grid.bin.gz).

Every differing byte range (gap 16) is split at class borders and every piece gets ONE class
(batch 10: classes are attributions per range, not address windows):
  1. BY-CONSTRUCTION windows (tools/gate/venue_diff_classes.txt kind "window"; the manifest's
     code sections CODE:*): memory that is never comparable as a whole (no code is shipped;
     RCP / RDP output; host DMA windows; display lists rebuilt every frame);
  2. per-range rules, each checked on the bytes of that range:
     HEAP_FREE_FILL:emu / :ours  every word of the (word-aligned) range is the heap free fill
                        0x7FFF0BAD on that side and not on the other (a block that side freed and
                        the other never allocated / still uses)
     MENU_OBJECT_FLAGS  the byte at +0x20 of a 0x44-byte object record (0x8012E900..0x80130600)
                        and the two sides differ only in bit 0x80
     CHEAT_STATE        the emulator run used the CHEATS menu (s8 0x801164A1 != 0) and the range
                        lies in the cheat screen state or the per-player unlock arrays (docs/054)
     CHEAT_PATH         the emulator run used the CHEATS menu and every differing byte of the range
                        also differs between the emulator's own Track 1 / car 0 runs without and
                        with the cheat path (dumps/load10/emu/v00_grid vs x00_grid: same choices,
                        x00 visits the CHEATS screen first) — a measured effect of that visit
  3. state windows (kind "hint": audio engine / buffers, OS threads + queues): a range inside is
     reported as WINDOW?:NAME — plausible (time-dependent state) but NOT verified per range;
  4. anything else: UNEXPLAINED.
"Open" (truly unexplained) = UNEXPLAINED + WINDOW?:*. Prints bytes / ranges per class and lists
the ranges of --list CLASS (default OPEN; ALL lists every range)."""
import gzip, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
FILL = bytes.fromhex('7fff0bad')
# docs/054: the CHEATS screen state (revealed flags 0x8011648C.., the CHEATS item flag
# 0x801164A1, value mirrors 0x801164A4 + 2i, i < 21) and the per-player unlock arrays
# (tracks 0x80150DD8 19/player, cars 0x80150E30 13, circuits 0x80150E88 4, transmissions
# 0x80150EB8 8, engines 0x80150ED8 9, tires 0x80150F00 5, frames 0x80150F40 6; 4 players)
CHEAT_RANGES = [(0x8011648C, 0x801164CE), (0x80150DD8, 0x80150DD8 + 76), (0x80150E30, 0x80150E30 + 52),
                (0x80150E88, 0x80150E88 + 16), (0x80150EB8, 0x80150EB8 + 32), (0x80150ED8, 0x80150ED8 + 36),
                (0x80150F00, 0x80150F00 + 20), (0x80150F40, 0x80150F40 + 24)]


def load(p):
    return gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()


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
        out.append((vram, vram + size, 'CODE:' + img, 'window'))
    return out


def classes(venue):
    out = code_ranges(venue)
    for l in open(os.path.join(HERE, 'venue_diff_classes.txt')):
        l = l.split('#')[0].split()
        if len(l) >= 4:
            out.append((int(l[0], 16), int(l[1], 16), l[2], l[3]))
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


def all_fill(d, p, q):
    lo, hi = (p & ~3) - 0x80000000, ((q + 3) & ~3) - 0x80000000
    seg = d[lo:hi]
    return len(seg) >= 4 and all(seg[i:i + 4] == FILL for i in range(0, len(seg), 4))


_mask = []


def cheat_mask():
    if not _mask:
        e = os.path.join(ROOT, 'dumps', 'load10', 'emu')
        a, b = load(os.path.join(e, 'v00_grid.bin.gz')), load(os.path.join(e, 'x00_grid.bin.gz'))
        _mask.append((a, b))
    return _mask[0]


def rule(emu, ours, p, q, cheats):
    """per-range attribution (section 2 of the docstring) or None"""
    # two-sided: the side that holds the free fill is named; a range where BOTH sides hold the fill
    # cannot differ, a range where the fill covers only part of it on either side is not attributed
    if all_fill(emu, p, q) and not all_fill(ours, p, q):
        return 'HEAP_FREE_FILL:emu'
    if all_fill(ours, p, q) and not all_fill(emu, p, q):
        return 'HEAP_FREE_FILL:ours'
    if 0x8012E900 <= p and q <= 0x80130600:
        ok = True
        for a in range(p, q):
            x = emu[a - 0x80000000] ^ ours[a - 0x80000000]
            if x and (x != 0x80 or (a - 0x8012E900) % 0x44 != 0x20):
                ok = False; break
        if ok:
            return 'MENU_OBJECT_FLAGS'
    if cheats and any(lo <= p and q <= hi for lo, hi in CHEAT_RANGES):
        return 'CHEAT_STATE'
    if cheats:
        a, b = cheat_mask()
        if all(a[x - 0x80000000] != b[x - 0x80000000] for x in range(p, q) if emu[x - 0x80000000] != ours[x - 0x80000000]):
            return 'CHEAT_PATH'
    return None


def classify(emu, ours, venue):
    cl = classes(venue)
    cheats = emu[0x1164A1] != 0
    res = []
    for s, e in ranges(emu, ours):
        p = s
        while p < e:
            c = next(((lo, hi, n, k) for lo, hi, n, k in cl if lo <= p < hi), None)
            q = min(e, c[1]) if c else min([e] + [lo for lo, hi, n, k in cl if p < lo < e])
            # trim the piece to its differing bytes (a merged range can span equal bytes at a border)
            pp, qq = p, q
            while pp < qq and emu[pp - 0x80000000] == ours[pp - 0x80000000]: pp += 1
            while qq > pp and emu[qq - 1 - 0x80000000] == ours[qq - 1 - 0x80000000]: qq -= 1
            if pp < qq:
                if c and c[3] == 'window':
                    n = c[2]
                else:
                    n = rule(emu, ours, pp, qq, cheats) or ('WINDOW?:' + c[2] if c else 'UNEXPLAINED')
                res.append((pp, qq, n))
            p = q
    return res


def is_open(n):
    return n == 'UNEXPLAINED' or n.startswith('WINDOW?')


def main():
    a = sys.argv[1:]
    pos = [x for x in a if not x.startswith('--') and (a.index(x) == 0 or not a[a.index(x) - 1].startswith('--'))]
    opt = {a[i]: a[i + 1] for i in range(len(a) - 1) if a[i].startswith('--')}
    emu, ours = load(pos[0]), load(pos[1])
    venue = int(opt.get('--venue', '0'))
    res = classify(emu, ours, venue)
    per, cnt = {}, {}
    for p, q, n in res:
        nd = sum(1 for a in range(p, q) if emu[a - 0x80000000] != ours[a - 0x80000000])
        per[n] = per.get(n, 0) + nd; cnt[n] = cnt.get(n, 0) + 1
    want = opt.get('--list', 'OPEN')
    tot = sum(per.values())
    op = sum(v for k, v in per.items() if is_open(k))
    print('# %d differing bytes in %d ranges; open (UNEXPLAINED + WINDOW?) %d bytes in %d ranges' %
          (tot, sum(cnt.values()), op, sum(v for k, v in cnt.items() if is_open(k))))
    for n in sorted(per, key=lambda k: -per[k]):
        print('%-28s %9d bytes %6d ranges' % (n, per[n], cnt[n]))
    mx = int(opt.get('--max', '60'))
    listed = [r for r in res if want == 'ALL' or r[2] == want or (want == 'OPEN' and is_open(r[2]))]
    for s, e, n in listed[:mx]:
        print('%08X-%08X %6d %-24s EMU=%s OURS=%s' % (s, e, e - s, n, emu[s - 0x80000000:min(e, s + 12) - 0x80000000].hex(),
                                                   ours[s - 0x80000000:min(e, s + 12) - 0x80000000].hex()))


if __name__ == '__main__':
    main()
