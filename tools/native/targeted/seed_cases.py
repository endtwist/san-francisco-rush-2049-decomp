#!/usr/bin/env python3
"""tools/native/targeted/seed_cases.py -- targeted cases whose expected result comes from the REFERENCE, not from the author.

  seed_cases.py --cases DIR --ref-tree TREE --fn NAME_OR_ADDR --spec SPEC.py [--entry seeds] [--tree TREE] [--out FILE] [--build DIR]
  seed_cases.py --regen FILE.dcc --out OUT.dcc --ref-tree TREE [--dc-tree TREE] [--build DIR]

For a branch or an array index the 22 recorded sessions never reach (a NOCASES function, a boundary such as `mode >= 4` taken at
exactly 4), the author writes only the *entry*: arguments and the words the call reads (physical address -> value). This tool writes
those seeds as .dcc records, has the reference (the unconverted port of TREE, an identity-state PP_CALLREC build) run each one with
its callees running for real (dc.py links the reference port of every callee, and of every callee those call: DC_REF_REAL_CALLEES),
and keeps the record the reference wrote (exit words, return value, the calls made with the callees' real results and writes) as
DIR/targeted/<addr>.dcc (or --out FILE). `diffcheck --cases DIR` then replays them against the native code like any recorded case.
A callee that has no reference port at all is answered from the seed's own log (the call the seed lists with that address); the
REFREAL line of the output names those callees.

The callee log a seed lists states the path the author meant (the results the callees give on that path). The seed is run twice on
the reference: once with its callees answered from that log (the run that made the earlier targeted cases), once with real callees,
both with clang coverage counters on the source under test (dc_main.c cov_record). A seed whose two runs take different paths through
the code under test (its own functions; callees defined in the same file are left out), or whose real run fails, cannot reach its
intended path once the callees run for real: <out>.regen.tsv lists every seed with its verdict (same / other_path / dropped), and the
summary line counts them.

--regen FILE.dcc: the seeds are the records of an existing case file (a targeted case written with the callee answers of its seed log):
their arguments and entry words are kept, the rest is made again by the reference with real callees, as above.

SPEC.py defines
    TEMPLATE = {'addr': 0x8008D870, 'sym': b'name', 'ret': 'v'|'i'|'f', 'sp': 0x8081A000}   (optional: taken from a recording if there is one)
    TEMPLATES = {0x8008D870: {...}, ...}   (a spec of several functions, one --entry each: the template of the --fn address; before TEMPLATE)
    def seeds(D):  a list of dicts
        {'args': [int, ...],                       # integer arguments (floats: the IEEE bits with kind 'f' via ('f', bits))
         'words': {0x8012E608: 4, ...},            # N64 address (KSEG0 or physical) -> entry value of the word the call reads
         'kids': [D.kid(addr, args, ret, chg), ...]}   # the path the author means (see above)
D is dcc_lib. The seeds are what the author states; nothing in a seed is an expectation.
"""
import argparse
import glob
import hashlib
import importlib.util
import os
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
import dcc_lib as D  # noqa: E402

KIND_F = 102          # 'f'
KIND_D = 100          # 'd'
RETK = {'v': 0x6776, 'i': 0x6769, 'f': 0x6766, 'd': 0x6764}      # origin 'g' (registry port) << 8 | return kind


def load_spec(path):
    s = importlib.util.spec_from_file_location('seed_spec', path)
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


def template_from(cases, addr):
    for f in sorted(glob.glob(os.path.join(cases, '*', '%08X.dcc' % addr))):
        r = D.read(f)
        if r:
            return r[0]
    return None


def phys(a):
    return a & 0x1FFFFFFF


def make_seed(tpl, sd, seq):
    args = []
    for a in sd.get('args', []):
        if isinstance(a, tuple):
            k, v = a
            if k == 'd':          # a double: the IEEE bits (64)
                args.append((KIND_D, v & 0xFFFFFFFFFFFFFFFF))
            else:
                args.append((KIND_F if k == 'f' else D.KIND_I, v & 0xFFFFFFFF))
        else:
            args.append((D.KIND_I, a & 0xFFFFFFFF))
    words = {phys(a): (v & 0xFFFFFFFF, v & 0xFFFFFFFF) for a, v in sd.get('words', {}).items()}
    c = {'addr': tpl['addr'], 'seq': seq, 'sp': tpl['sp'], 'retk': tpl['retk'], 'sym': tpl['sym'], 'args': args,
         'ret': (0, 0, 0, 0), 'w': [[a, e, x] for a, (e, x) in sorted(words.items())], 'kids': sd.get('kids', [])}
    return c


def name_refs(names):
    """the clang profile name hashes (low 64 bits of the MD5 of the name) of these functions"""
    return set('%016x' % struct.unpack('<Q', hashlib.md5(n.encode()).digest()[:8])[0] for n in names)


def callee_names(idx, addrs):
    out = []
    for x in addrs:
        n = idx.addrs.get(x)
        m = idx.manifest.get(x)
        for nm in set(filter(None, [n, m and m['name']])):
            out += [nm, 'pp_' + nm, 'pp_thunk_' + nm, 'nat_' + nm]
    return out


def read_cov(path, exclude):
    """case index -> (failed, path signature, why) from a DC_COV_OUT file; the counters of the excluded functions are left out of the signature"""
    res = {}
    if not os.path.exists(path):
        return res
    for l in open(path, errors='replace'):
        p = l.rstrip('\n').split('\t')
        if len(p) < 3:
            continue
        idx = int(p[0].rsplit(':', 1)[1])
        sig = ';'.join(x for x in p[2].split(';') if x and x.split(':')[0] not in exclude)
        res[idx] = (p[1] != '0', sig, p[3] if len(p) > 3 else '')
    return res


def run_ref(seed_file, addr, a, real, tmp, tag):
    """runs the seeds of seed_file on the reference (DC_PERTURB_EXACT: the cases themselves); returns (records written, coverage per case, dc.py output)"""
    d = os.path.join(tmp, tag)
    os.makedirs(os.path.join(d, 'seed'))
    os.symlink(os.path.abspath(seed_file), os.path.join(d, 'seed', '%08X.dcc' % addr))
    cov = os.path.join(tmp, tag + '.cov')
    kept = os.path.join(tmp, tag + '.kept')
    env = dict(os.environ, DC_PERTURB_EXACT='1', DC_PERTURB_ONLY='1', DC_COV_OUT=cov, DC_PERTURB_LOG=kept)
    env.pop('DC_REF_REAL_CALLEES', None)
    if real:
        env['DC_REF_REAL_CALLEES'] = '1'
    cmd = [sys.executable, os.path.join(HERE, '..', 'dc.py'), '--tree', a.dc_tree or a.ref_tree, '--cases', d, '--ref-tree', a.ref_tree,
           '--build', a.build or os.path.join(tmp, 'build'), '--perturb', '1', '--recorded-only', '-t', str(a.t), '0x%08X' % addr]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env)
    out = os.path.join(d, 'perturbed', '%08X.dcc' % addr)
    got = D.read(out) if os.path.exists(out) and os.path.getsize(out) else []
    written = set()          # the seeds whose record the reference wrote (DC_PERTURB_LOG: one line per record, `<n>\t<file>:<seed index>\t...`)
    if os.path.exists(kept):
        for l in open(kept, errors='replace'):
            p = l.split('\t')
            if len(p) > 1 and ':' in p[1]:
                written.add(int(p[1].rsplit(':', 1)[1]))
    return got, cov, r.stdout + r.stderr, written


OS_QUEUE_CALLS = (0x80007270, 0x80007440, 0x800075E0)      # osRecvMesg, osSendMesg / osJamMesg (decomp names swapped): their first argument is a queue
SND_FREE_LIST = 0x80143FF8                                   # SndNodeList snd_free_list: flags word, count, head, tail
_IMAGES = None


def session_images(d):
    """the reference images of the recorded sessions (tools/native/model_pointer_check.py --make-images): every 4th, as bytes"""
    global _IMAGES
    if _IMAGES is None:
        import gzip
        fs = sorted(glob.glob(os.path.join(d, '*', 'f_*.rdram.gz')))
        _IMAGES = [gzip.open(f).read() for f in fs[::4]]
        if not _IMAGES:
            sys.exit('seed_cases: no session images under %s (--base-images)' % d)
    return _IMAGES


def be32(img, p):
    return struct.unpack('>I', img[p:p + 4])[0]


def game_queues(ref_tree, seen):
    """the message queues of the game: every constant osCreateMesgQueue(queue, buffer, count) of the reference tree, and the queues the seeds' calls name"""
    import re
    qs = set(seen)
    rx = re.compile(r'rom_osCreateMesgQueue\(0x([0-9A-Fa-f]{8})u?,')
    for dp, dn, fn in os.walk(ref_tree):
        dn[:] = [x for x in dn if x not in ('test', 'tests')]
        for f in fn:
            if f.endswith('.c'):
                for m in rx.finditer(open(os.path.join(dp, f), errors='replace').read()):
                    qs.add(int(m.group(1), 16) & 0x1FFFFFFF)
    return sorted(qs)


def game_state_overlay(a, seeds, got, out_real):
    """The words of a seed that belong to the game's own structures, which the game sets up at boot and the seeds may not invent (a sound lock left taken,
    a free list of nodes that are no allocated SndNode table): the message queues (header and message buffer) when the real run used the OS queue calls,
    and snd_free_list with its node table when a seed reaches the list. Their values are those of the recorded sessions (the reference images of
    --base-images): per queue word the value most images hold (a lock is free between its owner's calls), the free list and its whole node block (heap
    header included) from one image whose list is the most common one. Returns {physical word address: value}."""
    import collections
    words = set(w[0] for r in seeds + got for w in r['w'])
    seen = set(k['args'][0][1] & 0x1FFFFFFF for r in seeds + got for k in r['kids'] if k['addr'] in OS_QUEUE_CALLS and k['args'])
    uses_q = bool(seen) or 'osRecvMesg' in out_real or 'osJamMesg' in out_real or 'osSendMesg' in out_real
    uses_fl = any(SND_FREE_LIST & 0x1FFFFFFF <= w < (SND_FREE_LIST & 0x1FFFFFFF) + 16 for w in words)
    if not (uses_q or uses_fl):
        return {}
    imgs = session_images(a.base_images)
    ov = {}
    if uses_q:
        for q in game_queues(a.ref_tree, seen):
            if q + 24 > len(imgs[0]):
                continue
            hdr = [collections.Counter(be32(im, q + 4 * k) for im in imgs).most_common(1)[0][0] for k in range(6)]
            for k in range(6):
                ov[q + 4 * k] = hdr[k]
            buf, cnt = hdr[5] & 0x1FFFFFFF, hdr[4]
            if 0 < cnt <= 0x100 and buf + 4 * cnt <= len(imgs[0]):
                for k in range(cnt):
                    ov[buf + 4 * k] = collections.Counter(be32(im, buf + 4 * k) for im in imgs).most_common(1)[0][0]
    if uses_fl:
        fl = SND_FREE_LIST & 0x1FFFFFFF
        roots = collections.Counter(tuple(be32(im, fl + 4 * k) for k in range(4)) for im in imgs)
        root = roots.most_common(1)[0][0]
        im = next(im for im in imgs if tuple(be32(im, fl + 4 * k) for k in range(4)) == root)
        for k in range(4):
            ov[fl + 4 * k] = root[k]
        nodes = [x & 0x1FFFFFFF for x in root[2:4] if x]
        if nodes:
            # the heap block that holds the SndNode table (68-byte nodes): its header (magic FEDCBA98, next, prev, size) lies a little before the
            # first node; the block and every node up to the last one the list names
            blk = next((b for b in range(min(nodes) - 4, min(nodes) - 0x44, -4) if be32(im, b) == 0xFEDCBA98), None)
            if blk is None:
                sys.exit('seed_cases: no heap block header before the snd_free_list nodes at 0x%08X in the session image' % (min(nodes) | 0x80000000))
            end = max(blk + 16 + be32(im, blk + 12), max(nodes) + 68)
            for p in range(blk, end, 4):
                ov[p] = be32(im, p)
    return ov


def with_overlay(seeds, ov):
    """the seeds with the game-state words of `ov` as their entry (and, untouched, exit) values; every other word as the seed states it"""
    out = []
    for r in seeds:
        r = dict(r)
        w = {x[0]: list(x) for x in r['w']}
        for p, v in ov.items():
            w[p] = [p, v, v]
        r['w'] = [w[p] for p in sorted(w)]
        out.append(r)
    return out


def regen(seed_file, a, dest_file, merge=False):
    seeds = D.read(seed_file)
    if not seeds:
        sys.exit('seed_cases: %s holds no record' % seed_file)
    addr = seeds[0]['addr']
    sys.path.insert(0, os.path.join(HERE, '..'))
    import dc
    idx = dc.Index(os.path.realpath(a.ref_tree))
    tmp = tempfile.mkdtemp(prefix='seedcases', dir=a.tmp)
    try:
        _, cov_a, out_a, _ = run_ref(seed_file, addr, a, False, tmp, 'log')
        got, cov_b, out_b, written = run_ref(seed_file, addr, a, True, tmp, 'real')
        ov = game_state_overlay(a, seeds, got, out_b) if a.base_images else {}
        if ov:                   # the seeds again, from the game's own lock / queue / free-list state (both runs: the path check compares like with like)
            seed_file = os.path.join(tmp, 'based_%08X.dcc' % addr)
            seeds = with_overlay(seeds, ov)
            D.write(seed_file, seeds)
            _, cov_a, out_a, _ = run_ref(seed_file, addr, a, False, tmp, 'log2')
            got, cov_b, out_b, written = run_ref(seed_file, addr, a, True, tmp, 'real2')
        kids = set(k['addr'] for s in seeds for k in s['kids']) | set(k['addr'] for s in got for k in s['kids'])
        ex = name_refs(callee_names(idx, kids - {addr}))
        ca, cb = read_cov(cov_a, ex), read_cov(cov_b, ex)
        refreal = [l for l in out_b.splitlines() if l.startswith('REFREAL')]
        if merge and os.path.exists(dest_file) and os.path.getsize(dest_file) > 0:
            got = D.read(dest_file) + got
        os.makedirs(os.path.dirname(os.path.abspath(dest_file)), exist_ok=True)
        if got:
            D.write(dest_file, got)
        counts = {'same': 0, 'other_path': 0, 'dropped': 0, 'log_failed': 0, 'nocov': 0}
        rows = []
        for i in range(len(seeds)):
            if i not in cb and i not in ca:
                continue             # a duplicate of an earlier seed (same arguments and entry words): run once
            fa, sa, wa = ca.get(i, (True, '', 'no run'))
            fb, sb, wb = cb.get(i, (True, '', 'no run (time limit?)'))
            if fb:
                v, det = 'dropped', wb
            elif i not in written:
                v, det = 'dropped', ('the reference ran it without a failure but kept no record of it: the record touches words of the null page '
                                     '(0x80000000..0x800003FF) the seed does not hold (dc_main.c record_touches_low), or the recorder dropped the call')
            elif fa:
                v, det = 'log_failed', 'the run with the seed log failed: ' + wa
            elif sa == 'nocov' or not sa:
                v, det = 'nocov', 'no coverage counters for the source under test'
            elif sa != sb:
                v, det = 'other_path', 'regions run with the seed log only: %s; with real callees only: %s' % sig_diff(sa, sb)
            else:
                v, det = 'same', ''
            counts[v] += 1
            rows.append('%d\t%s\t%s' % (i, v, det))
        rep = dest_file + '.regen.tsv'
        based = ('# game state from the session images: %d words (message queues%s)\n' % (len(ov), ', snd_free_list and its node table' if any(
            (SND_FREE_LIST & 0x1FFFFFFF) == p for p in ov) else '')) if ov else ''
        open(rep, 'w').write('# %s -> %s (reference %s)\n# %s\n%scase\tverdict\tdetail\n%s\n' % (seed_file, dest_file, a.ref_tree, ' | '.join(refreal), based, '\n'.join(rows)))
        print('seed_cases: 0x%08X: %d seeds (%d distinct), %d recorded by the reference with real callees -> %s; same path %d, other path %d, '
              'dropped %d, seed-log run failed %d, no coverage %d (%s)' % (addr, len(seeds), len(rows), len(got), dest_file, counts['same'],
                                                                         counts['other_path'], counts['dropped'], counts['log_failed'], counts['nocov'], rep))
        for l in refreal:
            print('  ' + l)
        if not got and not os.environ.get('SEED_CASES_QUIET'):
            print((out_b[:1500] + ' ... ' + out_b[-800:]))
        return counts, len(got)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def sig_diff(sa, sb):
    """the counters that ran in one path signature and not in the other (function hash:counter index)"""
    def bits(s):
        out = set()
        for part in s.split(';'):
            if ':' in part:
                h, b = part.split(':', 1)
                out |= set('%s:%d' % (h[:6], i) for i, c in enumerate(b) if c == '1')
        return out
    x, y = bits(sa), bits(sb)
    return ' '.join(sorted(x - y)[:12]) or '-', ' '.join(sorted(y - x)[:12]) or '-'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--cases')
    ap.add_argument('--ref-tree', required=True)
    ap.add_argument('--fn')
    ap.add_argument('--spec')
    ap.add_argument('--regen', help='a case file whose records are the seeds (arguments and entry words kept)')
    ap.add_argument('--out', help='the case file to write (default DIR/targeted/<addr>.dcc)')
    ap.add_argument('--entry', default='seeds', help='the function of SPEC.py that returns the seeds (default seeds)')
    ap.add_argument('--tree', default=None, help='tree whose registry names the function (default --ref-tree)')
    ap.add_argument('--merge', action='store_true', help='add the recorded cases to an existing case file instead of replacing it (a second spec of the same function)')
    ap.add_argument('--dc-tree', default=None, help='tree handed to dc.py (default --ref-tree): the converted tree, whose header lines (dc-direct, dc-keep, ...) steer the reference run')
    ap.add_argument('--build', default=None, help='build directory of the reference runs (kept between runs: the reference objects are compiled once)')
    ap.add_argument('--tmp', default=None, help='directory for the scratch files of a run')
    ap.add_argument('-t', type=int, default=5, help='time limit of one seed run (seconds)')
    ap.add_argument('--base-images', default=None, help='reference images of the recorded sessions (model_pointer_check.py --make-images): the game state '
                    '(message queues, snd_free_list and its nodes) every seed starts from; without it the seeds keep the words they state')
    a = ap.parse_args()
    if a.regen:
        if not a.out:
            sys.exit('seed_cases: --regen needs --out')
        regen(a.regen, a, a.out, a.merge)
        return
    if not (a.cases and a.fn and a.spec):
        sys.exit('seed_cases: --cases, --fn and --spec (or --regen)')
    spec = load_spec(a.spec)
    addr = int(a.fn, 0) if a.fn.lower().startswith('0x') else None
    if addr is None:
        sys.path.insert(0, os.path.join(HERE, '..'))
        import dc
        idx = dc.Index(os.path.realpath(a.tree or a.ref_tree))
        addr = dc.resolve(idx, a.fn)[0].addr
    t = getattr(spec, 'TEMPLATES', {}).get(addr) or getattr(spec, 'TEMPLATE', None)
    tpl = template_from(a.cases, addr)
    if tpl is None:
        if not t:
            sys.exit('seed_cases: no recording of 0x%08X under %s and the spec has no TEMPLATE' % (addr, a.cases))
        tpl = {'addr': t['addr'], 'sym': t['sym'], 'retk': t.get('retk', RETK[t.get('ret', 'v')]), 'sp': t.get('sp', 0x8081A000)}
    seeds = getattr(spec, a.entry)(D)
    tmp = tempfile.mkdtemp(prefix='seedspec', dir=a.tmp)
    try:
        sf = os.path.join(tmp, '%08X.dcc' % addr)
        D.write(sf, [make_seed(tpl, sd, 1000 + i) for i, sd in enumerate(seeds)])
        regen(sf, a, a.out or os.path.join(a.cases, 'targeted', '%08X.dcc' % addr), a.merge)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    main()
