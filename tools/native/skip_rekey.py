#!/usr/bin/env python3
"""skip_rekey.py: re-key the perturbed skip rows (tools/native/skips_allowed/*.tsv) to the variants of a new diffcheck run, after a harness change
gave the perturbed cases new hashes (the ROM-constant fill of dc.py rom_constants, say: the reference reads other words, so the variants' callee logs
and exit words, and with them their hashes, change).

  skip_rekey.py analyze --cases CASES --out OUT [--old-cases CASES0 --old-out OUT0] [--report DIR]
  skip_rekey.py apply REPORT/rekey.tsv [--drop] [--note TEXT]

analyze reads the new run: CASES/perturbed/<ADDR>.dcc (the variants), OUT/*.txt (diffcheck -v output: the FAIL lines), OUT/*.json (--json, which
functions have a result) and OUT/plog/*.plog (DC_PERTURB_LOG: the seed case and change of every variant). With --old-cases / --old-out (the same for a
run before the change) a row's variant is found by its old hash; otherwise by its evidence (`variant of SEED: CHANGE`, `variant of SEED (CHANGE)`).
Per perturbed row of a function the new run has a result for:
  unchanged  the row's hash is among the function's new variants
  rekey      the variant with the same seed case and the same change set fails in the new run, not skipped: the row gets that variant's hash
  passes     that variant exists and passes                                                -> dropped with --drop
  gone       no variant has that seed case and change set                                  -> dropped with --drop
  dup        that variant has its own row already                                          -> dropped with --drop
  unparsed   no old hash match and no seed/change in the evidence: a stale row the run cannot place (left as it is; look at it by hand)
  norun      the new run has no result for the function (left as it is)
A rekey whose new failure names a fault different from the one the row's evidence quotes is marked `recheck` in column 10: check it against the row's
proof before applying (apply leaves recheck rows out unless --recheck-ok). newfail.tsv lists the run's non-skipped perturbed failures of functions with
rows that no row maps to.
The case hash is the one of harness/dc_main.c load_file (case_hash below)."""
import argparse, glob, json, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
SKIPS = os.path.join(HERE, 'skips_allowed')
M = (1 << 64) - 1


def mix(h, v):
    return (h ^ ((v + 0x9E3779B97F4A7C15 + ((h << 6) & M) + (h >> 2)) & M)) & M


def records(path):
    """the records of a .dcc file: (index, function, args, entry words, callees, switch events), in the layout load_file reads"""
    data = open(path, 'rb').read()
    p = 0

    def u32():
        nonlocal p
        v, = struct.unpack_from('<I', data, p); p += 4
        return v

    def u64():
        nonlocal p
        v, = struct.unpack_from('<Q', data, p); p += 8
        return v
    idx = 0
    while p + 20 <= len(data):
        try:
            magic, addr, seq, sp, nargs = struct.unpack_from('<5I', data, p); p += 20
            u32(); sl = u32(); p += (sl + 3) & ~3
            args = [(u32(), u64()) for _ in range(nargs)]
            u32(); u32(); u32(); u64()
            w = [(u32(), u32(), u32()) for _ in range(u32())]
            kids = []
            for _ in range(u32()):
                ka = u32(); kn = u32()
                kargs = [(u32(), u64()) for _ in range(kn)]
                ri = u32(); u32(); u32(); u64()
                nchg = u32(); p += 8 * nchg          # (u32 moves p: read the count before adding to p)
                nin = u32(); p += 8 * nin
                kids.append((ka, ri, kargs))
            evs = []
            if magic == 0x32434344:
                for _ in range(u32()):
                    c = u32(); o = u32(); u32(); n = u32()
                    evs.append((c, o, [u32() for _ in range(2 * n)]))
        except struct.error:
            break
        yield idx, addr, args, w, kids, evs
        idx += 1


def case_hash(args, w, kids, evs):
    """dc_main.c load_file's c.hash (no dc-const words: the perturbed functions with rows have none; a function with them hashes the appended words too)"""
    h = 1469598103934665603
    for k, b in args:
        h = mix(mix(h, k), b)
    for a, v, _ in w:
        h = mix(mix(h, a), v)
    for ka, ri, kargs in kids:
        h = mix(mix(h, ka), ri)
        for _, b in kargs:
            h = mix(h, b)
    for c, o, ew in evs:
        h = mix(mix(h, c), o)
        for x in ew:
            h = mix(h, x)
    return '%016x' % h


def norm_changes(s):
    """'arg0 0x114 -> 0x116' / 'word 0x8004CC18 0xC4D08 -> 0xFFFFFFFF' / plog 'arg0 0x114 0x116;w80142738 0x1 0x2;' -> frozenset of (field, old, new)"""
    out = set()
    for m in re.finditer(r'(arg\d+|w[0-9A-Fa-f]{8}|word 0x[0-9A-Fa-f]{8})\s+(0x[0-9A-Fa-f]+)\s+(?:->\s+)?(0x[0-9A-Fa-f]+)', s):
        f = m.group(1)
        if f.startswith('word 0x'):
            f = 'w' + f[7:]
        if f.startswith('w'):
            f = 'w' + f[1:].upper()
        out.add((f, int(m.group(2), 16), int(m.group(3), 16)))
    return frozenset(out)


def variants(cases, out):
    """ADDR -> {(seed rel path:idx, change): hash}: the plog's last round of each function joined with the hashes of CASES/perturbed/ADDR.dcc"""
    base = os.path.abspath(cases).rstrip('/') + '/'
    pl = {}
    for f in sorted(glob.glob(os.path.join(out, 'plog', '*.plog'))):
        last = {}
        for l in open(f, errors='replace'):
            p = l.rstrip('\n').split('\t')
            m = re.search(r'/([0-9A-F]{8})\.dcc:\d+$', p[1]) if len(p) >= 4 else None
            if not m:
                continue
            a, i = m.group(1), int(p[0])
            d = pl.setdefault(a, {})
            if i <= last.get(a, -1):        # the function's perturb run went round again (REFREAL-MISSING): its last round wrote the file
                d.clear()
            last[a] = i
            seed = p[1][len(base):] if p[1].startswith(base) else p[1].split('/', 3)[-1]
            d[i] = (seed, p[3])
    res = {}
    for a, d in pl.items():
        f = os.path.join(cases, 'perturbed', a + '.dcc')
        if not os.path.exists(f):
            continue
        hs = {i: case_hash(ar, w, k, e) for i, _, ar, w, k, e in records(f)}
        res[a] = {key: hs[i] for i, key in d.items() if i in hs}
    return res


def run_results(out):
    """hash -> (case, message) of every FAIL line; the functions (ADDR) with a --json result"""
    fails, done = {}, set()
    for f in glob.glob(os.path.join(out, '*.txt')):
        for l in open(f, errors='replace'):
            m = re.match(r'^    #\d+ (\S+?):(\d+) hash=([0-9a-f]+): (.*)$', l.rstrip('\n'))
            if m:
                fails[m.group(3)] = ('%s:%s' % (m.group(1), m.group(2)), m.group(4))
    for f in glob.glob(os.path.join(out, '*.json')):
        try:
            done.update('%08X' % r['addr'] for r in json.load(open(f)) if isinstance(r, dict) and 'addr' in r)
        except (ValueError, OSError):
            pass
    return fails, done


def fault_kinds(s):
    """the fault kinds a failure message (or an evidence text) names: crashed (signal N), native array index out of range (0xL), the words that differ"""
    k = set(re.findall(r'crashed \(signal \d+\)', s))
    k |= set(x.upper() for x in re.findall(r'out of range \((0x[0-9A-Fa-f]+)\)', s))
    k |= set(x.upper() for x in re.findall(r'not a heap place \((0x[0-9A-Fa-f]+)\)', s))
    return k


def rows():
    for f in sorted(glob.glob(os.path.join(SKIPS, '*.tsv'))):
        for n, l in enumerate(open(f), 1):
            p = l.rstrip('\n').split('\t')
            if not l.startswith('#') and len(p) == 8 and p[0] != 'function':
                yield f, n, p


def analyze(a):
    new = variants(a.cases, a.out)
    old = variants(a.old_cases, a.old_out) if a.old_cases and a.old_out else {}
    fails, done = run_results(a.out)
    allrows = list(rows())
    byfn = {}
    for f, n, p in allrows:
        byfn.setdefault(p[1][2:].upper(), set()).add(p[2])
    os.makedirs(a.report, exist_ok=True)
    cnt, mapped = {}, set()
    with open(os.path.join(a.report, 'rekey.tsv'), 'w') as out:
        out.write('# function\taddress\told_hash\tnew_hash\tstatus\tfile\tline\thow\tnew_failure\tcheck\n')
        for f, n, p in allrows:
            if not p[3].startswith('perturbed'):
                continue
            ad, h = p[1][2:].upper(), p[2]
            nh, how, msg, chk = '-', '-', '-', '-'
            if ad not in done:
                st = 'norun'
            elif h in set(new.get(ad, {}).values()):
                st = 'unchanged'
            else:
                inv = {v: k for k, v in old.get(ad, {}).items()}
                cands, nv = None, new.get(ad, {})
                if h in inv:
                    seed, ch = inv[h][0], norm_changes(inv[h][1])
                    how = 'old hash: %s %s' % inv[h]
                else:
                    m = re.search(r'variant of (\S+?\.dcc:\d+)(?::| \()\s*(.*?)(?:\)|;|$)', p[7])
                    seed, ch = (m.group(1), norm_changes(m.group(2))) if m else (None, None)
                    how = 'evidence: %s %s' % (seed, m.group(2)[:80]) if m else '-'
                if seed and ch:
                    cands = [x for k, x in nv.items() if (k[0] == seed or k[0].endswith('/' + seed) or seed.endswith('/' + k[0])) and norm_changes(k[1]) == ch]
                if cands is None:
                    st = 'unparsed'
                elif not cands:
                    st = 'gone'
                else:
                    fc = [x for x in cands if x in fails]
                    if fc:
                        st, nh, msg = 'rekey', fc[0], fails[fc[0]][1]
                        mapped.add(fc[0])
                        quoted, got = fault_kinds(p[7]), fault_kinds(msg)
                        chk = 'recheck' if quoted and not (quoted & got) else ('same fault' if quoted else 'proof on the input')
                    elif any(x in byfn.get(ad, ()) for x in cands):
                        st = 'dup'
                    else:
                        st, nh = 'passes', cands[0]
            cnt[st] = cnt.get(st, 0) + 1
            if st == 'rekey':
                cnt[chk] = cnt.get(chk, 0) + 1
            out.write('\t'.join([p[0], p[1], h, nh, st, os.path.basename(f), str(n), how, msg[:300], chk]) + '\n')
    nn = 0
    with open(os.path.join(a.report, 'newfail.tsv'), 'w') as out:
        out.write('# function_address\thash\tcase\tmessage\n')
        for hh, (case, msg) in sorted(fails.items()):
            ad = os.path.basename(case.split(':')[0])[:8]
            if '/perturbed/' in case and hh not in mapped and ad in byfn and hh not in byfn[ad]:
                nn += 1
                out.write('\t'.join([ad, hh, case, msg[:300]]) + '\n')
    print(' '.join('%s %d' % kv for kv in sorted(cnt.items())), '| non-skipped perturbed failures no row maps to: %d (newfail.tsv)' % nn)


def apply(a):
    plan = {}
    for l in open(a.rekey):
        p = l.rstrip('\n').split('\t')
        if l.startswith('#') or len(p) < 10:
            continue
        plan[(p[5], int(p[6]))] = p
    stat = {'rekeyed': 0, 'dropped': 0, 'recheck left': 0}
    for f in sorted(glob.glob(os.path.join(SKIPS, '*.tsv'))):
        b = os.path.basename(f)
        lines, ch = open(f).read().split('\n'), False
        keep = []
        for n, l in enumerate(lines, 1):
            q = plan.get((b, n))
            c = l.split('\t')
            if q and len(c) == 8 and c[2] == q[2]:
                if q[4] == 'rekey' and (q[9] != 'recheck' or a.recheck_ok):
                    c[7] += ' [re-keyed (%s): same seed case and changed value, %s (%s); old hash %s]' % (a.note, q[9], q[8].rstrip(';')[:120], c[2])
                    c[2] = q[3]
                    l, ch = '\t'.join(c), True
                    stat['rekeyed'] += 1
                elif q[4] == 'rekey':
                    stat['recheck left'] += 1
                elif a.drop and q[4] in ('gone', 'passes', 'dup'):
                    stat['dropped'] += 1
                    ch = True
                    continue
            keep.append(l)
        if ch:
            open(f, 'w').write('\n'.join(keep))
    print(stat)


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest='cmd', required=True)
    x = sp.add_parser('analyze')
    x.add_argument('--cases', required=True); x.add_argument('--out', required=True)
    x.add_argument('--old-cases'); x.add_argument('--old-out'); x.add_argument('--report', default='.')
    y = sp.add_parser('apply')
    y.add_argument('rekey'); y.add_argument('--drop', action='store_true'); y.add_argument('--recheck-ok', action='store_true')
    y.add_argument('--note', default='ROM-constant fill of every unwritten .data/.rodata word, modelled or not')
    a = ap.parse_args()
    analyze(a) if a.cmd == 'analyze' else apply(a)
