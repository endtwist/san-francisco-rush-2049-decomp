#!/usr/bin/env python3
"""tools/refactor/objcmp.py -- minimal object-identity check for the rewriter (docs/131).

Not the official G-obj gate (another lane builds that): just enough to prove a
rewrite. Each file is compiled twice with its production command from
compile_commands.json (the build's own compiler, `cc`, and flags): once from the
original tree, once from the rewritten tree. Both compiles add only
-ffile-prefix-map=<tree>=/gamecore so path strings (__FILE__) match. Then:

  identical   the two .o files are byte-identical
  same-code   bytes differ, but every section's contents, relocations and the
              symbol table are identical (llvm-objdump)
  DIFFERENT   some section, relocation or symbol differs (listed)
  orig-fails  the ORIGINAL file does not compile with that command (skipped)
  new-fails   the rewritten file does not compile (a rewriter bug)

Warnings: the compiler's warning lines are counted for both; a change is
reported (new warnings never change code, but a hand-written file must not
gain any).

  objcmp.py --orig ORIG/gamecore --new NEW/gamecore [-j N] [--out report.tsv] [REL ...]
REL are paths relative to the gamecore root (default: every .c that differs).
"""
import argparse, concurrent.futures as cf, json, os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
OBJDUMP = os.environ.get('OBJDUMP', '/opt/homebrew/opt/llvm/bin/llvm-objdump')


def compile_one(argv, root, src, obj):
    a = []
    skip = False
    for i, x in enumerate(argv):
        if skip:
            skip = False
            continue
        if x == '-o':
            skip = True
            continue
        a.append(x)
    a += ['-ffile-prefix-map=%s=/gamecore' % root, '-o', obj]
    p = subprocess.run(a, capture_output=True, text=True, cwd=os.path.dirname(src))
    warns = len([l for l in p.stderr.splitlines() if ': warning:' in l])
    return p.returncode == 0, warns, p.stderr


def dump(obj):
    out = {}
    for name, flags in (('sections', ['-s']), ('relocs', ['-r']), ('symbols', ['-t']), ('headers', ['-h'])):
        p = subprocess.run([OBJDUMP] + flags + [obj], capture_output=True, text=True)
        out[name] = [l for l in p.stdout.splitlines() if obj not in l]
    return out


def compare(orig, new, rels=None, jobs=os.cpu_count() or 4):
    """rows (rel, result, warnings_orig, warnings_new, detail), sorted by rel"""
    orig, new = os.path.abspath(orig), os.path.abspath(new)
    work = tempfile.mkdtemp(prefix='objcmp-')
    dbo = os.path.join(work, 'orig.json')
    subprocess.run([sys.executable, os.path.join(HERE, 'gen_compdb.py'), '--gamecore', os.path.join(REPO, 'gamecore'),
                    '--rebase', orig, '-o', dbo], check=True, stdout=subprocess.DEVNULL)
    db = {e['file']: e for e in json.load(open(dbo))}
    rels = list(rels or [])
    if not rels:
        rels = []
        for r, _, fs in os.walk(orig):
            for f in fs:
                if f.endswith('.c'):
                    p = os.path.join(r, f)
                    rel = os.path.relpath(p, orig)
                    q = os.path.join(new, rel)
                    if os.path.exists(q) and open(p, 'rb').read() != open(q, 'rb').read():
                        rels.append(rel)
    rels = sorted(rels)

    def one(rel):
        so, sn = os.path.join(orig, rel), os.path.join(new, rel)
        e = db.get(so)
        if not e:
            return rel, 'no-command', 0, 0, ''
        argv_o = e['arguments']
        argv_n = [x.replace(orig, new) for x in argv_o]
        oo = os.path.join(work, 'o', rel + '.o')
        on = os.path.join(work, 'n', rel + '.o')
        os.makedirs(os.path.dirname(oo), exist_ok=True)
        os.makedirs(os.path.dirname(on), exist_ok=True)
        ok_o, w_o, err_o = compile_one(argv_o, orig, so, oo)
        if not ok_o:
            return rel, 'orig-fails', w_o, 0, err_o.strip().splitlines()[0] if err_o.strip() else ''
        ok_n, w_n, err_n = compile_one(argv_n, new, sn, on)
        if not ok_n:
            return rel, 'new-fails', w_o, w_n, (err_n.strip().splitlines() or [''])[0]
        if open(oo, 'rb').read() == open(on, 'rb').read():
            return rel, 'identical', w_o, w_n, ''
        do, dn = dump(oo), dump(on)
        diffs = [k for k in ('sections', 'relocs', 'symbols', 'headers') if do[k] != dn[k]]
        if not diffs:
            return rel, 'same-code', w_o, w_n, ''
        return rel, 'DIFFERENT', w_o, w_n, 'differs: ' + ','.join(diffs)

    rows = []
    with cf.ThreadPoolExecutor(max_workers=jobs) as ex:
        rows = list(ex.map(one, rels))
    shutil.rmtree(work, ignore_errors=True)
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--orig', required=True)
    ap.add_argument('--new', required=True)
    ap.add_argument('-j', '--jobs', type=int, default=os.cpu_count() or 4)
    ap.add_argument('--out', default=None)
    ap.add_argument('rel', nargs='*')
    a = ap.parse_args()
    rows = compare(a.orig, a.new, a.rel, a.jobs)
    counts = {}
    for r in rows:
        counts[r[1]] = counts.get(r[1], 0) + 1
    warn_changed = [r for r in rows if r[1] in ('identical', 'same-code', 'DIFFERENT') and r[2] != r[3]]
    lines = ['file\tresult\twarnings_orig\twarnings_new\tdetail']
    lines += ['%s\t%s\t%d\t%d\t%s' % r for r in rows]
    if a.out:
        with open(a.out, 'w') as f:
            f.write('\n'.join(lines) + '\n')
    for r in rows:
        if r[1] not in ('identical', 'same-code'):
            print('%s\t%s\t%s' % (r[0], r[1], r[4]))
    for r in warn_changed:
        print('%s\twarnings %d -> %d' % (r[0], r[2], r[3]))
    print('objcmp: %d files %s, warning count changed in %d' % (len(rows), json.dumps(counts, sort_keys=True),
                                                                 len(warn_changed)))
    sys.exit(1 if counts.get('DIFFERENT') or counts.get('new-fails') else 0)


if __name__ == '__main__':
    main()
