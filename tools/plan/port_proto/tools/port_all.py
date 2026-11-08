#!/usr/bin/env python3
"""Run port.py over every byte-matched game function (singles + groups) and
record whether the transform succeeds unaided and whether the output
compiles with host clang. Writes port_all.json + prints a failure histogram.
Generated C goes to $PP_SCRATCH/gen_all (not committed)."""
import collections, json, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import port

HERE = os.path.dirname(os.path.abspath(__file__))
PROTO = os.path.dirname(HERE)
DECOMP = port.DECOMP
SCR = os.environ.get('PP_SCRATCH', '/tmp')
OUT = os.path.join(SCR, 'gen_all')
os.makedirs(OUT, exist_ok=True)


def main():
    t = json.load(open(os.path.join(PROTO, 'functable.json')))
    res = {}
    for name, v in sorted(t.items()):
        if not v['matched']:
            continue
        src = v['lock']['source']
        if src.endswith('group.json'):
            g = json.load(open(os.path.join(DECOMP, src)))
            files = [os.path.join(DECOMP, os.path.dirname(src), f) for f in g['files']]
        else:
            files = [os.path.join(DECOMP, src)]
        r = {'size': v['size'], 'group': src.endswith('group.json')}
        out = os.path.join(OUT, name + '.c')
        err = None
        for f in files:
            try:
                names = port.port(f, out, only=[name], scratch=SCR)
                if name in names:
                    err = None
                    break
                err = 'not defined in ' + os.path.basename(f)
            except port.Unsupported as e:
                err = str(e)
            except Exception as e:  # translator bug
                err = 'CRASH %s: %s' % (type(e).__name__, e)
        r['transform'] = err is None
        r['error'] = err
        if err is None:
            c = subprocess.run(['clang', '-std=gnu11', '-fwrapv', '-ffp-contract=off', '-c', '-w',
                                '-I', os.path.join(PROTO, 'rt'), out, '-o', os.devnull],
                               capture_output=True, text=True)
            r['compiles'] = c.returncode == 0
            if c.returncode:
                r['cc_error'] = c.stderr[:300]
        res[name] = r
    json.dump(res, open(os.path.join(PROTO, 'port_all.json'), 'w'), indent=1)
    n = len(res)
    ok = sum(1 for r in res.values() if r['transform'])
    cc = sum(1 for r in res.values() if r.get('compiles'))
    b_all = sum(r['size'] for r in res.values())
    b_cc = sum(r['size'] for r in res.values() if r.get('compiles'))
    print('functions %d  transformed %d  compile %d  (bytes %d/%d = %.1f%%)' % (n, ok, cc, b_cc, b_all, 100.0 * b_cc / b_all))
    hist = collections.Counter(re.sub(r'0x[0-9A-Fa-f]+|\b[A-Za-z_]\w*_[0-9A-Fa-f]{6,}\b|\d+', 'N', r['error'])[:70]
                               for r in res.values() if not r['transform'])
    for k, v in hist.most_common(40):
        print('%4d  %s' % (v, k))


if __name__ == '__main__':
    main()
