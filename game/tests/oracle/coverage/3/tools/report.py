#!/usr/bin/env python3
"""report.py — coverage/3 per-function / per-group tables from the coverage
runs (cov.py before/after) and the executed-line mutation pass (mutate3.py).

  report.py COV_BEFORE.json COV_AFTER.json MUT.json
writes reports/functions.tsv, reports/groups.tsv, reports/<subsystem>.tsv,
reports/weak.tsv and prints the markdown summary tables (pasted into REPORT.md).
"""
import json, os, sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
C3 = os.path.abspath(os.path.join(HERE, '..'))
R = os.path.join(C3, 'reports')
GROUPS = ['physics', 'frontend', 'objects', 'camera', 'track', 'input', 'inflate', 'effects', 'hud', 'battle']
FINDINGS = {'sound_node_state_assign', 'scene_node_flags_get', 'scene_node_model_id_set', 'func_800D18C8'}
UNREACH = {
    'voices_shutdown': 'single-threaded oracle cannot run it: voices_stop_all sets 0x8011028C=1 and only the audio thread clears it; the ROM then spins forever (REF budget exhausted; the port would hang the same way)',
    'profile_progress_erase': 'object pool 0x8013F1F8 empty in every dump; on synthetic objects the ROM reaches the async loader drone_set_catchup / OS thread dispatch (eret) or null slot chains',
    'ghost_slot_bind_back_select': 'object pool 0x8013F1F8 empty in every dump; on synthetic objects the ROM reaches OS thread dispatch (eret) via drone_set_catchup/ghost_entry_images_release or null slot chains',
    'tex_image_load_emit': 'FINDING (cases_findings.txt): reads uninitialized mode when type is not 0/2/3/4/5; REF==CAND only at -O0',
}


def case_counts():
    cnt = defaultdict(lambda: defaultdict(int))
    for fn, kind in (('cases_real.txt', 'real'), ('cases_direct.txt', 'direct'), ('cases_oracle3.txt', 'o3'), ('cases_pregs.txt', 'pregs'), ('cases_synth.txt', 'synth')):
        for l in open(os.path.join(C3, fn)):
            if l.strip() and not l.startswith('#'):
                f = l.split()
                k = kind
                if kind == 'o3':
                    k = 'perturbed' if 'poke=' in l else 'ipa_direct'
                cnt[f[1]][k] += 1
    std = os.path.join(C3, '../../test/cases.txt')
    for l in open(std):
        if l.strip() and not l.startswith('#'):
            cnt[l.split()[1]]['std'] += 1
    return cnt


def reason(n, a, m):
    if n in FINDINGS:
        return 'FINDING: ROM at this address is an empty stub (jr ra; nop) but the port has a body (wrong address/lock)'
    if n in UNREACH:
        return UNREACH[n]
    if not a['executed']:
        return 'unexecuted'
    return ''


def main():
    b = json.load(open(sys.argv[1])); a = json.load(open(sys.argv[2])); mu = json.load(open(sys.argv[3]))
    cnt = case_counts()
    rows = []
    for n in sorted(a, key=lambda n: (a[n]['subsystem'], n)):
        x, y, m = b[n], a[n], mu.get(n, {})
        c = cnt[n]
        kr = (m.get('killed', 0) / m['mutants']) if m.get('mutants') else None
        cov = len(y['executed']) / y['coverable'] if y['coverable'] else 0
        weak = []
        if not y['executed']:
            weak.append('unexecuted')
        else:
            if cov < 0.5:
                weak.append('lines<50%')
            if kr is not None and kr < 0.5:
                weak.append('kill<50%')
            if m.get('mutants', 0) == 0:
                weak.append('no mutable site on executed lines')
        rows.append({'name': n, 'subsystem': y['subsystem'], 'verdict_before': x['verdict'], 'verdict': y['verdict'],
                     'diffs': '%d/%d' % (y['diff_pass'], y['diff_total']), 'invalid': y['invalid'],
                     'cases_std': c['std'], 'cases_real': c['real'], 'cases_direct': c['direct'],
                     'cases_perturbed': c['perturbed'], 'cases_ipa_direct': c['ipa_direct'], 'cases_pregs': c['pregs'], 'cases_synth': c['synth'],
                     'lines_before': len(x['executed']), 'lines_after': len(y['executed']), 'coverable': y['coverable'],
                     'mutants': m.get('mutants', 0), 'killed': m.get('killed', 0),
                     'kill_rate': '' if kr is None else '%.0f%%' % (100 * kr),
                     'survivors': ' | '.join(l for l in m.get('log', []) if 'SURVIVED' in l)[:600],
                     'weak': ','.join(weak), 'note': reason(n, y, m)})
    keys = list(rows[0].keys())
    with open(os.path.join(R, 'functions.tsv'), 'w') as f:
        f.write('\t'.join(keys) + '\n')
        for r in rows:
            f.write('\t'.join(str(r[k]) for k in keys) + '\n')
    for g in GROUPS:
        with open(os.path.join(R, 'group_%s.tsv' % g), 'w') as f:
            f.write('\t'.join(keys) + '\n')
            for r in rows:
                if r['subsystem'] == g:
                    f.write('\t'.join(str(r[k]) for k in keys) + '\n')
    with open(os.path.join(R, 'weak.tsv'), 'w') as f:
        f.write('name\tsubsystem\tweak\tlines\tcoverable\tkill\tnote\n')
        for r in rows:
            if r['weak'] or r['note']:
                f.write('%s\t%s\t%s\t%d\t%d\t%s\t%s\n' % (r['name'], r['subsystem'], r['weak'], r['lines_after'],
                                                       r['coverable'], r['kill_rate'], r['note']))
    # group summary
    print('| subsystem | fns | executed before -> after | oracle PASS after | lines executed before -> after | mutants killed (executed lines) |')
    print('|---|---|---|---|---|---|')
    tot = defaultdict(int)
    gl = []
    for g in GROUPS:
        rs = [r for r in rows if r['subsystem'] == g]
        e0 = sum(1 for r in rs if r['lines_before']); e1 = sum(1 for r in rs if r['lines_after'] and r['name'] not in FINDINGS)
        ps = sum(1 for r in rs if r['verdict'] == 'PASS')
        l0 = sum(r['lines_before'] for r in rs); l1 = sum(r['lines_after'] for r in rs); cv = sum(r['coverable'] for r in rs)
        mm = sum(r['mutants'] for r in rs); kk = sum(r['killed'] for r in rs)
        for k, v in (('fns', len(rs)), ('e0', e0), ('e1', e1), ('ps', ps), ('l0', l0), ('l1', l1), ('cv', cv), ('mm', mm), ('kk', kk)):
            tot[k] += v
        line = '| %s | %d | %d -> %d | %d | %d -> %d of %d (%.0f%% -> %.0f%%) | %d/%d (%.0f%%) |' % (
            g, len(rs), e0, e1, ps, l0, l1, cv, 100.0 * l0 / max(cv, 1), 100.0 * l1 / max(cv, 1), kk, mm, 100.0 * kk / max(mm, 1))
        print(line); gl.append(line)
    print('| **total** | %d | %d -> %d | %d | %d -> %d of %d (%.0f%% -> %.0f%%) | %d/%d (%.0f%%) |' % (
        tot['fns'], tot['e0'], tot['e1'], tot['ps'], tot['l0'], tot['l1'], tot['cv'], 100.0 * tot['l0'] / tot['cv'],
        100.0 * tot['l1'] / tot['cv'], tot['kk'], tot['mm'], 100.0 * tot['kk'] / max(tot['mm'], 1)))
    with open(os.path.join(R, 'groups.tsv'), 'w') as f:
        f.write('subsystem\tline\n' + '\n'.join(gl) + '\n')


if __name__ == '__main__':
    main()
