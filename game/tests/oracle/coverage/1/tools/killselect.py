#!/usr/bin/env python3
"""killselect.py MUT.json CANDIDATES OUT [--jobs J] [--only a,b] — mutation-guided
selection: for each function with surviving mutants (MUT.json from mutate_exec.py),
rebuild those survivors, run every candidate case line of that function on the
ORIGINAL oracle (must pass) and on each survivor; greedily keep the candidate lines
that kill the most still-surviving mutants. Candidates should be real contexts
(capture lines) first. Writes the kept lines to OUT and a JSON summary OUT.json."""
import concurrent.futures, json, os, re, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import mutate_exec as ME
P, ROOT, B, C = ME.P, ME.ROOT, ME.B, ME.C

def cases_run(exe, cf, n):
    r = subprocess.run([exe, cf, '-a', os.path.join(P, 'test/ipa_maps.txt'), '-f', n], capture_output=True,
                       text=True, env=dict(os.environ, ROOT=ROOT), timeout=900)
    res = []
    for l in r.stdout.splitlines():
        if l.startswith('CASE '):
            res.append('FAIL' if re.search(r'\s(FAIL)\s', l) else 'PASS' if re.search(r'\sPASS\s', l) else 'OTHER')
    return res, r.returncode

def main():
    a = sys.argv[1:]
    def opt(k, d):
        if k in a: i = a.index(k); v = a[i + 1]; del a[i:i + 2]; return v
        return d
    jobs = int(opt('--jobs', str(os.cpu_count() or 8))); only = opt('--only', '')
    mut = json.load(open(a[0])); cands = {}
    for l in open(a[1]):
        w = l.split()
        if len(w) > 2: cands.setdefault(w[1], []).append(l.rstrip('\n'))
    out = a[2]
    man = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
    srcs = subprocess.run(['make', '-s', '-C', P, 'list'], capture_output=True, text=True).stdout.split()
    port = [os.path.join(B, 'obj', s[:-2] + '.o') for s in srcs]
    rest = [os.path.join(B, 'obj', s) for s in ('rt/pp_fallback_rom.o', 'rt/mipsi.o', 'rt/oracle.o', 'hand/hand_adapters.o')] + \
           [os.path.join(B, 'host', s) for s in ('race/race.o', 'core/core.o', 'core/test/rdram_mirror.o', 'core/os_shim.o')]
    work = tempfile.mkdtemp(prefix='kill', dir=C)
    todo = [n for n, r in mut.items() if r.get('survived') and n in cands and (not only or n in only.split(','))]

    def one(n):
        rec = man[n]; rel = rec['override_file'] if rec.get('override') else rec['file']
        src = open(os.path.join(P, rel)).read()
        cf = os.path.join(work, n + '.cases'); open(cf, 'w').write('\n'.join(cands[n]) + '\n')
        base, _ = cases_run(os.path.join(B, 'oracle'), cf, n)
        if len(base) != len(cands[n]): return n, [], {'note': 'case count mismatch %d/%d' % (len(base), len(cands[n]))}
        ok = [i for i, v in enumerate(base) if v == 'PASS']
        kills = {}
        mine = os.path.join(B, 'obj', rel[:-2] + '.o'); objs = [o for o in port if o != mine]
        for si, s in enumerate(mut[n]['survived']):
            m = re.match(r"line (\d+): (.*) -> (.*)$", s)
            ln, old, new = int(m.group(1)), eval(m.group(2)), eval(m.group(3))
            lines = src.split('\n'); 
            if old not in lines[ln - 1]: continue
            # same occurrence choice as mutate_exec is not recorded: try every occurrence on the line
            occ = [mm.start() for mm in re.finditer(re.escape(old), lines[ln - 1])]
            for oi, pos in enumerate(occ):
                L2 = lines[:]; L2[ln - 1] = L2[ln - 1][:pos] + new + L2[ln - 1][pos + len(old):]
                mc, mo, exe = (os.path.join(work, '%s_%d_%d%s' % (n, si, oi, x)) for x in ('.c', '.o', '.oracle'))
                open(mc, 'w').write('\n'.join(L2))
                if subprocess.run(['cc'] + ME.CFLAGS + ['-c', mc, '-o', mo], capture_output=True).returncode: continue
                if subprocess.run(['cc', '-o', exe] + objs + [mo] + rest + ['-lz', '-lm'], capture_output=True).returncode: continue
                try: res, rc = cases_run(exe, cf, n)
                except subprocess.TimeoutExpired: res = ['FAIL'] * len(cands[n])
                key = (si, oi)
                kills[key] = {i for i in ok if i < len(res) and res[i] != 'PASS'}
                for x in (mc, mo, exe):
                    try: os.remove(x)
                    except OSError: pass
        # greedy cover
        remaining = {k for k, v in kills.items() if v}
        chosen = []
        while remaining:
            best = max(ok, key=lambda i: sum(1 for k in remaining if i in kills[k]))
            got = {k for k in remaining if best in kills[k]}
            if not got: break
            chosen.append(best); remaining -= got
        return n, [cands[n][i] for i in chosen], {'survivor_variants': len(kills),
                                                 'killable': sum(1 for v in kills.values() if v), 'chosen': len(chosen)}
    kept, summ = [], {}
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for n, ls, s in ex.map(one, todo):
            kept += ls; summ[n] = s
            print('%-28s %s' % (n, s), flush=True)
    open(out, 'w').write('\n'.join(kept) + ('\n' if kept else ''))
    json.dump(summ, open(out + '.json', 'w'), indent=1)
    print('kept %d lines for %d functions' % (len(kept), sum(1 for s in summ.values() if s.get('chosen'))))

if __name__ == '__main__':
    main()
