#!/usr/bin/env python3
"""survey_all.py — coverage/3 context discovery over MANY real RDRAM dumps.

Same method as tools/port/discover.py (rt/survey.c: every game function run
with zero args in mipsi from a real dump; every game function it reaches is a
capture target with real args + real memory), but over an arbitrary dump list
(the repo fixtures, /tmp/m64ctl and the other agents' private emulator
captures, plus coverage/3's own captures), cached per dump content hash.

  survey_all.py DUMPLIST.txt OUT.json [--budget N] [--extra]
    --extra: also use function entries OUTSIDE the game image found in each
             dump (static/libultra + resident overlays) as zero-arg parents
    DUMPLIST: one path per line (8 MB .bin, word-swapped or not, or .bin.gz)
    OUT.json: {"dumps": {hash: path}, "reach": {target_name: [[hash, parent_name, hits, icount], ...]}}
Env: COV3_BUILD (default /tmp/m64-cov3/build/ported) holds the survey binary.
"""
import concurrent.futures, gzip, hashlib, json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../../../..'))
BUILD = os.environ.get('COV3_BUILD', '/tmp/m64-cov3/build/ported')
CACHE = os.environ.get('COV3_CACHE', '/tmp/m64-cov3/survey')
RAM = 0x800000


def read_dump(p):
    try:
        d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
    except OSError:
        return None
    if len(d) != RAM:
        return None
    if not (d[0x400] == 0x3C and d[0x401] == 0x08):
        b = bytearray(d)
        b[0::4], b[1::4], b[2::4], b[3::4] = d[3::4], d[2::4], d[1::4], d[0::4]
        d = bytes(b)
    return d


def extra_parents(d, known):
    """function entries outside the game image: 'jr ra' (+delay slot)
    followed by 'addiu sp,sp,-N' — static/libultra code and the overlays
    (front-end module image B, battle/stunt overlays) resident in this dump."""
    import struct
    w = struct.unpack('>%dI' % (RAM // 4), d)
    out = []
    for i in range(0x100, RAM // 4):
        a = 0x80000000 + 4 * i
        if 0x80086A50 <= a < 0x80110000 or a in known:
            continue
        x = w[i]
        if (x >> 16) == 0x27BD and (x & 0x8000) and w[i - 2] == 0x03E00008:
            out.append(a)
    return out


def main():
    lst, out = sys.argv[1], sys.argv[2]
    extra = '--extra' in sys.argv
    budget = sys.argv[sys.argv.index('--budget') + 1] if '--budget' in sys.argv else '3000000'
    table = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
    by_addr = {v['addr']: k for k, v in table.items()}
    known = set(by_addr)
    os.makedirs(CACHE, exist_ok=True)
    addrs = os.path.join(CACHE, 'addrs.txt')
    open(addrs, 'w').write('\n'.join('%08X' % v['addr'] for v in table.values()) + '\n')
    dumps = {}
    for p in [l.strip() for l in open(lst) if l.strip() and not l.startswith('#')]:
        d = read_dump(p)
        if d is None:
            continue
        h = hashlib.sha256(d).hexdigest()[:16]
        dumps.setdefault(h, p)
    print('%d distinct dumps' % len(dumps))

    def run(item):
        h, p = item
        tsv = os.path.join(CACHE, '%s_%s%s.tsv' % (h, budget, 'x' if extra else ''))
        if not os.path.exists(tsv):
            al = addrs
            if extra:
                al = os.path.join(CACHE, '%s_addrs.txt' % h)
                ex = extra_parents(read_dump(p), known)
                open(al, 'w').write(open(addrs).read() + ''.join('%08X\n' % a for a in ex))
            r = subprocess.run([os.path.join(BUILD, 'survey'), p, al, budget], capture_output=True, text=True)
            open(tsv + '.tmp', 'w').write(r.stdout)
            os.replace(tsv + '.tmp', tsv)
        return h, open(tsv).read()
    reach = {}
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as ex:
        for h, txt in ex.map(run, dumps.items()):
            for line in txt.splitlines():
                parent, ok, ic, hl = (line.split('\t') + [''] * 4)[:4]
                if ok != '1' or not hl:
                    continue
                for e in hl.split(','):
                    a, n = e.split(':')
                    if int(a, 16) not in by_addr:
                        continue
                    pa = int(parent, 16)
                    reach.setdefault(by_addr[int(a, 16)], []).append(
                        [h, by_addr.get(pa, 'x_%08X' % pa), int(n), int(ic)])
    json.dump({'dumps': dumps, 'reach': reach}, open(out, 'w'))
    print('%d targets reached' % len(reach))


if __name__ == '__main__':
    main()
