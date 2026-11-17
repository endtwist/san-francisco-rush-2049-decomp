#!/usr/bin/env python3
"""tools/port2/vehicle/gen.py — transform every candidate C body of the wave-2
vehicle batch into host C with the wave-1 transform (tools/port/port.py,
imported read-only as a library), so the oracle can pick the candidate that is
behaviourally identical to the ROM.

Per candidate (tools/port2/triage.json + extra attempt files found here):
  1. stage it in scratch (tools/port2/triage.py `stage`: libc stubs, header
     symlinks, anonymous-struct header inlining), plus our pre-pass
     (`prepass`: m2c idioms);
  2. SLICE (preferred): only the target body is kept; every other function
     body that has a ROM address becomes a prototype, so it is called through
     pp_call (ROM code in the oracle, the registered port in production) —
     group files carry stand-in copies of callees that must not be embedded.
     Bodies with no ROM address (static helpers IDO inlined) are kept and
     embedded as static copies. Fallback: the whole file as is;
  3. port.port(only=[sym]); post-pass: rename the alt symbol to the batch
     name, force the descriptor address to the batch address.

Output: $GC_BUILD_DIR/wave2-vehicle/cands/<name>/c<k>.c + cands.json.
  gen.py [NAME ...] [-j N]
"""
import sys as _retired_sys
_retired_sys.exit('retired: this generator wrote the porting-era gen/ and overrides/ directories, which game/ no longer has (docs/133, docs/138). What it produced is ordinary source in game/<subsystem>/ now: edit it there. tools/port/port.py (the transform) still runs on a single function.')
import concurrent.futures, glob, json, os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
DECOMP = os.path.join(ROOT, 'SFRush2049-decomp')
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build'))
BUILD = os.path.join(GCB, 'wave2-vehicle')
CANDS = os.path.join(BUILD, 'cands')
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(ROOT, 'tools/port2'))
sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
import triage as T   # noqa: E402  (read-only library use)
import port as P     # noqa: E402


def batch():
    out = []
    for l in open(os.path.join(ROOT, 'tools/port2/batches/vehicle.txt')):
        if l.startswith('#') or not l.strip():
            continue
        t = l.split()
        out.append({'name': t[1], 'addr': int(t[0], 16), 'size': int(t[2])})
    return out


def extra_attempts(name):
    """attempt files beyond triage's best 3: any cloud/work or work file whose
    path names the function and that defines it."""
    found = []
    for base in ('cloud/work', 'work'):
        for p in glob.glob(os.path.join(DECOMP, base, '**', '*%s*' % name), recursive=True):
            fs = [p] if p.endswith('.c') else (glob.glob(os.path.join(p, '*.c')) if os.path.isdir(p) else [])
            for f in fs:
                try:
                    t = open(f, errors='replace').read()
                except OSError:
                    continue
                if re.search(r'\b%s\s*\([^;]*\)\s*\{' % name, t):
                    found.append(os.path.relpath(f, DECOMP))
    return sorted(set(found))


HAND = os.path.join(HERE, 'hand')


def candidates(fn, tri):
    rec = tri.get(fn['name'])
    out, seen = [], set()
    h = os.path.join(HAND, fn['name'] + '.c')
    if os.path.exists(h):     # our own decompilation from the ROM disassembly: first
        out.append({'kind': 'hand', 'path': os.path.relpath(h, DECOMP), 'sym': fn['name']})
    if rec:
        for c in rec['candidates']:
            if c['kind'] in ('ghidra',):
                continue
            out.append({'kind': c['kind'], 'path': c['path'], 'sym': c['sym']})
            seen.add((c['path'], c['sym']))
    for p in extra_attempts(fn['name']):
        if (p, fn['name']) not in seen:
            out.append({'kind': 'attempt+', 'path': p, 'sym': fn['name']})
            seen.add((p, fn['name']))
    return out


def has_addr(name):
    try:
        P.sym_addr(name)
        return True
    except P.Unsupported:
        return False


def slice_keep(text, sym, drop=()):
    """keep the target body and `static` bodies with no ROM address (helpers IDO
    inlined); every other body -> prototype."""
    out, pos, found = [], 0, False
    for m in T.DEF_RE.finditer(text):
        if m.start() < pos or m.group(1) in T.KW:
            continue
        ob = m.end() - 1
        cb = T.match_brace(text, ob)
        if cb < 0:
            break
        out.append(text[pos:ob])
        nm = m.group(1)
        if nm in drop and nm != sym:      # conflicting re-declaration: drop it whole
            out[-1] = out[-1][:m.start() - pos]
            pos = cb + 1
            continue
        if nm == sym and not found:
            out.append(text[ob:cb + 1])
            found = True
        elif nm != sym and re.match(r'\s*static\b', m.group(0)) and not has_addr(nm):
            out.append(text[ob:cb + 1])
        else:
            out.append(';')
        pos = cb + 1
    out.append(text[pos:])
    return ''.join(out) if found else None


M2C_MACROS = """#include "types.h"
#ifndef M2C_ERROR
#define M2C_ERROR(x) 0
#define M2C_BREAK(x) ((void)0)
#define M2C_TRAP_IF(x) ((void)0)
#define M2C_FIELD(expr, type, off) (*(type)((u8 *)(expr) + (off)))
#define M2C_CARRY 0
typedef s32 M2C_UNK; typedef s8 M2C_UNK8; typedef s16 M2C_UNK16; typedef s32 M2C_UNK32; typedef s64 M2C_UNK64;
#endif
"""


def prepass(text):
    """m2c idioms clang/port.py reject: '?' unknown types -> s32 and the M2C_*
    macros (only when the file uses them without defining them)."""
    if re.search(r'\bM2C_(ERROR|BREAK|TRAP_IF|FIELD|CARRY|UNK\d*)\b', text) and 'define M2C_ERROR' not in text:
        text = re.sub(r'(^|[(,]\s*|\b(?:extern|static)\s+)\?(?=[\s*)])', r'\1s32', text, flags=re.M)
        k = text.find('\n', text.find('#define __unaligned')) + 1
        text = text[:k] + M2C_MACROS + text[k:]
    return text


def postpass(code, sym, fn, cand, mode):
    name, addr = fn['name'], fn['addr']
    if sym != name:
        code = re.sub(r'\bpp_(thunk_|info_)?%s\b' % re.escape(sym), lambda m: 'pp_%s%s' % (m.group(1) or '', name), code)
        code = code.replace('"%s"' % sym, '"%s"' % name)
    code = re.sub(r'(const PPPortInfo pp_info_%s = \{ "%s", )0x[0-9A-F]+u' % (name, name),
                  lambda m: m.group(1) + '0x%08Xu' % addr, code)
    hdr = ('/* GENERATED by tools/port2/vehicle/gen.py — wave-2 vehicle candidate. DO NOT EDIT.\n'
           ' *   function : %s\n *   ROM addr : 0x%08X   size: %d bytes   image: game\n'
           ' *   source   : SFRush2049-decomp/%s : %s  (%s, NOT byte-matched; %s)\n'
           ' *   generator: %s + tools/port2/vehicle pre/post-pass\n'
           ' * Accepted only on oracle behavioural identity (game/tests/oracle_vehicle/test.sh). */\n'
           % (name, addr, fn['size'], cand['path'], sym, cand['kind'], mode, P.GEN_VERSION))
    return hdr + code[code.index('#include "pp_rt.h"'):]


def src_abs(cand):
    """absolute source path. hand/ files are named relative to SFRush2049-decomp for the
    headers (../tools/port2/vehicle/hand/X.c); that relative path is wrong when
    SFRush2049-decomp is a symlink (git worktrees: '..' leaves through the link target),
    so they are opened from this directory."""
    if cand['kind'] == 'hand':
        return os.path.join(HAND, os.path.basename(cand['path']))
    return os.path.join(DECOMP, cand['path'])


def gen_one(job):
    fn, k, cand = job
    d = os.path.join(BUILD, 'stage', fn['name'], 'c%d' % k)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    res = dict(cand, k=k, name=fn['name'], ok=False, mode='', err='')
    try:
        text, base = T.stage(dict(cand, path=src_abs(cand)), d)
    except Exception as e:
        res['err'] = 'stage: %s' % e
        return res
    text = prepass(text)
    if P.SYMS is None:
        P.SYMS = P.load_symbols()
    errs = []
    variants = []
    inc = ['-I', d, '-I', os.path.join(DECOMP, 'include'), '-I', os.path.dirname(src_abs(cand)),
           '-I', os.path.join(DECOMP, 'src')]
    drop = set()
    st = None
    for _ in range(40):
        st = slice_keep(text, cand['sym'], drop)
        if st is None:
            break
        f = os.path.join(d, 'chk_' + base)
        open(f, 'w').write(P.preprocess(st))
        r = subprocess.run(T.CLANG + inc + [f], capture_output=True, text=True)
        m = re.search(r"error: conflicting types for '(\w+)'", r.stderr)
        if r.returncode == 0 or not m or m.group(1) in drop or m.group(1) == cand['sym']:
            break
        drop.add(m.group(1))
    if st is not None:
        variants.append(('sliced', st))
    variants.append(('whole', text))
    for mode, t in variants:
        f = os.path.join(d, mode + '_' + base)
        open(f, 'w').write(t)
        out = os.path.join(d, 'out_%s.c' % mode)
        try:
            P.port(f, out, only=[cand['sym']], scratch=d)
        except Exception as e:
            em = str(e)
            el = [l for l in em.splitlines() if 'error:' in l]
            errs.append('%s: %s' % (mode, (el[0].split('error:', 1)[1] if el else em.replace('\n', ' '))[:200]))
            continue
        code = postpass(open(out).read(), cand['sym'], fn, cand, mode)
        os.makedirs(os.path.join(CANDS, fn['name']), exist_ok=True)
        open(os.path.join(CANDS, fn['name'], 'c%d.c' % k), 'w').write(code)
        res.update(ok=True, mode=mode)
        break
    res['err'] = '; '.join(errs)
    return res


def main():
    args = sys.argv[1:]
    jobs = os.cpu_count() or 4
    if '-j' in args:
        i = args.index('-j'); jobs = int(args[i + 1]); del args[i:i + 2]
    fs = json.load(open(os.path.join(ROOT, 'tools/port2/triage.json')))['functions']
    tri = {v['name']: v for v in (fs.values() if isinstance(fs, dict) else fs)}
    fns = [f for f in batch() if not args or f['name'] in args]
    work = []
    for fn in fns:
        shutil.rmtree(os.path.join(CANDS, fn['name']), ignore_errors=True)
        for k, c in enumerate(candidates(fn, tri)):
            work.append((fn, k, c))
    print('%d functions, %d candidates' % (len(fns), len(work)))
    dbp = os.path.join(BUILD, 'cands.json')
    db = json.load(open(dbp)) if os.path.exists(dbp) else {}
    for fn in fns:
        db[fn['name']] = {'addr': fn['addr'], 'size': fn['size'], 'cands': []}
    with concurrent.futures.ProcessPoolExecutor(jobs) as ex:
        for r in ex.map(gen_one, work):
            db[r['name']]['cands'].append(r)
    for fn in fns:
        db[fn['name']]['cands'].sort(key=lambda r: r['k'])
        ok = [c for c in db[fn['name']]['cands'] if c['ok']]
        print('%-26s %d/%d candidates transform' % (fn['name'], len(ok), len(db[fn['name']]['cands'])))
    json.dump(db, open(dbp, 'w'), indent=1)


if __name__ == '__main__':
    main()
