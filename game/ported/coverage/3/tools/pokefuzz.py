#!/usr/bin/env python3
"""pokefuzz.py — PERTURBED real states for branches no captured state takes.

For a function T, start from its real contexts (capture cases, or for a T no
context reaches: the real contexts of its callers, still hooking T), and
perturb ONE global the code reads (absolute addresses parsed from the
generated C of T — or of the caller — e.g. game-mode words, option flags,
counters) to a small set of values (0, 1, 2, 3, 4, 7, 0xFF, -1, value^1,
value+1; floats 0, 1, -1, 1000). The perturbed dump is fed IDENTICALLY to the
ROM (REF) and the port (CAND) (oracle3 poke=). A candidate is kept when it
executes lines no kept case executes (greedy); ROM faults are INVALID and
dropped. This raises branch coverage; it never claims the perturbed state is
one the game reaches — the case file marks every such line `perturbed`.

  pokefuzz.py REACH.json BASE.json OUT.json --names a,b [--cands 80] [--keep 6]
  BASE.json: {name: {"cases": [...], "lines": [...]}} (choose/fuzzdirect output, merged)
"""
import json, os, random, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evalcases
from choose import candidates
from survey_all import read_dump

HERE = os.path.dirname(os.path.abspath(__file__))
CG = json.load(open(os.path.join(evalcases.ROOT, 'tools/plan/port_proto/callgraph.json')))
ACC = re.compile(r'pp_ld_(u8|s8|u16|s16|u32|s32|f32)\(\(?(0x8[0-9A-Fa-f]{7})u')
_DUMPS = {}


def dump_word(path, addr, kind):
    if path not in _DUMPS:
        if len(_DUMPS) > 8:
            _DUMPS.clear()
        _DUMPS[path] = read_dump(path)
    d = _DUMPS[path]; o = addr & 0x7FFFFF
    if kind in ('u8', 's8'):
        return d[o]
    if kind in ('u16', 's16'):
        return struct.unpack('>H', d[o:o + 2])[0]
    return struct.unpack('>I', d[o:o + 4])[0]


def globals_of(name):
    if name not in evalcases.MAN:
        return []
    path, lo, hi = evalcases.code_range(name)
    src = '\n'.join(open(path).read().split('\n')[lo - 1:hi])
    seen, out = set(), []
    for k, a in ACC.findall(src):
        a = int(a, 16)
        if a < 0x80800000 and (a, k) not in seen:
            seen.add((a, k)); out.append((a, k))
    return out


def values(kind, cur):
    if kind == 'f32':
        return [('%r' % v, 'f') for v in (0.0, 1.0, -1.0, 1000.0)]
    sz = {'u8': 'b', 's8': 'b', 'u16': 'h', 's16': 'h', 'u32': 'w', 's32': 'w'}[kind]
    mask = {'b': 0xFF, 'h': 0xFFFF, 'w': 0xFFFFFFFF}[sz]
    vs = [0, 1, 2, 3, 4, 7, 0xFF & mask, mask, (cur ^ 1) & mask, (cur + 1) & mask, (cur & ~0xFF | 0x80) & mask]
    if sz == 'w':
        vs += [0x400000, 0x200000]                 # game-state bit words (0x801174B4 family)
    seen, out = set(), []
    for v in vs:
        if v != cur and v not in seen:
            seen.add(v); out.append(('0x%X' % v, sz))
    return out


def opt(a, k, d):
    return a[a.index(k) + 1] if k in a else d


def main():
    a = sys.argv[1:]
    J = json.load(open(a[0])); reach, dumps = J['reach'], J['dumps']
    base = json.load(open(a[1])); outp = a[2]
    names = opt(a, '--names', '').split(',')
    ncand, keep = int(opt(a, '--cands', 80)), int(opt(a, '--keep', 6))
    items = []
    for n in names:
        rnd = random.Random(n)
        bcases = [c for c in base.get(n, {}).get('cases', []) if c.startswith('capture') or c.startswith('direct')]
        gl = globals_of(n)
        if not bcases:                              # unreached: hook T under its callers' contexts
            for c in sorted(set(CG['callers'].get(n, []))):
                for cc in candidates(c, reach, dumps, 4):
                    f = cc.split()
                    bcases.append('capture %s %s %s 8 # via caller %s context' % (n, f[2], f[3], c))
                gl += globals_of(c)
        bcases = bcases[:4]
        cands = []
        for bc in bcases:
            dump = bc.split()[2]
            for addr, kind in gl[:24]:
                try:
                    cur = dump_word(dump, addr, kind)
                except Exception:
                    continue
                for v, sz in values(kind, cur):
                    head = bc.split(' #')[0]
                    cands.append('%s poke=%08X:%s:%s # perturbed %s=%s (was 0x%X)' % (head, addr, v, sz, '%08X' % addr, v, cur))
        rnd.shuffle(cands)
        for c in cands[:ncand]:
            items.append((n, c))
    print('%d perturbed candidates for %d functions' % (len(items), len(names)), flush=True)
    res = evalcases.evaluate(items)
    by = {}
    for r in res:
        by.setdefault(r['name'], []).append(r)
    out = {}
    for n in names:
        have = set(base.get(n, {}).get('lines', []))
        chosen, got = [], set()
        pool = [r for r in by.get(n, []) if r['pass'] + r['fail'] > 0]
        while len(chosen) < keep:
            best = max(pool, key=lambda r: len(set(r['lines']) - have - got), default=None)
            if best is None or not (set(best['lines']) - have - got):
                break
            chosen.append(best); got |= set(best['lines']); pool.remove(best)
        out[n] = {'cases': [r['case'] for r in chosen], 'new_lines': sorted(got - have),
                  'fails': [r['case'] + ' => ' + r['first_fail'] for r in by.get(n, []) if r['fail']][:5],
                  'evaluated': len(by.get(n, []))}
    json.dump(out, open(outp, 'w'), indent=0)
    print('functions gaining lines: %d/%d, new lines %d' % (sum(1 for v in out.values() if v['new_lines']), len(names),
                                                          sum(len(v['new_lines']) for v in out.values())))


if __name__ == '__main__':
    main()
