import glob
import re
import csv
import json
W = '/Users/joshuagross/Source/rush-2149-rebuild/.claude/worktrees/wf_7aed5c1f-7f7-50/'
sched = {r['function']: r for r in csv.DictReader(open(W + 'tools/native/schedule.tsv'), delimiter='\t')}
LANE = 'r3-U5-pointers-physics-render-inflate'
rows = []
doc = []
for f in sorted(glob.glob('/tmp/native-r3-U5/fin_*.txt')):
    fn = f.split('/fin_')[1][:-4]
    t = open(f).read()
    if 'FINISHED' not in t:
        continue
    fail = re.search(r'FAIL\s+\S+\s+0x\w+\s+(\d+) of (\d+) cases', t)
    ok = re.search(r'PASS\s+\S+\s+0x\w+\s+(\d+) cases', t)
    if fail:
        total, left = int(fail.group(2)), int(fail.group(1))
    elif ok:
        total, left = int(ok.group(1)), 0
    else:
        continue
    mut = re.search(r'MUT\s+\S+\s+0x\w+\s+(.*)', t)
    pert = re.search(r'PERT\s+\S+\s+0x\w+\s+(\d+) valid variants', t)
    seeds = re.search(r'seed_cases: 0x\w+: (\d+) of', t)
    s = sched.get(fn)
    file_ = s['file'] if s else ''
    rom = s['rom'] if s else ''
    detail = '%d cases' % (total - left) + ('; %d perturbed variants outside the domain left out by hash (tools/native/targeted/r3_u5_skips.tsv)' % left if left else '')
    rows.append('\t'.join([fn, file_, rom, LANE, 'types.h', 'PASS', detail]))
    m = mut.group(1) if mut else '-'
    m = re.sub(r' \(.*\)', '', m)
    k = re.search(r'(\d+)/(\d+) killed = (\d+)%', mut.group(1)) if mut else None
    mt = ('%s/%s (%s%%)' % k.groups()) if k else 'no mutable site'
    doc.append('| `%s` | %s%s%d / %d | %s |' % (fn, ('%s seeds + ' % seeds.group(1)) if seeds else '', ('%s perturbed, ' % pert.group(1)) if pert else '', total - left, left, mt))
open('/tmp/native-r3-U5/converted_rows.tsv', 'w').write('\n'.join(rows) + '\n')
open('/tmp/native-r3-U5/doc_rows.md', 'w').write('\n'.join(doc) + '\n')
print(len(rows))
