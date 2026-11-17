#!/usr/bin/env python3
"""tools/port2/musyx/gen.py — wave-2 batch musyx: transform EVERY portable
candidate source of every worklist function (tools/port2/batches/musyx.txt)
into host C with the unmodified wave-1 transform (tools/port/port.py, used as a
library) plus wave-2 pre/post-processing:

  pre : tools/port2/triage.py stage() (libc stubs, anon-struct header inlining,
        header symlinks) and slice_to() for S candidates (other bodies ->
        prototypes);
  post: pp_info address fix — port.py's thunk() takes the address from its
        symbol table, which has no entries for static-image (MusyX) functions,
        so it emits 0x00000000; we stamp the worklist address (upstream fix 1
        in STATUS.md).

Writes: $PP2M_SCRATCH/cand/<name>/<k>.c (+ cand.json index). Read-only:
SFRush2049-decomp/, tools/port/, tools/port2/triage.py.
usage: gen.py [-j N] [--only NAME,...]
"""
import sys as _retired_sys
_retired_sys.exit('retired: this generator wrote the porting-era gen/ and overrides/ directories, which game/ no longer has (docs/133, docs/138). What it produced is ordinary source in game/<subsystem>/ now: edit it there. tools/port/port.py (the transform) still runs on a single function.')
import concurrent.futures, json, os, re, shutil, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(ROOT, 'tools/port2'))
sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
SCR = os.environ.get('PP2M_SCRATCH', os.path.join(tempfile.gettempdir(), 'port2-musyx'))
WORK = os.path.join(ROOT, 'tools/port2/batches/musyx.txt')
# MusyX CPU-engine residue (static audio functions the matching repo has not matched):
# tools/port2/musyx/engine_batch.py; same line format, appended after the wave-2 batch
WORK_ENGINE = os.path.join(HERE, 'batch_engine.txt')


def worklist():
    out = []
    lines = list(open(WORK))
    if os.path.exists(WORK_ENGINE) and os.environ.get('MUSYX_ENGINE', '1') != '0':
        lines += list(open(WORK_ENGINE))
    for line in lines:
        if line.startswith('#') or not line.strip():
            continue
        t = line.split()
        cands = []
        for c in t[3:]:
            m = re.match(r'(\w+)=([^:]+):(\w+)\[(.)\]', c)
            if m:
                cands.append(dict(kind=m.group(1), path=m.group(2), sym=m.group(3), st=m.group(4)))
        out.append(dict(addr=int(t[0], 16), name=t[1], size=int(t[2]), cands=cands))
    return out


def fix_addr(text, sym, name, addr):
    # rename the sym (candidate symbol) to the worklist name if they differ, and stamp the address
    if sym != name:
        text = re.sub(r'\b(pp_|pp_thunk_|pp_info_)%s\b' % re.escape(sym), r'\g<1>%s' % name, text)
        text = text.replace('{ "%s",' % sym, '{ "%s",' % name)
    text = re.sub(r'(const PPPortInfo pp_info_%s = \{ "%s", )0x[0-9A-Fa-f]+u' % (re.escape(name), re.escape(name)),
                  r'\g<1>0x%08Xu' % addr, text)
    return text


def one(job):
    import triage as T
    import port as P
    fn, k, c = job
    if P.SYMS is None:
        # upstream gap: port.py's symbol table has no static-image (libultra/MusyX) function
        # names; add them from the inventory (pre-processing hook, port.py untouched)
        import csv
        P.SYMS = P.load_symbols()
        for r in csv.DictReader(open(os.path.join(ROOT, 'tools/plan/inventory/functions.csv'))):
            if r['image'] == 'static':
                for nm in [r['name']] + [x for x in r['alt_names'].split('|') if x]:
                    P.SYMS.setdefault(nm, int(r['addr'], 16))
    d = os.path.join(SCR, 'stage', fn['name'], str(k))
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    j = dict(kind=c['kind'], path=c['path'], sym=c['sym'], key='%s_%d' % (fn['name'], k))
    try:
        text, nm = T.stage(j, d)
        if c['st'] == 'S':
            drop = set()
            for _ in range(40):
                st = T.slice_to(text, c['sym'], drop)
                if st is None:
                    return job, None, 'slice: body not found'
                f = os.path.join(d, 'slice_' + nm)
                open(f, 'w').write(st)
                # conflicting-type drop loop as in triage
                import subprocess
                inc = ['-I', d, '-I', os.path.join(T.DECOMP, 'include'),
                       '-I', os.path.dirname(os.path.join(T.DECOMP, c['path'])), '-I', os.path.join(T.DECOMP, 'src')]
                open(os.path.join(d, 'chk.c'), 'w').write(P.preprocess(st))
                r = subprocess.run(T.CLANG + inc + [os.path.join(d, 'chk.c')], capture_output=True, text=True)
                err = next((l for l in r.stderr.splitlines() if 'error' in l), '')
                m = re.search(r"conflicting types for '(\w+)'", err)
                if r.returncode == 0 or not m or m.group(1) in drop or m.group(1) == c['sym']:
                    break
                drop.add(m.group(1))
            src = f
        else:
            src = os.path.join(d, nm)
            open(src, 'w').write(text)
        out = os.path.join(SCR, 'cand', fn['name'], '%d.c' % k)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        # port.py's clang call has no -I for the file dir: it copies to scratch d (headers symlinked there)
        P.port(src, out, only=[c['sym']], scratch=d)
        txt = fix_addr(open(out).read(), c['sym'], fn['name'], fn['addr'])
        open(out, 'w').write(txt)
        m = re.search(r'\n[\w ]+\bpp_%s\([^)]*\)\n\{(.*?)\n\}\n' % re.escape(fn['name']), txt, re.S)
        if fn['size'] > 8 and m and not re.sub(r'[\s{}]', '', m.group(1)):
            os.remove(out)
            return job, None, 'stub: candidate body is empty (ROM function is %d bytes)' % fn['size']
        return job, out, ''
    except P.Unsupported as e:
        return job, None, 'unsupported: ' + str(e).replace('\n', ' ')[:200]
    except Exception as e:
        return job, None, 'crash %s: %s' % (type(e).__name__, str(e)[:200])


def main():
    a = sys.argv[1:]
    nj = int(a[a.index('-j') + 1]) if '-j' in a else (os.cpu_count() or 4)
    only = set(a[a.index('--only') + 1].split(',')) if '--only' in a else None
    wl = worklist()
    jobs = []
    for fn in wl:
        if only and fn['name'] not in only:
            continue
        for k, c in enumerate(fn['cands']):
            if c['kind'] == 'ghidra' or c['st'] not in 'PSp':
                continue
            jobs.append((fn, k, c))
    idxp = os.path.join(SCR, 'cand.json')
    index = json.load(open(idxp)) if (only and os.path.exists(idxp)) else {}
    for fn in wl:
        if only and fn['name'] not in only:
            continue
        index[fn['name']] = dict(addr=fn['addr'], size=fn['size'], cands=[])
    with concurrent.futures.ProcessPoolExecutor(nj) as ex:
        for (fn, k, c), out, why in ex.map(one, jobs):
            index[fn['name']]['cands'].append(dict(k=k, kind=c['kind'], path=c['path'], sym=c['sym'],
                                                   out=out, why=why))
    for v in index.values():
        v['cands'].sort(key=lambda c: c['k'])
    json.dump(index, open(idxp, 'w'), indent=1)
    n = sum(1 for v in index.values() if any(c['out'] for c in v['cands']))
    print('%d functions, %d with >=1 transformed candidate, %d candidate files' % (
        len(index), n, sum(1 for v in index.values() for c in v['cands'] if c['out'])))
    for name, v in index.items():
        if not any(c['out'] for c in v['cands']):
            print('  NO CANDIDATE %s: %s' % (name, '; '.join(c['why'] for c in v['cands'])))


if __name__ == '__main__':
    main()
