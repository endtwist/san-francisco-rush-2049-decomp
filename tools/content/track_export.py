#!/usr/bin/env python3
"""Export one track from a race-resident RDRAM dump into the app + asset formats.

usage: track_export.py <rdram.bin> <TRACK_ID> <name> [--rice <texture_dump/Rush 2049 dir>] [--no-app]
  TRACK_ID: ROM track id (TRACK1..6, DM1..8) -> finds the placement table header
  name:     output stem, e.g. track2 / battle3

Writes (the app's single resources folder, Rush2049-Mac/Resources/README.md):
  Rush2049-Mac/Resources/meshes/<name>_mesh.json        app TrackMeshData JSON (+ materials, docs/062 sec. 7)
  Rush2049-Mac/Resources/meshes/<name>_textures.json    {KEY: {png: textures/<KEY>.png, w, h, cms, cmt, ...}}
  Rush2049-Mac/Resources/textures/<KEY>.png
  Rush2049-Mac/Resources/meshes/<name>_{props,sky}_mesh.json + _textures.json, <name>_aliases.json
  assets/tracks/<name>/textures/<name>_tex_<KEY>.png
  assets/tracks/<name>/<name>.glb                                   (metres, Y-up)
  assets/tracks/<name>/report.json                                  extraction + validation report
Unique file stems matter: SwiftPM .process flattens resource dirs, so a second
textures.json would collide with track1_textures/textures.json.
"""
import json, os, sys, hashlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdram import RDRAM
import track_mesh, texexport, glb
from collections import Counter

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
import paths
RES = paths.MESHES
ASSETS = os.path.join(ROOT, 'assets', 'tracks')
OWNED_NAMES = tuple('track%d' % i for i in range(1, 7)) + tuple('battle%d' % i for i in range(1, 9))
LABEL = dict([('track%d' % i, 'Track %d' % i) for i in range(1, 7)] + [('battle%d' % i, 'BATTLE%d' % i) for i in range(1, 9)])


def export(dump, track_id, name, rice_dir=None, app=True):
    if app and name not in OWNED_NAMES:
        raise SystemExit('refusing to write app resources for %s (not an owned name)' % name)
    import observe, venue_extras
    ram = RDRAM(dump)
    obs, props_map, odumps = observe.cached_observations(name, track_id, dump)
    ctx = track_mesh.context(ram, track_id)
    mesh, rep, skipped, textures = track_mesh.build(ram, LABEL.get(name, name), track_id, observations=obs, ctx=ctx)
    adir = os.path.join(ASSETS, name)
    rdir = paths.TEXTURES
    rice = None
    if rice_dir:
        import rice_compare
        rice = rice_compare.MultiRice(rice_dir if isinstance(rice_dir, (list, tuple)) else [rice_dir])
    texexport.clean(os.path.join(adir, 'textures'), name + '_')
    texexport.clean(os.path.join(adir, 'rgba'), name + '_tex_')
    if app:
        os.makedirs(RES, exist_ok=True)
        os.makedirs(rdir, exist_ok=True)
    man, mipman, rres, info = texexport.write(name, textures, mesh['triangles'], rdir if app else None, adir,
                                              rice, ram, stage_rgba=None if app else os.path.join(adir, 'rgba'))
    for t in mesh['triangles']:
        for k in ('tile', 'mips', 'flags'):
            t.pop(k, None)
    mesh['meta']['source'] = mesh['meta']['source'].replace(ram.path, os.path.relpath(ram.path, ROOT))
    if not app:
        json.dump(mesh, open(os.path.join(adir, '%s_mesh.json' % name), 'w'), separators=(',', ':'))
    if app:
        json.dump(mesh, open(os.path.join(RES, '%s_mesh.json' % name), 'w'), separators=(',', ':'))
        json.dump(man, open(os.path.join(RES, '%s_textures.json' % name), 'w'), indent=1, sort_keys=True)
    json.dump(man, open(os.path.join(adir, '%s_textures.json' % name), 'w'), indent=1, sort_keys=True)
    json.dump(mipman, open(os.path.join(adir, '%s_mips.json' % name), 'w'), indent=1, sort_keys=True)
    json.dump(skipped, open(os.path.join(adir, '%s_branch_skipped.json' % name), 'w'), separators=(',', ':'))
    size = glb.write_glb(os.path.join(adir, '%s.glb' % name), mesh['triangles'], info, 0.3048, name,
                         materials=mesh['materials'])
    rep.update({'dump': os.path.relpath(dump, ROOT), 'track_id': track_id, 'textures_decoded': len(man),
                'mip_textures': len(mipman), 'glb_bytes': size,
                'bbox_ft': [[min(p[i] for t in mesh['triangles'] for p in t['p']) for i in range(3)],
                            [max(p[i] for t in mesh['triangles'] for p in t['p']) for i in range(3)]]})
    if rice:
        rep['rice'] = {'dirs': rice_dir, 'dumps_indexed': rice.n_ci + rice.n_rgba, 'result': dict(rres),
                       'mips': dict(Counter(e['rice'].split(':')[0] for e in mipman.values()))}
    rep['observation_dumps'] = [os.path.relpath(p, ROOT) for p in odumps]
    rep['extras'] = venue_extras.write(name, LABEL.get(name, name), ram, ctx, obs, props_map, rice, app, RES, adir,
                                       ROOT)
    json.dump(rep, open(os.path.join(adir, 'report.json'), 'w'), indent=1, sort_keys=True)
    return mesh, man, rep


if __name__ == '__main__':
    a = sys.argv
    rice = [a[i + 1] for i, x in enumerate(a) if x == '--rice'] or None
    m, man, rep = export(a[1], a[2], a[3], rice, app='--no-app' not in a)
    print(json.dumps({k: rep[k] for k in ('track_id', 'triangles', 'texture_keys', 'textures_decoded', 'shade_tris',
                                          'stale_tmem_tris', 'unresolved_tris', 'branch_skipped_tris')}),
          'rice:', rep.get('rice', {}).get('result'), 'mips:', rep.get('rice', {}).get('mips'),
          'tex errors:', len(rep['texture_errors']), 'state-dep:', len(rep['state_dependence']['differing']))
