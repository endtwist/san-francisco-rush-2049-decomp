#!/usr/bin/env python3
"""Signature scans that find a track's object catalog (OBHD) and placement
table in a race-resident RDRAM dump (addresses move per track/session).

OBHD entry (88 B, references/tracks-and-roads.md): NUL-terminated name of up to 13 chars that
overlays the format word at +0x0C (0x1007xxxx when the name is short;
'TRACK2WATER01' runs into it), +0x10 f32 radius,
+0x20 u32 F3DEX2 command stream, +0x24 u32 vertex pool base.
Instance entry (0x68 B, references/tracks-and-roads.md): name[12..16], +0x10 3x3 f32 matrix (rows),
+0x34 f32 world position (ft).
"""
import re, struct

NAME_RE = re.compile(rb'[A-Z0-9_]{2,15}')
FIRST_OPS = {0x01, 0xDE, 0xD7, 0xD9, 0xE2, 0xE3, 0xE7, 0xFC, 0xE0, 0x05, 0x06, 0xDF}


def _name(raw):
    n = raw.split(b'\0')[0]
    return n.decode() if NAME_RE.fullmatch(n) else None


def find_catalogs(ram, lo=0x80100000, hi=0x80800000, min_len=3):
    """All runs of >= min_len consecutive OBHD-shaped 88-byte entries."""
    d = ram.d
    starts = sorted(lo + m.start() for m in re.finditer(rb'[A-Z0-9_]{2,15}\x00', d[lo - 0x80000000:hi - 0x80000000])
                    if (m.start() & 3) == 0)

    def ok(e):
        if _name(ram.rd(e, 16)) is None:
            return False
        p = ram.u32(e + 0x20)
        return 0x80000000 <= p < 0x807FFFF8 and (ram.u32(p) >> 24) in FIRST_OPS
    seen = set()
    runs = []
    for s in starts:
        if s in seen or not ok(s):
            continue
        n = 0
        e = s
        while ok(e):
            seen.add(e)
            n += 1
            e += 88
        if n >= min_len:
            runs.append((s, n))
    return runs


def find_instance_header(ram, track_name):
    """The placement table is preceded by a 0x20-byte header
       u32 ptr, u32 4, u32 1, u32 (header+0x20), char name[16]
    whose name is the ROM track id (TRACK1..6, DM1..8, STUNT1..4, OBSTACLE1;
    string list near 0x80122550). Seen on T1 (0x80345B40) and all
    captures in references/tracks-and-roads.md."""
    key = track_name.encode() + b'\0'
    hits = []
    for m in re.finditer(re.escape(key), ram.d):
        s = 0x80000000 + m.start()
        h = s - 0x10
        if (s & 3) or h < 0x80000000:
            continue
        if ram.u32(h + 4) == 4 and ram.u32(h + 8) == 1 and ram.u32(h + 0xC) == h + 0x20:
            hits.append(h)
    if len(hits) != 1:
        raise RuntimeError('instance header for %s: %d candidates %s' % (track_name, len(hits), [hex(x) for x in hits]))
    return hits[0]


def find_track(ram, track_name=None):
    """-> (obhd_base, obhd_count, instance_base, n_placed)

    With track_name: instance table from its header (exact), catalog = the
    OBHD run (any length >= 1) that the most instance names resolve into.
    Without: pick the catalog/instance pair with the most placements (weapon/
    FX/car catalogs are larger than a battle arena's, so 'longest run' alone
    picks the wrong one)."""
    if track_name:
        ib = find_instance_header(ram, track_name) + 0x20
        inst_names = [r['name'] for r in read_instances(ram, ib, None)]
        best = None
        for base, n in find_catalogs(ram, min_len=1):
            names = set(read_obhd(ram, base, n))
            score = sum(1 for nm in inst_names if nm in names)
            if score and (best is None or score > best[3]):
                best = (base, n, ib, score)
        if best is None:
            raise RuntimeError('no catalog holds the %s instance names' % track_name)
        return best
    best = None
    for base, n in find_catalogs(ram):
        names = set(read_obhd(ram, base, n))
        ib, score = find_instances(ram, names)
        if ib and (best is None or score > best[3]):
            best = (base, n, ib, score)
    if best is None:
        raise RuntimeError('no OBHD catalog with an instance table found')
    return best


def find_obhd(ram, lo=0x80100000, hi=0x80800000):
    """Longest catalog run (kept for diagnostics; find_track is authoritative)."""
    runs = find_catalogs(ram, lo, hi)
    if not runs:
        return None, 0
    return max(runs, key=lambda r: r[1])


def read_obhd(ram, base, count):
    """LOD records are 16 B from +0x1C: (f32 switch distance, cmds, pool, flags);
    LOD0 = +0x20/+0x24 (the stream every extractor uses), e.g. CAR3FRAME1 LOD1
    switches at 600.0 to cmds 0x80464148 (legacy T1 dump)."""
    out = {}
    for k in range(count):
        e = base + k * 88
        nm = _name(ram.rd(e, 16))
        lods = []
        for li in range(4):
            c = ram.u32(e + 0x20 + 16 * li)
            if 0x80000000 <= c < 0x80800000 and li * 16 + 0x28 <= 88:
                lods.append({'dist': ram.f32(e + 0x1C + 16 * li), 'cmds': c, 'pool': ram.u32(e + 0x24 + 16 * li)})
        out[nm] = {'index': k, 'entry': e, 'cmds': ram.u32(e + 0x20), 'pool': ram.u32(e + 0x24),
                   'radius': ram.f32(e + 0x10), 'lods': lods}
    return out


def find_instances(ram, names, lo=0x80100000, hi=0x80600000):
    """Run of 0x68-stride named records containing the most OBHD names."""
    d = ram.d
    best = (0, None)
    seen = set()
    for nm in names:
        key = nm.encode() + b'\0'
        for m in re.finditer(re.escape(key), d[lo - 0x80000000:hi - 0x80000000]):
            s = lo + m.start()
            if s & 3 or s in seen:
                continue
            # walk back to the first record of the run (any valid name)
            while _name(ram.rd(s - 0x68, 16)) is not None:
                s -= 0x68
            n = 0
            e = s
            while _name(ram.rd(e, 16)) is not None:
                seen.add(e)
                if _name(ram.rd(e, 16)) in names:
                    n += 1
                e += 0x68
            if n > best[0]:
                best = (n, s)
    return best[1], best[0]


def read_instances(ram, base, names):
    out = []
    e = base
    while True:
        nm = _name(ram.rd(e, 16))
        if nm is None:
            break
        m = [[ram.f32(e + 0x10 + r * 12 + c * 4) for c in range(3)] for r in range(3)]
        pos = [ram.f32(e + 0x34), ram.f32(e + 0x38), ram.f32(e + 0x3C)]
        out.append({'name': nm, 'entry': e, 'matrix': m, 'position': pos,
                    'in_obhd': names is not None and nm in names})
        e += 0x68
    return out
