#!/usr/bin/env python3
"""tools/refactor/run.py -- run rush-rewrite over a tree (or some files) in parallel.

  run.py --tree DIR/game [--passes stmtexpr,casts,parens,hexfloat] [--rename map.tsv]
         [-j N] [--out DIR] [FILE ...]

Rewrites IN PLACE under --tree (always point it at a scratch copy). With no
FILE, every .c under the tree. Writes into --out (default <tree>/../rewrite-run):
  compile_commands.json   the database the parse used (tools/refactor/gen_compdb.py)
  report.tsv              per file: status, error, bytes before/after, edits per rule, notes
  manifest.json           provenance: LLVM version, tool commit + binary hash, passes,
                          database hash, per-file input/output sha256, summary
  stderr.log              parser diagnostics of failing files
  gate.tsv                (--gate) per changed file: object result and the passes kept

--gate ORIG/game (a pristine copy of the same tree): after rewriting, every
changed file is compiled from both trees with its production command
(objcmp.py). A file whose object differs is redone from its original with
smaller pass sets, largest first, in a fixed order (all subsets of the pass
list, by size, then in pass-list order); the first set that compiles to an
identical object is kept, and if none does the file is restored. Phase 1's
rule: a change that does not keep the object code is
moved to a later phase.
Determinism: files are independent; the report and manifest are sorted by path,
so the outputs do not depend on -j or scheduling.
"""
import argparse, concurrent.futures as cf, hashlib, json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
TOOL = os.path.join(HERE, 'build', 'rush-rewrite')
LLVM = os.environ.get('LLVM', '/opt/homebrew/opt/llvm')


def sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        h.update(f.read())
    return h.hexdigest()


def env_file():
    d = {}
    for ln in open(TOOL + '.env'):
        k, _, v = ln.strip().partition('=')
        d[k] = v
    return d


def git(*a):
    try:
        return subprocess.run(['git', '-C', REPO] + list(a), capture_output=True, text=True).stdout.strip()
    except OSError:
        return ''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', required=True)
    ap.add_argument('--passes', default='stmtexpr,casts,parens,hexfloat', help='comma list; also callscan, callwrap (see the call-wrapper step)')
    ap.add_argument('--rename', default=None)
    ap.add_argument('-j', '--jobs', type=int, default=os.cpu_count() or 4)
    ap.add_argument('--out', default=None)
    ap.add_argument('--chunk', type=int, default=8)
    ap.add_argument('--callwrap', default=None, help='call-wrapper table (tools/refactor/data/call_wrappers.tsv) for the callwrap pass')
    ap.add_argument('--fieldtable', default=None, help='rewrite table (tools/refactor/data/field_table.tsv, from gen_state_h.py) for the fieldrw pass')
    ap.add_argument('--callwrap-loose-kind', action='store_true', help='callwrap: also rewrite a discarded pp_call_v / pp_call_i call whose address '
                    'has the wrapper of the other kind (the object code differs: another pp_call_* function; not a G-obj step)')
    ap.add_argument('--callscan', default=None, help='callscan pass: write the merged scan rows (sites and name clashes) to this file')
    ap.add_argument('--callnames', default=None, help='callscan pass: file of identifiers a wrapper name could clash with')
    ap.add_argument('--gate', default=None, help='pristine copy of the tree: keep only object-identical rewrites')
    ap.add_argument('files', nargs='*')
    a = ap.parse_args()
    tree = os.path.abspath(a.tree)
    out = os.path.abspath(a.out or os.path.join(os.path.dirname(tree), 'rewrite-run'))
    os.makedirs(out, exist_ok=True)
    if not os.path.exists(TOOL):
        sys.exit('build the tool first: tools/refactor/build.sh')
    cc = os.path.join(out, 'compile_commands.json')
    subprocess.run([sys.executable, os.path.join(HERE, 'gen_compdb.py'), '--tree',
                    os.path.join(REPO, 'game'), '--rebase', tree, '-o', cc], check=True,
                   stdout=subprocess.DEVNULL)
    if a.files:
        files = sorted(os.path.abspath(f) for f in a.files)
    else:
        files = sorted(os.path.join(r, f) for r, _, fs in os.walk(tree) for f in fs if f.endswith('.c'))
    before = {f: sha(f) for f in files}
    tool_sha = sha(TOOL)
    ev = env_file()
    base = [TOOL, '-p', cc, '--resource-dir=' + ev['resource_dir'], '--sysroot=' + ev['sysroot']]
    if a.rename:
        base.append('--rename=' + os.path.abspath(a.rename))
    else:
        base.append('--passes=' + a.passes)
    # (before the pass list: the gate below swaps the last element for a smaller pass set)
    if a.callwrap:
        base.insert(5, '--callwrap=' + os.path.abspath(a.callwrap))
    if a.callnames:
        base.insert(5, '--callnames=' + os.path.abspath(a.callnames))
    if a.fieldtable:
        base.insert(5, '--fieldtable=' + os.path.abspath(a.fieldtable))
    if a.callwrap_loose_kind:
        base.insert(5, '--callwrap-loose-kind')
    chunks = [files[i:i + a.chunk] for i in range(0, len(files), a.chunk)]
    tmpd = os.path.join(out, 'chunks')
    os.makedirs(tmpd, exist_ok=True)

    def work(i):
        rep = os.path.join(tmpd, '%05d.tsv' % i)
        sc = ['--callscan-out=' + os.path.join(tmpd, '%05d.scan' % i)] if a.callscan else []
        p = subprocess.run(base + ['--report=' + rep] + sc + chunks[i], capture_output=True, text=True)
        return i, p.stderr

    errs = {}
    with cf.ThreadPoolExecutor(max_workers=a.jobs) as ex:
        for i, err in ex.map(work, range(len(chunks))):
            errs[i] = err
    rows = []
    for i in range(len(chunks)):
        with open(os.path.join(tmpd, '%05d.tsv' % i)) as f:
            rows += [ln.rstrip('\n').split('\t') for ln in f if ln.strip()]
    rows.sort(key=lambda r: r[0])
    with open(os.path.join(out, 'report.tsv'), 'w') as f:
        f.write('file\tstatus\terror\tbytes_before\tbytes_after\tedits\tnotes\n')
        for r in rows:
            r = list(r) + [''] * (7 - len(r))
            r[0] = os.path.relpath(r[0], os.path.dirname(tree))
            f.write('\t'.join(r) + '\n')
    with open(os.path.join(out, 'stderr.log'), 'w') as f:
        for i in sorted(errs):
            f.write(errs[i])
    if a.callscan:
        with open(a.callscan, 'w') as f:
            for i in range(len(chunks)):
                sf = os.path.join(tmpd, '%05d.scan' % i)
                if os.path.exists(sf):
                    f.write(open(sf).read())
    for d in os.listdir(tmpd):
        os.remove(os.path.join(tmpd, d))
    os.rmdir(tmpd)
    gate_rows = []
    applied = {}
    if a.gate:
        sys.path.insert(0, HERE)
        import itertools, objcmp, shutil
        orig = os.path.abspath(a.gate)
        changed = [os.path.relpath(f, tree) for f in files if sha(f) != before[f]]
        res = {r[0]: r for r in objcmp.compare(orig, tree, changed, a.jobs)}
        passes = a.passes.split(',')
        subsets = [list(c) for n in range(len(passes) - 1, 0, -1) for c in itertools.combinations(passes, n)]
        for rel in sorted(changed):
            r = res[rel]
            if r[1] in ('identical', 'same-code'):
                gate_rows.append((rel, r[1], ','.join(passes), ''))
                continue
            kept = None
            for sub in subsets:
                shutil.copyfile(os.path.join(orig, rel), os.path.join(tree, rel))
                subprocess.run(base[:-1] + ['--passes=' + ','.join(sub), os.path.join(tree, rel)],
                               capture_output=True, text=True)
                if sha(os.path.join(tree, rel)) == sha(os.path.join(orig, rel)):
                    continue
                r2 = objcmp.compare(orig, tree, [rel], 1)[0]
                if r2[1] in ('identical', 'same-code'):
                    kept = sub
                    break
            if kept is None:
                shutil.copyfile(os.path.join(orig, rel), os.path.join(tree, rel))
                gate_rows.append((rel, r[1] + '->reverted', '', r[4]))
            else:
                gate_rows.append((rel, r[1] + '->subset', ','.join(kept), r[4]))
            applied[rel] = kept or []
        with open(os.path.join(out, 'gate.tsv'), 'w') as f:
            f.write('file\tresult\tpasses_kept\tdetail\n')
            for g in gate_rows:
                f.write('\t'.join(g) + '\n')
    if sha(TOOL) != tool_sha:
        sys.exit('rush-rewrite changed during the run (rebuilt?): results are not reproducible, rerun')
    after = {f: sha(f) for f in files}
    status = {}
    for r in rows:
        status[r[1]] = status.get(r[1], 0) + 1
    tree_hash = hashlib.sha256(''.join('%s %s\n' % (os.path.relpath(f, tree), after[f]) for f in files).encode()).hexdigest()
    clang_v = subprocess.run([LLVM + '/bin/clang', '--version'], capture_output=True, text=True).stdout.splitlines()
    manifest = {
        'tool': 'tools/refactor/rush-rewrite',
        'tool_commit': git('rev-parse', 'HEAD'),
        'tool_source_dirty': bool(git('status', '--porcelain', '--', 'tools/refactor/src', 'tools/refactor/build.sh',
                                      'tools/refactor/run.py', 'tools/refactor/gen_compdb.py',
                                      'tools/refactor/objcmp.py')),
        'tool_binary_sha256': tool_sha,
        'tool_source_sha256': sha(os.path.join(HERE, 'src', 'rewrite.cpp')),
        'llvm_prefix': os.path.realpath(LLVM),
        'llvm_version': clang_v[0] if clang_v else '',
        'resource_dir': ev['resource_dir'], 'sysroot': ev['sysroot'],
        'passes': (['rename:' + os.path.basename(a.rename)] if a.rename else a.passes.split(',')),
        'rename_tsv_sha256': sha(a.rename) if a.rename else None,
        'compile_commands_sha256': sha(cc),
        'files': len(files), 'status': status,
        'output_tree_sha256': tree_hash,
        'gate': ({'orig': os.path.abspath(a.gate), 'changed_files': len(gate_rows),
                  'results': dict(sorted({k: sum(1 for g in gate_rows if g[1] == k)
                                          for k in set(g[1] for g in gate_rows)}.items())),
                  'passes_kept': {g[0]: g[2] for g in gate_rows if g[2] != ','.join(a.passes.split(','))}}
                 if a.gate else None),
        'per_file': {os.path.relpath(f, tree): {'in': before[f], 'out': after[f]} for f in files},
    }
    with open(os.path.join(out, 'manifest.json'), 'w') as f:
        json.dump(manifest, f, indent=1, sort_keys=True)
    print('rewrite: %d files %s; output tree sha256 %s; -> %s' % (len(files), json.dumps(status, sort_keys=True),
                                                                    tree_hash, out))


if __name__ == '__main__':
    main()
