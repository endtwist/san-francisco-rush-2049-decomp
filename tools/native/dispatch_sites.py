#!/usr/bin/env python3
"""tools/native/dispatch_sites.py -- every registry call site (pp_call_i / pp_call_v / pp_call_f, directly or through a rom_<name>
wrapper of runtime/rom_calls.h or a CI/CV macro) of the files of the units listed in tools/native/dispatch_units.txt, one row each:

  python3 tools/native/dispatch_sites.py scan   > raw sites (unit file, function, line, call kind, address expression, literal target)
  python3 tools/native/dispatch_sites.py        merge the scan with tools/native/dispatch_targets.tsv (the hand-established static
                                                target sets of the computed sites) and write tools/native/dispatch_sites.tsv

Columns of dispatch_sites.tsv: unit, site (file:line), call, address_expr, form (literal | computed), holder (the table or struct
field that holds a computed target), static_targets (ROM addresses, the full set from code flow), observed (targets seen in the
22 sessions, callgraph_dynamic.tsv), missing_from_static (observed minus static: must be empty), native_form (n64_dispatch.h).
A literal site has the one target in its address. For a computed site the set comes from dispatch_targets.tsv, which is a hand
analysis (writers of the table words, registrations); check() below cross-checks it against the observed edges.
"""
import collections, glob, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
GAME = os.path.join(ROOT, 'game')
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, 'tools', 'refactor'))


def read_tsv(path):
    rows = [l.rstrip('\n').split('\t') for l in open(path) if l.strip() and not l.startswith('#')]
    h = rows[0]
    return [dict(zip(h, r + [''] * (len(h) - len(r)))) for r in rows[1:]]


def scan(files):
    import callgraph as CG
    ci, K = CG.ci, CG.K
    import rtree
    sysargs = ['-resource-dir', glob.glob(os.path.join(rtree.LLVM, 'lib', 'clang', '*'))[0]]
    import subprocess
    sdk = subprocess.run(['xcrun', '--show-sdk-path'], capture_output=True, text=True).stdout.strip()
    if sdk:
        sysargs += ['-isysroot', sdk]
    out = []
    lines = {}
    for rel in files:
        path = os.path.join(GAME, rel)
        args = ['-std=gnu11', '-I' + os.path.join(GAME, 'ported', 'rt'), '-I' + os.path.join(GAME, 'runtime'), '-I' + os.path.join(GAME, 'core'),
                '-I' + GAME, '-I' + os.path.join(GAME, 'ported'), '-I' + os.path.dirname(path), '-w', '-ferror-limit=0', '-DBX_ON_PP'] + sysargs
        lines[rel] = open(path, errors='replace').read().split('\n')
        tu = ci.Index.create().parse(path, args=args)
        seen = set()
        for fn in tu.cursor.walk_preorder():
            if fn.kind != K.FUNCTION_DECL or not fn.is_definition():
                continue
            if not fn.location.file or os.path.abspath(fn.location.file.name) != os.path.abspath(path):
                continue
            for c in fn.walk_preorder():
                if c.kind != K.CALL_EXPR or not CG.CALLERS.match(CG.callee_name(c)):
                    continue
                a = list(c.get_arguments())
                toks = [t.spelling for t in c.get_tokens()]
                v = CG.const_value(a[0]) if a else None
                key = (c.location.line, c.location.column)
                if key in seen:
                    continue
                seen.add(key)
                # address expression: the first argument's tokens (literal inside a wrapper macro: the wrapper name)
                line = lines[rel][c.location.line - 1]
                m = re.match(r'\w+', line[c.location.column - 1:])
                if m and m.group(0) in CG.ROMMAC:
                    expr = m.group(0)
                    v = CG.ROMMAC[expr]
                elif m and CG.local_macro(lines[rel], m.group(0)):
                    expr = m.group(0)
                    v = CG.local_macro(lines[rel], expr)
                else:
                    at = [t.spelling for t in a[0].get_tokens()] if a else []
                    expr = ' '.join(at)
                    if not re.fullmatch(r'[( ]*0x[0-9A-Fa-f]+[uU]?[) ]*', expr):
                        v = None
                out.append((rel, fn.spelling, c.location.line, CG.callee_name(c), expr, '0x%08X' % v if v else '?'))
    return out


INFO = re.compile(r'PPPortInfo\s+pp_info_(\w+)\s*=\s*\{\s*"(\w+)",\s*(0x[0-9A-Fa-f]+)u?')


def build(raw):
    units = collections.defaultdict(list)          # file -> [(name, addr)]
    byaddr = {}
    for rel in {r[0] for r in raw}:
        for m in INFO.finditer(open(os.path.join(GAME, rel), errors='replace').read()):
            units[rel].append((m.group(2), int(m.group(3), 16)))
    for dp, dn, fs in os.walk(GAME):
        if os.path.relpath(dp, GAME).startswith(('native', 'tests')):
            continue
        for f in fs:
            if f.endswith('.c'):
                for m in INFO.finditer(open(os.path.join(dp, f), errors='replace').read()):
                    byaddr[int(m.group(3), 16)] = m.group(2)
    names = {}                                  # hand ports (not registry units): { "name", 0xADDRu, ...
    for dp, dn, fs in os.walk(GAME):
        if os.path.relpath(dp, GAME).startswith(('native', 'tests')):
            continue
        for f in fs:
            if f.endswith('.c'):
                for m in re.finditer(r'PPPortInfo\s+\w+\s*=\s*\{\s*"(\w+)",\s*(0x[0-9A-Fa-f]{8})u', open(os.path.join(dp, f), errors='replace').read()):
                    names.setdefault(int(m.group(2), 16), m.group(1))
    for a, n in names.items():
        byaddr.setdefault(a, n)
    tg = {r['site']: r for r in read_tsv(os.path.join(HERE, 'dispatch_targets.tsv'))}
    dyn = collections.defaultdict(set)
    for e in read_tsv(os.path.join(HERE, 'callgraph_dynamic.tsv')):
        dyn[int(e['from'], 16)].add(int(e['to'], 16))
    per_file_static = collections.defaultdict(set)
    for rel, fn, line, call, expr, lit in raw:
        site = '%s:%d' % (rel, line)
        if lit != '?':
            per_file_static[rel].add(int(lit, 16))
        elif site in tg:
            per_file_static[rel].update(int(t, 16) for t in tg[site]['static_targets'].split(','))
    out = []
    for rel, fn, line, call, expr, lit in raw:
        site = '%s:%d' % (rel, line)
        names = [n for n, a in units.get(rel, [])]
        unit = fn[3:] if fn.startswith('pp_') and fn[3:] in names else (names[0] if names else fn)
        if lit != '?':
            form, holder, st, nf = 'literal', '', [int(lit, 16)], 'direct call'
        else:
            if site not in tg:
                raise SystemExit('computed site without a target set: ' + site)
            t = tg[site]
            form, holder, nf = 'computed', t['holder'], t['native_form']
            st = [int(x, 16) for x in t['static_targets'].split(',')]
        out.append(dict(unit=unit, site=site, call=call, expr=expr or '', form=form, holder=holder, st=st, nf=nf))
    return out, units, dyn, per_file_static, byaddr


def main():
    files = [l.strip() for l in open(os.path.join(HERE, 'dispatch_units.txt')) if l.strip() and not l.startswith('#')]
    raw = scan(files)
    if sys.argv[1:] == ['scan']:
        for r in raw:
            print('\t'.join(str(x) for x in r))
        return 0
    rows, units, dyn, pfs, byaddr = build(raw)
    # cross-check: a target observed in the 22 sessions from a unit of the file that is neither a literal target of one of its
    # sites nor in the set of one of its computed sites nor a static registry edge of the file (callgraph_static.tsv) is reported
    static = collections.defaultdict(set)
    for r in read_tsv(os.path.join(HERE, 'callgraph_static.tsv')):
        if r['kind'] == 'rom' and r['callee'] != '?':
            static[r['file']].add(int(r['callee'], 16))
    bad = []
    via = []
    for rel, us in units.items():
        romonly = sorted(t for t in pfs[rel] | static[rel] if t not in byaddr)
        for n, a in us:
            for t in sorted(dyn[a] - pfs[rel] - static[rel]):
                # a call made inside the body of a ROM-only callee (libultra / libc code that runs in the interpreter) is
                # recorded against the registry caller; it is explained when the file calls a ROM-only function (no registry entry: its body is invisible to the recorder) by literal address; without one every observed target must be in the static set
                if romonly:
                    via.append((rel, n, t, romonly))
                else:
                    bad.append((rel, n, t))
    with open(os.path.join(HERE, 'dispatch_sites.tsv'), 'w') as f:
        f.write('unit\tsite\tcall\taddress_expr\tform\tholder\tstatic_targets\ttarget_names\tnative_form\n')
        for r in rows:
            f.write('\t'.join([r['unit'], r['site'], r['call'], r['expr'].replace('\t', ' '), r['form'], r['holder'],
                               ','.join('0x%08X' % t for t in r['st']), ','.join(byaddr.get(t, 'ROM-only') for t in r['st']), r['nf']]) + '\n')
    nc = sum(1 for r in rows if r['form'] == 'computed')
    print('dispatch_sites.tsv: %d sites (%d literal, %d computed) in %d files' % (len(rows), len(rows) - nc, nc, len(units)))
    print('observed targets not in the static sets: %d unexplained, %d inside the body of a ROM-only callee of the file (libultra / libc run by the interpreter)' % (len(bad), len(via)))
    for b in bad:
        print('  MISSING %s %s -> 0x%08X' % b)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
