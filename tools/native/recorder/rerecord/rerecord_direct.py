#!/usr/bin/env python3
"""tools/native/recorder/rerecord/rerecord_direct.py -- re-record the direct-call case sets of the union with the fixed recorder (c0e67da6a).

Before c0e67da6a, pp_cr_direct_enter called cr_select and cr_enter called it again: every direct call was counted twice, cr_enter saw only odd
counts after the first call, and a directly called function got one record per session. These are the union sets that were recorded with
PP_CALLREC_DIRECT=1 (the only ones: every other set is registry-only or a targeted seed set):

  dir__<s>           44 sessions  dir_fns.txt   --words 65536    (the coverage lane's rec4.sh, cases4)
  nest__<s>          44 sessions  nest_fns.txt  --words 4000000  (rec5.sh, cases5)
  glo__attract       attract      glo_fns.txt   --words 65536    (rec7.sh, cases7)
  cv_<s>             10 coverage sessions: cv_fns.txt --words 4000000 over all ten, then the nested passes cv_n1 (cv_ghost_save), cv_n2
                     (cv_ghost_save, cv_circuit_code), cv_n3 (cv_ghost_save), cv_e (cv_pause_options); a function's file is the first pass's
                     that has one (cov2a final_rec.sh, merge_final.py)
  gfx__ft_mirror_t3  gfx_fns.txt --words 65536 (8038B388, 8038B940 kept), then gfx_b_fns.txt --words 2000000 (8039D05C) (cov2b rec.sh)

Every pass is the original's: record_calls.py, --max 16 (the default cap per function per session), PP_CALLREC_DIRECT=1, PP_CALLREC_MINWORDS
unset. The reference tree is record_calls.py's default (the merge base with main, recorder patches of this tree applied).

  rerecord_direct.py record OUT [--only JOB,...]   run the passes one after another (run it in ONE harvest slot: slot.sh python3 ...),
                                                    each record_calls.py under MEMCAP (env, default /tmp/native-w5-rerecord/memcap.sh 2000)
  rerecord_direct.py assemble OUT UNION             OUT/raw -> OUT/cases/<union set>/<ADDR>.dcc (real files; see assemble())
  rerecord_direct.py compare OUT UNION              superset check (every old record is in the new file) and the per-function table
                                                    (distinct cases over the whole union, before / with the new sets added)
"""
import collections, glob, os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/native/targeted'))
S44 = [l.split() for l in open(os.path.join(HERE, 'sessions44.txt')) if l.strip()]
CV = ['attract_long', 'battle3p_mines', 'battle_sonic', 'battle_weapons', 'circuit_code', 'ghost_save', 'pak_manager', 'pause_options',
      'players_profile', 'records_pages']

# job: (name, fns file, words, [(gram set, session)])
JOBS = [('dir', 'dir_fns.txt', 65536, S44), ('nest', 'nest_fns.txt', 4000000, S44), ('glo', 'glo_fns.txt', 65536, [('modes', 'attract')]),
        ('cv_a', 'cv_fns.txt', 4000000, [('coverage', 'cv_' + s) for s in CV]),
        ('cv_b', 'cv_n1_fns.txt', 4000000, [('coverage', 'cv_ghost_save')]),
        ('cv_c', 'cv_n2_fns.txt', 4000000, [('coverage', 'cv_ghost_save'), ('coverage', 'cv_circuit_code')]),
        ('cv_d', 'cv_n3_fns.txt', 4000000, [('coverage', 'cv_ghost_save')]),
        ('cv_e', 'cv_e_fns.txt', 4000000, [('coverage', 'cv_pause_options')]),
        ('gfx_a', 'gfx_fns.txt', 65536, [('features', 'ft_mirror_t3')]),
        ('gfx_b', 'gfx_b_fns.txt', 2000000, [('features', 'ft_mirror_t3')])]


def record(out, only):
    memcap = os.environ.get('MEMCAP', 'bash /tmp/native-w5-rerecord/memcap.sh 2000').split()
    env = dict(os.environ, PP_CALLREC_DIRECT='1')
    env.pop('PP_CALLREC_MINWORDS', None)
    os.makedirs(os.path.join(out, 'logs'), exist_ok=True)
    for name, fns, words, sess in JOBS:
        if only and name not in only:
            continue
        fl = open(os.path.join(HERE, fns)).read().strip()
        for st, s in sess:
            log = os.path.join(out, 'logs', '%s__%s.txt' % (name, s))
            cmd = memcap + [os.path.join(out, 'logs', 'memcap.txt'), 'timeout', '5400', sys.executable, os.path.join(ROOT, 'tools/native/record_calls.py'),
                            '--fn', fl, '--words', str(words), '--sets', st, '--only', s, '-j', '1', '--fresh', '--out', os.path.join(out, 'raw', name)]
            with open(log, 'w') as lo:
                rc = subprocess.run(cmd, stdout=lo, stderr=subprocess.STDOUT, env=env, cwd=ROOT).returncode
            line = '%s %s rc=%d %s' % (name, s, rc, open(log).read().strip().splitlines()[0] if os.path.getsize(log) else '')
            print(line, flush=True)
            open(os.path.join(out, 'logs', 'rc.txt'), 'a').write(line + '\n')


def target_sets():
    """union set -> [(job, session dir name, keep addresses or None)], first that has a file wins"""
    t = {}
    for _, s in S44:
        t['dir__' + s] = [('dir', s, None)]
        t['nest__' + s] = [('nest', s, None)]
    t['glo__attract'] = [('glo', 'attract', None)]
    for s in CV:
        t['cv_' + s] = [(j, 'cv_' + s, None) for j in ('cv_a', 'cv_b', 'cv_c', 'cv_d', 'cv_e')]
    t['gfx__ft_mirror_t3'] = [('gfx_a', 'ft_mirror_t3', {'8038B388', '8038B940'}), ('gfx_b', 'ft_mirror_t3', {'8039D05C'})]
    return t


# direct_argorder.py's reordering row of the tree the union was built from (/tmp/native-merge6/union_build.sh; its direct_calls.ARGMAP has
# (0x800B4738, 3): [1, 2, 0], this tree's has not): the union's dir__*/800B4738 records hold the registry entry's argument order, the private copy
# records its own. The new dir__ records of it get the union's rewrite: argument k of the entry is the copy's parameter REORDER[addr][k].
REORDER = {0x800B4738: [1, 2, 0]}


def assemble(out, union):
    """OUT/raw -> OUT/cases; then the union's argument-order rewrite (REORDER, dir__ sets), then every record of the union's set that the new
    recording lacks is appended to the new file (the one-record-per-session recordings are right, only too few: a function whose callers are now
    recorded 16 times instead of once has some of its early calls inside a recorded caller frame, where they are the caller's children and not
    records of their own; and a session's calls are counted differently, so the old record can be a call the new sampling skips)"""
    import dcc_lib
    dst = os.path.join(out, 'cases')
    shutil.rmtree(dst, ignore_errors=True)
    n = nre = 0; kept = collections.Counter()
    for us, srcs in sorted(target_sets().items()):
        os.makedirs(os.path.join(dst, us))
        for job, s, keep in srcs:
            for f in sorted(glob.glob(os.path.join(out, 'raw', job, s, '*.dcc'))):
                b = os.path.basename(f)
                if keep is not None and b[:8] not in keep:
                    continue
                if not os.path.exists(os.path.join(dst, us, b)):
                    shutil.copy2(f, os.path.join(dst, us, b))
                    n += 1
        for addr, m in REORDER.items():
            f = os.path.join(dst, us, '%08X.dcc' % addr)
            if us.startswith('dir__') and os.path.exists(f):
                cs = dcc_lib.read(f)
                for c in cs:
                    if c['addr'] == addr and len(c['args']) == len(m):
                        c['args'] = [c['args'][j] for j in m]
                        nre += 1
                dcc_lib.write(f, cs)
        for f in sorted(glob.glob(os.path.join(union, us, '*.dcc'))):
            nf = os.path.join(dst, us, os.path.basename(f))
            new = dcc_lib.read(nf) if os.path.exists(nf) else []
            have = {ckey(c) for c in new}
            add = [c for c in dcc_lib.read(f) if ckey(c) not in have]
            if add:
                dcc_lib.write(nf, new + add)
                kept[us.split('__')[0] if '__' in us else 'cv'] += len(add)
    open(os.path.join(dst, 'kept_from_union.txt'), 'w').write(''.join('%s\t%d\n' % kv for kv in sorted(kept.items())))
    print('assembled %d files in %s; %d records argument-reordered; old union records appended: %s' % (n, dst, nre, dict(kept)))


def key(c):
    return repr(sorted((k, v) for k, v in c.items()))


def ckey(c):
    """a case as diffcheck counts it: the record without its sequence number (dc_main.c skips a record whose exit-word hash repeats)"""
    return repr(sorted((k, v) for k, v in c.items() if k != 'seq'))


def names(addrs):
    """the function names of diffcheck's index (dc.resolve: the switched tree's manifest)"""
    sys.path.insert(0, os.path.join(ROOT, 'tools/native'))
    import dc
    idx = dc.Index(dc.tree_path(None)); m = {}
    for a in addrs:
        try:
            m[a] = dc.resolve(idx, '0x' + a)[0].name
        except Exception:
            m[a] = '?'
    return m


def compare(out, union):
    """superset check of every re-recorded set against the union's, and per function: distinct cases over the whole union before, and over the
    union plus the new sets after"""
    import dcc_lib
    dst = os.path.join(out, 'cases')
    missing = []; nfiles = 0; addrs = set()
    for us in sorted(target_sets()):
        for f in sorted(glob.glob(os.path.join(union, us, '*.dcc'))):
            b = os.path.basename(f); nf = os.path.join(dst, us, b)
            old = dcc_lib.read(f)
            if not os.path.exists(nf):
                missing.append('%s/%s: no new file (%d old records)' % (us, b, len(old)))
                continue
            new = {ckey(c) for c in dcc_lib.read(nf)}
            for i, c in enumerate(old):
                if ckey(c) not in new:
                    missing.append('%s/%s: old record %d (seq %d) not in the new file' % (us, b, i, c['seq']))
            nfiles += 1
        addrs |= {os.path.basename(f)[:8] for f in glob.glob(os.path.join(dst, us, '*.dcc'))}
    before = collections.defaultdict(set)
    for f in glob.glob(os.path.join(union, '*', '*.dcc')):
        a = os.path.basename(f)[:8]
        if a in addrs and os.path.basename(os.path.dirname(f)) != 'perturbed':
            before[a] |= {ckey(c) for c in dcc_lib.read(f)}
    after = {a: set(v) for a, v in before.items()}
    for f in glob.glob(os.path.join(dst, '*', '*.dcc')):
        a = os.path.basename(f)[:8]
        after.setdefault(a, set()).update(ckey(c) for c in dcc_lib.read(f))
    return ({a: len(before.get(a, ())) for a in addrs}, {a: len(after.get(a, ())) for a in addrs}, missing, nfiles)


def main():
    cmd, out = sys.argv[1], os.path.abspath(sys.argv[2])
    if cmd == 'record':
        only = set(sys.argv[4].split(',')) if len(sys.argv) > 4 and sys.argv[3] == '--only' else None
        record(out, only)
    elif cmd == 'assemble':
        assemble(out, sys.argv[3])
    elif cmd == 'compare':
        before, after, missing, nfiles = compare(out, sys.argv[3])
        nm = names(before)
        print('# old files compared: %d; old records missing from the new sets: %d' % (nfiles, len(missing)))
        for m in missing:
            print('# MISSING ' + m)
        print('function\taddr\tcases_before_union\tcases_after')
        for a in sorted(before, key=lambda a: (-(after[a] - before[a]), a)):
            print('%s\t%s\t%d\t%d' % (nm.get(a, '?'), a, before[a], after[a]))
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
