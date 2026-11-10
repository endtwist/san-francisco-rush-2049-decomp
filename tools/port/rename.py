#!/usr/bin/env python3
"""tools/port/rename.py — apply tools/port/data/names.tsv to the tree (idempotent).

  rename.py [--part wave1] [--dry]

For every row SYMBOL -> NAME of the part (only `wave1` is implemented; wave-2 rows
are recorded in names.tsv and wait for their batch's regen, see docs/059 sec. 14):
  - the port source gen/<sub>/SYMBOL.c -> gen/<sub>/NAME.c (names.canon: pp_<s>,
    pp_info_<s>, pp_thunk_<s>, the registry name string, comments); an override
    gamecore/ported/overrides/SYMBOL.c likewise;
  - functable.json: key NAME, `symbol` = SYMBOL (gen_all.py ports the decomp
    symbol and emits it under NAME);
  - gen/registry.c, gen/sources.mk, gen/manifest.json, fninfo.tsv;
  - every gating case / map / data file that names the function (test/*.txt,
    coverage/**/*.txt, tools/port/data/*.txt, known_failures.txt), JSON/TSV
    evidence (contexts.json, coverage reports), the mutation archive
    tools/port/data/mutation/wave1.json (keys + src; the archived sha no longer
    matches the renamed source, so the function loses V3 until mutgate.py
    measures it again — never re-stamped by hand);
  - registry-name string literals in gamecore/ported/shims/*.c and test/*.c
    (pp_lookup_name roots).
Other ports' pp_call labels ("SYMBOL") are diagnostic strings of THEIR sources and
are left alone (changing them would change those sources and their evidence).
"""
import glob, json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import names as N

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
P = os.path.join(ROOT, 'gamecore/ported')
DRY = '--dry' in sys.argv
changed = []


def put(path, text):
    old = open(path).read() if os.path.exists(path) else None
    if old != text:
        changed.append(os.path.relpath(path, ROOT))
        if not DRY:
            open(path, 'w').write(text)


def sub_all(text, rows):
    for s, n in rows:
        text = N.path_re(s).sub(lambda m: m.group(1) + n + '.c', text)
        text = N.token_re(s).sub(lambda m: m.group(1) + n, text)
    return text


def strlit(text, rows):
    for s, n in rows:
        text = text.replace('"%s"' % s, '"%s"' % n)
    return text


def main():
    rows = [(s, n) for p, a, s, n, ev in N.load('wave1')]
    addrs = {s: a for p, a, s, n, ev in N.load('wave1')}
    # 1. port sources
    for s, n in rows:
        for src in glob.glob(os.path.join(P, 'gen', '*', s + '.c')) + glob.glob(os.path.join(P, 'overrides', s + '.c')):
            dst = os.path.join(os.path.dirname(src), n + '.c')
            put(dst, N.canon(open(src).read(), s, n))
            changed.append('rm ' + os.path.relpath(src, ROOT))
            if not DRY:
                os.remove(src)
    # 2. functable.json
    ft = os.path.join(HERE, 'data', 'functable.json')
    t = json.load(open(ft))
    for s, n in rows:
        if s in t:
            v = t.pop(s)
            assert v['addr'] == addrs[s], (s, hex(v['addr']))
            v['symbol'] = s
            t[n] = v
    put(ft, json.dumps(t, indent=1, sort_keys=True) + '\n' if open(ft).read().endswith('\n') else json.dumps(t, indent=1, sort_keys=True))
    # 3. registry, build list, manifest, fninfo, data/case/map files, JSON/TSV evidence
    files = [os.path.join(P, 'gen', f) for f in ('registry.c', 'sources.mk', 'manifest.json')]
    files += [os.path.join(HERE, 'data', 'fninfo.tsv'), os.path.join(P, 'known_failures.txt'),
              os.path.join(HERE, 'data', 'mutation', 'wave1.json')]
    files += glob.glob(os.path.join(HERE, 'data', '*.txt'))
    files += glob.glob(os.path.join(P, 'test', '*.txt')) + glob.glob(os.path.join(P, 'test', '*.json'))
    for ext in ('txt', 'json', 'tsv'):
        files += glob.glob(os.path.join(P, 'coverage', '**', '*.' + ext), recursive=True)
    for f in sorted(set(files)):
        if os.path.basename(f) == 'names.tsv':
            continue
        put(f, sub_all(open(f).read(), rows))
    # 4. registry-name string literals (pp_lookup_name roots) in test/shim C sources
    for f in glob.glob(os.path.join(P, 'shims', '*.c')) + glob.glob(os.path.join(P, 'test', '*.c')):
        put(f, strlit(open(f).read(), rows))
    for c in changed:
        print(('would change ' if DRY else 'changed ') + c)
    print('rename: %d rows, %d files %s' % (len(rows), len(changed), 'to change' if DRY else 'changed'))


if __name__ == '__main__':
    main()
