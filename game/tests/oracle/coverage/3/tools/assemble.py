#!/usr/bin/env python3
"""assemble.py — write coverage/3's checked-in case files and fixtures from
the selection outputs (choose.py / fuzzdirect.py / ipafit.py / pokefuzz.py).

  assemble.py BASE.json PERTURBED.json FINDINGS.json [EXTRA_CASES.txt]

Writes (all under game/tests/oracle/coverage/3/):
  cases_real.txt       capture cases on real dumps (standard oracle format;
                       args= only where an IPA map was identified)
  cases_direct.txt     direct cases on real dumps, ROM-harvested argument vectors
                       (standard oracle format)
  cases_oracle3.txt    lines that need tools/oracle3 (poke= perturbed states,
                       ipa= direct register maps)
  cases_findings.txt   cases that FAIL because the port is wrong (see report)
  fixtures/*.bin.gz    every referenced dump that is not already a repo fixture
                       or in ${M64CTL} (de-swapped, gzip), + fixtures/MANIFEST.tsv
Paths: ${ROOT}/... for repo files, ${M64CTL}/... for /tmp/m64ctl.
"""
import gzip, hashlib, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from survey_all import read_dump

HERE = os.path.dirname(os.path.abspath(__file__))
C3 = os.path.abspath(os.path.join(HERE, '..'))
ROOT = os.path.abspath(os.path.join(C3, '../../../..'))
FX = os.path.join(C3, 'fixtures')
M64 = '/tmp/m64ctl'


def fixture_name(p):
    parts = p.split('/')
    src = parts[2].replace('m64-', '') if p.startswith('/tmp/') else 'x'
    return '%s_%s.bin.gz' % (src, os.path.basename(p).replace('.bin', '').replace('.gz', ''))


def main():
    base = json.load(open(sys.argv[1])); pert = json.load(open(sys.argv[2])); finds = json.load(open(sys.argv[3]))
    extra = [l.rstrip('\n') for l in open(sys.argv[4])] if len(sys.argv) > 4 else []
    os.makedirs(FX, exist_ok=True)
    mapping, manifest = {}, []

    def place(p):
        if p in mapping:
            return mapping[p]
        if p.startswith(ROOT + '/'):
            r = '${ROOT}/' + os.path.relpath(p, ROOT)
        elif p.startswith(M64 + '/'):
            r = '${M64CTL}/' + os.path.relpath(p, M64)
        else:
            name = fixture_name(p)
            out = os.path.join(FX, name)
            d = read_dump(p)
            if not os.path.exists(out):
                with gzip.open(out, 'wb', compresslevel=9) as f:
                    f.write(d)
            manifest.append((name, p, hashlib.sha256(d).hexdigest()[:16]))
            r = '${ROOT}/' + os.path.relpath(out, ROOT)
        mapping[p] = r
        return r

    def fix(line):
        f = line.split(' ')
        f[2] = place(f[2])
        return ' '.join(f)
    real, direct, o3, fl = [], [], [], []
    for n in sorted(base):
        for c in base[n]['cases']:
            c2 = fix(c)
            if 'poke=' in c2 or 'ipa=' in c2:
                o3.append(c2)
            elif c2.startswith('capture'):
                real.append(c2)
            else:
                direct.append(c2)
    for n in sorted(pert):
        for c in pert[n]['cases']:
            o3.append(fix(c))
    for c in extra:
        if c.strip():
            o3.append(fix(c))
    for n, c in finds:
        fl.append(fix(c) + ' [FINDING: see the coverage/3 findings]')
    hdr = {
        'cases_real.txt': '# coverage/3 REAL capture contexts (tools/choose.py over tools/survey_all.py --extra);\n'
                          '# standard oracle format: capture NAME DUMP PARENT MAXHITS [args=IPA-MAP] # parent\n',
        'cases_direct.txt': '# coverage/3 direct cases on REAL dumps with argument vectors the ROM computed on that dump\n'
                            '# (tools/argpool.c + tools/fuzzdirect.py); standard oracle format\n',
        'cases_oracle3.txt': '# coverage/3 cases that need tools/oracle3 (poke= PERTURBED real state, fed identically to\n'
                             '# ROM and port; ipa= register map for direct cases of IPA functions)\n',
        'cases_findings.txt': '# coverage/3 cases on which the PORT is WRONG (REF != CAND); not for gating until fixed\n',
    }
    for fn, lines in (('cases_real.txt', real), ('cases_direct.txt', direct), ('cases_oracle3.txt', o3), ('cases_findings.txt', fl)):
        open(os.path.join(C3, fn), 'w').write(hdr[fn] + '\n'.join(lines) + '\n')
        print(fn, len(lines))
    old = {}
    mf = os.path.join(FX, 'MANIFEST.tsv')
    if os.path.exists(mf):
        for l in open(mf):
            if l.strip() and not l.startswith('#'):
                old[l.split('\t')[0]] = l.rstrip('\n')
    for name, p, h in manifest:
        old[name] = '%s\t%s\t%s' % (name, p, h)
    open(mf, 'w').write('# fixture\tcaptured as (private emulator copy)\tsha256[:16] of the de-swapped 8 MB RDRAM\n' +
                        '\n'.join(old[k] for k in sorted(old)) + '\n')
    print('fixtures:', len(old))


if __name__ == '__main__':
    main()
