#!/usr/bin/env python3
"""gen_all.py — generate every transformable byte-matched game function into
gamecore/ported/gen/<subsystem>/<name>.c, plus the dispatch registry, the
build file list and the manifest (docs/058).

  gen_all.py [--jobs N] [--no-compile]

Inputs (read-only): tools/port/data/functable.json (functable.py),
SFRush2049-decomp sources, gamecore/ported/overrides/*.c.
Outputs (build products — never hand-edit):
  gamecore/ported/gen/<subsystem>/<name>.c   one per transformable function
  game/tests/oracle/registry.c             pp_registry[] sorted by address
  game/tests/oracle/sources.mk             PP_GEN_SRCS / PP_OVR_SRCS
  game/tests/oracle/manifest.json          per-function status
  game/tests/oracle/groups.txt             subsystem -> function count

Override rule: if gamecore/ported/overrides/<name>.c exists, the generated
file is still written (reference + staleness check) but the build and the
registry use the override instead. Every other generated caller that would
embed a static copy of <name> calls the override's extern pp_<name> instead.
"""
import sys as _retired_sys
_retired_sys.exit('retired: this generator wrote the porting-era gen/ and overrides/ directories, which game/ no longer has (docs/133, docs/138). What it produced is ordinary source in game/<subsystem>/ now: edit it there. tools/port/port.py (the transform) still runs on a single function.')
import concurrent.futures, hashlib, json, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import port
import names

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = port.ROOT
DECOMP = port.DECOMP
PORTED = os.path.join(ROOT, 'gamecore/ported')
GEN = os.path.join(PORTED, 'gen')
OVR = os.path.join(PORTED, 'overrides')
RT = os.path.join(PORTED, 'rt')
CORE = os.path.join(ROOT, 'game/core')
SCR = os.environ.get('PP_SCRATCH', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build', 'port'))
CFLAGS = ['-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-O1', '-w']


def sources_for(v):
    src = v['lock']['source']
    if src.endswith('group.json'):
        g = json.load(open(os.path.join(DECOMP, src)))
        return [os.path.join(DECOMP, os.path.dirname(src), f) for f in g['files']]
    return [os.path.join(DECOMP, src)]


TABLE = {}


def group_context(v):
    """a group's `context` functions (defined in its files for compilation, not
    members): their text is a stand-in, not necessarily the ROM function at that
    address (func_800F2718_grp's func_800F1210 is a 25-line stand-in of a
    1816-byte ROM function). An UNMATCHED context function is never copied:
    calls go through the registry (its wave-2 port when linked, the ROM in the
    oracle, a loud stub otherwise). A matched one has its own byte-matched
    source, so its copy is that code (kept as a static copy)."""
    src = v['lock']['source']
    if not src.endswith('group.json'):
        return set()
    g = json.load(open(os.path.join(DECOMP, src)))
    ctx = set(g.get('context', [])) - set(g.get('members', []))
    return {c for c in ctx if not TABLE.get(c, {}).get('matched')}


def holdbacks():
    """tools/port/data/holdback.txt: `NAME reason` — transformed + compiled
    functions kept OUT of the registry/build (generated file and manifest still
    written) because something outside tools/port depends on them being
    unported. Validate them with a scratch registry before release."""
    out = {}
    p = os.path.join(HERE, 'data', 'holdback.txt')
    if os.path.exists(p):
        for line in open(p):
            if line.strip() and not line.startswith('#'):
                n, _, why = line.strip().partition(' ')
                out[n] = why.strip()
    return out


def overrides():
    out = {}
    if os.path.isdir(OVR):
        for f in sorted(os.listdir(OVR)):
            if f.endswith('.c'):
                out[f[:-2]] = os.path.join(OVR, f)
    return out


def context_ports():
    """tools/port/data/context_ports.txt: `NAME GROUP_JSON  # evidence` — a decomp
    group's CONTEXT function (never byte-matched: no lock) whose text is ported
    as its own registered function, because generated callers reach it through
    pp_call since GEN 1.3 (no_copy) and without a registered port the
    production build hits the loud stub. Its ROM equivalence is oracle
    evidence ONLY (the header says so; the manifest marks `context_port`)."""
    out = {}
    p = os.path.join(HERE, 'data', 'context_ports.txt')
    if os.path.exists(p):
        for line in open(p):
            line = line.split('#', 1)[0].strip()
            if line:
                n, g = line.split()[:2]
                out[n] = g
    return out


def header(name, v, src, subsys):
    if v.get('context_port'):
        return ('/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.\n'
                ' *   function : %s\n'
                ' *   ROM addr : 0x%08X   size: %d bytes   image: game (0x80086A50)\n'
                ' *   subsystem: %s\n'
                ' *   source   : %s — CONTEXT definition of group %s, NOT byte-matched\n'
                ' *              (tools/port/data/context_ports.txt; ROM equivalence = oracle evidence only)\n'
                ' *   generator: %s\n'
                ' * Hand fixes go in gamecore/ported/overrides/%s.c (see docs/058). */\n'
                % (name, v['addr'], v['size'], subsys, os.path.relpath(src, ROOT), v['lock']['source'],
                   port.GEN_VERSION, name))
    return ('/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.\n'
            ' *   function : %s\n'
            ' *   ROM addr : 0x%08X   size: %d bytes   image: game (0x80086A50)\n'
            ' *   subsystem: %s\n'
            ' *   source   : %s (byte-matched; lock %s)\n'
            ' *   generator: %s\n'
            ' * Hand fixes go in gamecore/ported/overrides/%s.c (see docs/058). */\n'
            % (name, v['addr'], v['size'], subsys, os.path.relpath(src, ROOT), v['lock']['source'],
               port.GEN_VERSION, name))


def write_if_changed(path, text):
    if os.path.exists(path) and open(path).read() == text:
        return False
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w').write(text)
    return True


def compile_one(path):
    r = subprocess.run(['clang'] + CFLAGS + ['-c', '-I', RT, '-I', CORE, path, '-o', os.devnull],
                       capture_output=True, text=True)
    return r.returncode == 0, r.stderr[:600]


def gen_hash(text):
    """hash of the generated text below the header (what an override replaces)"""
    body = text.split('#include "pp_rt.h"', 1)[-1]
    return hashlib.sha256(body.encode()).hexdigest()[:12]


def main():
    args = sys.argv[1:]
    jobs = int(args[args.index('--jobs') + 1]) if '--jobs' in args else min(os.cpu_count() or 4, int(os.environ.get("GC_MAX_JOBS", "4")))
    do_cc = '--no-compile' not in args
    os.makedirs(SCR, exist_ok=True)
    table = json.load(open(os.path.join(HERE, 'data', 'functable.json')))
    TABLE.update(table)
    ovr = overrides()
    manifest, written = {}, set()
    ctxp = context_ports()
    for n, g in ctxp.items():
        v = table.get(n)
        if v is None or v.get('matched'):
            print('WARNING: context port %s: %s' % (n, 'not in functable' if v is None else 'is matched (drop it from context_ports.txt)'))
            continue
        table[n] = dict(v, context_port=True, lock={'source': g})
    for sym, v in sorted(table.items(), key=lambda kv: kv[1]['addr']):
        if not v['matched'] and not v.get('context_port'):
            continue
        name = v.get('name', sym)   # registry name: evidence name (data/names.tsv) or the decomp symbol
        subsys = v.get('subsystem') or 'unknown'
        rec = {'addr': '0x%08X' % v['addr'], 'size': v['size'], 'subsystem': subsys,
               'source': v['lock']['source'], 'override': name in ovr}
        if v.get('context_port'):
            rec['context_port'] = True
        out = os.path.join(GEN, subsys, name + '.c')
        err, text = None, None
        tmp = os.path.join(SCR, 'gen_tmp.c')
        if sym != name:
            rec['symbol'] = sym
        for f in sources_for(v):
            try:
                got = port.port(f, tmp, only=[sym], scratch=SCR, extern_direct=set(ovr),
                                header=header(sym, v, f, subsys),
                                no_copy=group_context(v) | (set(ctxp) - {sym}))
                if sym in got:
                    err = None
                    rec['source_file'] = os.path.relpath(f, ROOT)
                    rec['static_copies'] = sorted(g for g in got if g != sym and g not in ovr)
                    text = open(tmp).read()
                    if sym != name:
                        text = names.canon(text, sym, name)
                    break
                err = 'not defined in ' + os.path.basename(f)
            except port.Unsupported as e:
                err = str(e)
            except Exception as e:                       # translator bug
                err = 'CRASH %s: %s' % (type(e).__name__, e)
        rec['transform'] = err is None
        if err:
            rec['error'] = err
        else:
            write_if_changed(out, text)
            written.add(out)
            rec['file'] = os.path.relpath(out, PORTED)
            rec['gen_hash'] = gen_hash(text)
        manifest[name] = rec
    # stale generated files (function no longer transformable / renamed)
    for d, _, fs in os.walk(GEN):
        for f in fs:
            p = os.path.join(d, f)
            if f.endswith('.c') and os.path.dirname(p) != GEN and p not in written:
                os.remove(p)
    # override bookkeeping: staleness = generated body changed since the
    # override was written (override header records `generated-hash: X`)
    for name, p in ovr.items():
        rec = manifest.get(name)
        if rec is None:
            print('WARNING: override %s matches no matched function' % name)
            continue
        m = re.search(r'generated-hash:\s*([0-9a-f]+)', open(p).read())
        rec['override_file'] = os.path.relpath(p, PORTED)
        rec['override_stale'] = bool(m and rec.get('gen_hash') and m.group(1) != rec['gen_hash'])
        if rec['override_stale']:
            print('WARNING: override %s is STALE: generated body hash is now %s (override says %s)'
                  % (name, rec['gen_hash'], m.group(1)))
    # compile check (generated files that are built, and overrides)
    if do_cc:
        todo = {n: os.path.join(PORTED, (r['override_file'] if r.get('override') else r['file']))
                for n, r in manifest.items() if r.get('override') or r['transform']}
        with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
            res = dict(zip(todo, ex.map(compile_one, todo.values())))
        for n, (ok, msg) in res.items():
            manifest[n]['compiles'] = ok
            if not ok:
                manifest[n]['cc_error'] = msg
    held = holdbacks()
    for n, why in held.items():
        if n in manifest:
            manifest[n]['held_back'] = why
    built = [n for n, r in manifest.items() if r.get('compiles', r['transform'] or r.get('override'))
             and not r.get('held_back')]
    built.sort(key=lambda n: int(manifest[n]['addr'], 16))
    # registry
    reg = ['/* GENERATED by tools/port/gen_all.py (%s) — DO NOT EDIT.' % port.GEN_VERSION,
           ' * pp_call dispatch table: one entry per ported function (override if',
           ' * present, else generated), sorted by ROM address for binary search. */',
           '#include "pp_rt.h"', '']
    reg += ['extern const PPPortInfo pp_info_%s;' % n for n in built]
    reg += ['', 'const PPPortInfo *const pp_registry[] = {']
    reg += ['    &pp_info_%s,%s' % (n, '   /* override */' if manifest[n].get('override') else '') for n in built]
    reg += ['    0 };', 'const int pp_registry_count = %d;' % len(built), '']
    write_if_changed(os.path.join(GEN, 'registry.c'), '\n'.join(reg))
    # build lists
    gsrc = [manifest[n]['file'] for n in built if not manifest[n].get('override')]
    osrc = [manifest[n]['override_file'] for n in built if manifest[n].get('override')]
    mk = ['# GENERATED by tools/port/gen_all.py — DO NOT EDIT. Paths relative to gamecore/ported.',
          'PP_GEN_SRCS := \\'] + ['  %s \\' % s for s in gsrc] + ['', 'PP_OVR_SRCS := \\'] + \
         ['  %s \\' % s for s in osrc] + ['']
    write_if_changed(os.path.join(GEN, 'sources.mk'), '\n'.join(mk))
    # groups
    groups = {}
    for n in built:
        groups.setdefault(manifest[n]['subsystem'], []).append(n)
    gl = ['# subsystem  functions  bytes   (ported = transformed + compiles, incl. overrides)']
    for s, ns in sorted(groups.items(), key=lambda kv: (-len(kv[1]), kv[0])):
        gl.append('%-12s %5d %8d' % (s, len(ns), sum(manifest[n]['size'] for n in ns)))
    gl.append('%-12s %5d %8d' % ('TOTAL', len(built), sum(manifest[n]['size'] for n in built)))
    write_if_changed(os.path.join(GEN, 'groups.txt'), '\n'.join(gl) + '\n')
    json.dump({'generator': port.GEN_VERSION, 'functions': manifest},
              open(os.path.join(GEN, 'manifest.json'), 'w'), indent=1, sort_keys=True)
    n = len(manifest)
    tr = sum(1 for r in manifest.values() if r['transform'])
    print('matched %d  transformed %d  built %d  overrides %d  held back %d  (bytes built %d/%d)' % (
        n, tr, len(built), len(ovr), sum(1 for r in manifest.values() if r.get('held_back')),
        sum(manifest[x]['size'] for x in built), sum(r['size'] for r in manifest.values())))
    for nm, r in manifest.items():
        if not r['transform']:
            print('  not transformed: %-28s %s' % (nm, r['error'][:90]))
        elif r.get('compiles') is False:
            print('  does not compile: %-27s %s' % (nm, r['cc_error'].splitlines()[0][:90] if r['cc_error'] else ''))


if __name__ == '__main__':
    main()
