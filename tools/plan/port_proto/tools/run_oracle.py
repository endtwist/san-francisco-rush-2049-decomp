#!/usr/bin/env python3
"""run_oracle.py — port the selected functions with port.py (unaided, unless a
hand-fixed override exists in ../handfix/NAME.c), find real call contexts
with the mipsi survey, build the oracle and run every case.

  run_oracle.py [NAME ...]      (default: the SELECTION below)
Outputs: gen/*.c (generated), gen/registry.c, gen/cases.txt,
         oracle_results.json, oracle_log.txt
"""
import json, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import port

HERE = os.path.dirname(os.path.abspath(__file__))
PROTO = os.path.dirname(HERE)
ROOT = port.ROOT
DECOMP = port.DECOMP
GEN = os.path.join(PROTO, 'gen')
HAND = os.path.join(PROTO, 'handfix')
RT = os.path.join(PROTO, 'rt')
SCR = os.environ.get('PP_SCRATCH', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'port_proto'))
os.makedirs(SCR, exist_ok=True)
os.makedirs(GEN, exist_ok=True)

# category -> functions (all byte-matched in SFRush2049-decomp)
SELECTION = {
    'leaf-math': ['func_8008B424', 'vector_copy_scale', 'math_utility', 'func_8009E820'],
    'struct-walk': ['func_80095EF4', 'entity_transform_apply', 'func_800B9F60'],
    'pointer-lists': ['pool_linked_list_init', 'sound_handles_clear', 'func_800AFA84'],
    'callers': ['audio_channel_alloc', 'validate_and_call', 'camera_update_a', 'func_800B0580'],
    'globals': ['Input_SetAnalogBounds', 'input_status_update', 'ambient_sound_set'],
    'float': ['vector_normalize_length', 'camera_smooth_follow', 'func_800E32CC', 'func_800D0424'],
    'large': ['camera_follow_target', 'func_800E23A4', 'world_gravity_apply', 'camera_dolly'],
}

DUMPS = [os.path.join(ROOT, 'gamecore/battle/fixtures', f) for f in
         ('race_t1.bin.gz', 'battle_k1.bin.gz', 'fl_k2_005.bin.gz', 'fl_k4_007.bin.gz')]
DUMPS += [os.path.join(ROOT, 'gamecore/battle/fixtures', f) for f in
          ('battle_k3.bin.gz', 'battle_k7.bin.gz', 'fl_k0_007.bin.gz', 'fl_k3_017.bin.gz')]
# optional extra real dumps (mupen64plus, /tmp: skipped when absent)
DUMPS += ['/tmp/m64ctl/%s.bin' % f for f in
          ('rdram_race2_true', 'fr_600', 'fr_900', 'fr_1500', 'ai_live', 'full_a', 'rdram_T4', 'rdram_new_true')]
HITS_PER_CASE = 8
ARGMAPS = {}
if os.path.exists(os.path.join(PROTO, 'argmaps.txt')):
    for _l in open(os.path.join(PROTO, 'argmaps.txt')):
        if _l.strip() and not _l.startswith('#'):
            ARGMAPS[_l.split()[0]] = _l.split()[1]
COV = '--cov' in sys.argv
if COV:
    sys.argv.remove('--cov')


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def build_survey_tool():
    exe = os.path.join(SCR, 'survey')
    r = sh(['clang', '-O2', '-o', exe, os.path.join(RT, 'survey.c'), os.path.join(RT, 'mipsi.c'), '-lz', '-lm'])
    if r.returncode:
        sys.exit(r.stderr)
    return exe


def survey(table):
    exe = None
    addrs = os.path.join(SCR, 'addrs.txt')
    open(addrs, 'w').write('\n'.join('%08X' % v['addr'] for v in table.values()))
    by = {v['addr']: k for k, v in table.items()}
    reach = {}
    for d in DUMPS:
        if not os.path.exists(d):
            continue
        out = os.path.join(SCR, 'survey_%s.tsv' % os.path.basename(d).split('.')[0])
        if not os.path.exists(out):
            exe = exe or build_survey_tool()
            open(out, 'w').write(sh([exe, d, addrs, '3000000']).stdout)
        for line in open(out):
            p, ok, ic, hits = line.rstrip('\n').split('\t')
            if ok != '1' or not hits:
                continue
            for e in hits.split(','):
                a, n = e.split(':')
                reach.setdefault(by[int(a, 16)], []).append((d, by[int(p, 16)], int(p, 16), int(n), int(ic)))
    return reach


def sources_for(name, v):
    src = v['lock']['source']
    if src.endswith('group.json'):
        g = json.load(open(os.path.join(DECOMP, src)))
        return [os.path.join(DECOMP, os.path.dirname(src), f) for f in g['files']]
    return [os.path.join(DECOMP, src)]


def coverage(results, objs, exe):
    """branch + line coverage of the generated C reached by the oracle's
    real inputs (clang source-based coverage)."""
    prof = os.path.join(SCR, 'oracle.profdata')
    sh(['xcrun', 'llvm-profdata', 'merge', '-o', prof, os.path.join(SCR, 'oracle.profraw')])
    r = sh(['xcrun', 'llvm-cov', 'export', exe, '-instr-profile', prof, '-skip-expansions'])
    data = json.loads(r.stdout)
    lines = {}
    for f in data['data'][0]['files']:
        base = os.path.basename(f['filename'])[:-2]
        if base not in results:
            continue
        hit = {}
        segs = f['segments']
        # a segment's count applies from its start until the next segment
        for i, seg in enumerate(segs):
            line, col, count, has_count = seg[0], seg[1], seg[2], seg[3]
            end = segs[i + 1][0] if i + 1 < len(segs) else line
            if not has_count:
                continue
            for ln in range(line, end + 1):
                hit[ln] = max(hit.get(ln, 0), count)
        lines[base] = hit
    for fn in data['data'][0]['functions']:
        nm = fn['name']
        if not nm.startswith('pp_') or nm.startswith('pp_thunk_'):
            continue
        n = nm[3:]
        if n not in results:
            continue
        br = fn.get('branches', [])
        tot = 2 * len(br)
        cov = sum((b[4] > 0) + (b[5] > 0) for b in br)
        reg = fn['regions']
        rc = sum(1 for x in reg if x[4] > 0)
        results[n]['branch_cov'] = '%d/%d' % (cov, tot)
        results[n]['region_cov'] = '%d/%d' % (rc, len(reg))
    json.dump(lines, open(os.path.join(SCR, 'line_hits.json'), 'w'))


def main():
    table = json.load(open(os.path.join(PROTO, 'functable.json')))
    names = sys.argv[1:] or [n for ns in SELECTION.values() for n in ns]
    global GEN
    tag = ''
    if names == ['ALL']:     # every matched function with a real capture context
        tag = '_all'
        GEN = os.path.join(SCR, 'gen_all_oracle')
        os.makedirs(GEN, exist_ok=True)
        reach = survey(table)
        names = [n for n in sorted(reach) if table[n]['matched']]
    cat = {n: c for c, ns in SELECTION.items() for n in ns}
    results = {}
    gens = []
    for name in names:
        v = table[name]
        r = {'category': cat.get(name, '?'), 'addr': '0x%08X' % v['addr'], 'size': v['size'],
             'source': v['lock']['source']}
        out = os.path.join(GEN, name + '.c')
        err = None
        for f in sources_for(name, v):
            try:
                got = port.port(f, out, only=[name], scratch=SCR)
                if name in got:
                    r['pulled_in'] = [g for g in got if g != name]
                    err = None
                    break
                err = 'not defined'
            except port.Unsupported as e:
                err = str(e)
        r['transform_unaided'] = err is None
        r['transform_error'] = err
        hf = os.path.join(HAND, name + '.c')
        if os.path.exists(hf):
            r['handfix'] = os.path.relpath(hf, PROTO)
            out = hf
        if err is None or os.path.exists(hf):
            cc = sh(['clang', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-O1']
                    + (['-fprofile-instr-generate', '-fcoverage-mapping'] if COV else []) + [
                     '-Wall', '-Wno-unused-variable', '-Wno-unused-value', '-Wno-parentheses-equality',
                     '-c', '-I', RT, out, '-o', os.path.join(SCR, name + '.o')])
            r['compiles'] = cc.returncode == 0
            if cc.returncode:
                r['cc_error'] = cc.stderr[:600]
            else:
                gens.append((name, os.path.join(SCR, name + '.o')))
        results[name] = r
    # registry
    reg = os.path.join(GEN, 'registry.c')
    with open(reg, 'w') as f:
        f.write('/* GENERATED by run_oracle.py */\n#include "pp_rt.h"\n')
        for n, _ in gens:
            f.write('extern const PPPortInfo pp_info_%s;\n' % n)
        f.write('const PPPortInfo *pp_registry[] = {\n')
        for n, _ in gens:
            f.write('    &pp_info_%s,\n' % n)
        f.write('    0 };\n')
    exe = os.path.join(SCR, 'oracle')
    cc = sh(['clang', '-std=gnu11', '-O1', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-w', '-I', RT,
             '-o', exe] + (['-fprofile-instr-generate'] if COV else []) + [os.path.join(RT, 'oracle.c'), os.path.join(RT, 'pp_rt.c'), os.path.join(RT, 'mipsi.c'), reg]
            + [o for _, o in gens] + ['-lz', '-lm'])
    if cc.returncode:
        sys.exit(cc.stderr)
    # cases: up to 2 parents per dump, preferring cheap clean parents
    reach = survey(table)
    lines = []
    for n, _ in gens:
        ctx = sorted(reach.get(n, []), key=lambda x: x[4])
        per_dump = {}
        for d, pname, paddr, hits, ic in ctx:
            if len(per_dump.setdefault(d, [])) < 2 and pname not in [p for p, _ in per_dump[d]]:
                per_dump[d].append((pname, paddr))
        am = ARGMAPS.get(n, '')
        if am:
            results[n]['handfix_argmap'] = am
        for d, ps in per_dump.items():
            for pname, paddr in ps:
                lines.append('capture %s %s %08X %d %s # parent %s' % (n, d, paddr, HITS_PER_CASE, am, pname))
        results[n]['contexts'] = sum(len(p) for p in per_dump.values())
    extra = os.path.join(PROTO, 'cases_direct.txt')
    if os.path.exists(extra):
        for l in open(extra):
            if l.strip() and not l.startswith('#') and l.split()[1] in dict(gens):
                lines.append(l.strip().replace('$ROOT', ROOT))
    with open(os.path.join(GEN, 'ipa_maps.txt'), 'w') as f:
        for n, m in ARGMAPS.items():
            f.write('%08X %s\n' % (table[n]['addr'], m.split('=', 1)[1]))
    cases = os.path.join(GEN, 'cases.txt')
    open(cases, 'w').write('\n'.join(lines) + '\n')
    env = dict(os.environ, LLVM_PROFILE_FILE=os.path.join(SCR, 'oracle.profraw'))
    run = sh([exe, cases], timeout=3000, env=env)
    log = run.stdout + run.stderr
    open(os.path.join(PROTO, 'oracle%s_log.txt' % tag), 'w').write(log)
    for l in log.splitlines():
        m = re.match(r'CASE (\S+)\s+(PASS|FAIL|NOHIT)\s+(\d+)/(\d+)', l)
        if m:
            n = m.group(1).split('<-')[0].split('(')[0]
            r = results[n]
            r.setdefault('cases', []).append(l[5:].strip())
            r['diff_pass'] = r.get('diff_pass', 0) + int(m.group(3))
            r['diff_total'] = r.get('diff_total', 0) + int(m.group(4))
    for n, r in results.items():
        if r.get('diff_total'):
            r['oracle'] = 'PASS' if r['diff_pass'] == r['diff_total'] else 'FAIL'
        else:
            r['oracle'] = 'NO-INPUT' if r.get('compiles') else 'NOT-BUILT'
    if COV:
        coverage(results, [o for _, o in gens], exe)
    json.dump(results, open(os.path.join(PROTO, 'oracle%s_results.json' % tag), 'w'), indent=1)
    for n, r in results.items():
        print('%-26s %-14s %5d  unaided=%-5s compiles=%-5s oracle=%s %s/%s ctx=%s br=%s' % (
            n, r['category'], r['size'], r['transform_unaided'], r.get('compiles'), r['oracle'],
            r.get('diff_pass', 0), r.get('diff_total', 0), r.get('contexts'), r.get('branch_cov')))
    print(log.splitlines()[-1] if log else 'no log')


if __name__ == '__main__':
    main()
