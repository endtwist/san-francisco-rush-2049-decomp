#!/usr/bin/env python3
"""Validation of tools/census/rom_map.json against the ROM (used by test.sh).

  1. coverage : regions sorted by start tile [0, 0xC00000) exactly - no gap, no overlap
  2. content  : every resource region re-decodes (method from the loader tables) to its
                decoded_size / sha1 and consumes exactly [start, end); code images likewise;
                padding regions are all 0x00 (or 0xFF)
  3. table    : the 183 resource entries in the map == the loader tables in the game code image
  4. static   : the set of call sites of the request API 0x80097798 found by scanning all code
                (boot, game, ovl_a, ovl_b) equals the documented set in labels.py (+ the 0x800C9334
                wrapper); the id register (a0, or t0 for the wrapper) is resolved at every site by a
                reaching-definitions data-flow over the whole function (dataflow.py): no constant in
                0x45..0x4B (res069-075) reaches any site, and the computed-id sites are exactly the
                documented families
  5. trailer  : the 8 bytes after res059's DEFLATE stream are its CRC32 + ISIZE (gzip-style trailer)
usage: check_map.py [rom_map.json] [--patch seg:vram=word ...]   (--patch: mutation tests)"""
import json, os, sys, struct, hashlib, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import romimg, restable, xref, dataflow
from labels import STATIC_REFS

HERE = os.path.dirname(os.path.abspath(__file__))
CUT_LO, CUT_HI = 0x45, 0x4B          # res069-075
# request sites whose id is computed (base + variable); each is a documented family in labels.py
DYNAMIC_SITES = ['game 800979EC', 'game 800A519C', 'game 800B4254', 'game 800B42A4', 'game 800BB4F8', 'game 800BB604',
                 'game 800BB9E4', 'game 800BBA68', 'game 800BBC00', 'game 800BBCE0', 'game 800BBEA8',
                 'ovla 8038D0F0', 'ovla 80390CD4']
PATCHES = []                         # --patch seg:vram=word (mutation tests only)
fails = []
def check(ok, msg):
    if not ok: fails.append(msg)

def main():
    args = sys.argv[1:]
    while '--patch' in args:
        k = args.index('--patch'); PATCHES.append(args[k + 1]); del args[k:k + 2]
    path = args[0] if args else os.path.join(HERE, 'rom_map.json')
    m = json.load(open(path))
    img, res = restable.load(); r = img.r
    check(hashlib.sha1(r).hexdigest() == m['rom_sha1'], 'ROM sha1 differs from map')
    regs = sorted(m['regions'], key=lambda g: int(g['start'], 16))
    p = 0
    for g in regs:
        s, e = int(g['start'], 16), int(g['end'], 16)
        check(s == p, 'gap/overlap at 0x%06X (region %s starts 0x%06X)' % (p, g['name'], s))
        check(e - s == g['size'] and e > s, 'bad size %s' % g['name'])
        p = e
    check(p == len(r) == 0xC00000, 'coverage ends at 0x%X' % p)
    print('coverage: %d regions tile 0x000000-0x%06X' % (len(regs), p))
    nres = 0
    for g in regs:
        s, e = int(g['start'], 16), int(g['end'], 16)
        if g['kind'] == 'resource':
            nres += 1
            ent = res[g['id']]
            check(ent['rom'] == s, 'res%d rom start' % g['id'])
            d, used = restable.decode(r, ent)
            check(len(d) == g['decoded_size'] and s + used == e, 'res%d decode size/extent' % g['id'])
            check(hashlib.sha1(d).hexdigest() == g['sha1'], 'res%d sha1' % g['id'])
        elif g['kind'] == 'code' and 'method' in g:
            d, used = romimg.inflate_at(r, s)
            check(s + used == e and hashlib.sha1(d).hexdigest() == g['sha1'], 'code image %s' % g['name'])
        elif g['kind'] == 'trailer':
            pass                                   # checked below (res059 CRC32/ISIZE)
        elif g['kind'] == 'padding':
            check(set(r[s:e]) <= {0} or set(r[s:e]) <= {0xFF}, 'padding %s not uniform' % g['name'])
    check(nres == restable.N_RES == len({g['id'] for g in regs if g['kind'] == 'resource'}), 'resource count %d' % nres)
    print('content: %d resources re-decoded, code images and padding verified' % nres)
    # static load-site census: every jal of the request API / its wrapper, id register resolved by
    # reaching-definitions data-flow over the whole enclosing function (dataflow.py)
    patches = {}
    for p in PATCHES:
        seg, rest = p.split(':'); a, wv = rest.split('=')
        patches.setdefault(seg, {})[int(a, 16)] = int(wv, 16)
    codes = dataflow.images(img, patches)
    calls = []; resolved = {}
    for c in codes:
        fl = dataflow.Flow(c)
        for i, w in enumerate(c.w):
            if w >> 26 != 3: continue
            t = ((w & 0x3FFFFFF) << 2) | 0x80000000
            if t not in (0x80097798, 0x800C9334): continue
            pc = c.base + 4 * i
            calls.append((c.name, pc))
            if (c.name, pc) == ('game', 0x800C935C): continue       # inside the wrapper: id = its t0
            vals = fl.values(pc, 4 if t == 0x80097798 else 8)
            resolved[(c.name, pc)] = vals
            for v in vals:
                if isinstance(v, int):
                    check(not (CUT_LO <= v <= CUT_HI), 'constant id 0x%X reaches request site %s %08X' % (v, c.name, pc))
                    check(0 <= v < restable.N_RES, 'constant id 0x%X out of range at %s %08X' % (v, c.name, pc))
    consts = sorted({v for vs in resolved.values() for v in vs if isinstance(v, int)})
    dyn = sorted('%s %08X' % k for k, vs in resolved.items() if any(not isinstance(v, int) for v in vs))
    # every computed (non-constant) id must be one of the documented expression sites
    check(set(dyn) == set(DYNAMIC_SITES), 'computed-id request sites changed: %s' % sorted(set(dyn) ^ set(DYNAMIC_SITES)))
    documented = set()
    for v in STATIC_REFS.values():
        for ref in v:
            for tok in ref['site'].replace('ovl_a ', '').split('/'):
                documented.add(int(tok.strip(), 16))
    wrapper_calls = {a for nm, a in calls if a in (0x800C9384, 0x800C938C, 0x800C9394, 0x800CA374, 0x800CA37C, 0x800CA384)}
    api_calls = {a for nm, a in calls} - wrapper_calls
    undoc = sorted(a for a in api_calls if not ({a, a + 4} & documented) and a != 0x800C935C)
    check(not undoc, 'undocumented request sites: %s' % ', '.join('%08X' % a for a in undoc))
    print('static: %d request-API call sites + %d wrapper calls, all documented; data-flow resolves %d sites to '
          'constants %s, %d to computed ids; no path delivers 0x%X-0x%X' % (len(api_calls), len(wrapper_calls),
          len(resolved) - len(dyn), ','.join('0x%X' % v for v in consts), len(dyn), CUT_LO, CUT_HI))
    # res059 is followed by its gzip-style trailer: CRC32 + ISIZE of the decoded data (little-endian)
    e59 = res[59]; d59, u59 = restable.decode(r, e59)
    tr = r[e59['rom'] + u59:e59['rom'] + u59 + 8]
    check(struct.unpack('<II', tr) == (zlib.crc32(d59) & 0xFFFFFFFF, len(d59)), 'res059 trailer is not CRC32/ISIZE of res059')
    t = [g for g in regs if int(g['start'], 16) == e59['rom'] + u59]
    check(len(t) == 1 and t[0]['kind'] == 'trailer' and t[0]['size'] == 8, 'map does not label the res059 trailer')
    print('trailer: 8 bytes at 0x%06X = CRC32 0x%08X + ISIZE 0x%X of decoded res059' % (e59['rom'] + u59, zlib.crc32(d59), len(d59)))
    for f in fails: print('FAIL', f)
    sys.exit(1 if fails else 0)

if __name__ == '__main__':
    main()
