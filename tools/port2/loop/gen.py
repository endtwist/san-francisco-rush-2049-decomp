#!/usr/bin/env python3
"""tools/port2/loop/gen.py — wave-2 batch `loop`: transform every candidate C
body of every worklist function into host C (tools/port/port.py, unmodified,
used as a library) so the ROM-vs-C oracle can pick one that is behaviourally
identical to the ROM.

  gen.py cands     generate ALL candidates -> $W2_BUILD/cand/<k>/<name>.c
                   (+ $W2_BUILD/cands.json); k = candidate index in loop.txt
  gen.py select    write the chosen candidate of each function (from
                   game/tests/oracle_loop/choice.txt) to game/tests/oracle_loop/gen/,
                   plus gen/registry.c and gen/sources.mk; overrides in
                   game/tests/oracle_loop/overrides/<name>.c win over gen/.

Pre-passes (tools/port2, not in tools/port): stage() (local headers, libc
stubs, __unaligned), slice_to() (the target body only; every other body in
the candidate file becomes a prototype so callees — often stand-in copies in
attempt files — dispatch through pp_call to the ROM), canonical renaming
(candidates whose symbol is an alt name are emitted under the inventory name
and the inventory address).

Read-only: SFRush2049-decomp/, tools/port/, tools/port2/{triage.py,batches}.
Writes: game/tests/oracle_loop/gen/, $W2_BUILD (default $TMPDIR/game-build/wave2-loop).
"""
import sys as _retired_sys
_retired_sys.exit('retired: this generator wrote the porting-era gen/ and overrides/ directories, which game/ no longer has (docs/133, docs/138). What it produced is ordinary source in game/<subsystem>/ now: edit it there. tools/port/port.py (the transform) still runs on a single function.')
import concurrent.futures, json, os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(ROOT, 'tools/port2'))
sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
import triage as T          # noqa: E402  (stage, slice_to, DECOMP)
import port as P            # noqa: E402

OUT = os.path.join(ROOT, 'game/tests/oracle_loop')
GEN = os.path.join(OUT, 'gen')
OVR = os.path.join(OUT, 'overrides')
TMPB = os.environ.get('TMPDIR', '/tmp').rstrip('/')
BUILD = os.environ.get('W2_BUILD', os.path.join(os.environ.get('GC_BUILD_DIR', TMPB + '/game-build'), 'wave2-loop'))
WORK = os.path.join(ROOT, 'tools/port2/batches/loop.txt')
CFLAGS = ['-std=gnu11', '-fwrapv', '-ffp-contract=off', '-fno-strict-aliasing', '-O1', '-w',
          '-I', os.path.join(ROOT, 'game/runtime'), '-I', os.path.join(ROOT, 'game/core')]


def worklist():
    fns = []
    for line in open(WORK):
        if line.startswith('#') or not line.strip():
            continue
        t = line.split()
        c = []
        for tok in t[3:]:
            m = re.match(r'(\w+)=(.+):(\w+)\[(.)\]$', tok)
            if m:
                c.append({'kind': m.group(1), 'path': m.group(2), 'sym': m.group(3), 'st': m.group(4)})
        fns.append({'addr': int(t[0], 16), 'name': t[1], 'size': int(t[2]), 'cands': c})
    return fns


def canon(text, sym, name, addr):
    """emit under the inventory name/address whatever the candidate called it"""
    if sym != name:
        text = re.sub(r'\bpp_(thunk_|info_)?%s\b' % re.escape(sym), lambda m: 'pp_%s%s' % (m.group(1) or '', name), text)
        text = text.replace('"%s"' % sym, '"%s"' % name)
    text = re.sub(r'(const PPPortInfo pp_info_%s = \{ "%s", )0x[0-9A-F]+u' % (name, name),
                  lambda m: '%s0x%08Xu' % (m.group(1), addr), text)
    return text


def header(f, c, how):
    return ('/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.\n'
            ' *   function : %s\n'
            ' *   ROM addr : 0x%08X   size: %d bytes   batch: wave2/loop\n'
            ' *   source   : SFRush2049-decomp/%s:%s (%s candidate, NOT byte-matched; %s)\n'
            ' *   generator: %s via tools/port2 pre-pass\n'
            ' * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).\n'
            ' * Hand fixes go in game/tests/oracle_loop/overrides/%s.c. */\n'
            % (f['name'], f['addr'], f['size'], c['path'], c['sym'], c['kind'], how, P.GEN_VERSION, f['name']))


def string_pins():
    pins = {}
    for l in open(os.path.join(HERE, 'strings.txt')):
        m = re.match(r'(\w+)\s+("(?:[^"\\]|\\.)*")\s+(0x[0-9A-Fa-f]+)', l)
        if m and not l.startswith('#'):
            pins.setdefault(m.group(1), []).append((m.group(2), int(m.group(3), 16)))
    return pins


def pin_strings(text, pins):
    for lit, a in pins:
        text = text.replace(lit, '((char *)0x%08X)' % a)
    return text


def body_statements(text, name):
    """number of non-brace lines in the body of pp_NAME (0 = empty stub body)"""
    i = text.find('mechanically ported')
    m = re.search(r'\n[^\n]*\bpp_%s\([^;{]*\)\s*\{' % re.escape(name), text[i:])
    if not m:
        return -1
    j = i + m.end()
    depth, k = 1, j
    while k < len(text) and depth:
        depth += {'{': 1, '}': -1}.get(text[k], 0)
        k += 1
    return sum(1 for l in text[j:k - 1].splitlines() if l.strip() and l.strip() not in ('{', '}'))


def gen_one(job):
    f, k = job
    c = f['cands'][k]
    d = os.path.join(BUILD, 'stage', '%s_%d' % (f['name'], k))
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    rec = {'name': f['name'], 'k': k, 'kind': c['kind'], 'path': c['path'], 'sym': c['sym']}
    try:
        text, base = T.stage({'kind': c['kind'], 'path': c['path'], 'sym': c['sym']}, d)
    except Exception as e:
        rec['error'] = 'stage: %s' % e
        return rec
    pins = string_pins().get(f['name'], [])
    if pins:
        text = pin_strings(text, pins)
    tries = []
    drop = set()
    st = None
    for _ in range(40):
        st = T.slice_to(text, c['sym'], drop)
        if st is None:
            break
        # find conflicting redeclarations with a parse check
        chk = os.path.join(d, 'chk_slice_' + base)
        open(chk, 'w').write(P.preprocess(st))
        r = subprocess.run(T.CLANG + ['-I', d, '-I', os.path.join(T.DECOMP, 'include'),
                                      '-I', os.path.dirname(os.path.join(T.DECOMP, c['path'])),
                                      '-I', os.path.join(T.DECOMP, 'src'), chk], capture_output=True, text=True)
        m = re.search(r"conflicting types for '(\w+)'", r.stderr)
        if r.returncode == 0 or not m or m.group(1) in drop or m.group(1) == c['sym']:
            break
        drop.add(m.group(1))
    if st is not None:
        tries.append(('sliced', st))
    tries.append(('whole file', text))
    out = os.path.join(BUILD, 'cand', str(k), f['name'] + '.c')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    errs = []
    for how, t in tries:
        src = os.path.join(d, ('slice_' if how == 'sliced' else '') + base)
        open(src, 'w').write(t)
        try:
            got = P.port(src, out + '.tmp', only=[c['sym']], scratch=d, header=header(f, c, how))
        except P.Unsupported as e:
            errs.append('%s: %s' % (how, str(e).replace('\n', ' ')[:200]))
            continue
        except Exception as e:
            errs.append('%s: crash %s: %s' % (how, type(e).__name__, str(e)[:160]))
            continue
        g = canon(open(out + '.tmp').read(), c['sym'], f['name'], f['addr'])
        os.remove(out + '.tmp')
        r = subprocess.run(['clang'] + CFLAGS + ['-c', '-x', 'c', '-', '-o', os.devnull], input=g,
                           capture_output=True, text=True)
        if r.returncode:
            errs.append('%s: host compile: %s' % (how, r.stderr[:200].replace('\n', ' ')))
            continue
        if body_statements(g, f['name']) == 0:
            errs.append('%s: empty body (a stub, not a decompilation; refused)' % how)
            continue
        open(out, 'w').write(g)
        rec.update(file=out, how=how, static_copies=sorted(x for x in got if x != c['sym']))
        return rec
    rec['error'] = ' | '.join(errs)
    return rec


def cmd_cands():
    fns = worklist()
    shutil.rmtree(os.path.join(BUILD, 'cand'), ignore_errors=True)
    jobs = [(f, k) for f in fns for k in range(len(f['cands']))]
    with concurrent.futures.ProcessPoolExecutor(os.cpu_count() or 4) as ex:
        res = list(ex.map(gen_one, jobs))
    json.dump(res, open(os.path.join(BUILD, 'cands.json'), 'w'), indent=1)
    ok = [r for r in res if 'file' in r]
    print('%d candidates, %d transformed+compile, %d functions with >= 1' % (
        len(res), len(ok), len({r['name'] for r in ok})))
    for r in res:
        if 'error' in r:
            print('  refused %s[%d] %s: %s' % (r['name'], r['k'], r['path'], r['error'][:160]))


def read_choice():
    ch = {}
    p = os.path.join(OUT, 'choice.txt')
    if os.path.exists(p):
        for line in open(p):
            if line.strip() and not line.startswith('#'):
                n, k = line.split()[:2]
                ch[n] = k
    return ch


def cmd_select():
    """gen/<name>.c from the chosen candidate; registry over gen + overrides"""
    fns = {f['name']: f for f in worklist()}
    ch = read_choice()
    os.makedirs(GEN, exist_ok=True)
    for n, k in ch.items():
        if k in ('override', '-'):
            continue
        src = os.path.join(BUILD, 'cand', k, n + '.c')
        if not os.path.exists(src):
            sys.exit('select: %s candidate %s not generated (run gen.py cands)' % (n, k))
        t = open(src).read()
        dst = os.path.join(GEN, n + '.c')
        if not os.path.exists(dst) or open(dst).read() != t:
            open(dst, 'w').write(t)
    for f in os.listdir(GEN):
        if f.endswith('.c') and f != 'registry.c' and (f[:-2] not in ch or ch[f[:-2]] in ('override', '-')):
            os.remove(os.path.join(GEN, f))
    ovr = sorted(f[:-2] for f in os.listdir(OVR) if f.endswith('.c')) if os.path.isdir(OVR) else []
    names = sorted(set(n for n, k in ch.items() if k not in ('override', '-')) | set(ovr), key=lambda n: fns[n]['addr'])
    reg = ['/* GENERATED by tools/port2/loop/gen.py select — DO NOT EDIT.',
           ' * wave2/loop dispatch table (override if present, else gen/), sorted by ROM address. */',
           '#include "pp_rt.h"', '']
    reg += ['extern const PPPortInfo pp_info_%s;' % n for n in names]
    reg += ['', 'const PPPortInfo *const pp_registry[] = {']
    reg += ['    &pp_info_%s,%s' % (n, '   /* override */' if n in ovr else '') for n in names]
    reg += ['    0 };', 'const int pp_registry_count = %d;' % len(names), '']
    open(os.path.join(GEN, 'registry.c'), 'w').write('\n'.join(reg))
    srcs = ['overrides/%s.c' % n if n in ovr else 'gen/%s.c' % n for n in names]
    open(os.path.join(GEN, 'sources.mk'), 'w').write(
        '# GENERATED by tools/port2/loop/gen.py select\nW2_SRCS := \\\n' + ''.join('  %s \\\n' % s for s in srcs) + '  gen/registry.c\n')
    print('selected %d functions (%d overrides)' % (len(names), len(ovr)))


if __name__ == '__main__':
    {'cands': cmd_cands, 'select': cmd_select}[sys.argv[1]]()
