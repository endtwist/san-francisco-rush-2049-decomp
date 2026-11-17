#!/usr/bin/env python3
"""remove_ports.py — delete port source files from game/ together with every list that names them (docs/141).

  remove_ports.py PLAN.json [--dry-run]

PLAN.json: {"removed": ["game/<sub>/<file>.c", ...], "files": {"<file>": ["0xADDR", ...]}} (the second key is optional).
For every removed file the tool removes, from the checked-in build and test lists:

  runtime/ports.mk, runtime/manifest.tsv, runtime/registry_prod.c   the production registry (extern, table entry; the count)
  tests/oracle*/registry*.c, sources.mk, manifest.json              the validation registries and source lists
  tools/port/data/mutation/*.json, tests/oracle*/(test/)mutation.json   the mutation archives (entries by `src`)
  tests/oracle*/known_failures.txt                                  known failures of the removed functions
  tests/oracle*/test/cases*.txt, tests/oracle*/coverage/*/cases*.txt   case lines whose function (2nd word) was removed

and `git rm`s the files. Names and symbols come from the files themselves (`PPPortInfo pp_info_X`, `"name"`), and the
manifest. Selection records (selection.json, choice.txt, STATUS.md) are provenance of how a port was generated and stay.
"""
import glob, json, os, re, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..'))
os.chdir(ROOT)
GAME = 'game'


def rd(p):
    with open(p, errors='surrogateescape') as f:
        return f.read()


def wr(p, t):
    with open(p, 'w', errors='surrogateescape') as f:
        f.write(t)


def main():
    plan = json.load(open(sys.argv[1]))
    dry = '--dry-run' in sys.argv
    removed = plan['removed']
    rel = {f: os.path.relpath(f, GAME) for f in removed}
    man_rows = [l.rstrip('\n').split('\t') for l in open('game/runtime/manifest.tsv')]
    man_by_src = {}
    for r in man_rows:
        man_by_src.setdefault(r[6], []).append(r)
    infos, names, addrs = set(), set(), set()
    for f in removed:
        t = rd(f)
        for m in re.finditer(r'PPPortInfo\s+(pp_info_\w+)\s*=\s*\{\s*"([^"]*)"\s*,\s*(0x[0-9A-Fa-f]+)', t):
            infos.add(m.group(1))
            names.add(m.group(2))
            addrs.add('0x%08X' % int(m.group(3), 16))
        for r in man_by_src.get(f, []):
            names.add(r[1])
            addrs.add(r[0])
        for a in plan.get('files', {}).get(f, []):
            addrs.add(a)
    print('files %d, pp_info symbols %d, names %d, addresses %d' % (len(removed), len(infos), len(names), len(addrs)))

    # ---- file lists: a line that is (or ends with) a removed path
    def drop_list_lines(path, pat_fn):
        t = rd(path)
        lines = t.split('\n')
        out = [l for l in lines if not pat_fn(l)]
        n = len(lines) - len(out)
        if n:
            # a list ends without a continuation: if the last kept line of a `\`-list is a continuation, keep it
            # as is when something follows; fix when the list's final line was removed
            fixed = []
            for i, l in enumerate(out):
                fixed.append(l)
            out = fixed
            if not dry:
                wr(path, '\n'.join(out))
        return n

    relset = set(rel.values())

    def is_src_line(l):
        s = l.strip().rstrip('\\').strip()
        return s in relset

    for mk in ['game/runtime/ports.mk'] + sorted(glob.glob('game/tests/oracle*/sources.mk')):
        n = drop_list_lines(mk, is_src_line)
        if n and not dry:
            ls = rd(mk).split('\n')
            for i in range(len(ls) - 1):
                nxt = ls[i + 1]
                if ls[i].endswith('\\') and (nxt.strip() == '' or not nxt[0].isspace()):
                    ls[i] = ls[i][:-1].rstrip()
            wr(mk, '\n'.join(ls))
        if n:
            print('  %s: %d lines' % (mk, n))

    # manifest.tsv
    t = rd('game/runtime/manifest.tsv')
    lines = t.split('\n')
    out = [l for l in lines if not (l.split('\t')[0:1] and len(l.split('\t')) > 6 and l.split('\t')[6] in set(removed))]
    print('  manifest.tsv: %d rows' % (len(lines) - len(out)))
    if not dry:
        wr('game/runtime/manifest.tsv', '\n'.join(out))

    # registries
    regs = ['game/runtime/registry_prod.c'] + sorted(glob.glob('game/tests/oracle*/registry*.c'))
    for rg in regs:
        t = rd(rg)
        lines = t.split('\n')
        out = []
        ents = 0
        for l in lines:
            m = re.match(r'\s*extern\s+const\s+PPPortInfo\s+(pp_info_\w+)\s*;', l)
            if m and m.group(1) in infos:
                continue
            m = re.match(r'\s*&(pp_info_\w+)\s*,', l)
            if m and m.group(1) in infos:
                ents += 1
                continue
            out.append(l)
        t2 = '\n'.join(out)
        if ents:
            m = re.search(r'const int pp_registry_count = (\d+);', t2)
            t2 = t2.replace(m.group(0), 'const int pp_registry_count = %d;' % (int(m.group(1)) - ents))
            print('  %s: %d entries (count %s -> %d)' % (rg, ents, m.group(1), int(m.group(1)) - ents))
            if not dry:
                wr(rg, t2)

    # oracle manifest.json (functions keyed by name; entries carry the address)
    mp = 'game/tests/oracle/manifest.json'
    d = json.loads(rd(mp))
    k = [n for n, e in d['functions'].items() if e.get('addr') in addrs and n in names]
    for n in k:
        del d['functions'][n]
    print('  %s: %d functions' % (mp, len(k)))
    if not dry:
        wr(mp, json.dumps(d, indent=1))

    # mutation archives
    for mp in sorted(glob.glob('tools/port/data/mutation/*.json')) + sorted(glob.glob('game/tests/oracle*/mutation.json')) + \
            sorted(glob.glob('game/tests/oracle*/test/mutation.json')):
        raw = rd(mp)
        d = json.loads(raw)
        k = [n for n, e in d.items() if isinstance(e, dict) and e.get('src') in set(removed)]
        if not k:
            continue
        for n in k:
            del d[n]
        txt = None
        for kw in ({"indent": 1}, {"indent": 0, "sort_keys": True}, {"indent": 1, "sort_keys": True}):
            if json.dumps(json.loads(raw), **kw).rstrip('\n') == raw.rstrip('\n'):
                txt = json.dumps(d, **kw)
                break
        assert txt is not None, mp
        if raw.endswith('\n'):
            txt += '\n'
        print('  %s: %d entries' % (mp, len(k)))
        if not dry:
            wr(mp, txt)

    # known failures
    for kf in sorted(glob.glob('game/tests/oracle*/known_failures.txt')):
        t = rd(kf)
        out = []
        n = 0
        for l in t.split('\n'):
            w = l.split()
            if w and not l.startswith('#') and w[0].split('@')[0] in names:
                n += 1
                continue
            out.append(l)
        if n:
            print('  %s: %d lines' % (kf, n))
            if not dry:
                wr(kf, '\n'.join(out))

    # case lines
    kinds = {'direct', 'capture', 'entry', 'diros', 'capos', 'entryos', 'loop'}
    cfiles = set(glob.glob('game/tests/oracle*/test/cases*.txt')) | set(glob.glob('game/tests/oracle/coverage/*/cases*.txt')) | \
        set(glob.glob('game/tests/oracle_*/cases*.txt')) | set(glob.glob('game/tests/oracle/coverage/*/*/cases*.txt'))
    tot = 0
    for cf in sorted(cfiles):
        t = rd(cf)
        out = []
        n = 0
        for l in t.split('\n'):
            w = l.split()
            if len(w) > 1 and w[0] in kinds and w[1] in names:
                n += 1
                continue
            out.append(l)
        if n:
            tot += n
            if not dry:
                wr(cf, '\n'.join(out))
    print('  case lines removed: %d' % tot)

    if not dry:
        for i in range(0, len(removed), 100):
            subprocess.check_call(['git', 'rm', '-q', '--'] + removed[i:i + 100])
    print('done' + (' (dry run)' if dry else ''))


if __name__ == '__main__':
    main()
