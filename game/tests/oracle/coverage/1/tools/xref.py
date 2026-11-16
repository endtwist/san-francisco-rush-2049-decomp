#!/usr/bin/env python3
"""xref.py DUMP [NAME...] — jal callers + address references (lui/addiu pairs, data
words) of game functions inside one RDRAM dump, mapped to the containing function
of every image (functions.csv; ovl ranges only when the bytes look like code)."""
import bisect, csv, gzip, os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../../../..'))
rows = list(csv.DictReader(open(os.path.join(ROOT, 'tools/plan/inventory/functions.csv'))))
def load(p):
    d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
    if not (d[0x400] == 0x3C and d[0x401] == 0x08):
        b = bytearray(d); b[0::4], b[1::4], b[2::4], b[3::4] = d[3::4], d[2::4], d[1::4], d[0::4]; d = bytes(b)
    return d
def index(img_filter=None):
    fs = sorted((int(r['addr'], 16), int(r['end'], 16), r['name'] or r['addr'], r['image']) for r in rows
                if img_filter is None or r['image'] in img_filter)
    return fs
def owner(fs, starts, a):
    i = bisect.bisect_right(starts, a) - 1
    if i >= 0 and fs[i][0] <= a < fs[i][1]: return fs[i]
    return None
def scan(d, images):
    fs = index(images); starts = [f[0] for f in fs]
    jal, refs = {}, {}
    lo = min(f[0] for f in fs); hi = max(f[1] for f in fs)
    lui = {}
    for a in range(lo, hi, 4):
        w = struct.unpack_from('>I', d, a & 0x7FFFFF)[0]
        op = w >> 26
        if op == 3:
            t = (a & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
            o = owner(fs, starts, a)
            if o: jal.setdefault(t, []).append((a, o))
        elif op == 15:
            lui[(w >> 16) & 31] = ((w & 0xFFFF) << 16, a)
        elif op in (9, 13):   # addiu / ori
            rs = (w >> 21) & 31
            if rs in lui and a - lui[rs][1] < 64:
                imm = w & 0xFFFF
                v = (lui[rs][0] + (imm - 0x10000 if (op == 9 and imm & 0x8000) else imm)) & 0xFFFFFFFF
                o = owner(fs, starts, a)
                if o: refs.setdefault(v, []).append((a, o))
    return jal, refs
def data_refs(d, targets):
    out = {}
    tset = set(targets)
    for off in range(0, len(d), 4):
        v = struct.unpack_from('>I', d, off)[0]
        if v in tset: out.setdefault(v, []).append(0x80000000 | off)
    return out
if __name__ == '__main__':
    d = load(sys.argv[1])
    names = sys.argv[2:]
    byname = {r['name']: int(r['addr'], 16) for r in rows if r['image'] == 'game'}
    imgs = {'static', 'game'}
    if struct.unpack_from('>I', d, 0x38A400)[0] != 0: imgs |= {'ovl1'} if 'ovl' not in os.environ.get('NOOVL', '') else set()
    jal, refs = scan(d, imgs)
    dr = data_refs(d, [byname[n] for n in names])
    for n in names:
        a = byname[n]
        print('%s 0x%08X jal=%s refs=%s data=%s' % (n, a,
              ' '.join(sorted({o[2] for _, o in jal.get(a, [])})),
              ' '.join(sorted({o[2] for _, o in refs.get(a, [])})),
              ' '.join('%08X' % x for x in dr.get(a, [])[:6])))
