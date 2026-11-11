#!/usr/bin/env python3
"""tools/sbs/compare.py — side-by-side comparison (docs/081). DEVELOPMENT ONLY.

  compare.py hashes EMU_DIR RUN_DIR [--max N] [--json OUT]
      per sbs frame, the 16 KB blocks whose masked hash differs (both hash.bin written with the
      same tools/sbs/expected.txt). Prints the first divergent frame and a per-frame summary.
  compare.py dumps EMU.bin RUN.bin [--mask expected.txt] [--limit N]
      byte ranges that differ between two big-endian 8 MB dumps (word granularity, runs merged
      when closer than 16 bytes), each with the expected.txt entry that covers it (if any).
"""
import struct, sys, os, json

REC = struct.Struct('<4I' + 'Q' * 512)
HERE = os.path.dirname(os.path.abspath(__file__))


def read_hashes(path):
    out = {}
    with open(path, 'rb') as f:
        while True:
            b = f.read(REC.size)
            if len(b) < REC.size:
                break
            r = REC.unpack(b)
            if r[0] != 0x31534253:
                raise SystemExit('bad record in ' + path)
            out[r[1]] = (r[2], r[3], r[4:])
    return out


def load_mask(path):
    ent = []
    for l in open(path):
        if l.startswith('#') or not l.strip():
            continue
        p = l.split(None, 3)
        try:
            lo, hi = int(p[0], 16), int(p[1], 16)
        except ValueError:
            continue
        ent.append((lo & 0x7FFFFF, ((hi - 1) & 0x7FFFFF) + 1, p[2] if len(p) > 2 else '', p[3].strip() if len(p) > 3 else ''))
    return ent


def inflight(d):
    """LOAD_IN_FLIGHT ranges of a big-endian dump (tools/sbs/sbs_common.h sbs_inflight)"""
    out = []
    for i in range(64):
        sl = 0x156D38 + i * 20
        p = struct.unpack('>I', d[sl + 12:sl + 16])[0]
        if not p or d[sl] != 0:
            continue
        sid = d[sl + 6]
        size = (struct.unpack('>I', d[0x2E580 + sid * 4:0x2E584 + sid * 4])[0] + 0x1F) & ~0x1F
        if 0 < size <= 0x800000:
            out.append((p & 0x7FFFFC, (p & 0x7FFFFF) + size, 'LOAD_IN_FLIGHT', 'slot %d id %d not loaded yet' % (i, sid)))
    return out


def cmd_hashes(a):
    emu, run = read_hashes(os.path.join(a[0], 'hash.bin')), read_hashes(os.path.join(a[1], 'hash.bin'))
    mx = None
    if '--max' in a:
        mx = int(a[a.index('--max') + 1])
    common = sorted(set(emu) & set(run))
    if mx is not None:
        common = [n for n in common if n <= mx]
    first = None
    rows = []
    for n in common:
        de = [i for i in range(512) if emu[n][2][i] != run[n][2][i]]
        if de:
            rows.append((n, emu[n][0], run[n][0], emu[n][1], run[n][1], de))
            if first is None:
                first = n
    print('frames compared: %d (emu %d, run %d)' % (len(common), len(emu), len(run)))
    if first is None:
        print('MATCH all %d frames' % len(common))
        last = common[-1] if common else -1
        print('RESULT matched=%d first_divergence=-1' % (last + 1))
    else:
        print('RESULT matched=%d first_divergence=%d' % (first, first))
        for r in rows[:int(a[a.index('--show') + 1]) if '--show' in a else 20]:
            n, fe, fr, se, sr, de = r
            blocks = ','.join('%06X' % (0x80000000 + i * 0x4000 & 0xFFFFFF) for i in de[:24])
            print('  n=%d field emu=%d run=%d state emu=%08X run=%08X: %d blocks %s%s' % (n, fe, fr, se, sr, len(de), blocks, ' ...' if len(de) > 24 else ''))
    if '--json' in a:
        json.dump({'frames': len(common), 'first': first, 'rows': [[r[0], r[5]] for r in rows]}, open(a[a.index('--json') + 1], 'w'))
    return 0 if first is None else 1


def cmd_dumps(a):
    e, r = open(a[0], 'rb').read(), open(a[1], 'rb').read()
    mask = load_mask(a[a.index('--mask') + 1]) if '--mask' in a else []
    mask = mask + inflight(e) + inflight(r)
    fr = int(a[a.index('--frame') + 1]) if '--frame' in a else 99
    if fr >= 3:
        mask = [m for m in mask if not m[2].startswith('BOOT:')]
    lim = int(a[a.index('--limit') + 1]) if '--limit' in a else 200
    import array
    we, wr = array.array('I', e), array.array('I', r)
    diffs = [i for i in range(len(we)) if we[i] != wr[i]] if len(e) < 1 else None
    # fast path with memoryview comparison by 4 KB pages
    diffs = []
    for pg in range(0, len(e), 4096):
        if e[pg:pg + 4096] != r[pg:pg + 4096]:
            for w in range(pg, pg + 4096, 4):
                if e[w:w + 4] != r[w:w + 4]:
                    diffs.append(w)
    runs = []
    for w in diffs:
        if runs and w - runs[-1][1] < 16:
            runs[-1][1] = w + 4
        else:
            runs.append([w, w + 4])
    tot = unexp = 0
    for lo, hi in runs:
        cov = [m for m in mask if m[0] < hi and m[1] > lo]
        # fully expected when every differing word of the range lies in some entry (union of entries)
        full = all(any(m[0] <= w < m[1] for m in cov) for w in range(lo, hi, 4)
                   if e[w:w + 4] != r[w:w + 4])
        tot += 1
        if not full:
            unexp += 1
        if (not full and unexp <= lim) or '--all' in a:
            ex = ' '.join('%08X/%08X' % (struct.unpack('>I', e[w:w + 4])[0], struct.unpack('>I', r[w:w + 4])[0]) for w in range(lo, min(hi, lo + 16), 4))
            print('%08X-%08X %5d B %-10s %s  emu/run: %s' % (0x80000000 + lo, 0x80000000 + hi, hi - lo, 'EXPECTED' if full else 'UNEXPECTED',
                                                         ('[' + cov[0][2] + ']') if cov else '', ex))
    print('ranges: %d, unexpected: %d' % (tot, unexp))
    return 1 if unexp else 0


if __name__ == '__main__':
    if len(sys.argv) < 4:
        print(__doc__)
        sys.exit(2)
    sys.exit({'hashes': cmd_hashes, 'dumps': cmd_dumps}[sys.argv[1]](sys.argv[2:]))
