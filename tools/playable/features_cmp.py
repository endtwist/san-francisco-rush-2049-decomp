#!/usr/bin/env python3
"""tools/playable/features_cmp.py — the feature sessions (tools/playable/scripts/features/*.txt), field by field, on two runners.

  features_cmp.py --ref BIN --ref-other FILE --head BIN [--only a,b] [--scripts P,..] [--out DIR] [--timeout S] [--slot]

Each session runs on the reference runner (built from the reference revision, e.g. main) and on the head runner with
RUN_WATCH (run.c: the words of the watch list printed at every VI retrace). The watch list is the common one (seed,
game state, race clock, car 0-5 x, countdown, game mode, human count, venue) plus the session's own words, from its
'# watch ADDR:name ...' lines (word addresses, at most 32 words in all). Per session one line:
  NAME  EQUAL over N fields (ref end ..., head end ...)        or
  NAME  DIFF at field F: name ref->head; ...                   (the first field whose words differ)
plus the end line of each run (SESSION / SUMMARY / DIED / TIMEOUT) and the WAIT TIMEOUT count. Exit 0 iff every session is EQUAL
and both runs ended alike. The words of every field are kept in OUT/{ref,head}_NAME.txt.
--slot runs each game session through the machine-wide slot queue (tools/harvest/slot.sh of the main checkout, HARVEST_SLOTS=9)."""
import argparse, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
FEAT = os.path.join(HERE, 'scripts', 'features')
RES = os.path.abspath(os.path.join(HERE, '../../Rush2049-Mac/Resources'))
SLOT = '/Users/joshuagross/Source/rush-2149-rebuild/tools/harvest/slot.sh'
COMMON = [('seed', 0x8011735C), ('gstate', 0x801174B4), ('race_clock', 0x801543CC)] + \
         [('car%d.x' % i, 0x8014A250 + i * 0x808 + 0x22C) for i in range(6)] + \
         [('countdown', 0x80152030), ('game_mode', 0x8014A110), ('humans', 0x8014A108), ('venue', 0x8014978C)]


def sessions(paths=None):
    out = []
    for p in (paths or [os.path.join(FEAT, f) for f in sorted(os.listdir(FEAT))]):
        f = os.path.basename(p)
        if f.endswith('.txt') and not f.startswith('_'):
            t = open(p).read()
            m = re.search(r'^#\s*fields\s+(\d+)', t, re.M)
            w = []
            for l in re.findall(r'^#\s*watch\s+(.*)$', t, re.M):
                for it in l.split():
                    a, n = it.split(':', 1)
                    w.append((n, int(a, 16) & ~3))
            assert len(COMMON) + len(w) <= 32, '%s: %d watch words (run.c RUN_WATCH keeps 32)' % (f, len(COMMON) + len(w))
            out.append((f[:-4], p, int(m.group(1)) if m else 6000, COMMON + w))
    return out


def run(binp, other, script, name, fields, watch, timeout, slot, outf):
    env = dict(os.environ, RUN_WATCH=','.join('%08X' % a for _, a in watch), PP_STUB_QUIET='1')
    cmd = [binp, '--resources', RES, '--other', other, '--script', script, '--name', name, '--fields', str(fields), '--timeout', str(timeout)]
    if slot:
        cmd = ['sh', SLOT] + cmd
        env['HARVEST_SLOTS'] = env.get('HARVEST_SLOTS', '9')
    p = subprocess.run(cmd, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, errors='replace')
    words = [l for l in p.stderr.splitlines() if l.startswith('WATCH ')]
    open(outf, 'w').write('\n'.join(words) + '\n')
    open(outf[:-4] + '.log', 'w').write(p.stdout)
    ends = [l for l in p.stdout.splitlines() if re.match(r'^(SESSION|SUMMARY|DIED|TIMEOUT)', l)]
    tos = sum(1 for l in p.stdout.splitlines() if l.startswith('WAIT ') and ' TIMEOUT ' in l)
    died = [l for l in ends if l.startswith(('DIED', 'TIMEOUT'))]
    st = re.search(r'state=(0x[0-9A-F]+)', ends[-1]) if ends else None
    return words, '%s%s waits_timeout=%d' % (('DIED/TIMEOUT ' if died else ''), st.group(1) if st else '?', tos), bool(died)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--ref', required=True)
    ap.add_argument('--ref-other', required=True, help="the reference tree's tools/playable/other_lanes.txt")
    ap.add_argument('--head', required=True)
    ap.add_argument('--only')
    ap.add_argument('--out', default='/tmp/features_cmp')
    ap.add_argument('--timeout', type=int, default=3000)
    ap.add_argument('--slot', action='store_true')
    ap.add_argument('--scripts', help='comma-separated script paths instead of scripts/features (another gate set, the common watch list)')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    only = set(a.only.split(',')) if a.only else None
    bad = 0
    for name, path, fields, watch in sessions(a.scripts.split(',') if a.scripts else None):
        if only and name not in only:
            continue
        rw, rend, rd = run(a.ref, a.ref_other, path, name, fields, watch, a.timeout, a.slot, os.path.join(a.out, 'ref_%s.txt' % name))
        hw, hend, hd = run(a.head, os.path.join(HERE, 'other_lanes.txt'), path, name, fields, watch, a.timeout, a.slot,
                           os.path.join(a.out, 'head_%s.txt' % name))
        first = next(((x, y) for x, y in zip(rw, hw) if x != y), None)
        if first is None and len(rw) == len(hw) and rend == hend and not hd:
            v = 'EQUAL over %d fields x %d words' % (len(rw), len(watch))
        elif first is None:
            v = 'SAME WORDS over %d fields, ends differ (ref %d lines, head %d)' % (min(len(rw), len(hw)), len(rw), len(hw))
            bad += 1
        else:
            fa, fb = first[0].split(), first[1].split()
            d = ['%s %s->%s' % (watch[k][0], fa[k + 2], fb[k + 2]) for k in range(len(watch)) if fa[k + 2] != fb[k + 2]]
            v = 'DIFF at field %s: %s' % (fa[1], '; '.join(d))
            bad += 1
        line = '%-16s %s | ref %s | head %s' % (name, v, rend, hend)
        print(line, flush=True)
        open(os.path.join(a.out, 'summary.txt'), 'a').write(line + '\n')
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
