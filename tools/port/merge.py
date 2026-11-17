#!/usr/bin/env python3
"""tools/port/merge.py — builds the ONE production registry (docs/071).

Collects every registered port of every lane that is not a runtime hand adapter:
  wave1   game/tests/oracle/sources.mk (generated + overrides/)
  wave2   gamecore/wave2/<batch>: `make -s -C <batch> list-ports` (same set as the
          batch's `lib` archive), minus the batch's known-wrong functions
          (STATUS.md verdict KFAIL/FAIL, or a bare NAME line in known_failures.txt)
          and its unvalidated ones (STATUS.md UNTESTED/UNTESTABLE/NO-SOURCE), except
          that a port whose tools/coverage/data/evidence.tsv row is PASS at V1+ or
          EMPTY is admitted (docs/127; merge.log `admit` lines)
and writes, into OUT (a build directory, never the source tree):
  registry_prod.c   pp_registry[] / pp_registry_count: one entry per ROM address,
                    sorted (the production dispatch table under the hand table)
  sources.mk        PP_PROD_SRCS := absolute paths of every port source compiled
  manifest.tsv      addr name sig ret origin part source
  merge.log         what was excluded / resolved and why
Wave-2 integration overrides (docs/073 sec. 4): gamecore/ported/overrides/wave2/
<batch>/<file>.c is compiled INSTEAD of the batch's <file>.c (same symbols); its
validation is game/tests/oracle/test/w2ovr.sh; an override that replaces nothing
is an error.
Hand adapters (gamecore/ported/hand/*_adapters.c) are NOT listed here: they are
installed at run time by pp_hand_install() (searched before pp_registry).

Conflicts (fail, exit 1) unless resolved in tools/port/data/merge_policy.txt:
  - two parts register the same ROM address
  - two sources define the same pp_info_<sym> (link collision)
Policy lines:  0xADDR  KEEP  <part>  reason...   (part = wave1 | wave2/<batch>)
               0xADDR  DROP  <part>  reason...   (exclude that part's port; others stay)
"""
import sys as _retired_sys
_retired_sys.exit('retired: the merged production registry and its source list are checked-in files of game/runtime now (ports.mk, registry_prod.c, manifest.tsv, merge.log; docs/133 sec. 4, docs/138). Edit them with the port that changes; tools/port/regcheck.py checks them.')
import glob, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
GCT = os.path.join(ROOT, os.environ.get('GC_TREE') or 'game')   # the tree: game (default) | a path to a scratch copy (tools/refactor/tree.sh)
GCN = os.path.basename(os.path.normpath(GCT))
GC = GCT
BATCHES = ['loop', 'musyx', 'ui', 'vehicle', 'world']
INFO_RE = re.compile(r'^const PPPortInfo (pp_info_[A-Za-z0-9_]+) = \{ "([^"]*)", (0x[0-9A-Fa-f]+)u, "([^"]*)", \'(.)\', \d+, [A-Za-z0-9_]+, \'(.)\' \};', re.M)


def mk_list(path, var):
    txt = open(path).read().replace('\\\n', ' ')
    m = re.search(r'^' + var + r'\s*:?=\s*(.*)$', txt, re.M)
    return m.group(1).split() if m else []


def infos(path):
    return [(m.group(1), m.group(2), int(m.group(3), 16), m.group(4), m.group(5), m.group(6))
            for m in INFO_RE.finditer(open(path, errors='replace').read())]


EVIDENCE = os.path.join(ROOT, 'tools', 'coverage', 'data', 'evidence.tsv')
ADMIT_LEVELS = ('V1', 'V2', 'V3', 'NOMUT', 'NOOUT')
_EV = None


def evidence_admits(part, name):
    """docs/127 (owner decision 2026-11-15): the batch STATUS.md verdict UNTESTED / UNTESTABLE / NO-SOURCE is the
    first-stage dump oracle's, which never reached some ports that the shared evidence oracle (tools/port/report.py
    -> tools/coverage/data/evidence.tsv, `reachmap.py evidence`) has since validated on the batch's own C file.
    Such a port is admitted when its evidence row is PASS at V1 or above, or EMPTY (tools/port/empty.py: the ROM
    body is `jr ra` and the C body is empty). -> the reason string, or None. KFAIL / FAIL / known_failures.txt /
    holdback.txt are never overridden."""
    global _EV
    if _EV is None:
        _EV = {}
        if os.path.exists(EVIDENCE):
            import csv
            for r in csv.DictReader(open(EVIDENCE), delimiter='\t'):
                _EV[(r['part'], r['name'])] = r
    r = _EV.get((part, name))
    if r is None:
        return None
    if r['verdict'] == 'PASS' and r['level'] in ADMIT_LEVELS:
        return 'evidence.tsv %s PASS %s' % (part, r['level'])
    if r['level'] == 'EMPTY':
        return 'evidence.tsv %s EMPTY (empty.py: ROM jr ra, empty C body)' % part
    return None


ADMITTED = []


def known_wrong(bdir):
    """function names a wave-2 batch keeps out of production: known wrong
    (STATUS.md KFAIL/FAIL, bare NAME in known_failures.txt) or without any
    oracle evidence (UNTESTED/UNTESTABLE/NO-SOURCE: below V1, docs/056 sec. 9
    lets V1+ run for playability; an unvalidated port stays a loud stub).
    A STATUS.md UNTESTED/UNTESTABLE/NO-SOURCE port that the evidence oracle
    validated (evidence_admits) is NOT kept out (docs/127)."""
    bad = {}
    part = 'wave2/' + os.path.basename(bdir.rstrip(os.sep))
    st = os.path.join(bdir, 'STATUS.md')
    if os.path.exists(st):
        for line in open(st):
            if not line.startswith('|'):
                continue
            c = [x.strip() for x in line.strip().strip('|').split('|')]
            if len(c) < 3 or not re.fullmatch(r'0x8[0-9A-Fa-f]{7}', c[1]):
                continue
            for x in c[2:]:
                m = re.match(r'(SYNTH-PASS|PASS|KFAIL|FAIL|VACUOUS|UNTESTED|UNTESTABLE|NO-SOURCE)\b', x)
                if m:
                    if m.group(1) in ('UNTESTED', 'UNTESTABLE', 'NO-SOURCE'):
                        adm = evidence_admits(part, c[0])
                        if adm:
                            ADMITTED.append('admit %s 0x%s %s: STATUS.md %s, %s' % (part, c[1][2:].upper(), c[0], m.group(1), adm))
                            break
                    if m.group(1) in ('KFAIL', 'FAIL', 'UNTESTED', 'UNTESTABLE', 'NO-SOURCE'):
                        bad[c[0]] = 'STATUS.md ' + m.group(1)
                    break
    kf = os.path.join(bdir, 'known_failures.txt')
    if os.path.exists(kf):
        for line in open(kf):
            t = line.split()
            if t and not t[0].startswith('#') and '@' not in t[0]:
                bad.setdefault(t[0], 'known_failures.txt')
    return bad


def holdback():
    """tools/port/data/holdback.txt (NAME reason): kept out of production in every part."""
    hb = {}
    p = os.path.join(HERE, 'data', 'holdback.txt')
    if os.path.exists(p):
        for line in open(p):
            t = line.split(None, 1)
            if t and not t[0].startswith('#'):
                hb[t[0]] = 'holdback.txt: ' + (t[1].strip()[:80] if len(t) > 1 else '')
    return hb


def policy():
    pol = {}
    p = os.path.join(HERE, 'data', 'merge_policy.txt')
    if os.path.exists(p):
        for line in open(p):
            t = line.split(None, 3)
            if len(t) >= 3 and not t[0].startswith('#'):
                pol.setdefault(int(t[0], 16), []).append((t[1].upper(), t[2], t[3].strip() if len(t) > 3 else ''))
    return pol


W2OVR = os.path.join(GC, 'ported', 'overrides', 'wave2')
W2OVR_USED = []


def w2_override(batch, f):
    """integration override of a wave-2 port (docs/073 sec. 4): a file
    gamecore/ported/overrides/wave2/<batch>/<basename> is compiled INSTEAD of
    the batch's file of the same name (same pp_info_/pp_ symbols, so no
    collision); its header gives the ROM evidence and its validation."""
    o = os.path.join(W2OVR, batch, os.path.basename(f))
    if os.path.exists(o):
        W2OVR_USED.append((batch, f, o))
        return o
    return f


def collect():
    parts = []   # (part, [source paths], excluded names dict)
    w1 = os.path.join(GC, 'ported')
    srcs = mk_list(os.path.join(w1, 'gen', 'sources.mk'), 'PP_GEN_SRCS') + mk_list(os.path.join(w1, 'gen', 'sources.mk'), 'PP_OVR_SRCS')
    parts.append(('wave1', [os.path.join(w1, s) for s in srcs], dict(holdback())))
    for b in BATCHES:
        bdir = os.path.join(GC, 'wave2', b)
        out = subprocess.run(['make', '-s', '--no-print-directory', '-C', bdir, 'list-ports'],
                             capture_output=True, text=True)
        if out.returncode:
            sys.exit('merge.py: make -C %s list-ports failed:\n%s' % (bdir, out.stderr))
        files = [l.strip() for l in out.stdout.splitlines() if l.strip().endswith('.c')
                 and os.path.basename(l.strip()) not in ('registry.c', 'registry_all.c')]   # batch tables: replaced by ours
        files = [w2_override(b, f) for f in files]
        bad = known_wrong(bdir)
        bad.update(holdback())
        parts.append(('wave2/' + b, files, bad))
    return parts


def main():
    out = sys.argv[sys.argv.index('--out') + 1] if '--out' in sys.argv else None
    if not out:
        sys.exit('usage: merge.py --out DIR')
    os.makedirs(out, exist_ok=True)
    pol = policy()
    log, errors = [], []
    entries = {}      # addr -> list of (part, sym, label, sig, ret, origin, src)
    syms = {}         # pp_info sym -> src
    srcs = []
    parts = collect()
    for part, files, bad in parts:
        for f in files:
            inf = infos(f)
            if not inf:   # helper TU without a registry entry (shared code): compiled, nothing registered
                srcs.append(f); log.append('helper %s %s (no PPPortInfo)' % (part, f)); continue
            keep = []
            for sym, label, addr, sig, ret, origin in inf:
                if label in bad or sym[len('pp_info_'):] in bad:
                    log.append('exclude %s 0x%08X %s: kept out (%s)' % (part, addr, label, bad.get(label) or bad.get(sym[8:])))
                    continue
                keep.append((part, sym, label, sig, ret, origin, f, addr))
            if not keep:
                continue
            srcs.append(f)
            for k in keep:
                if k[1] in syms:
                    errors.append('SYMBOL %s defined by %s and %s' % (k[1], syms[k[1]], k[6]))
                syms[k[1]] = k[6]
                entries.setdefault(k[7], []).append(k[:7])
    # admitted by evidence (docs/127): only those that are still kept (a holdback / known_failures name stays out)
    for l in ADMITTED:
        nm = l.split()[3].rstrip(':')
        if any(e[2] == nm and e[0] == l.split()[1] for lst in entries.values() for e in lst):
            log.append(l)
    # address collisions
    drop_src = set()
    final = {}
    for addr, lst in sorted(entries.items()):
        if len(lst) == 1:
            final[addr] = lst[0]; continue
        rules = pol.get(addr, [])
        keepp = [p for a, p, _ in rules if a == 'KEEP']
        dropp = {p for a, p, _ in rules if a == 'DROP'}
        cand = [e for e in lst if e[0] not in dropp]
        if keepp:
            cand = [e for e in cand if e[0] == keepp[0]]
        desc = ', '.join('%s:%s(%s)' % (e[0], e[2], e[3]) for e in lst)
        if len(cand) != 1:
            errors.append('ADDRESS 0x%08X registered by %d parts, unresolved: %s' % (addr, len(lst), desc))
            final[addr] = lst[0]
            continue
        final[addr] = cand[0]
        why = '; '.join(r for _, _, r in rules)
        log.append('resolve 0x%08X keep %s:%s drop %s  (%s)' % (addr, cand[0][0], cand[0][2],
                   ', '.join('%s:%s' % (e[0], e[2]) for e in lst if e is not cand[0]), why))
        for e in lst:
            if e is not cand[0]:
                drop_src.add(e[6])
    # a dropped source must not register anything else that we keep
    used = {e[6] for e in final.values()}
    for f in drop_src:
        if f in used:
            errors.append('SOURCE %s is both dropped (policy) and needed for another entry' % f)
    srcs = [s for s in dict.fromkeys(srcs) if s not in drop_src]
    # wave-2 integration overrides: logged; one that replaces nothing is an error (stale)
    for b, f, o in W2OVR_USED:
        log.append('w2override %s %s -> %s' % (b, os.path.relpath(f, ROOT), os.path.relpath(o, ROOT)))
    if os.path.isdir(W2OVR):
        used_o = {o for _, _, o in W2OVR_USED}
        for b in sorted(os.listdir(W2OVR)):
            for fn in sorted(glob.glob(os.path.join(W2OVR, b, '*.c'))):
                if fn not in used_o:
                    errors.append('W2OVERRIDE %s replaces no source of wave2/%s (stale: remove it)' % (os.path.relpath(fn, ROOT), b))
    # policy lines that no longer match a collision (stale policy is an error: keep the file honest)
    for addr in pol:
        if len(entries.get(addr, [])) < 2:
            errors.append('POLICY 0x%08X: no collision at this address any more (remove the line)' % addr)
    with open(os.path.join(out, 'registry_prod.c.tmp'), 'w') as fo:
        fo.write('/* GENERATED by tools/port/merge.py — DO NOT EDIT. The ONE production dispatch\n'
                 ' * table (docs/071): wave 1 + every wave-2 batch, one entry per ROM address, sorted.\n'
                 ' * Hand adapters are installed over it at run time by pp_hand_install(). */\n#include "pp_rt.h"\n\n')
        for addr, e in sorted(final.items()):
            fo.write('extern const PPPortInfo %s;\n' % e[1])
        fo.write('\nconst PPPortInfo *const pp_registry[] = {\n')
        for addr, e in sorted(final.items()):
            fo.write('    &%s,   /* %s */\n' % (e[1], e[0]))
        fo.write('};\nconst int pp_registry_count = %d;\n' % len(final))
        # production hook (rt/pp_registry.c calls it from pp_rt_init / the first pp_call)
        fo.write('\n/* production: install the hand adapters over this table (docs/071) */\n'
                 'void pp_hand_install(void);\nvoid pp_registry_init_hook(void) { pp_hand_install(); }\n')
    rp = os.path.join(out, 'registry_prod.c')
    _replace(rp, open(rp + '.tmp').read()); os.remove(rp + '.tmp')
    _replace(os.path.join(out, 'sources.mk'),
             '# GENERATED by tools/port/merge.py — production port sources (absolute)\nPP_PROD_SRCS := \\\n' +
             ''.join('  %s \\\n' % s.replace(os.sep, '/') for s in srcs) + '\n')   # make wants '/' (Windows os.sep)
    _replace(os.path.join(out, 'manifest.tsv'),
             'addr\tname\tsig\tret\torigin\tpart\tsource\n' +
             ''.join('0x%08X\t%s\t%s\t%s\t%s\t%s\t%s\n' % (a, e[2], e[3], e[4], e[5], e[0], os.path.relpath(e[6], ROOT))
                     for a, e in sorted(final.items())))
    with open(os.path.join(out, 'merge.log'), 'w') as fo:
        fo.write('\n'.join(log + ['ERROR ' + e for e in errors]) + '\n')
    byp = {}
    for e in final.values():
        byp[e[0]] = byp.get(e[0], 0) + 1
    summary = 'merge: %d entries (%s), %d sources; %d excluded, %d resolved, %d wave-2 overrides, %d errors' % (
        len(final), ', '.join('%s %d' % kv for kv in sorted(byp.items())), len(srcs),
        sum(l.startswith('exclude') for l in log), sum(l.startswith('resolve') for l in log), len(W2OVR_USED), len(errors))
    summary += '; %d admitted by evidence (docs/127)' % sum(l.startswith('admit') for l in log)
    with open(os.path.join(out, 'merge.log'), 'a') as fo:
        fo.write(summary + '\n')
    print(summary)
    for e in errors:
        print('merge: ERROR ' + e, file=sys.stderr)
    return 1 if errors else 0


def _replace(path, text):
    if os.path.exists(path) and open(path).read() == text:
        return
    with open(path, 'w') as fo:
        fo.write(text)


if __name__ == '__main__':
    sys.exit(main())
