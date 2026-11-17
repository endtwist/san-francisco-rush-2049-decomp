#!/usr/bin/env python3
"""Per-venue extra outputs, shared by track_export.py and
tools/content_stunt/export.py:

  <name>_props_mesh.json + <name>_props_textures/   shared-catalog props at their
        placement records (coins, cones, flags, meters, weapon icons...)
  <name>_sky_mesh.json + <name>_sky_textures/       SKY* objects, camera-anchored
  <name>_aliases.json                               animated textures -> stable keys
All in the single resources folder tools/content/meshes (textures in
Resources/textures/<KEY>.png). Mesh files use the app venue schema
(SceneAssets.loadVenue("<name>_props") / ("<name>_sky") load them unchanged)
plus 'materials'/'m'. Assets: GLB + PNG under assets/tracks/<name>/{props,sky,anim}/.
"""
import json, os
import glb, texanim_alias, texexport, track_mesh


def strip(mesh):
    for t in mesh['triangles']:
        for k in ('tile', 'mips', 'flags'):
            t.pop(k, None)
    return mesh


def _write_mesh(sname, mesh, textures, ram, rice, app, res_root, sadir, scale, mirror, root):
    import paths
    rdir = paths.TEXTURES
    texexport.clean(os.path.join(sadir, 'textures'), sname + '_')
    texexport.clean(os.path.join(sadir, 'rgba'), sname + '_tex_')
    man, mipman, rres, info = texexport.write(sname, textures, mesh['triangles'], rdir if app else None, sadir,
                                              rice, ram, stage_rgba=None if app else os.path.join(sadir, 'rgba'))
    strip(mesh)
    mesh['meta']['source'] = mesh['meta']['source'].replace(ram.path, os.path.relpath(ram.path, root))
    if app:
        json.dump(mesh, open(os.path.join(res_root, sname + '_mesh.json'), 'w'), separators=(',', ':'))
        json.dump(man, open(os.path.join(res_root, sname + '_textures.json'), 'w'), indent=1, sort_keys=True)
    else:
        json.dump(mesh, open(os.path.join(sadir, sname + '_mesh.json'), 'w'), separators=(',', ':'))
    json.dump(man, open(os.path.join(sadir, sname + '_textures.json'), 'w'), indent=1, sort_keys=True)
    json.dump(mipman, open(os.path.join(sadir, sname + '_mips.json'), 'w'), indent=1, sort_keys=True)
    size = glb.write_glb(os.path.join(sadir, sname + '.glb'), mesh['triangles'], info, scale, sname, mirror=mirror,
                         materials=mesh['materials'])
    from collections import Counter
    return {'triangles': len(mesh['triangles']), 'textures': len(man), 'mip_textures': len(mipman),
            'glb_bytes': size, 'rice': dict(rres) if rice else None,
            'rice_mips': dict(Counter(e['rice'].split(':')[0] for e in mipman.values())) if rice else None}


def _remove(sname, app, res_root, sadir):
    for p in (os.path.join(res_root, sname + '_mesh.json'), os.path.join(res_root, sname + '_textures.json')):
        if app and os.path.exists(p):
            os.remove(p)
    if os.path.isdir(sadir):                 # stale GLB/PNGs of an earlier export
        import shutil
        shutil.rmtree(sadir)


def write(name, label, ram, ctx, obs, props_map, rice, app, res_root, adir, root, mirror=(1, 1, -1)):
    props, sky, rep, textures = track_mesh.build_extras(ram, label, ctx, obs, props_map)
    out = {'props': rep['props'], 'sky': rep['sky']}
    for suffix, mesh in (('props', props), ('sky', sky)):
        sname = '%s_%s' % (name, suffix)
        sadir = os.path.join(adir, suffix)
        if mesh and mesh['triangles']:
            out[suffix + '_export'] = _write_mesh(sname, mesh, textures, ram, rice, app, res_root, sadir,
                                                  0.3048, mirror, root)
        else:
            _remove(sname, app, res_root, sadir)
            out[suffix + '_export'] = None
    # animated textures: every stream the venue + extras exports walked, from the same state
    streams = [(nm, c, ctx['st0'], True) for c, nm in ctx['streams'].items()] + ctx.get('extra_streams', [])
    aliases, groups, atex, arep = texanim_alias.build(ram, streams)
    ad = os.path.join(adir, 'anim')
    texexport.clean(ad, name + '_anim_')
    keys = sorted({k for g in groups.values() for k in g['keys'] if k})
    if keys:
        os.makedirs(ad, exist_ok=True)
    import paths
    for k in keys:
        d = atex[k]
        png = glb.png_bytes(d['rgba'], d['w'], d['h'])
        open(os.path.join(ad, '%s_anim_%s.png' % (name, k)), 'wb').write(png)
        if app:
            # every animation state is a resources texture too: <KEY>.png wins over the alias in the
            # renderer (RHLETextureCache: PNG -> alias -> TMEM), so the default render is the exact frame
            tp = paths.tex_png(k)
            if not os.path.exists(tp):
                open(tp, 'wb').write(png)
    doc = {'note': 'references/display-lists-and-textures.md: animated textures. aliases maps every animation-state key to the group\'s '
                   'canonical key (state 0); a texture pack overrides <canonical>.png for all states. uv_scroll '
                   'groups keep one key (the scroll moves the tile origin, not the TMEM image): the renderer '
                   'animates the UV origin with the listed step/period.',
           'aliases': dict(sorted(aliases.items())), 'groups': dict(sorted(groups.items())), 'report': arep}
    json.dump(doc, open(os.path.join(adir, '%s_aliases.json' % name), 'w'), indent=1, sort_keys=True)
    if app:
        json.dump(doc, open(os.path.join(res_root, '%s_aliases.json' % name), 'w'), indent=1, sort_keys=True)
    out['aliases'] = {'groups': len(groups), 'aliases': len(aliases), 'state_keys': len(keys),
                      'unused': len(arep['unused'])}
    return out


def write_global_aliases(res_meshes=None, textures=None):
    """Merge every venue's <name>_aliases.json into Resources/textures/aliases.json,
    the renderer's many-keys -> one-asset table (references/display-lists-and-textures.md:
    {"KEY": "CANONICALKEY"}). -> (aliases, conflicts)."""
    import glob, paths
    res_meshes = res_meshes or paths.MESHES
    textures = textures or paths.TEXTURES
    merged, conflicts = {}, []
    for f in sorted(glob.glob(os.path.join(res_meshes, '*_aliases.json'))):
        for k, v in json.load(open(f))['aliases'].items():
            if merged.get(k, v) != v:
                conflicts.append([k, merged[k], v, os.path.basename(f)])
            merged.setdefault(k, v)
    tmp = os.path.join(textures, '.aliases.json.%d' % os.getpid())
    json.dump(dict(sorted(merged.items())), open(tmp, 'w'), indent=1)
    os.replace(tmp, os.path.join(textures, 'aliases.json'))
    return merged, conflicts
