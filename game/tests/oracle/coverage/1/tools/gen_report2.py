#!/usr/bin/env python3
"""gen_report2.py PREV.tsv COV.json MUT.json MUTLOOP.json ENTRY_REPORT.tsv DEADHITS.txt OUT.tsv
Second-pass per-function table for the group (supersedes gen_report.py's table):
  - *_before columns and diff_suite/real_new/perturbed/synthetic are carried over from
    PREV.tsv (the first pass: suite baseline, captured real contexts, perturbed real
    dumps, synthetic args);
  - diff_entry_real = differentials from cases_entry.txt (RDRAM + args captured at the
    game's real entry, tools/emu/cov1cap) — ENTRY_REPORT.tsv is an oracle -r report
    over cases_entry.txt alone; diff_loop = bounded differentials (cases_loop.txt);
  - lines/branches after = COV.json (covreport.py over suite + coverage/1 cases), for
    loop-only functions the loopdiff llvm-cov numbers recorded in MUTLOOP.json;
  - mutants = EVERY operator site on executed lines (mutate_exec.py --per unlimited),
    not a sample; MUTLOOP.json for loop-driven functions;
  - DEADHITS.txt: names whose entry breakpoint fired in a session (refutes "dead").
Weak = not executed, synthetic-only evidence, lines < 70%, branch edges < 50%, or
kill < 60% with >= 3 mutants."""
import csv, json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.abspath(os.path.join(HERE, '../../..'))
prev_f, cov_f, mut_f, ml_f, ent_f, dead_f, out = sys.argv[1:8]
prev = {r['name']: r for r in csv.DictReader(open(prev_f), delimiter='\t')}
cov, mut, ml = json.load(open(cov_f)), json.load(open(mut_f)), json.load(open(ml_f))
ent = {r['name']: int(r['diff_pass']) for r in csv.DictReader(open(ent_f), delimiter='\t')}
loopn = {}
for l in open(os.path.join(P, 'coverage/1/cases_loop.txt')):
    if l.strip() and not l.startswith('#'): loopn[l.split()[0]] = loopn.get(l.split()[0], 0) + 1
import collections, re
man = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
ZERO = re.compile(r' [-+] \(u32\)\(\(?0\)?\) \* \d+u\)')
def equiv_lb(n, surv):
    """lower bound on survivors that are equivalent by construction: ' + '/' - ' applied to a
    zero-index address term `+ (u32)(0) * Ku)` (x - 0 == x). Per (line, token): at least
    survivors - (occurrences that are not zero-index) of them must be zero-index sites."""
    if not surv: return 0
    r = man[n]; src = open(os.path.join(P, r['override_file'] if r.get('override') else r['file'])).read().split('\n')
    per = collections.Counter()
    for x in surv:
        mm = re.match(r"line (\d+): '( [-+] )' ->", x)
        if mm: per[(int(mm.group(1)), mm.group(2))] += 1
    lb = 0
    for (ln, tok), k in per.items():
        line = src[ln - 1]
        occ = line.count(tok); zero = sum(1 for z in ZERO.finditer(line) if z.group(0).startswith(tok))
        lb += max(0, k - (occ - zero))
    return lb
dead_hit = set(open(dead_f).read().split()) if os.path.exists(dead_f) else set()
SESS = 'tracksel-load/race/stunt/battle/menus breakpoint sessions'
rows = []
for n, p in prev.items():
    c, m = cov.get(n, {}), mut.get(n, {})
    de, dl = ent.get(n, 0), loopn.get(n, 0)
    real = int(p['diff_suite']) + int(p['diff_real_new']) + de + (dl if n in ml else 0)
    if real: evid = 'real'
    elif int(p['diff_perturbed']): evid = 'perturbed-real'
    elif int(p['diff_synthetic']): evid = 'synthetic'
    else: evid = 'none'
    if n in ml:     # loop-driven: coverage + mutation from the loopdiff harness
        L = LE = ml[n].get('lines', 0); LE = ml[n].get('lines_exec', L); BR = ml[n].get('br', 0); BC = ml[n].get('br_cov', BR)
        M, K, S, surv, note = ml[n]['mutants'], ml[n]['killed'], ml[n]['sites'], ml[n]['survived'], 'bounded loop harness (tools/loopdiff.c)'
        if dl and real == dl: evid = 'real (bounded loop)'
    else:
        L, LE, BR, BC = c.get('lines', 0), c.get('lines_exec', 0), 2 * c.get('branches', 0), c.get('br_cov', 0)
        M, K, S, surv, note = m.get('mutants', 0), m.get('killed', 0), m.get('sites_exec', 0), m.get('survived', []), m.get('note', '')
    EQ = equiv_lb(n, surv) if n not in ml else 0
    why = []
    ex = c.get('count', 0) > 0 or (n in ml and ml[n]['mutants'] >= 0 and dl > 0)
    if not ex: why.append('not executed')
    if evid == 'synthetic':
        if p['rom_refs'] == 'no-ref-found':
            why.append('synthetic args only (dead code: no ROM reference%s)' % ('; BUT entered in a session' if n in dead_hit else
                                                                                '; entry breakpoint never fired in 2 sessions'))
        else:
            why.append('synthetic args only (ROM-%s, but never entered in the 5 %s and reached by no root on 256+ dumps)'
                       % ('called' if p['rom_refs'] == 'called' else 'address-taken', SESS))
    if L and LE / L < 0.7: why.append('lines %d/%d' % (LE, L))
    if BR and BC / BR < 0.5: why.append('branch edges %d/%d' % (BC, BR))
    if M - EQ >= 3 and K / (M - EQ) < 0.6: why.append('kill %d/%d (%d equivalent excluded)' % (K, M - EQ, EQ))
    rows.append([n, p['addr'], p['size'], p['rom_refs'], 'yes' if ex else 'NO', evid, p['diff_suite'], p['diff_real_new'], de, dl,
                 p['diff_perturbed'], p['diff_synthetic'], p['lines_before'], '%d/%d' % (LE, L),
                 p['branch_edges_before'], '%d/%d' % (BC, BR), S, '%d/%d' % (K, M),
                 ('%.0f%%' % (100.0 * K / M)) if M else 'n/a', EQ, ('%.0f%%' % (100.0 * K / (M - EQ))) if M - EQ > 0 else 'n/a',
                 p['mutants_killed'] + ' (' + p['kill_rate'] + ')',
                 note, 'WEAK' if why else '', '; '.join(why), ' | '.join(surv[:4])])
hdr = ['name', 'addr', 'size', 'rom_refs', 'executed', 'evidence', 'diff_suite', 'diff_real_capture', 'diff_real_entry', 'diff_loop',
       'diff_perturbed', 'diff_synthetic', 'lines_before', 'lines_after', 'branch_edges_before', 'branch_edges_after',
       'mutant_sites_exec', 'mutants_killed', 'kill_rate', 'equiv_survivors_lb', 'kill_rate_nonequiv', 'pass1_sampled_kill', 'mutation_note', 'weak', 'weak_reason',
       'survivors(first 4)']
with open(out, 'w') as fo:
    fo.write('\t'.join(hdr) + '\n')
    for r in rows: fo.write('\t'.join(str(x) for x in r) + '\n')
import collections
ev = collections.Counter(r[5] for r in rows)
M = sum(int(r[17].split('/')[1]) for r in rows); K = sum(int(r[17].split('/')[0]) for r in rows)
EQT = sum(int(r[19]) for r in rows)
print('equivalent-by-construction survivors (lower bound): %d -> non-equivalent kill %d/%d (%.1f%%)' % (EQT, K, M - EQT, 100.0 * K / max(M - EQT, 1)))
print('functions %d; executed %d; evidence %s; weak %d; mutants %d/%d killed (%.1f%%)' % (
    len(rows), sum(1 for r in rows if r[4] == 'yes'), dict(ev), sum(1 for r in rows if r[23]), K, M, 100.0 * K / max(M, 1)))
