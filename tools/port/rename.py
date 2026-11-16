#!/usr/bin/env python3
"""tools/port/rename.py — apply tools/port/data/names.tsv to the tree (idempotent).

  rename.py [--part wave1] [--dry | --check]

Idempotent: a second run changes nothing (`--check` = dry run that exits 1 if
any file would change; run it after every rename / regen). The conventions it
keeps (docs/059 sec. 14.2), which a blind token substitution would break:
  - functable.json stays KEYED BY THE DECOMP SYMBOL (port.py resolves symbols
    through it) and carries `name`;
  - gen/manifest.json is keyed by NAME and keeps `"symbol": SYMBOL` (gen_all.py
    writes it so);
  - port.py / gen_all.py inputs keyed by symbol are not renamed: romslots.txt
    (FUNC LOCAL ...), linkaddrs.txt (FUNC.LOCAL), context_ports.txt (SYMBOL GROUP).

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
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'gamecore')   # the tree: gamecore (reference, default) | game | a path (tools/refactor/tree.sh, docs/129)
GCN = os.path.basename(os.path.normpath(GCT))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  the tree's layout (docs/133): every ported/ path goes through layout.path / glob
L = lambda rel: layout.path(GCT, 'ported/' + rel)
CHECK = '--check' in sys.argv
DRY = '--dry' in sys.argv or CHECK
# port.py / gen_all.py inputs keyed by the decomp symbol: never renamed
SYMBOL_KEYED = ('romslots.txt', 'linkaddrs.txt', 'context_ports.txt', 'names.tsv')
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
        for src in layout.glob(GCT, 'ported/gen/*/' + s + '.c') + layout.glob(GCT, 'ported/overrides/' + s + '.c'):
            dst = os.path.join(os.path.dirname(src), n + '.c')
            put(dst, N.canon(open(src).read(), s, n))
            changed.append('rm ' + os.path.relpath(src, ROOT))
            if not DRY:
                os.remove(src)
    # 2. functable.json: keyed by the decomp symbol, `name` = the evidence name
    ft = os.path.join(HERE, 'data', 'functable.json')
    raw = open(ft).read()
    t = json.loads(raw)
    for s, n in rows:
        if s not in t and n in t:          # an earlier rename.py re-keyed it: undo
            v = t.pop(n)
            v.pop('symbol', None)
            t[s] = v
        if s in t:
            assert t[s]['addr'] == addrs[s], (s, hex(t[s]['addr']))
            t[s]['name'] = n
    put(ft, json.dumps(t, indent=1, sort_keys=True) + ('\n' if raw.endswith('\n') else ''))
    # 2b. gen/manifest.json: keyed by the name, "symbol" = the decomp symbol, "file" = the renamed port
    mf = L('gen/manifest.json')
    if os.path.exists(mf):
        raw = open(mf).read()
        m = json.loads(raw)
        fns = m.get('functions', m)
        for s, n in rows:
            if s in fns and n not in fns:
                fns[n] = fns.pop(s)
            if n in fns:
                fns[n]['symbol'] = s
                if 'file' in fns[n]:
                    fns[n]['file'] = N.path_re(s).sub(lambda mm: mm.group(1) + n + '.c', fns[n]['file'])
        put(mf, json.dumps(m, indent=1, sort_keys=True) + ('\n' if raw.endswith('\n') else '')
            if raw == json.dumps(json.loads(raw), indent=1, sort_keys=True) + ('\n' if raw.endswith('\n') else '')
            else json.dumps(m, indent=1) + ('\n' if raw.endswith('\n') else ''))
    # 3. registry, build list, fninfo, data/case/map files, JSON/TSV evidence
    files = [L('gen/' + f) for f in ('registry.c', 'sources.mk')]
    files += [os.path.join(HERE, 'data', 'fninfo.tsv'), L('known_failures.txt'),
              os.path.join(HERE, 'data', 'mutation', 'wave1.json')]
    files += glob.glob(os.path.join(HERE, 'data', '*.txt'))
    files += glob.glob(os.path.join(L('test'), '*.txt')) + glob.glob(os.path.join(L('test'), '*.json'))
    for ext in ('txt', 'json', 'tsv'):
        files += glob.glob(os.path.join(L('coverage'), '**', '*.' + ext), recursive=True)
    for f in sorted(set(files)):
        if os.path.basename(f) in SYMBOL_KEYED:
            continue
        put(f, sub_all(open(f).read(), rows))
    # 4. registry-name string literals (pp_lookup_name roots) in test/shim C sources
    for f in glob.glob(os.path.join(L('shims'), '*.c')) + glob.glob(os.path.join(L('test'), '*.c')):
        put(f, strlit(open(f).read(), rows))
    for c in changed:
        print(('would change ' if DRY else 'changed ') + c)
    print('rename: %d rows, %d files %s' % (len(rows), len(changed), 'to change' if DRY else 'changed'))
    if CHECK and changed:
        print('FAIL rename.py --check: the tree is not at the rename fixpoint (a run would change the files above)')
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
