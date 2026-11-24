#!/usr/bin/env python3
"""tools/native/targeted/seed_cases.py -- targeted cases whose expected result comes from the REFERENCE, not from the author.

  seed_cases.py --cases DIR --ref-tree TREE --fn NAME_OR_ADDR --spec SPEC.py [--entry seeds] [--tree TREE]

For a branch or an array index the 22 recorded sessions never reach (a NOCASES function, a boundary such as `mode >= 4` taken at
exactly 4), the author writes only the *entry*: arguments, the words the call reads (physical address -> value) and, when the
function calls others, the callee log it expects. This tool writes those seeds as .dcc records, has the reference (the unconverted
port of TREE, an identity-state PP_CALLREC build) run each one, and keeps the record the reference wrote (exit words, return value,
calls made) as DIR/targeted/<addr>.dcc. `diffcheck --cases DIR` then replays them against the native code like any recorded case.
A seed whose callee calls differ from the log it declares is dropped by the harness (what those callees would do is unknown), and
this tool says so.

SPEC.py defines
    TEMPLATE = {'addr': 0x8008D870, 'sym': b'name', 'ret': 'v'|'i'|'f', 'sp': 0x8081A000}   (optional: taken from a recording if there is one)
    def seeds(D):  a list of dicts
        {'args': [int, ...],                       # integer arguments (floats: the IEEE bits with kind 'f' via ('f', bits))
         'words': {0x8012E608: 4, ...},            # N64 address (KSEG0 or physical) -> entry value of the word the call reads
         'kids': [D.kid(addr, args, ret, chg), ...]}
D is dcc_lib. The seeds are what the author states; nothing in a seed is an expectation.
"""
import argparse
import glob
import importlib.util
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
import dcc_lib as D  # noqa: E402

KIND_F = 102          # 'f'
KIND_D = 100          # 'd'
RETK = {'v': 0x6776, 'i': 0x6769, 'f': 0x6766, 'd': 0x6764}      # origin 'g' (registry port) << 8 | return kind


def load_spec(path):
    s = importlib.util.spec_from_file_location('seed_spec', path)
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


def template_from(cases, addr):
    for f in sorted(glob.glob(os.path.join(cases, '*', '%08X.dcc' % addr))):
        r = D.read(f)
        if r:
            return r[0]
    return None


def phys(a):
    return a & 0x1FFFFFFF


def make_seed(tpl, sd, seq):
    args = []
    for a in sd.get('args', []):
        if isinstance(a, tuple):
            k, v = a
            if k == 'd':          # a double: the IEEE bits (64)
                args.append((KIND_D, v & 0xFFFFFFFFFFFFFFFF))
            else:
                args.append((KIND_F if k == 'f' else D.KIND_I, v & 0xFFFFFFFF))
        else:
            args.append((D.KIND_I, a & 0xFFFFFFFF))
    words = {phys(a): (v & 0xFFFFFFFF, v & 0xFFFFFFFF) for a, v in sd.get('words', {}).items()}
    c = {'addr': tpl['addr'], 'seq': seq, 'sp': tpl['sp'], 'retk': tpl['retk'], 'sym': tpl['sym'], 'args': args,
         'ret': (0, 0, 0, 0), 'w': [[a, e, x] for a, (e, x) in sorted(words.items())], 'kids': sd.get('kids', [])}
    return c


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--cases', required=True)
    ap.add_argument('--ref-tree', required=True)
    ap.add_argument('--fn', required=True)
    ap.add_argument('--spec', required=True)
    ap.add_argument('--entry', default='seeds', help='the function of SPEC.py that returns the seeds (default seeds)')
    ap.add_argument('--tree', default=None, help='tree whose registry names the function (default --ref-tree)')
    ap.add_argument('--merge', action='store_true', help='add the recorded cases to an existing DIR/targeted/<addr>.dcc instead of replacing it (a second spec of the same function)')
    ap.add_argument('--dc-tree', default=None, help='tree handed to dc.py (default --ref-tree): the converted tree, whose header lines (dc-direct, dc-keep, ...) steer the reference run')
    a = ap.parse_args()
    spec = load_spec(a.spec)
    t = getattr(spec, 'TEMPLATE', None)
    addr = int(a.fn, 0) if a.fn.lower().startswith('0x') else None
    if addr is None:
        sys.path.insert(0, os.path.join(HERE, '..'))
        import dc
        idx = dc.Index(os.path.realpath(a.tree or a.ref_tree))
        addr = dc.resolve(idx, a.fn)[0].addr
    tpl = template_from(a.cases, addr)
    if tpl is None:
        if not t:
            sys.exit('seed_cases: no recording of 0x%08X under %s and the spec has no TEMPLATE' % (addr, a.cases))
        tpl = {'addr': t['addr'], 'sym': t['sym'], 'retk': t.get('retk', RETK[t.get('ret', 'v')]), 'sp': t.get('sp', 0x8081A000)}
    seeds = getattr(spec, a.entry)(D)
    tmp = tempfile.mkdtemp(prefix='seedcases')
    try:
        os.makedirs(os.path.join(tmp, 'seed'))
        D.write(os.path.join(tmp, 'seed', '%08X.dcc' % addr), [make_seed(tpl, sd, 1000 + i) for i, sd in enumerate(seeds)])
        env = dict(os.environ, DC_PERTURB_EXACT='1')
        cmd = [sys.executable, os.path.join(HERE, '..', 'dc.py'), '--tree', a.dc_tree or a.ref_tree, '--cases', tmp, '--ref-tree', a.ref_tree,
               '--build', os.path.join(tmp, 'build'), '--perturb', '1', '%08X' % addr if False else '0x%08X' % addr]
        r = subprocess.run(cmd, capture_output=True, text=True, env=env)
        out = os.path.join(tmp, 'perturbed', '%08X.dcc' % addr)
        if not os.path.exists(out) or os.path.getsize(out) == 0:
            sys.exit('seed_cases: the reference produced no case (callee calls differ from the declared log?)\n' + (r.stdout + r.stderr)[:1500] + ' ... ' + (r.stdout + r.stderr)[-500:])
        got = D.read(out)
        dest = os.path.join(a.cases, 'targeted')
        os.makedirs(dest, exist_ok=True)
        dest_file = os.path.join(dest, '%08X.dcc' % addr)
        if a.merge and os.path.exists(dest_file) and os.path.getsize(dest_file) > 0:
            got = D.read(dest_file) + got
        D.write(dest_file, got)
        print('seed_cases: 0x%08X: %d of %d seeds recorded by the reference -> %s' % (addr, len(got), len(seeds),
                                                                                       os.path.join(dest, '%08X.dcc' % addr)))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    main()
