#!/usr/bin/env python3
"""tools/refactor/progress.py -- readability progress report per subsystem (docs/121 sec. 5, docs/130).

For a tree (gamecore/ = the frozen reference, or game/ = the updated version) it counts, per
subsystem (rtree.subsystem: top directory, ported/gen/<sub>, wave2/<part>):

  access     RDRAM load/store sites (pp_ld_*/pp_st_*, gc_r*/gc_w*, after macro expansion)
  raw        of those, sites not written through a typed state accessor: the call is spelled as the
             accessor itself or as a local macro (LDF, CV ...), not as one of --typed (default LD, ST,
             LDP, STP: the phase-2 field accessors of docs/121 sec. 5). Phase 2 exit: raw = 0.
  mapped     sites whose address is a NAMED field of tools/refactor/state_map.tsv (state-map coverage)
  unres      sites whose address the scan could not resolve (heap pointers, computed addresses);
             these need types at their allocation sites before phase 2 can finish
  regcall    registry calls pp_call / pp_call_<r> left (phase 4 turns them into direct calls)
  func_      function definitions still named func_XXXXXXXX / pp_func_XXXXXXXX (one per ROM address)

  python3 tools/refactor/progress.py [--tree gamecore] [--set prod|all] [--accesses FILE] [--json OUT]
--accesses reuses a scan.py table of the same tree; otherwise scan.py runs first (about 20 s).
"""
import argparse, collections, json, os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rtree

FUNCRE = re.compile(r'^(pp_)?func_([0-9A-Fa-f]{8})$')


def load_map(path, inv_path):
    """named scalar addresses and named (base, stride, offset) array fields of the state map"""
    named_scalar, named_field, arrays = set(), set(), collections.defaultdict(set)
    inv = {}
    for line in open(inv_path):
        if line.startswith('#') or line.startswith('addr\t'):
            continue
        t = line.rstrip('\n').split('\t')
        inv[t[0]] = t
    for line in open(path):
        if line.startswith('#') or line.startswith('addr\t'):
            continue
        t = line.rstrip('\n').split('\t')
        named = bool(t[8]) if len(t) > 8 else False
        iv = inv.get(t[0])
        if iv is None:
            continue
        if iv[1] == 'scalar':
            if named:
                named_scalar.add(int(t[0], 16))
        else:
            b, S, off = int(iv[2], 16), int(iv[3], 16), int(iv[4], 16)
            arrays[S].add(b)
            if named:
                named_field.add((b, S, off))
    return named_scalar, named_field, arrays


def place(addr, S, arrays):
    best = None
    for b in arrays.get(S, ()):
        if b - S < addr < b + S * 64 and (best is None or abs(addr - b) < abs(addr - best)):
            best = b
    if best is None:
        return None
    return best, S, (addr - best) % S


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', default=os.path.join(rtree.REPO, 'gamecore'))
    ap.add_argument('--set', default='prod', choices=['prod', 'all'])
    ap.add_argument('--accesses')
    ap.add_argument('--manifest')
    ap.add_argument('--map', default=os.path.join(HERE, 'state_map.tsv'))
    ap.add_argument('--inventory', default=os.path.join(HERE, 'data', 'address_inventory.tsv'))
    ap.add_argument('--typed', default='LD,ST,LDP,STP')
    ap.add_argument('--json')
    o = ap.parse_args()
    tree = os.path.abspath(o.tree)
    acc = o.accesses
    if not acc:
        acc = os.path.join(tempfile.mkdtemp(prefix='progress-'), 'accesses.tsv')
        cmd = [sys.executable, os.path.join(HERE, 'scan.py'), '--tree', tree, '--set', o.set, '--out', acc]
        if o.manifest:
            cmd += ['--manifest', o.manifest]
        subprocess.run(cmd, check=True)
    typed = set(o.typed.split(','))
    named_scalar, named_field, arrays = load_map(o.map, o.inventory)

    import statemap
    accs, _, _ = statemap.resolve_params(statemap.load_scan(acc))
    sub = collections.defaultdict(collections.Counter)
    funcs = collections.defaultdict(set)
    allfunc = collections.defaultdict(set)
    for a in accs:
        s = rtree.subsystem(tree, os.path.join(tree, a.file))
        if a.kind == 'sig':
            allfunc[s].add(a.rom or (a.file + ':' + a.func))
            m = FUNCRE.match(a.func)
            if m:
                funcs[s].add('0x' + m.group(2).upper())
            continue
        if a.kind == 'regcall':
            sub[s]['regcall'] += 1
            continue
        if a.kind not in ('ld', 'st') or a.via.startswith('param-extra'):
            continue          # a site resolved through a parameter with several callers counts once
        c = sub[s]
        c['access'] += 1
        if a.written not in typed:
            c['raw'] += 1
        cls = a.cls
        if cls in ('ptr', 'ptrglob', 'opaque'):
            c['unres'] += 1
        elif cls == 'stack':
            c['stack'] += 1
        mapped = False
        if cls == 'abs':
            ad = int(a.addr, 16)
            mapped = ad in named_scalar
            if not mapped:
                for S, bs in arrays.items():
                    for b in bs:
                        if b <= ad < b + S * 8 and (b, S, (ad - b) % S) in named_field:
                            mapped = True
                            break
                    if mapped:
                        break
        elif cls == 'indexed':
            S = int(a.stride.split(',')[0])
            p = place(int(a.addr, 16), S, arrays)
            mapped = p in named_field if p else False
        if mapped:
            c['mapped'] += 1
    rows = []
    tot = collections.Counter()
    unnamed_total = set()
    for s in sorted(set(sub) | set(funcs)):
        c = sub[s]
        r = dict(subsystem=s, access=c['access'], raw=c['raw'], mapped=c['mapped'], unres=c['unres'],
                 stack=c['stack'], regcall=c['regcall'], func_=len(funcs[s]), functions=len(allfunc[s]))
        rows.append(r)
        for k in ('access', 'raw', 'mapped', 'unres', 'stack', 'regcall', 'functions'):
            tot[k] += r[k]
        unnamed_total |= funcs[s]
    hdr = '%-22s %8s %8s %8s %6s %8s %8s %8s %8s %6s' % ('subsystem', 'access', 'raw', 'mapped', 'map%', 'unres',
                                                        'stack', 'regcall', 'func_', 'fns')
    print('readability progress: %s (%s set)' % (os.path.relpath(tree, rtree.REPO), o.set))
    print(hdr)
    print('-' * len(hdr))
    for r in rows:
        pct = 100.0 * r['mapped'] / r['access'] if r['access'] else 0.0
        print('%-22s %8d %8d %8d %5.1f%% %8d %8d %8d %8d %6d' % (r['subsystem'], r['access'], r['raw'], r['mapped'], pct,
                                                               r['unres'], r['stack'], r['regcall'], r['func_'],
                                                               r['functions']))
    print('-' * len(hdr))
    pct = 100.0 * tot['mapped'] / tot['access'] if tot['access'] else 0.0
    print('%-22s %8d %8d %8d %5.1f%% %8d %8d %8d %8d %6d' % ('TOTAL', tot['access'], tot['raw'], tot['mapped'], pct,
                                                           tot['unres'], tot['stack'], tot['regcall'],
                                                           len(unnamed_total), tot['functions']))
    print('(func_ total counts distinct ROM addresses; fns = function definitions scanned)')
    if o.json:
        json.dump(dict(tree=os.path.relpath(tree, rtree.REPO), set=o.set, subsystems=rows,
                       total=dict(tot, func_=len(unnamed_total))), open(o.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
