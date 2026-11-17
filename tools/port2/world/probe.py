#!/usr/bin/env python3
"""probe.py NAME... — direct-call contexts for functions no captured call reaches.

For each NAME (zero-parameter functions only; void functions must change RDRAM, value functions
may be pure (their return value is compared): the caller vouches for that with the
disassembly, see regs_in.py), call it directly with no arguments on every distinct
full RDRAM dump (the same set survey.py uses) through the oracle (REF = ROM in mipsi,
CAND = first transformable candidate). A dump qualifies when REF runs to completion
without faulting and changes RDRAM; up to 8 qualifying dumps per function (distinct
REF write sets first) are written to game/tests/oracle_world/test/cases_direct.txt
(kept: hand-added lines; replaced: earlier probe lines for the same NAME).
These are *direct* contexts: real memory, but the call timing is ours, not the
game's (STATUS.md marks them `direct`)."""
import json, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gen, survey  # noqa: E402

def main(specs):
    # NAME or NAME:ARG,ARG (args as in a direct case line: ints, f:x, *ADDR); one
    # NAME may be given several times with different argument tuples.
    argsets = {}
    for sp in specs:
        n, _, a = sp.partition(':')
        argsets.setdefault(n, []).append(a.replace(',', ' '))
    names = list(argsets)
    cands = json.load(open(os.path.join(gen.DATA, 'cands.json')))
    addr = {n: a for n, a, s in gen.batch()}
    dumps = []
    seen = set()
    import hashlib
    for p, kind in survey.candidate_dumps():
        d = survey.read_dump(p)
        if d is None:
            continue
        h = hashlib.sha256(d).hexdigest()
        if h not in seen:
            seen.add(h); dumps.append(survey.placeholder(p))
    files = []
    for n in names:
        ov = os.path.join(gen.OUT, 'overrides', n + '.c')
        if os.path.exists(ov):
            files.append((n, addr[n], ov)); continue
        k = next((k for k, v in sorted(cands.get(n, {}).items(), key=lambda kv: int(kv[0])) if v['ok']), None)
        if k is not None:
            files.append((n, addr[n], os.path.join(gen.BUILD, 'cands', n, k + '.c')))
    exe = gen.build_oracle('probe', files)
    cf = os.path.join(gen.BUILD, 'probe_cases.txt')
    open(cf, 'w').write(''.join('direct %s %s %s\n' % (n, d, a) for n, _, _ in files for a in argsets[n] for d in dumps))
    env = dict(os.environ, ROOT=gen.ROOT, M64CTL=os.environ.get('M64CTL', '/tmp/m64ctl'))
    out = subprocess.run([exe, cf, '-v', '-a', os.path.join(gen.OUT, 'test', 'ipa_maps.txt')],
                         capture_output=True, text=True, env=env, timeout=1800).stdout
    retv = {n: ("'v'," not in open(c).read().split('pp_info_' + n)[-1]) for n, _, c in files}
    good = {}
    # the oracle prints one CASE line per case after its differential lines: walk in order
    lines_in = [l for l in open(cf).read().splitlines()]
    li = 0
    for m in re.finditer(r'^  (PASS|FAIL|INVALID) (\w+)\(direct\)@(\S+) #1: REF (ok \((\d+) instr, (\d+) bytes changed\))?', out, re.M):
        v, n, base, _, ic, ch = m.groups()
        args = lines_in[li].split(None, 3)[3] if len(lines_in[li].split(None, 3)) > 3 else ''
        li += 1
        if v == 'INVALID':
            continue
        if int(ch) > 0 or (retv[n] and int(ic) > 20):   # value functions: the return is compared
            good.setdefault(n, []).append((base + '\t' + args, int(ic), int(ch), v))
    keep = []
    df = os.path.join(gen.OUT, 'test', 'cases_direct.txt')
    if os.path.exists(df):
        keep = [l for l in open(df) if not (l.startswith('direct ') and l.split()[1] in names and '# probe' in l)]
    lines = []
    for n, _, _ in files:
        g = good.get(n, [])
        # prefer distinct (instr, bytes) signatures = different paths/states
        sel, sigs = [], set()
        for base, ic, ch, v in sorted(g, key=lambda x: -x[1]):
            if (ic, ch) in sigs:
                continue
            sigs.add((ic, ch)); sel.append(base)
        for base, ic, ch, v in g:
            if len(sel) >= 12:
                break
            if base not in sel:
                sel.append(base)
        sel = sel[:12]
        full = {os.path.basename(d): d for d in dumps}
        for key in sel:
            base, args = key.split('\t')
            lines.append('direct %s %s %s # probe: direct call%s\n' % (n, full[base], args, '' if args else ' (no args)'))
        print('%-24s %d/%d dumps qualify; kept %d; CAND verdicts there: %s' % (
            n, len(g), len(dumps), len(sel), ','.join(sorted({x[3] for x in g})) or '-'))
    if not keep:
        keep = ['# Direct oracle cases (rt/oracle.c `direct NAME DUMP ARG...`). Lines tagged `# probe` are\n',
                '# written by tools/port2/world/probe.py; others are hand-written.\n']
    open(df, 'w').write(''.join(keep + lines))

if __name__ == '__main__':
    main(sys.argv[1:])
