#!/usr/bin/env python3
"""Regenerate every extracted asset with the references/display-lists-and-textures.md TMEM pipeline.

usage: export_all.py [--scratch DIR] [--only name[,name]] [-j N]
  default: writes app resources (Rush2049-Mac/Resources: textures/, textures/aliases.json; meshes -> tools/content/meshes/) + assets/
  --scratch DIR: assets-style output under DIR only (no app writes) for review.
Sources: the archived dumps in dumps/ (m64-content, m64ctl, m64-stunt) and the
Rice texture dumps archived under dumps/content/rice (paths.py; /tmp session dirs only as fallback). Prints one summary line per asset and writes export_summary.json (tools/content/fixtures, or the scratch dir).
"""
import json, os, sys, time
from concurrent.futures import ProcessPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE)
D = os.path.join(ROOT, 'dumps', 'm64-content')
SD = os.path.join(ROOT, 'dumps', 'm64-stunt')
CTL = os.path.join(ROOT, 'dumps', 'm64ctl')
from paths import RICE_USER, RICE_CONTENT, RICE_STUNT   # archived under dumps/content (paths.py)

VENUES = ([('track1', os.path.join(CTL, 'rdram_race2_true.bin'), 'TRACK1'),
           ('track4', os.path.join(CTL, 'rdram_T4.bin'), 'TRACK4')]
          + [('track%d' % i, os.path.join(D, 'track%d_race.bin' % i), 'TRACK%d' % i) for i in (2, 3, 5, 6)]
          + [('battle%d' % i, os.path.join(D, 'battle%d_race.bin' % i), 'DM%d' % i) for i in range(1, 9)])
STUNTS = [(n, os.path.join(SD, '%s_t08.bin' % n), n.upper()) for n in ('stunt1', 'stunt2', 'stunt3', 'stunt4', 'obstacle1')]
CARS = [('car_%02d' % i, os.path.join(D, 'car_%02d_race.bin' % i), i) for i in range(13)]


def rice_dirs(name):
    out = [d for d in (RICE_USER, RICE_CONTENT) if os.path.isdir(d)]
    for suf in ('', '_b'):
        p = os.path.join(RICE_STUNT, name + suf)
        if os.path.isdir(p):
            out.append(p)
    return out


def one(job):
    kind, name, dump, ident, scratch = job
    t0 = time.time()
    if kind == 'car':
        import car_export
        if scratch:
            car_export.ASSETS = os.path.join(scratch, 'cars')
        mesh, man, rep = car_export.export(dump, ident, rice_dirs(name), app=not scratch)
        s = {'triangles': rep['triangles'], 'textures': rep['textures'], 'rice': rep.get('rice'),
             'rice_mips': rep.get('rice_mips'), 'tile_use': rep['tile_use'], 'shade': rep['shade_tris'],
             'stale': rep['stale_tmem_tris'], 'failures': len(rep['texture_failures'])}
    elif kind == 'venue':
        import track_export
        if scratch:
            track_export.ASSETS = os.path.join(scratch, 'tracks')
        mesh, man, rep = track_export.export(dump, ident, name, rice_dirs(name), app=not scratch and name in track_export.OWNED_NAMES)
        s = venue_summary(rep, man)
    else:
        sys.path.insert(0, os.path.join(HERE, '..', 'content_stunt'))
        import importlib.util
        spec = importlib.util.spec_from_file_location('stunt_export', os.path.join(HERE, '..', 'content_stunt', 'export.py'))
        se = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(se)
        mesh, man, rep = se.export(dump, ident, name, rice_dirs(name),
                                   assets=os.path.join(scratch, 'tracks') if scratch else None, app=not scratch)
        s = venue_summary(rep, man)
    s['secs'] = round(time.time() - t0, 1)
    return name, s


def venue_summary(rep, man):
    objs = rep['objects']
    return {'triangles': rep['triangles'], 'textures': rep['textures_decoded'], 'shade': rep['shade_tris'],
            'stale': rep['stale_tmem_tris'], 'skipped': rep['branch_skipped_tris'],
            'rice': rep.get('rice', {}).get('result'), 'rice_mips': rep.get('rice', {}).get('mips'),
            'state_dependent': rep['state_dependence']['differing'],
            'nonzero_tile_objects': {n: o['tiles'] for n, o in objs.items() if any(t != 0 for t in o['tiles'])},
            'multi_texture_loads': {n: o['multi_texture_loads'] for n, o in objs.items() if o['multi_texture_loads']},
            'period_beyond_tile': {k: [e['w'], e['h'], e['tile_w'], e['tile_h'], e.get('foreign_texels', 0),
                                       e.get('unknown_texels', 0)]
                                   for k, e in man.items() if (e['w'], e['h']) != (e['tile_w'], e['tile_h'])},
            'texture_errors': rep['texture_errors']}


def main():
    a = sys.argv[1:]
    scratch = a[a.index('--scratch') + 1] if '--scratch' in a else None
    only = set(a[a.index('--only') + 1].split(',')) if '--only' in a else None
    nj = int(a[a.index('-j') + 1]) if '-j' in a else 6
    jobs = [('venue',) + v + (scratch,) for v in VENUES] + [('stunt',) + v + (scratch,) for v in STUNTS] + \
           [('car',) + c + (scratch,) for c in CARS]
    if only:
        jobs = [j for j in jobs if j[1] in only]
    out = {}
    with ProcessPoolExecutor(nj) as ex:
        for name, s in ex.map(one, sorted(jobs, key=lambda j: j[1] not in ('track6', 'track1', 'track4', 'track3'))):
            out[name] = s
            print(name, json.dumps({k: s[k] for k in ('triangles', 'textures', 'shade', 'stale', 'rice', 'rice_mips', 'secs')}))
    if not scratch:
        import venue_extras
        al, conf = venue_extras.write_global_aliases()
        print('textures/aliases.json: %d frame keys -> canonical, %d conflicts' % (len(al), len(conf)))
    base = scratch or os.path.join(HERE, 'fixtures')
    path = os.path.join(base, 'export_summary.json')
    if only and os.path.exists(path):
        prev = json.load(open(path))
        prev.update(out)
        out = prev
    json.dump(out, open(path, 'w'), indent=1, sort_keys=True)


if __name__ == '__main__':
    main()
