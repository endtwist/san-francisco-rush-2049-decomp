#!/usr/bin/env python3
"""Export a stunt arena / the obstacle course from a race-resident RDRAM dump
into the references/tracks-and-roads.md app + asset formats.

usage: export.py <rdram.bin> <ROM_ID> <name> [--rice <texture_dump dir>]...
  ROM_ID: STUNT1..STUNT4 | OBSTACLE1 (placement-table header name)
  name:   stunt1..stunt4 | obstacle1 (output stem; only these are accepted)

Writes (only paths owned by this task):
  tools/content/meshes/<name>_mesh.json (+ materials), tools/content/meshes/<name>_textures.json,
  Rush2049-Mac/Resources/textures/<KEY>.png (single resources folder),
  tools/content/meshes/<name>_{props,sky}_mesh.json + _textures.json, meshes/<name>_aliases.json
  assets/tracks/<name>/{<name>.glb, <name>_textures.json, <name>_branch_skipped.json,
                        textures/<name>_tex_<KEY>.png, report.json}
Untextured shade-only geometry (combiner reads no texel / G_TEXTURE off,
references/display-lists-and-textures.md) is kept with tex = "SHADE": a key with no manifest entry, which the
app loads as a texture-less group (vertex colour only) and the GLB as an
untextured material. Since references/display-lists-and-textures.md the pipeline is tools/content's
(dlwalk + rdp TMEM model); lib/ is kept only for the legacy unit tests.
"""
import json, os, sys
from collections import Counter
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'content'))     # references/display-lists-and-textures.md: one shared pipeline
from rdram import RDRAM
import track_mesh, texexport, glb

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
import paths
RES = paths.MESHES
ASSETS = os.path.join(ROOT, 'assets', 'tracks')
OWNED = {'stunt1': 'STUNT1', 'stunt2': 'STUNT2', 'stunt3': 'STUNT3', 'stunt4': 'STUNT4',
         'obstacle1': 'OBSTACLE1'}
LABEL = {'stunt1': 'Stunt 1', 'stunt2': 'Stunt 2', 'stunt3': 'Stunt 3', 'stunt4': 'Stunt 4',
         'obstacle1': 'Obstacle 1'}


def export(dump, track_id, name, rice_dirs=None, assets=None, app=True):
    if OWNED.get(name) != track_id:
        raise SystemExit('refusing: %s/%s is not an owned stunt/obstacle asset' % (name, track_id))
    import observe, venue_extras
    ram = RDRAM(dump)
    obs, props_map, odumps = observe.cached_observations(name, track_id, dump)
    ctx = track_mesh.context(ram, track_id)
    mesh, rep, skipped, textures = track_mesh.build(ram, LABEL[name], track_id, observations=obs, ctx=ctx)
    mesh['meta']['coordinate_system'] = 'x east, y up (ft), z north (left-handed as stored; references/tracks-and-roads.md Finding 6)'
    mesh['meta']['source'] = mesh['meta']['source'].replace(ram.path, os.path.relpath(ram.path, ROOT))
    adir = os.path.join(assets or ASSETS, name)
    rdir = paths.TEXTURES
    rice = None
    if rice_dirs:
        import rice_compare
        rice = rice_compare.MultiRice(rice_dirs)
    texexport.clean(os.path.join(adir, 'textures'), name + '_')
    if app:
        os.makedirs(RES, exist_ok=True)
        os.makedirs(rdir, exist_ok=True)
    man, mipman, rres, info = texexport.write(name, textures, mesh['triangles'], rdir if app else None, adir, rice, ram)
    hw = {}
    for k, e in man.items():
        if (e['w'], e['h']) != (e['tile_w'], e['tile_h']):
            uv = [q for t in mesh['triangles'] if t['tex'] == k for q in t['uv']]
            hw[k] = {'image': [e['w'], e['h']], 'tile': [e['tile_w'], e['tile_h']], 'foreign_texels': e.get('foreign_texels', 0),
                     'unknown_texels': e.get('unknown_texels', 0),
                     'uv_range_texels': [[min(q[0] for q in uv) / 32.0, max(q[0] for q in uv) / 32.0],
                                         [min(q[1] for q in uv) / 32.0, max(q[1] for q in uv) / 32.0]]}
    for t in mesh['triangles']:
        for k in ('tile', 'mips', 'flags'):
            t.pop(k, None)
    if app:
        json.dump(mesh, open(os.path.join(RES, '%s_mesh.json' % name), 'w'), separators=(',', ':'))
        json.dump(man, open(os.path.join(RES, '%s_textures.json' % name), 'w'), indent=1, sort_keys=True)
    else:
        json.dump(mesh, open(os.path.join(adir, '%s_mesh.json' % name), 'w'), separators=(',', ':'))
    json.dump(man, open(os.path.join(adir, '%s_textures.json' % name), 'w'), indent=1, sort_keys=True)
    json.dump(mipman, open(os.path.join(adir, '%s_mips.json' % name), 'w'), indent=1, sort_keys=True)
    json.dump(skipped, open(os.path.join(adir, '%s_branch_skipped.json' % name), 'w'), separators=(',', ':'))
    size = glb.write_glb(os.path.join(adir, '%s.glb' % name), mesh['triangles'], info, 0.3048, name,
                         materials=mesh['materials'])
    rep.update({'dump': os.path.relpath(dump, ROOT), 'track_id': track_id, 'textures_decoded': len(man),
                'mip_textures': len(mipman), 'glb_bytes': size, 'hw_dims': hw,
                'screen_index': '%02X' % ram.u32(0x801613AC),
                'bbox_ft': [[min(p[i] for t in mesh['triangles'] for p in t['p']) for i in range(3)],
                            [max(p[i] for t in mesh['triangles'] for p in t['p']) for i in range(3)]]})
    if rice:
        rep['rice'] = {'dirs': rice_dirs, 'dumps_indexed': rice.n_ci + rice.n_rgba, 'result': dict(rres),
                       'mips': dict(Counter(e['rice'].split(':')[0] for e in mipman.values()))}
    rep['observation_dumps'] = [os.path.relpath(p, ROOT) for p in odumps]
    rep['extras'] = venue_extras.write(name, LABEL[name], ram, ctx, obs, props_map, rice, app, RES, adir, ROOT)
    json.dump(rep, open(os.path.join(adir, 'report.json'), 'w'), indent=1, sort_keys=True)
    return mesh, man, rep


if __name__ == '__main__':
    a = sys.argv
    rice = [a[i + 1] for i, x in enumerate(a) if x == '--rice'] or None
    m, man, rep = export(a[1], a[2], a[3], rice)
    print(a[3], json.dumps({k: rep[k] for k in ('track_id', 'triangles', 'texture_keys', 'textures_decoded',
                                                'shade_tris', 'stale_tmem_tris', 'unresolved_tris',
                                                'branch_skipped_tris')}),
          'rice:', rep.get('rice', {}).get('result'), 'mips:', rep.get('rice', {}).get('mips'),
          'tex errors:', len(rep['texture_errors']), 'state-dep:', len(rep['state_dependence']['differing']))
