#!/usr/bin/env python3
"""tools/port/mutarchive.py — durable mutation evidence.

The executed-line mutation passes (tools/port/mutgate.py for wave 1,
tools/port/mutgate_w2.py per wave-2 batch) take 30-60 min and write into a
build directory ($GC_BUILD_DIR/ported/mutation_gate.json,
$GC_BUILD_DIR/wave2-<batch>/*/evidence/mutation_gate.json). The default scripts
(game/run_all.sh) do not run them, so a fresh build dir had no V3 at all and
two counts of the same tree disagreed ( vs : wave-2 V3).

This tool archives each lane's mutation results in the repository,
tools/port/data/mutation/<part>.json (part = wave1, wave2-loop, wave2-musyx,
wave2-ui, wave2-vehicle, wave2-world), every function entry stamped with
  src      the port source the mutants were applied to (repo-relative)
  src_sha  sha256 of that source when it was archived
tools/port/report.py reads a fresh build-dir result first and otherwise the
archive, counting an archived entry ONLY while its source still has that sha
(a regenerated or edited port loses its V3 until the pass runs again).

  mutarchive.py [--gcb DIR]... [--part P=FILE]... [--backfill]
    --gcb DIR    collect DIR/ported/mutation_gate.json and
                 DIR/wave2-<b>/*/evidence/mutation_gate.json (default $GC_BUILD_DIR)
    --part P=F   one explicit file for part P (e.g. wave2-musyx=/tmp/x/mutation_gate.json)
    --backfill   archive a result only for functions whose source has not been
                 modified since that JSON was written (mtime), for results
                 produced before this tool existed
Entries merge into the existing archive per function (newest run wins), except a result
whose run failed (0 mutants and LINK ERROR / coverage build failed / no source in its log):
that is refused, so a stale-build run never replaces a valid record with 0/0.
  mutarchive.py --drop-invalid   remove such entries already in the archive (batch 11 clean-up)
mutgate.py / mutgate_w2.py call this at the end of every run.
"""
import glob, hashlib, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402
ARCH = os.path.join(HERE, 'data', 'mutation')
BATCHES = ['loop', 'musyx', 'ui', 'vehicle', 'world']


def sha(path):
    return hashlib.sha256(open(path, 'rb').read()).hexdigest()


def wave1_sources():
    """name -> source file of every production port: runtime/manifest.tsv (tools/port/fnbody.py). The JSON manifest of
    the oracle suite still names the porting-era paths (gen/<part>/...), which no longer exist."""
    sys.path.insert(0, HERE)
    import fnbody
    tree = os.path.join(ROOT, os.environ.get('GC_TREE') or 'game')
    return {n: os.path.join(tree, r['file']) for n, r in fnbody.manifest(tree).items()}


def source_of(part, name, entry, w1):
    s = entry.get('source')
    if s:
        return s if os.path.isabs(s) else os.path.join(ROOT, s)
    if part == 'wave1':
        return w1.get(name)
    return None


INVALID = ('LINK ERROR', 'coverage build/run failed', 'no source/compile command found')


def invalid(e):
    """a result that measured nothing because the RUN failed (a stale build dir: LINK ERROR on every
    mutant; no coverage build; no source), not because the function has no mutable executed site.
    Never archived: it would replace a valid record with 0/0 ( 11)."""
    return e.get('mutants', 0) == 0 and any(any(x in l for x in INVALID) for l in e.get('log', []))


def archive(part, path, backfill, w1):
    data = json.load(open(path))
    t = os.path.getmtime(path)
    ap = os.path.join(ARCH, part + '.json')
    old = json.load(open(ap)) if os.path.exists(ap) else {}
    n = skipped = bad = 0
    for name, e in data.items():
        src = source_of(part, name, e, w1)
        if not src or not os.path.exists(src):
            skipped += 1
            continue
        if invalid(e):
            bad += 1
            print('mutarchive: %-14s %s NOT archived: failed run (%s)' % (part, name, next(
                l for l in e['log'] if any(x in l for x in INVALID))[:90].replace('\n', ' ')))
            continue
        if backfill and os.path.getmtime(src) > t:
            skipped += 1      # changed since that run: not this source's evidence
            continue
        e = {k: v for k, v in e.items() if k != 'source'}
        e['src'] = os.path.relpath(src, ROOT)
        e['src_sha'] = sha(src)
        old[name] = e
        n += 1
    os.makedirs(ARCH, exist_ok=True)
    with open(ap, 'w') as f:
        json.dump(old, f, indent=0, sort_keys=True)
    print('mutarchive: %-14s %4d entries archived from %s (%d skipped, %d failed runs refused)' % (part, n, path, skipped, bad))


def main():
    a = sys.argv[1:]
    if '--drop-invalid' in a:
        for ap in sorted(glob.glob(os.path.join(ARCH, '*.json'))):
            d = json.load(open(ap))
            bad = sorted(n for n, e in d.items() if invalid(e))
            for n in bad:
                del d[n]
            if bad:
                with open(ap, 'w') as f:
                    json.dump(d, f, indent=0, sort_keys=True)
            print('mutarchive: %s: dropped %d failed-run entries %s' % (os.path.basename(ap), len(bad), ' '.join(bad)))
        return 0
    backfill = '--backfill' in a
    gcbs = [a[i + 1] for i, x in enumerate(a) if x == '--gcb']
    parts = [a[i + 1] for i, x in enumerate(a) if x == '--part']
    if not gcbs and not parts:
        gcbs = [os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build'))]
    w1 = wave1_sources()
    todo = []
    for g in gcbs:
        g = g.rstrip('/')
        p = os.path.join(g, 'ported/mutation_gate.json')
        if os.path.exists(p):
            todo.append(('wave1', p))
        for b in BATCHES:
            c = sorted(glob.glob(os.path.join(g, 'wave2-%s/*/evidence/mutation_gate.json' % b)), key=os.path.getmtime)
            if c:
                todo.append(('wave2-' + b, c[-1]))
    for x in parts:
        k, _, v = x.partition('=')
        todo.append((k, v))
    if not todo:
        print('mutarchive: no mutation_gate.json found (nothing archived)')
        return 0
    for part, path in todo:
        archive(part, path, backfill, w1)
    return 0


if __name__ == '__main__':
    sys.exit(main())
