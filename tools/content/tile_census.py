#!/usr/bin/env python3
"""Census of multi-tile texturing across every venue, prop and car (docs/062 sec. 6).

For each archived race dump:
  frame:   replay both frame display lists (dlwalk, frame mode) and count, per
           drawn object (OBHD name, or '-' for frame-DL geometry), triangles
           sampled through a tile other than 0, and texture loads that are
           sampled through MORE THAN ONE (tile, palette) -- the wheel pattern.
  catalog: walk EVERY object stream of EVERY resident OBHD catalog (all LODs:
           venue pieces, shared props such as GOLDCOIN/CONE1/flags, car parts)
           in stream mode from the frame's state with an empty TMEM, and
           count the same, plus triangles that would need TMEM the stream
           did not load (texture inherited from the caller: car wheels/bodies).
usage: tile_census.py [--json out.json] [name ...]
"""
import json, os, sys
from collections import defaultdict
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from rdram import RDRAM
import dlwalk, locate, track_mesh, export_all


def dumps():
    out = [(n, d) for n, d, _ in export_all.VENUES + export_all.STUNTS]
    out += [(n, d) for n, d, _ in export_all.CARS]
    return out


def census(path):
    ram = RDRAM(path)
    objs = {}
    for b, n in locate.find_catalogs(ram, min_len=1):
        for nm, o in locate.read_obhd(ram, b, n).items():
            for li, l in enumerate(o['lods']):
                objs.setdefault(l['cmds'], (nm, li))
    res = {'frame': {}, 'catalog': {}}
    st0 = None
    for fi, (start, root) in enumerate(dlwalk.find_frame_starts(ram)):
        w = dlwalk.Walker(ram, frame=True)
        cur = ['-']

        def oc(wk, tgt, at):
            nonlocal st0
            if tgt in objs:
                cur[0] = '%s/LOD%d' % objs[tgt]
                if st0 is None:
                    st0 = wk.st.copy()
            return False
        w.on_call = oc
        per = defaultdict(lambda: {'tris': 0, 'tile_nz': 0, 'loads': defaultdict(set), 'tiles': set()})

        def emit(t):
            o = per[cur[0]]
            o['tris'] += 1
            if t.tex not in (None, dlwalk.SHADE):
                o['tiles'].add(t.tile)
                if t.tile != 0:
                    o['tile_nz'] += 1
                d = w.textures[t.tex]
                o['loads'][d.get('load_at')].add((d['tile'], d['pal'], t.tex))
        try:
            w.run(start, emit)
        except dlwalk.UnknownCommand as e:
            res['frame']['error%d' % fi] = str(e)
            continue
        for nm, o in per.items():
            multi = {a: sorted(v) for a, v in o['loads'].items() if a and len({(x[0], x[1]) for x in v}) > 1}
            if o['tile_nz'] or multi:
                r = res['frame'].setdefault(nm, {'tris': 0, 'tile_nz': 0, 'multi_loads': {}, 'tiles': []})
                r['tris'] = max(r['tris'], o['tris'])
                r['tile_nz'] = max(r['tile_nz'], o['tile_nz'])
                r['tiles'] = sorted(set(r['tiles']) | o['tiles'])
                r['multi_loads'].update({k: [list(x) for x in v] for k, v in multi.items()})
        res.setdefault('frame_tris', 0)
        res['frame_tris'] += sum(o['tris'] for o in per.values())
    if st0 is None:
        res['catalog_error'] = 'no object call in any frame DL'
        return res
    tot = {'streams': 0, 'tris': 0, 'tile_nz': 0, 'inherited_tmem_tris': 0, 'errors': 0}
    for cmds, (nm, li) in sorted(objs.items(), key=lambda kv: kv[1]):
        try:
            tris, w = track_mesh.walk_stream(ram, cmds, st0)
        except (dlwalk.UnknownCommand, Exception) as e:
            tot['errors'] += 1
            res['catalog']['%s/LOD%d' % (nm, li)] = {'error': str(e)[:160]}
            continue
        tot['streams'] += 1
        tot['tris'] += len(tris)
        nz = sum(1 for t in tris if t.tex not in (None, dlwalk.SHADE) and t.tile != 0)
        inh = sum(1 for t in tris if t.tex is None)
        tot['tile_nz'] += nz
        tot['inherited_tmem_tris'] += inh
        loads = defaultdict(set)
        for t in tris:
            if t.tex not in (None, dlwalk.SHADE):
                d = w.textures[t.tex]
                loads[d.get('load_at')].add((d['tile'], d['pal'], t.tex))
        multi = {a: [list(x) for x in sorted(v)] for a, v in loads.items() if a and len({(x[0], x[1]) for x in v}) > 1}
        if nz or multi or inh:
            res['catalog']['%s/LOD%d' % (nm, li)] = {'tris': len(tris), 'tile_nz': nz, 'inherited_tmem_tris': inh,
                                                     'multi_loads': multi,
                                                     'tiles': sorted({t.tile for t in tris if t.tex not in (None, dlwalk.SHADE)})}
    res['catalog_totals'] = tot
    return res


def main():
    a = sys.argv[1:]
    out = a[a.index('--json') + 1] if '--json' in a else None
    names = [x for x in a if not x.startswith('--') and x != out]
    allres = {}
    for n, d in dumps():
        if names and n not in names:
            continue
        if not os.path.exists(d):
            print('SKIP', n, d)
            continue
        r = census(d)
        allres[n] = r
        nzf = {k: v['tile_nz'] for k, v in r['frame'].items() if isinstance(v, dict)}
        nzc = {k: v.get('tile_nz') for k, v in r['catalog'].items() if v.get('tile_nz')}
        print(n, 'frame tris', r.get('frame_tris'), 'catalog', r.get('catalog_totals'), '| frame tile!=0:', nzf,
              '| catalog tile!=0:', nzc)
    if out:
        json.dump(allres, open(out, 'w'), indent=1, sort_keys=True)


if __name__ == '__main__':
    main()
