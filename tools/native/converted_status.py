#!/usr/bin/env python3
"""tools/native/converted_status.py -- tools/native/converted.tsv: every function converted to native code, with its diffcheck status.

  tools/native/converted_status.py [DIFFCHECK_JSON ...]

The rows are the converted functions of the tree: the rows of the previous converted.tsv (function, file, ROM address, lane, kind) checked against the
tree, plus the functions of the registry manifest (game/runtime/manifest.tsv) whose file includes native/types.h and that the table did not list yet.
A row is checked by its ROM address:

  - a source file whose header names the address (`ROM: 0xADDR`) carries it: the row takes that file (a file moved or renamed by the cleanup) and the
    name of the address in the manifest (a function renamed by it);
  - no source names the address any more (the function was deleted): the row is dropped.

Status of a row (the `--json` file of one `diffcheck --json F.json ...` run per argument, later files win; the status comes from the cases of the
tree as it is now, nothing is carried over from an earlier tree): PASS (all cases), FAIL (cases failed), NOCASES (no recorded call: unverified, not
failed), NOSRC (the harness cannot start the function: the reason is in the detail), ERROR (the harness failed on it), NOTRUN (not run yet).
"""
import json, os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
GAME = os.path.join(ROOT, 'game')
TSV = os.path.join(ROOT, 'tools', 'native', 'converted.tsv')


def rom_files():
    """ROM address -> [(file relative to game/, source text)] for the `ROM: 0xADDR` header lines of the tree's sources"""
    out = {}
    for dp, dn, fn in os.walk(GAME):
        dn[:] = [d for d in dn if d not in ('tests', 'test', 'fixtures')]
        for f in sorted(fn):
            if not f.endswith('.c'):
                continue
            p = os.path.join(dp, f)
            try:
                text = open(p, errors='replace').read()
            except OSError:
                continue
            for m in re.finditer(r'ROM:\s*0x([0-9A-Fa-f]{8})', text[:6000]):
                out.setdefault(int(m.group(1), 16), []).append((os.path.relpath(p, GAME), text))
    return out


def manifest():
    m = {}
    f = os.path.join(GAME, 'runtime', 'manifest.tsv')
    for l in list(open(f))[1:]:
        t = l.rstrip('\n').split('\t')
        if len(t) >= 7 and t[0].startswith('0x'):
            m[int(t[0], 16)] = (t[1], re.sub(r'^game/', '', t[6]))
    return m


def main():
    res = {}
    for jf in sys.argv[1:]:
        for x in json.load(open(jf)):
            res[x['addr']] = x
    old = {}
    if os.path.exists(TSV):
        for l in list(open(TSV))[1:]:
            t = l.rstrip('\n').split('\t')
            if len(t) >= 5:
                old[int(t[2], 16)] = t
    roms, man = rom_files(), manifest()
    rows, dropped, moved = {}, [], []
    for a, t in old.items():
        name, file_, lane, kind = t[0], t[1], t[3], t[4]
        where = roms.get(a, [])
        if not where:
            dropped.append((name, file_, a))
            continue
        if file_ not in [w[0] for w in where]:
            file_ = where[0][0]
            moved.append((t[0], t[1], file_))
        if a in man:
            name = man[a][0]
        rows[a] = [name, file_, '0x%08X' % a, lane, kind]
    added = []
    for a, (name, src) in man.items():
        if a in rows:
            continue
        for f, text in roms.get(a, []):
            if 'native/types.h' in text and f == src:
                rows[a] = [name, f, '0x%08X' % a, '-', 'types.h']
                added.append(name)
                break
    out = []
    for a, r in rows.items():
        x = res.get(a)
        if x is None or x['status'] == 'NOTRUN':
            st, detail = 'NOTRUN', 'not run on this tree'
        elif x['status'] == 'PASS':
            st, detail = 'PASS', '%d cases' % x['cases']
        elif x['status'] == 'FAIL':
            st, detail = 'FAIL', ('%d of %d cases failed' % (x['failed'], x['cases'])) if 'cases' in x else 'harness error'
        elif x['status'] == 'NOSRC':
            st, detail = 'NOSRC', (x.get('msg') or 'the harness cannot start the function').replace('\t', ' ').replace('\n', ' ')[:300]
        elif x['status'] == 'NOCASES':
            st, detail = 'NOCASES', 'no call in the recorded sessions'
        else:
            st, detail = x['status'], (x.get('out') or '').replace('\t', ' ').replace('\n', ' ')[:200]
        out.append(r + [st, detail])
    out.sort(key=lambda r: (r[3], r[1], r[0]))
    with open(TSV, 'w') as f:
        f.write('function\tfile\trom\tlane\tkind\tdiffcheck\tdetail\n')
        for r in out:
            f.write('\t'.join(r) + '\n')
    import collections
    print('%d rows (%d from the previous table, %d moved or renamed, %d dropped, %d added)' % (len(out), len(rows) - len(added), len(moved), len(dropped), len(added)),
          dict(collections.Counter(r[5] for r in out)))
    for d in dropped:
        print('dropped: %s %s 0x%08X' % d)


if __name__ == '__main__':
    main()
