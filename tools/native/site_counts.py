#!/usr/bin/env python3
"""tools/native/site_counts.py -- per-source-line execution counts of the 22 sessions, from the per-session site tables that
tools/native/uninit_run.py leaves in its work dir (<work>/out/<session>.site.tsv, <session>.trace.tsv).

Writes tools/native/data/site_counts_d.tsv.gz (file line func accesses sessions rw) and ports_reached_d.tsv.gz (ROM address of
a registered port, sessions that ran it, accesses).  Only counts and session numbers: no addresses, no memory values.

  python3 tools/native/site_counts.py [--work /tmp/s1-audit-d]"""
import argparse, collections, glob, gzip, os

HERE = os.path.dirname(os.path.abspath(__file__))
SLICE = ('race', 'modes', 'battle', 'unlocks', 'objects', 'save', 'input', 'boot', 'crash', 'debugmenu', 'core', 'libultra',
         'memory', 'inflate', 'math', 'libc', 'runtime')


def rel(p):
    i = p.rfind('/game/')
    return p[i + 6:] if i >= 0 else p


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--work', default='/tmp/s1-audit-d')
    a = ap.parse_args()
    out = os.path.join(a.work, 'out')
    sites = collections.defaultdict(lambda: [0, 0, set()])
    ports = collections.defaultdict(lambda: [0, set()])
    names = sorted(glob.glob(out + '/*.site.tsv'))
    for fn in names:
        sess = os.path.basename(fn)[:-len('.site.tsv')]
        for l in open(fn):
            f = l.rstrip('\n').split('\t')
            if f[0] != 'S' or len(f) < 9:
                continue
            r = rel(f[1])
            if r.split('/')[0] not in SLICE:
                continue
            k = (r, int(f[2]), f[4], f[7])
            s = sites[k]
            s[0] += int(f[8])
            s[2].add(sess)
        tf = os.path.join(out, sess + '.trace.tsv')
        if os.path.exists(tf):
            for l in list(open(tf))[1:]:
                f = l.rstrip('\n').split('\t')
                p = ports[f[0]]
                p[0] += int(f[5])
                p[1].add(sess)
    os.makedirs(os.path.join(HERE, 'data'), exist_ok=True)
    with gzip.open(os.path.join(HERE, 'data/site_counts_d.tsv.gz'), 'wt') as o:
        o.write('file\tline\tfunc\trw\taccesses\tsessions\n')
        for k in sorted(sites):
            s = sites[k]
            o.write('%s\t%d\t%s\t%s\t%d\t%d\n' % (k[0], k[1], k[2], k[3], s[0], len(s[2])))
    with gzip.open(os.path.join(HERE, 'data/ports_reached_d.tsv.gz'), 'wt') as o:
        o.write('port\taccesses\tsessions\n')
        for k in sorted(ports):
            o.write('%s\t%d\t%d\n' % (k, ports[k][0], len(ports[k][1])))
    print('site_counts: %d sessions, %d site rows, %d ports' % (len(names), len(sites), len(ports)))


if __name__ == '__main__':
    main()
