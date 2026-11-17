#!/usr/bin/env python3
"""discover.py — find REAL call contexts for every ported function and write
the oracle case list game/tests/oracle/test/cases.txt (checked in) + the IPA
map file game/tests/oracle/test/ipa_maps.txt (docs/058).

Context discovery (from the prototype's run_oracle.py survey): for each full
8 MB RDRAM dump, run every game function with zero args in mipsi
(rt/survey.c) and record which game functions each one reaches. A parent that
reaches target T on dump D is a capture context: the oracle re-runs the parent
and diffs T at each real entry (real args, real memory).

Dumps (deduplicated by content after de-swap):
  1. repo fixtures: game/*/fixtures/*.bin.gz|*.bin that are full 8 MB
     RDRAM images (always available -> the always-on part of test.sh)
  2. /tmp/m64ctl/*.bin full 8 MB dumps (mupen64plus; SKIPped when absent)
  3. extra paths in $PP_EXTRA_DUMPS (colon-separated)
Paths are written with ${ROOT}/${M64CTL} placeholders.

  discover.py --remap   (only rewrite args= from data/argmaps.txt; no survey)
  discover.py [--per-dump-parents 2] [--max-fixture-cases 8] [--max-other-cases 8] [--hits 8]
"""
import concurrent.futures, glob, gzip, hashlib, json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))
import layout   # noqa: E402  (docs/133: where a porting-era path of ported/ lives in game/)
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'game')


def PP(rel):
    """game/ path of a porting-era path relative to ported/ (tools/refactor/layout_map.tsv)"""
    return layout.path(GCT, 'ported/' + rel)


PORTED = os.path.join(GCT, 'tests/oracle')      # the wave-1 oracle suite (ported/ before docs/133)
RT = os.path.join(GCT, 'runtime')
M64 = os.environ.get('M64CTL', '/tmp/m64ctl')
BUILD = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build')), 'ported')
RAM = 0x800000



def registry_table(ft):
    """functable.json is keyed by the decomp symbol; registry names (cases, argmaps,
    manifest) are its `name` when tools/port/data/names.tsv renames it"""
    return {v.get('name', k): v for k, v in ft.items()}

def opt(name, default):
    a = sys.argv
    return int(a[a.index(name) + 1]) if name in a else default


def read_dump(p):
    d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
    if len(d) != RAM:
        return None
    if not (d[0x400] == 0x3C and d[0x401] == 0x08):      # word-swapped mupen dump
        b = bytearray(d)
        b[0::4], b[1::4], b[2::4], b[3::4] = d[3::4], d[2::4], d[1::4], d[0::4]
        d = bytes(b)
    return d


def placeholder(p):
    if p.startswith(ROOT + '/'):
        return '${ROOT}/' + os.path.relpath(p, ROOT)
    if p.startswith(M64.rstrip('/') + '/'):
        return '${M64CTL}/' + os.path.relpath(p, M64)
    return p


def candidate_dumps():
    fx = sorted(glob.glob(os.path.join(GCT, '*/fixtures/*.bin.gz')) +
                glob.glob(os.path.join(GCT, '*/fixtures/*.bin')))
    other = sorted(p for p in glob.glob(os.path.join(M64, '*.bin')) if os.path.getsize(p) == RAM)
    other += [p for p in os.environ.get('PP_EXTRA_DUMPS', '').split(':') if p]
    return [(p, 'fixture') for p in fx] + [(p, 'm64ctl') for p in other]


def load_argmaps(table):
    """tools/port/data/argmaps.txt: `NAME args=MAP` (every capture of NAME, and
    the map the ROM fallback uses when a port calls NAME as ROM code) and
    `NAME@PARENT args=MAP` (captures under that parent only; PARENT = function
    name or hex address). Returns (default maps, {(name, parent addr): map})."""
    by_name = {k: v['addr'] for k, v in table.items()}
    argmaps, parent_maps = {}, {}
    for line in open(os.path.join(HERE, 'data', 'argmaps.txt')):
        if not line.strip() or line.startswith('#'):
            continue
        key, m = line.split()[0], line.split()[1]
        if '@' in key:
            n, par = key.split('@', 1)
            pa = by_name[par] if par in by_name else int(par, 16)
            parent_maps[(n, pa)] = m
        else:
            argmaps[key] = m
    return argmaps, parent_maps


def name_addr(table, n):
    """address of a function name; func_XXXXXXXX names of functions outside
    the function table (unmatched ROM callees) resolve from the name."""
    if n in table:
        return table[n]['addr']
    if n.startswith('func_') and len(n) == 13:
        try:
            return int(n[5:], 16)
        except ValueError:
            pass
    return None


def map_for(argmaps, parent_maps, n, paddr):
    return parent_maps.get((n, paddr), argmaps.get(n, ''))


def write_ipa_maps(table, argmaps):
    with open(os.path.join(PORTED, 'test', 'ipa_maps.txt'), 'w') as f:
        # No header: rt/oracle.c reads this with fscanf("%x %s") and stops at
        # the first line that is not an entry, so a leading comment silently
        # disabled EVERY map (the ROM fallback then ran IPA callees with zero
        # registers). The provenance comment goes last.
        for n, m in sorted(argmaps.items()):
            a = name_addr(table, n)
            if a is not None:
                f.write('%08X %s\n' % (a, m.split('=', 1)[1]))
        f.write('# GENERATED by tools/port/discover.py from tools/port/data/argmaps.txt: ADDR map'
                ' (this comment must stay LAST: the oracle stops reading at it)\n')


def remap():
    """--remap: rewrite only the args= field of the existing cases.txt (and
    ipa_maps.txt) from argmaps.txt, without re-running the survey."""
    table = registry_table(json.load(open(os.path.join(HERE, 'data', 'functable.json'))))
    argmaps, parent_maps = load_argmaps(table)
    cf = os.path.join(PORTED, 'test', 'cases.txt')
    out = []
    for line in open(cf):
        t = line.split()
        if t and t[0] == 'capture':
            body, _, comment = line.rstrip('\n').partition('#')
            f = [x for x in body.split() if not x.startswith('args=')]
            am = map_for(argmaps, parent_maps, f[1], int(f[3], 16))
            line = '%s %s # %s\n' % (' '.join(f), am, comment.strip())
        out.append(line)
    open(cf, 'w').write(''.join(out))
    write_ipa_maps(table, argmaps)
    print('remapped %s' % cf)


def main():
    per_dump = opt('--per-dump-parents', 2)
    max_fx = opt('--max-fixture-cases', 8)
    max_other = opt('--max-other-cases', 8)
    hits = opt('--hits', 8)
    os.makedirs(BUILD, exist_ok=True)
    r = subprocess.run(['make', '-s', '-C', RT, 'survey'], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stderr)
    survey = os.path.join(BUILD, 'survey')
    table = registry_table(json.load(open(os.path.join(HERE, 'data', 'functable.json'))))
    manifest = json.load(open(PP('gen/manifest.json')))['functions']
    ported = {n for n, rec in manifest.items() if rec.get('compiles') and not rec.get('held_back')}
    by_addr = {v['addr']: k for k, v in table.items()}
    addrs = os.path.join(BUILD, 'addrs.txt')
    open(addrs, 'w').write('\n'.join('%08X' % v['addr'] for v in table.values()) + '\n')
    # dedupe dumps by content
    seen, dumps = {}, []
    for p, kind in candidate_dumps():
        d = read_dump(p)
        if d is None:
            continue
        h = hashlib.sha256(d).hexdigest()
        if h in seen:
            print('  duplicate dump %s == %s' % (p, seen[h]))
            continue
        seen[h] = p
        dumps.append((p, kind))
    print('%d distinct full RDRAM dumps (%d fixtures)' % (len(dumps), sum(k == 'fixture' for _, k in dumps)))

    def run(pk):
        p, _ = pk
        out = subprocess.run([survey, p, addrs, '3000000'], capture_output=True, text=True).stdout
        return pk, out
    reach = {}
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as ex:
        for (p, kind), out in ex.map(run, dumps):
            for line in out.splitlines():
                parent, ok, ic, hl = (line.split('\t') + [''] * 4)[:4]
                if ok != '1' or not hl:
                    continue
                for e in hl.split(','):
                    a, n = e.split(':')
                    reach.setdefault(by_addr[int(a, 16)], []).append((p, kind, by_addr[int(parent, 16)],
                                                                       int(parent, 16), int(n), int(ic)))
    argmaps, parent_maps = load_argmaps(table)
    lines = ['# GENERATED by tools/port/discover.py — oracle cases for game/tests/oracle/test.sh.',
             '# capture NAME DUMP PARENTHEX MAXHITS [args=MAP]  # parent name, dump kind',
             '# Re-run tools/port/regen.sh --discover after adding dumps or ports.']
    ctx_count = {}
    for n in sorted(ported, key=lambda x: table[x]['addr']):
        ctx = sorted(reach.get(n, []), key=lambda x: (x[5], x[2]))
        chosen = {'fixture': [], 'm64ctl': []}
        per = {}
        for p, kind, pname, paddr, nh, ic in ctx:
            lst = per.setdefault(p, [])
            cap = max_fx if kind == 'fixture' else max_other
            if len(lst) >= per_dump or pname in lst or len(chosen[kind]) >= cap or pname == n:
                continue
            lst.append(pname)
            chosen[kind].append((p, pname, paddr))
        for kind in ('fixture', 'm64ctl'):
            for p, pname, paddr in chosen[kind]:
                am = map_for(argmaps, parent_maps, n, paddr)
                lines.append('capture %s %s %08X %d %s # parent %s, %s' % (
                    n, placeholder(p), paddr, hits, am, pname, kind))
        ctx_count[n] = (len(chosen['fixture']), len(chosen['m64ctl']))
    for direct, label in ((os.path.join(PORTED, 'test', 'cases_direct.txt'), 'test/cases_direct.txt'),
                          (os.path.join(HERE, 'data', 'cases_direct.txt'), 'tools/port/data/cases_direct.txt')):
        if os.path.exists(direct):
            lines.append('# --- hand-written direct cases (%s) ---' % label)
            lines += [l.rstrip('\n') for l in open(direct) if l.strip() and not l.startswith('#')]
    open(os.path.join(PORTED, 'test', 'cases.txt'), 'w').write('\n'.join(lines) + '\n')
    write_ipa_maps(table, argmaps)
    nfx = sum(1 for a, b in ctx_count.values() if a)
    nany = sum(1 for a, b in ctx_count.values() if a or b)
    print('ported %d: %d with a fixture context, %d with any context, %d with none; %d case lines' % (
        len(ported), nfx, nany, len(ported) - nany, sum(a + b for a, b in ctx_count.values())))
    json.dump({'dumps': [[placeholder(p), k] for p, k in dumps],
               'contexts': {n: list(v) for n, v in sorted(ctx_count.items())}},
              open(os.path.join(PORTED, 'test', 'contexts.json'), 'w'), indent=1)


if __name__ == '__main__':
    remap() if '--remap' in sys.argv else main()
