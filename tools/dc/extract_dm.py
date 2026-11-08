"""Extract DM1-DM10 arena files (+1ST_READ.BIN, WEAPONS) from each DC build into
assets/dc_cut/raw/<build>/ and write assets/dc_cut/raw/hashes.json + hashes.md."""
import os, sys, json, hashlib
sys.path.insert(0, os.path.dirname(__file__))
from gdfs import Disc
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
DCV = os.path.join(ROOT, 'dc-versions')
OUT = os.path.join(ROOT, 'assets', 'dc_cut', 'raw')
BUILDS = {
    'feb': 'RUSH_2049 - feb 2000',
    'apr': 'San Francisco Rush 2049 (Apr 10, 2000 prototype)',
    'aug1': 'San Francisco Rush 2049 (Aug 1, 2000 prototype)',
    'aug7': 'RUSH 2049 v1.000 2000-08-07 E White-label Bananabreak',
}
SUF = ['', 'PATH', 'PATHBACK', 'ROAD', 'WORLDS']
EXTRA = ['1ST_READ.BIN', 'WEAPONS', 'BATTLE.KAT', 'HUDBATTLE']

def main():
    table = {}
    for b, d in BUILDS.items():
        disc = Disc(os.path.join(DCV, d))
        od = os.path.join(OUT, b); os.makedirs(od, exist_ok=True)
        names = []
        for n in range(1, 11):
            for s in SUF:
                for ext in ('.ROM', '.LZS'):
                    names.append('DM%d%s%s' % (n, s, ext))
        for e in EXTRA:
            names += [e] if '.' in e else [e + '.ROM', e + '.LZS']
        for nm in names:
            if nm.upper() not in disc.files: continue
            data = disc.get(nm)
            if nm != '1ST_READ.BIN':
                open(os.path.join(od, nm), 'wb').write(data)
            else:
                open(os.path.join(od, nm), 'wb').write(data)
            table.setdefault(nm.rsplit('.', 1)[0] if nm != '1ST_READ.BIN' else nm, {})[b] = {
                'file': nm, 'size': len(data), 'sha1': hashlib.sha1(data).hexdigest()}
    json.dump(table, open(os.path.join(OUT, 'hashes.json'), 'w'), indent=1, sort_keys=True)
    with open(os.path.join(OUT, 'hashes.md'), 'w') as f:
        f.write('| file | ' + ' | '.join(BUILDS) + ' |\n|---|' + '---|' * len(BUILDS) + '\n')
        for k in sorted(table, key=lambda s: (len(s.split('PATH')[0].split('ROAD')[0].split('WORLDS')[0]), s)):
            row = []
            for b in BUILDS:
                v = table[k].get(b)
                row.append('%d %s%s' % (v['size'], v['sha1'][:8], ' (LZS)' if v['file'].endswith('LZS') else '') if v else '-')
            f.write('| %s | %s |\n' % (k, ' | '.join(row)))
    print(open(os.path.join(OUT, 'hashes.md')).read())

if __name__ == '__main__':
    main()
