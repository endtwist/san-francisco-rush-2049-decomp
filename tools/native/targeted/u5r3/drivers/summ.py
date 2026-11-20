import glob
import re
rows = []
for f in sorted(glob.glob('/tmp/native-r3-U5/fin_*.txt')):
    fn = f.split('/fin_')[1][:-4]
    t = open(f).read()
    seeds = re.search(r'seed_cases: 0x\w+: (\d+) of (\d+) seeds', t)
    pert = re.search(r'PERT\s+\S+\s+0x\w+\s+(\d+) valid variants of (\d+) tried, from (\d+) recorded', t)
    tot = re.search(r'(?:FAIL|PASS)\s+\S+\s+0x\w+\s+(\d+)(?: of (\d+))? cases', t)
    fail = re.search(r'FAIL\s+\S+\s+0x\w+\s+(\d+) of (\d+) cases', t)
    mut = re.search(r'MUT\s+\S+\s+0x\w+\s+(.*)', t)
    groups = re.findall(r'^(fault|oob|overlay|len15|bits|negmax|window|uninit_heading|treeidx) (\d+)$', t, re.M)
    rows.append((fn, seeds.group(1) if seeds else '-', pert.group(1) if pert else '-', pert.group(3) if pert else '-',
                 ('%s of %s failing' % (fail.group(1), fail.group(2))) if fail else (tot.group(1) + ' pass' if tot else '-'),
                 ','.join('%s %s' % g for g in groups), mut.group(1)[:75] if mut else 'no MUT line', 'FINISHED' in t))
for r in rows:
    print('\t'.join(str(x) for x in r))
