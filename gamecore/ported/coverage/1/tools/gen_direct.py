#!/usr/bin/env python3
"""gen_direct.py HARVESTDIR DUMPLIST OUT [PER_DUMP] [NDUMPS] [NAMES...] — direct-case
candidates (synthetic arguments on REAL dump states) for GROUP functions.
Per parameter the value pool is, in order: the function's own harvested real
args (argharvest.c), harvested args of functions from the same decomp source
file at the same position, then generic pools (pointer-like parameters: the
most frequent real pointer arguments seen anywhere; ints: small/edge values;
floats: frequent real float args + edge values). Parameter kind comes from the
generated C (used inside a pp_ld/pp_st address -> pointer). Deterministic
(seeded by name). The selector keeps only lines that add C coverage."""
import collections, json, os, random, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.abspath(os.path.join(HERE, '../../..'))
GROUP = os.environ.get('GROUP', 'unknown')
man = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
by_addr = {int(r['addr'], 16): n for n, r in man.items()}
hd, dl, out = sys.argv[1], sys.argv[2], sys.argv[3]
per = int(sys.argv[4]) if len(sys.argv) > 4 else 24
nd = int(sys.argv[5]) if len(sys.argv) > 5 else 8
only = set(sys.argv[6:])
dumps = [l.strip() for l in open(dl) if l.strip()]
own = collections.defaultdict(set)
ptrc, fltc = collections.Counter(), collections.Counter()
for f in os.listdir(hd):
    if not f.endswith('.tsv'): continue
    for l in open(os.path.join(hd, f)):
        w = l.split()
        a = int(w[0], 16); v = tuple(int(x, 16) for x in w[1:])
        n = by_addr.get(a)
        if n: own[n].add(v)
        for x in v[:4]:
            if 0x80000400 <= x < 0x80800000 and x & 3 == 0: ptrc[x] += 1
        for x in v[4:6]:
            fl = struct.unpack('>f', struct.pack('>I', x))[0]
            if x and abs(fl) < 1e7 and fl == fl: fltc[x] += 1
PTR = [p for p, _ in ptrc.most_common(48)]
FLT = [x for x, _ in fltc.most_common(24)] + [struct.unpack('>I', struct.pack('>f', v))[0] for v in
       (0.0, 1.0, -1.0, 0.5, 2.0, 10.0, 100.0, -100.0, 1000.0, 0.001, 3.14159, -0.5, 30.0)]
INT = [0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 15, 16, 31, 32, 63, 64, 100, 127, 128, 255, 256, 1000,
       -1, -2, 0x7FFF, 0x8000, 0xFFFF, 0x10000, 0x7FFFFFFF]
by_file = collections.defaultdict(list)
for n, r in man.items(): by_file[r.get('source_file')].append(n)

def sig_and_kinds(n):
    src = open(os.path.join(P, man[n]['file'])).read()
    m = re.search(r'PPPortInfo pp_info_%s = \{[^}]*\}' % re.escape(n), src)
    sig = re.findall(r'"([^"]*)"', m.group(0))[1]
    hm = re.search(r'\n\S[^\n]* pp_%s\(([^)]*)\)\n\{' % re.escape(n), src)
    plist = [p.strip().split() for p in hm.group(1).split(',')] if hm and hm.group(1).strip() not in ('', 'void') else []
    params = [p[-1] for p in plist]
    ctypes = [p[0] for p in plist]
    body = src[hm.end():src.find('\nPPRet pp_thunk_%s' % n)] if hm else ''
    kinds = []
    for i, k in enumerate(sig):
        if k in 'fd': kinds.append(k); continue
        p = params[i] if i < len(params) else None
        ptr = False
        if p:
            for mm in re.finditer(r'pp_(ld|st)_\w+\(', body):
                seg = body[mm.end():mm.end() + 160]
                depth, j = 1, 0
                while j < len(seg) and depth:
                    depth += seg[j] == '('; depth -= seg[j] == ')'; j += 1
                addr = seg[:j]
                if mm.group(1) == 'st': addr = addr.split(', ')[0]
                if re.search(r'\b%s\b' % re.escape(p), addr): ptr = True; break
        kinds.append('p' if ptr else 'i')
    return sig, kinds, ctypes

def narrow(v, ct):
    # a real o32 caller passes promoted args: sign/zero-extended to the declared type
    v &= 0xFFFFFFFF
    if ct == 's8': v &= 0xFF; return v - 0x100 if v & 0x80 else v
    if ct == 'u8': return v & 0xFF
    if ct == 's16': v &= 0xFFFF; return v - 0x10000 if v & 0x8000 else v
    if ct == 'u16': return v & 0xFFFF
    return v

def okval(v):
    # never a pointer into the oracle scratch (stack locals of a harvested caller)
    return not (0x80800000 <= (v & 0xFFFFFFFF) < 0x80840000 or 0x00800000 <= (v & 0xFFFFFFFF) < 0x00840000)

def fmt(k, v):
    if k == 'f': return 'f:%r' % struct.unpack('>f', struct.pack('>I', v & 0xFFFFFFFF))[0]
    if k == 'd': return 'd:%r' % v
    return '0x%X' % (v & 0xFFFFFFFF)

lines = []
names = sorted((n for n, r in man.items() if r.get('subsystem') == GROUP and r.get('compiles')), key=lambda n: man[n]['addr'])
if only: names = [n for n in names if n in only]
# -O3 group internals entered with non-o32 registers (argmaps): a direct case
# (o32 args) cannot reproduce their entry, so none are generated
ipa = set()
for f in (os.path.join(P, '../../tools/port/data/argmaps.txt'), os.path.join(P, 'coverage/1/argmaps.txt')):
    for l in open(f):
        if l.strip() and not l.startswith('#'): ipa.add(l.split()[0])
names = [n for n in names if n not in ipa]
for n in names:
    sig, kinds, ctypes = sig_and_kinds(n)
    rnd = random.Random(n)
    sib = [s for s in by_file.get(man[n].get('source_file'), []) if s != n]
    pools = []
    for i, k in enumerate(kinds):
        if k == 'd': pools.append([0.0, 1.0, -1.0, 100.0]); continue
        idx = i if i < 4 else None
        mine = [t[idx] for t in own.get(n, ()) if idx is not None and okval(t[idx])] if k != 'f' else \
               [t[4 + i] for t in own.get(n, ()) if i < 3]
        sibv = [t[idx] for s in sib for t in own.get(s, ()) if okval(t[idx])] if (k != 'f' and idx is not None) else []
        if k == 'p':
            mine = [v for v in mine if 0x80000400 <= v < 0x80800000] or mine

        if k == 'f': pools.append((mine, [], FLT))
        elif k == 'p': pools.append((mine, sibv, PTR + INT[:4]))
        else: pools.append((mine, sibv, INT + PTR[:8]))
    ds = dumps[:] ; rnd.shuffle(ds); ds = ds[:nd] if sig else dumps
    for d in ds:
        seen = set()
        for c in range(per if sig else 1):
            args = []
            for i, (k, pool) in enumerate(zip(kinds, pools)):
                if k == 'd': args.append(fmt('d', rnd.choice(pool))); continue
                mine, sibv, gen = pool
                r = rnd.random()
                src = mine if (mine and r < 0.4) else sibv if (sibv and r < 0.6) else gen
                if c < 6 and not mine:          # conservative first: small ints / real pointers
                    src = (INT[:8] if k == 'i' else PTR if k == 'p' else src) if not (sibv and r < 0.6) else sibv
                v = rnd.choice(src)
                if k in 'ip' and i < len(ctypes): v = narrow(v, ctypes[i])
                args.append(fmt(k, v))
            t = ' '.join(args)
            if t in seen: continue
            seen.add(t)
            lines.append(('direct %s %s %s' % (n, d, t)).rstrip())
open(out, 'w').write('\n'.join(lines) + '\n')
print('%d direct candidates for %d functions' % (len(lines), len(names)))
