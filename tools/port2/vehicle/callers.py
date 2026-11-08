#!/usr/bin/env python3
"""callers.py [NAME...] — static jal callers of vehicle-batch functions (race_t1
image) + which callers the survey reached (any dump, any budget cached)."""
import glob, gzip, json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'gamecore-build'))
t = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
fns = sorted((v['addr'], v['size'], k) for k, v in t.items())
by = {a: k for a, s, k in fns}
d = gzip.open(os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz')).read()
callers, ptrs = {}, {}
for a, s, k in fns:
    for pc in range(a, a + s, 4):
        w = int.from_bytes(d[pc & 0x1FFFFFFF:(pc & 0x1FFFFFFF) + 4], 'big')
        if w >> 26 == 3:
            tg = 0x80000000 | ((w & 0x3FFFFFF) << 2)
            callers.setdefault(tg, set()).add(k)
# words equal to a function address anywhere in the image data = pointer tables
img = d[0x86A50:0x86A50 + 0x120000]
reach = {}
for f in glob.glob(os.path.join(GCB, 'wave2-vehicle/survey/*.tsv')):
    for line in open(f):
        p, ok, ic, hl = (line.rstrip('\n').split('\t') + [''] * 4)[:4]
        if ok == '1' and hl:
            for e in hl.split(','):
                reach.setdefault(int(e.split(':')[0], 16), set()).add(int(p, 16))
okparents = set()
for f in glob.glob(os.path.join(GCB, 'wave2-vehicle/survey/*.tsv')):
    for line in open(f):
        p, ok = line.split('\t')[:2]
        if ok == '1': okparents.add(int(p, 16))
names = sys.argv[1:]
for n in names:
    a = t[n]['addr']
    pt = [hex(0x80086A50 + i) for i in range(0, len(img) - 3, 4) if int.from_bytes(img[i:i+4], 'big') == a]
    print('%s 0x%08X  ptr-refs:%s  runs-as-parent-ok:%s' % (n, a, pt[:4], a in okparents))
    for c in sorted(callers.get(a, [])):
        ca = t[c]['addr']
        print('   caller %-26s 0x%08X reached-by:%d  callers-of-caller:%s' % (c, ca, len(reach.get(ca, ())),
              ','.join(sorted(callers.get(ca, [])))[:120]))
