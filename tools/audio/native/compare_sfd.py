#!/usr/bin/env python3
"""tools/audio/native/compare_sfd.py NATIVE_DIR TASKS.BIN [N] — the decompiled engine's SFD
blocks (native.c sfd.bin) against the emulator's (tools/audio/rec tasks.bin, pre-RSP chunks).

The native run starts from an RDRAM dump taken mid-session, so the recorded stream is
searched for the SFD equal to the native run's first one; from there both streams are
compared block by block (SFD header + every voice record up to the end marker, i.e. the
bytes the mixer reads; docs/063 sec. 2). Fields that hold N64 physical addresses of the
sample cache are compared too: the native run must stream the same lines.
Prints the match offset and per-block identical / differing counts; exits 1 if the first
N (default all) aligned blocks are not all identical."""
import os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '../rec'))
from tasks import read_tasks

SFD = 0xA10


def live(b):
    """SFD header + the voice records it counts (u16 +0), with the bytes the engine leaves
    unwritten on a path masked to 0: they keep whatever an earlier block left in that buffer
    (which buffer a subframe lands in depends on how many subframes a task carries, i.e. on
    AI timing), and the mixer never reads them (docs/063 sec. 2):
      catsrc[0] piece 2 pointer (+0x28) when its size (+0x2E) is 0;
      loop-start fields (+0x30..+0x3B, +0x3D, +0x3F, +0x4A) when the voice does not loop
      (end +0x48 == 0x4000) or has no loop piece (+0x30 == 0);
      catsrc[1] piece 2 pointer (+0x34) when its size (+0x3A) is 0."""
    n = struct.unpack_from('>H', b, 0)[0]
    out = bytearray(b[:0x10 + 0x50 * min(n, 32)])
    for v in range(min(n, 32)):
        o = 0x10 + 0x50 * v
        h = lambda x: struct.unpack_from('>H', out, o + x)[0]
        w = lambda x: struct.unpack_from('>I', out, o + x)[0]
        if h(0x2E) == 0:
            out[o + 0x28:o + 0x2C] = bytes(4)
        if h(0x48) == 0x4000 or w(0x30) == 0:
            out[o + 0x30:o + 0x3C] = bytes(12)
            out[o + 0x3D] = 0
            out[o + 0x3F] = 0
            out[o + 0x4A:o + 0x4C] = bytes(2)
        elif h(0x3A) == 0:
            out[o + 0x34:o + 0x38] = bytes(4)
    return bytes(out)


def native_blocks(d):
    raw = open(os.path.join(d, 'sfd.bin'), 'rb').read()
    out, o = [], 0
    while o < len(raw):
        b = raw[o + 12:o + 12 + SFD]
        o += 12 + SFD
        k = struct.unpack_from('<I', raw, o)[0]
        o += 4
        ch = []
        for _ in range(k):
            a, l = struct.unpack_from('<II', raw, o)
            ch.append((a, raw[o + 8:o + 8 + l]))
            o += 8 + l
        out.append((b, ch))
    return out


def chunks_differ(nch, pre):
    """native referenced bytes vs the recorded pre-RSP chunks, over every byte both have
    (rsprec records the bytes the reference RSP consumes, sometimes fewer than the field
    says). Returns the addresses of differing pieces."""
    bad = []
    for a, b in nch:
        for ca, cb in pre.items():
            lo, hi = max(a, ca), min(a + len(b), ca + len(cb))
            if lo < hi and b[lo - a:hi - a] != cb[lo - ca:hi - ca]:
                bad.append(a)
                break
    return bad


def rec_blocks(path, limit):
    out = []
    for t in read_tasks(path):
        for s in range(t['data_size']):
            a = t['data_ptr'] + s * SFD
            ch = t['pre'].get(a)
            if ch is None:
                ch = b''
            out.append((t['no'], s, ch, t['pre']))
        if len(out) >= limit:
            break
    return out


def diff_fields(a, b):
    """list of (voice, offset) where two live SFDs differ"""
    r = []
    for i in range(min(len(a), len(b))):
        if a[i] != b[i]:
            v = -1 if i < 0x10 else (i - 0x10) // 0x50
            off = i if i < 0x10 else (i - 0x10) % 0x50
            if not r or r[-1] != (v, off & ~3):
                r.append((v, off & ~3))
    return r


def main():
    nd, tp = sys.argv[1], sys.argv[2]
    nreq = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    nat = native_blocks(nd)
    rec = rec_blocks(tp, 10 ** 9)
    first = live(nat[0][0])
    cand = [i for i, r in enumerate(rec) if live(r[2][:SFD]) == first]
    if not cand:
        best = max(range(len(rec)), key=lambda i: sum(x == y for x, y in zip(live(rec[i][2]), first)))
        print('no recorded SFD equals the native first block; closest: task %d sfd %d, diffs %s' % (
            rec[best][0], rec[best][1], diff_fields(live(rec[best][2]), first)[:12]))
        return 1
    k = cand[0]
    print('native block 0 == recorded task %d sfd %d (%d candidate positions)' % (rec[k][0], rec[k][1], len(cand)))
    same = sames = 0
    firstdiff = firstsamp = None
    n = min(len(nat), len(rec) - k)
    for j in range(n):
        a, b = live(nat[j][0]), live(rec[k + j][2])
        if a == b:
            same += 1
        elif firstdiff is None:
            firstdiff = (j, rec[k + j][0], rec[k + j][1], diff_fields(a, b)[:16], len(a), len(b))
        bad = chunks_differ(nat[j][1], rec[k + j][3])
        if not bad:
            sames += 1
        elif firstsamp is None:
            firstsamp = (j, rec[k + j][0], rec[k + j][1], [hex(x) for x in bad])
    print('aligned blocks: %d, voice records identical: %d, referenced sample/codebook bytes identical: %d' % (n, same, sames))
    if firstdiff:
        print('first record difference: native block %d = recorded task %d sfd %d; (voice, field) %s; live bytes %d vs %d' % firstdiff)
    if firstsamp:
        print('first sample-byte difference: native block %d = recorded task %d sfd %d; pieces %s' % firstsamp)
        if firstdiff is None or firstsamp[0] < firstdiff[0]:
            firstdiff = firstsamp
    # recorded tasks covering the aligned blocks (for the audio comparison: mixval FIRST COUNT)
    if rec[k][1] == 0:
        import collections
        tot = collections.Counter(r[0] for r in rec)
        got = collections.Counter(rec[k + j][0] for j in range(n))
        full = [t for t in sorted(got) if got[t] == tot[t]]
        print('ALIGN %d %d %d' % (rec[k][0], len(full), sum(tot[t] for t in full)))
    lim = nreq or n
    ok = firstdiff is None or firstdiff[0] >= lim
    print('RESULT %s: first %d aligned blocks %s' % ('PASS' if ok else 'FAIL', lim, 'identical' if ok else 'differ'))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
