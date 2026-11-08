#!/usr/bin/env python3
"""Print the docs/062 sec. 7-11 tables from the current exports (report.json of
every venue/car, the resources meshes, fixtures/frame_validation.json).

  python3 doc062_tables.py [materials|aliases|props|sky|mips|all]

The tables in docs/062 are pasted from this output; regenerate after export_all.py.
"""
import glob, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import export_all, paths

ROOT = paths.ROOT
VENUES = [v[0] for v in export_all.VENUES] + [s[0] for s in export_all.STUNTS]


def rep(n):
    p = os.path.join(ROOT, 'assets', 'tracks', n, 'report.json')
    return json.load(open(p)) if os.path.exists(p) else None


def materials():
    print('| venue | tris | material records | alpha-blended tris | cut-out tris | tris with observed state | '
          'unobserved (venue default) | dumps observed |')
    print('|---|---|---|---|---|---|---|---|')
    for n in VENUES:
        r = rep(n)
        if not r:
            continue
        m = json.load(open(paths.mesh_path(n)))
        mats = m['materials']
        ts = m['triangles']
        blend = sum(1 for t in ts if mats[t['m']]['translucent'])
        cut = sum(1 for t in ts if not mats[t['m']]['translucent'] and mats[t['m']]['alpha_cutoff'] is not None
                  and mats[t['m']]['alpha_compare'] != 'none' or (mats[t['m']]['alpha_cutoff'] == 0.5 and
                                                                   not mats[t['m']]['translucent']))
        obs = sum(1 for t in ts if mats[t['m']].get('observed'))
        od = r.get('observation_dumps')
        print('| %s | %d | %d | %d | %d | %d | %d | %s |' % (n, len(ts), len(mats), blend, cut, obs, len(ts) - obs,
                                                           len(od) if od else '-'))


def aliases():
    print('| venue | groups (uv scroll / flipbook) | frame keys -> canonical | state PNGs | unused entries |')
    print('|---|---|---|---|---|')
    tot = 0
    for n in VENUES:
        p = paths.mesh_path(n).replace('_mesh.json', '_aliases.json')
        if not os.path.exists(p):
            continue
        a = json.load(open(p))
        g = a['groups'].values()
        us = sum(1 for x in g if x['kind'] == 'uv_scroll')
        names = sorted({x['name'] for x in g})
        keys = {k for x in g for k in x['keys'] if k}
        tot += len(a['aliases'])
        print('| %s | %d (%d / %d): %s | %d | %d | %d |' % (n, len(a['groups']), us, len(a['groups']) - us,
                                                         ', '.join(names), len(a['aliases']), len(keys),
                                                         len(a['report']['unused'])))
    g = json.load(open(os.path.join(paths.TEXTURES, 'aliases.json'))) if os.path.exists(
        os.path.join(paths.TEXTURES, 'aliases.json')) else {}
    print('\n`Resources/textures/aliases.json`: %d entries (merge of the venue files).' % len(g))


def props():
    print('| venue | resolved records -> tris | unresolved records (never drawn in an archived frame) |')
    print('|---|---|---|')
    for n in VENUES:
        r = rep(n)
        if not r:
            continue
        p = r['extras']['props']
        res = ', '.join('%s %d' % kv for kv in sorted(p['resolved_records'].items()))
        un = ', '.join('%s %d' % kv for kv in sorted(p['unresolved_records'].items()))
        print('| %s | %s -> %d | %s |' % (n, res or '-', p['triangles'], un or '-'))


def sky():
    print('| venue | sky object | drawn | tris | camera consensus | depth (test, write) |')
    print('|---|---|---|---|---|---|')
    for n in VENUES:
        r = rep(n)
        if not r:
            continue
        s = r['extras']['sky'] or {}
        if not s:
            print('| %s | (none in catalog) | - | - | - | - |' % n)
        for on, x in sorted(s.items()):
            z = '-'
            if os.path.exists(paths.mesh_path(n + '_sky')):
                m = json.load(open(paths.mesh_path(n + '_sky')))
                z = ', '.join(sorted({'%s/%s' % (mm['depth']['test'], mm['depth']['write'])
                                      for mm in m['materials']}))
            print('| %s | %s | %s | %s | %s | %s |' % (n, on, 'yes' if x.get('drawn', True) else 'no (not exported)',
                                                     x.get('tris', '-'), x.get('camera_consensus', '-'),
                                                     z if x.get('drawn', True) else '-'))


def mips():
    print('| asset | chains | mip tiles | halved | same size | shift-scaled | degenerate | median MAE vs box | '
          'control | Rice exact/crop mip tiles |')
    print('|---|---|---|---|---|---|---|---|---|---|')
    f = os.path.join(HERE, 'fixtures', 'mip_summary_last.json')     # written by test_content.py t_reextract
    allm = json.load(open(f)) if os.path.exists(f) else {}
    for n in VENUES + [c[0] for c in export_all.CARS]:
        s = allm.get(n)
        if not s:
            continue
        rc = s.get('rice') or {}
        print('| %s | %d | %d | %d | %d | %d | %d | %.2f | %.2f | %d |' % (
            n, s['chains'], s['mip_tiles'], s['halved'], s['same_size'], s.get('shift_scaled', 0),
            s.get('degenerate', 0), s['median_mae'] or 0, s['median_control'] or 0,
            rc.get('exact', 0) + rc.get('crop', 0)))


if __name__ == '__main__':
    what = sys.argv[1] if len(sys.argv) > 1 else 'all'
    for f in (materials, aliases, props, sky, mips):
        if what in ('all', f.__name__):
            print('\n### %s\n' % f.__name__)
            f()
