#!/usr/bin/env python3
"""tools/port2/ui/gen.py — wave-2 `ui` batch: candidate C -> host C variants.

For every function of tools/port2/batches/ui.txt and every candidate source
(triage.json, plus extra candidates in tools/port2/ui/extra_candidates.txt),
stage the candidate exactly like tools/port2/triage.py (header shims, libc
stubs, anonymous-struct header inlining; imported read-only) and run the
UNMODIFIED wave-1 transform tools/port/port.py as a library, in two flavours:

  slice  every other function body in the file -> prototype (so same-file
         callees — often stand-ins in attempt/group files — dispatch through
         pp_call; under oracle isolation that is the ROM callee);
  whole  the file as is (same-file callees become static copies).

Post-processing (our own path; port.py untouched):
  - the candidate symbol is renamed to the worklist name when it is an alt
    name; the PPPortInfo address is forced to the worklist address;
  - each distinct output becomes variant k with symbols suffixed __v<k>
    ($GC_BUILD_DIR/wave2-ui/variants/<name>/v<k>.c, registry entry
    "<name>~v<k>") so ONE oracle binary can differential-test every variant.

Hand decompilations live in game/tests/oracle_ui/overrides/<name>.c (define
pp_<name>, pp_thunk_<name>, pp_info_<name> with origin 'o'); they are always
variant "o" and win when they pass.

Selection (tools/port2/ui/choose.py, after the variant oracle) copies the
chosen variant to game/tests/oracle_ui/gen/<name>.c.

  gen.py [NAME ...]
"""
import sys as _retired_sys
_retired_sys.exit('retired: this generator wrote the porting-era gen/ and overrides/ directories, which game/ no longer has (docs/133, docs/138). What it produced is ordinary source in game/<subsystem>/ now: edit it there. tools/port/port.py (the transform) still runs on a single function.')
import hashlib, json, os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/port'))
sys.path.insert(0, os.path.join(ROOT, 'tools/port2'))
sys.dont_write_bytecode = True
import port as P          # wave-1 transform, read-only
import triage as T        # wave-2 triage staging, read-only

W2 = os.path.join(ROOT, 'game/tests/oracle_ui')
GCB = os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build'))
B = os.path.join(GCB, 'wave2-ui')
SCR = os.path.join(B, 'stage')


def worklist():
    out = []
    for l in open(os.path.join(ROOT, 'tools/port2/batches/ui.txt')):
        if l.startswith('0x'):
            t = l.split()
            out.append((int(t[0], 16), t[1], int(t[2])))
    return out


def candidates(name):
    tj = json.load(open(os.path.join(ROOT, 'tools/port2/triage.json')))
    rec = next(f for f in tj['functions'] if f['name'] == name)
    c = [dict(kind=x['kind'], path=x['path'], sym=x['sym']) for x in rec['candidates'] if x['kind'] != 'ghidra']
    ex = os.path.join(HERE, 'extra_candidates.txt')
    if os.path.exists(ex):
        for l in open(ex):
            t = l.split()
            if len(t) >= 3 and t[0] == name and not l.startswith('#'):
                c.append(dict(kind=t[3] if len(t) > 3 else 'attempt', path=(os.path.join(ROOT, t[1][2:]) if t[1].startswith('@/') else t[1]), sym=t[2]))
    return c


def try_port(job, name, d):
    """yield (flavour, host C text) for each flavour that transforms."""
    if os.path.isdir(d):
        shutil.rmtree(d)
    os.makedirs(d)
    text, fname = T.stage(job, d)
    inc = ['-I', d, '-I', os.path.join(T.DECOMP, 'include'),
           '-I', os.path.dirname(os.path.join(T.DECOMP, job['path'])), '-I', os.path.join(T.DECOMP, 'src')]
    res = []
    drop = set()
    st = None
    for _ in range(40):
        st = T.slice_to(text, job['sym'], drop)
        if st is None:
            break
        f = os.path.join(d, 'chk_slice_' + fname)
        open(f, 'w').write(P.preprocess(st))
        r = subprocess.run(T.CLANG + inc + [f], capture_output=True, text=True)
        err = next((l for l in r.stderr.splitlines() if 'error' in l), '')
        m = re.search(r"conflicting types for '(\w+)'", err)
        if r.returncode == 0 or not m or m.group(1) in drop or m.group(1) == job['sym']:
            break
        drop.add(m.group(1))
    why = []
    for flav, t in (('slice', st), ('whole', text)):
        if t is None:
            continue
        src = os.path.join(d, flav + '_' + fname)
        open(src, 'w').write(t)
        out = os.path.join(d, flav + '_out.c')
        # port.py runs clang without our -I list: give it the include path through CPATH
        env_cpath = os.environ.get('CPATH')
        os.environ['CPATH'] = ':'.join(inc[1::2])
        try:
            P.port(src, out, only=[job['sym']], scratch=d)
            res.append((flav, open(out).read()))
        except P.Unsupported as e:
            why.append('%s: %s' % (flav, str(e).replace('\n', ' ')[:200]))
        except Exception as e:
            why.append('%s: crash %s: %s' % (flav, type(e).__name__, str(e)[:160]))
        finally:
            if env_cpath is None:
                os.environ.pop('CPATH', None)
            else:
                os.environ['CPATH'] = env_cpath
    return res, why


def body_of(text):
    """drop the generator comment line for hashing."""
    return re.sub(r'^/\* GENERATED.*?\*/\n', '', text, flags=re.S)


def finalize(text, sym, name, addr, origin='g'):
    """rename an alt symbol to the worklist name; force the info address."""
    if sym != name:
        text = re.sub(r'\bpp_(thunk_|info_)?%s\b' % re.escape(sym), lambda m: 'pp_%s%s' % (m.group(1) or '', name), text)
        text = text.replace('"%s", 0x' % sym, '"%s", 0x' % name)
    text = re.sub(r'(const PPPortInfo pp_info_%s = \{ "%s", )0x[0-9A-Fa-f]+u' % (re.escape(name), re.escape(name)),
                  lambda m: '%s0x%08Xu' % (m.group(1), addr), text)
    return text


def variantize(text, name, tag):
    """suffix the exported symbols so several variants link into one oracle."""
    text = re.sub(r'\bpp_(thunk_|info_)?%s\b' % re.escape(name), lambda m: 'pp_%s%s__%s' % (m.group(1) or '', name, tag), text)
    return text.replace('{ "%s", 0x' % name, '{ "%s~%s", 0x' % (name, tag))


def main():
    only = set(sys.argv[1:])
    os.makedirs(SCR, exist_ok=True)
    manifest_p = os.path.join(B, 'variants.json')
    manifest = json.load(open(manifest_p)) if os.path.exists(manifest_p) and only else {}
    for addr, name, size in worklist():
        if only and name not in only:
            continue
        vd = os.path.join(B, 'variants', name)
        if os.path.isdir(vd):
            shutil.rmtree(vd)
        os.makedirs(vd)
        rec = {'addr': addr, 'size': size, 'variants': [], 'refused': []}
        seen = {}
        ov = os.path.join(W2, 'overrides', name + '.c')
        if os.path.exists(ov):
            t = open(ov).read()
            open(os.path.join(vd, 'vo.c'), 'w').write(variantize(t, name, 'vo'))
            rec['variants'].append({'tag': 'vo', 'kind': 'override', 'path': 'game/tests/oracle_ui/overrides/%s.c' % name,
                                    'sym': name, 'flavour': 'hand'})
        for ci, job in enumerate(candidates(name)):
            job['key'] = '%s_%d' % (name, ci)
            try:
                outs, why = try_port(job, name, os.path.join(SCR, job['key']))
            except Exception as e:
                outs, why = [], ['stage crash %s: %s' % (type(e).__name__, str(e)[:160])]
            for flav, t in outs:
                t = finalize(t, job['sym'], name, addr)
                h = hashlib.sha256(body_of(t).encode()).hexdigest()[:12]
                if h in seen:
                    rec['variants'][seen[h]].setdefault('same', []).append('%s:%s:%s' % (job['kind'], job['path'], flav))
                    continue
                tag = 'v%d' % len([v for v in rec['variants'] if v['tag'] != 'vo'])
                seen[h] = len(rec['variants'])
                hdr = '/* wave-2 ui variant %s of %s: %s %s:%s (%s) */\n' % (tag, name, job['kind'], job['path'], job['sym'], flav)
                open(os.path.join(vd, tag + '.c'), 'w').write(hdr + variantize(t, name, tag))
                open(os.path.join(vd, tag + '.plain.c'), 'w').write(t)
                rec['variants'].append({'tag': tag, 'kind': job['kind'], 'path': job['path'], 'sym': job['sym'],
                                        'flavour': flav, 'hash': h})
            for w in why:
                rec['refused'].append('%s:%s: %s' % (job['kind'], job['path'], w))
        manifest[name] = rec
        print('%-26s %d variants%s' % (name, len(rec['variants']),
                                        '' if rec['variants'] else '  (none: %s)' % (rec['refused'][:1] or ['no candidate'])[0][:150]))
    json.dump(manifest, open(manifest_p, 'w'), indent=1)


if __name__ == '__main__':
    main()
