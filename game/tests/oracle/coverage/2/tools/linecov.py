#!/usr/bin/env python3
"""linecov.py — line coverage of each ported function's OWN body (the
pp_NAME definition up to its thunk, i.e. exactly the region tools/port/mutate.py
mutates) under the coverage-group-2 oracle cases.

Needs the instrumented oracle + merged profile written by
`run_oracle2.py --cov` ($GC_BUILD_DIR/ported/cov2/cov.profdata).
  linecov.py [--o2] NAME... | --groups   -> $B/cov2/linecov.json
  --o2: profile came from run_oracle2.py --cov --o2 (map with the cov oracle2 binary)
    {name: {file, first, last, code_lines, exec_lines, executed:[line...], unexecuted:[line...]}}
"""
import json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
COV = os.path.dirname(HERE)
ROOT = os.path.abspath(os.path.join(COV, '../../../../..'))
P = os.path.join(ROOT, 'game/tests/oracle')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  (docs/133)


def _ported(rel):
    """game/ path of a manifest path (relative to the porting-era ported/)"""
    return layout.path(os.path.join(ROOT, 'game'), 'ported/' + rel)
TMP = os.environ.get('TMPDIR', '/tmp')
B = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(TMP, 'game-build')), 'ported')
BC = os.path.join(os.environ.get('GC_COV_BUILD_DIR', os.path.join(TMP, 'game-build-cov')), 'ported')
GROUPS = ["audio", "game_loop", "race", "render", "modes", "ai", "memory_res", "math", "multiplayer", "boot_sched"]


def body_range(src, name):
    i = src.find(' pp_%s(' % name, src.find('mechanically ported'))
    j = src.find('\nPPRet pp_thunk_%s' % name)
    return src[:i].count('\n') + 1, src[:j].count('\n') + 1


def main():
    man = json.load(open(os.path.join(P, 'manifest.json')))['functions']
    names = [n for n, r in man.items() if r.get('subsystem') in GROUPS and r.get('compiles')] \
        if '--groups' in sys.argv else [x for x in sys.argv[1:] if not x.startswith('--')]
    files = {}
    for n in names:
        rel = man[n]['override_file'] if man[n].get('override') else man[n]['file']
        files.setdefault(_ported(rel), []).append(n)
    prof = os.path.join(B, 'cov2', 'cov.profdata')
    exe = os.path.join(BC, 'cov2/oracle2/oracle2') if '--o2' in sys.argv else os.path.join(BC, 'oracle')
    out = subprocess.run(['xcrun', 'llvm-cov', 'show', exe, '-instr-profile', prof,
                          '-show-line-counts', '-use-color=false'] + sorted(files),
                         capture_output=True, text=True).stdout
    counts, cur = {}, None
    for l in out.splitlines():
        if l.startswith('/') and l.endswith(':'):
            cur = l[:-1]; counts[cur] = {}; continue
        m = re.match(r'\s*(\d+)\|\s*([0-9.kMG]*)\|', l)
        if m and cur:
            c = m.group(2)
            if c:
                mul = {'k': 1e3, 'M': 1e6, 'G': 1e9}.get(c[-1], 1)
                counts[cur][int(m.group(1))] = float(c.rstrip('kMG')) * mul
    if len(counts) == 1 and len(files) == 1 and list(files)[0] not in counts:
        counts = {list(files)[0]: list(counts.values())[0]}
    res = {}
    for f, ns in files.items():
        src = open(f).read()
        cf = counts.get(os.path.realpath(f), counts.get(f, {}))
        for n in ns:
            a, b = body_range(src, n)
            code = {ln: c for ln, c in cf.items() if a <= ln < b}
            ex = sorted(ln for ln, c in code.items() if c > 0)
            res[n] = {'file': os.path.relpath(f, P), 'first': a, 'last': b - 1, 'code_lines': len(code),
                      'exec_lines': len(ex), 'executed': ex,
                      'unexecuted': sorted(ln for ln, c in code.items() if c == 0)}
    os.makedirs(os.path.join(B, 'cov2'), exist_ok=True)
    json.dump(res, open(os.path.join(B, 'cov2', 'linecov.json'), 'w'), indent=0)
    tot = sum(r['code_lines'] for r in res.values()); ex = sum(r['exec_lines'] for r in res.values())
    print('%d functions: %d/%d body lines executed (%.1f%%) -> %s' % (len(res), ex, tot, 100.0 * ex / max(tot, 1),
                                                                  os.path.join(B, 'cov2', 'linecov.json')))


if __name__ == '__main__':
    main()
