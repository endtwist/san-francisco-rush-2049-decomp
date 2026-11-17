#!/usr/bin/env python3
"""Extract a car's RACE model from a race-resident RDRAM dump.

Sources (all runtime data, nothing hand-placed):
  * per-car catalog CAR<n>FRAME1 / CAR<n>HOOD / CAR<n>SHEEN (88-byte OBHD
    entries, LOD0 at +0x20); n = car index + 1 (CAR1 = FORMULA 1 ... CAR13 =
    PANTHER; ids at 0x8011F9F4, names at 0x8011FA5C in the track2 dump).
  * the frame display list: the car draw is
        [FD10 <tlut> ... F0] (paint palette) FA prim  DE CAR<n>FRAME1
        ... texgen setup  DE CAR<n>SHEEN ...
        DA push-mul <wheel mtx>  DE WHEELWHEEL1_LOD   (x4)
    The wheel matrices are pushed ON TOP of the body matrix, so
    inv(MV_body) . MV_wheel is the wheel's placement in car-local units.
Output mesh (app car format, like car_mesh.json): car-local 1/16 ft, nose +z.
  body = FRAME1 LOD0 (textured with the frame-DL palette)
  wheels = WHEELWHEEL1_LOD LOD0 x4 transformed by the dumped relative matrices
           (spin angle + suspension travel are the dump's runtime state)
SHEEN (environment-map overlay; vertex 'colours' are normals for texgen) and
HOOD (not drawn in race frames observed) are exported as separate parts.
Textures: every part is walked by dlwalk from the RDP state
snapshot taken when the frame DL calls it, so a triangle gets the tile the
RDP samples (G_TEXTURE tile/level, tile descriptor, emulated TMEM, palette).
The wheel stream draws the hubcap with tile 0 (palette 0) and the 96 tread
triangles with tile 2 (32x8 CI4, palette 1) of the SAME texture load.
"""
import re
import dlwalk, framedl, locate

CAR_NAMES = ['FORMULA 1', '8-BALL', 'ROCKET ZX', 'MAGNUM', 'SUPER GT', 'BRUISER', 'LOCUST LX',
             'GX-2', 'MINI XS', 'VENOM', 'CRUSHER', 'EURO LX', 'PANTHER']


def read_car_names(ram):
    """Read the 13 names from RDRAM (they follow 'CAR13\\0') -- used to check CAR_NAMES."""
    i = ram.d.find(b'CAR13\x00\x00\x00')
    if i < 0:
        return None
    a = 0x80000000 + i + 8
    out = []
    while len(out) < 13:
        s = ram.d[a - 0x80000000:].split(b'\0')[0]
        out.append(s.decode())
        a += len(s)
        while ram.d[a - 0x80000000] == 0:
            a += 1
    return out


def all_objects(ram):
    objs, names = {}, {}
    for b, n in locate.find_catalogs(ram, min_len=1):
        for nm, o in locate.read_obhd(ram, b, n).items():
            names[nm] = o
            for li, l in enumerate(o['lods']):
                objs[l['cmds']] = (nm, li)
    return objs, names


def inv4(m):
    # affine inverse (rows: 3x3 rotation/scale + translation row 3)
    import copy
    a = [row[:3] for row in m[:3]]
    det = (a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1]) - a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0])
           + a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]))
    ia = [[(a[(j + 1) % 3][(i + 1) % 3] * a[(j + 2) % 3][(i + 2) % 3] - a[(j + 1) % 3][(i + 2) % 3] * a[(j + 2) % 3][(i + 1) % 3]) / det
           for j in range(3)] for i in range(3)]
    t = m[3][:3]
    it = [-sum(t[k] * ia[k][j] for k in range(3)) for j in range(3)]
    return [ia[0] + [0.0], ia[1] + [0.0], ia[2] + [0.0], it + [1.0]]


def frame_draws(ram, objs):
    """Replay each frame DL (dlwalk, frame mode) and record every call into a
    known object stream: dict(target, name, lod, mv, state (RDPState copy at
    the call), at). The RDP state at the call is what the object inherits:
    the paint TLUT and the wheel texture are loaded by the frame DL itself."""
    out = []
    for start, root in dlwalk.find_frame_starts(ram):
        w = dlwalk.Walker(ram, frame=True)
        draws = []

        def oc(wk, tgt, at):
            if tgt in objs:
                draws.append({'target': tgt, 'name': objs[tgt][0], 'lod': objs[tgt][1],
                              'mv': [r[:] for r in wk.mv] if wk.mv else None, 'state': wk.st.copy(), 'at': at,
                              'proj': [r[:] for r in wk.proj] if wk.proj else None, 'lights': dict(wk.lights)})
            return False                # descend: the object's own state changes carry on
        w.on_call = oc
        try:
            w.run(start, lambda t: None)
        except dlwalk.UnknownCommand:
            continue
        out.append((start, root, draws))
    return out


def find_car_draw(ram, n, objs, with_sheen=False):
    """-> (body_draw, [wheel_draws], frame start[, sheen_draw]) from whichever
    frame DL draws CAR<n>FRAME1. sheen_draw = the CAR<n>SHEEN call that follows
    the body (texgen environment map, references/display-lists-and-textures.md) or None."""
    want = 'CAR%dFRAME1' % n
    for start, root, dr in frame_draws(ram, objs):
        for i, d in enumerate(dr):
            if d['name'] == want:
                wheels, sheen = [], None
                for e in dr[i + 1:i + 12]:
                    nm = e['name']
                    if nm.startswith('WHEEL'):
                        wheels.append(e)
                    elif nm == 'CAR%dSHEEN' % n and sheen is None and not wheels:
                        sheen = e
                    elif nm.startswith('CAR') and not nm.startswith('CAR%dS' % n) and not nm.startswith('CAR%dH' % n):
                        break
                    if len(wheels) == 4:
                        break
                return (d, wheels, start, sheen) if with_sheen else (d, wheels, start)
    return (None, [], None, None) if with_sheen else (None, [], None)


def xform(v, m):
    x, y, z = v
    return [x * m[0][c] + y * m[1][c] + z * m[2][c] + m[3][c] for c in range(3)]


def walk_part(ram, cmds, state):
    """Walk one object stream (stream mode) from the RDP state inherited at its call."""
    w = dlwalk.Walker(ram, state=state.copy())
    tris = []
    w.run(cmds, tris.append)
    return tris, w


def tri_rec(t, part, xf=None, mats=None):
    r = {'p': [xform(v[:3], xf) if xf else list(v[:3]) for v in t.v], 'c': [list(v[5]) for v in t.v],
         'uv': [dlwalk.apply_uv(v, t.uvx) for v in t.v], 'tex': t.tex or '', 'part': part,
         'tile': t.tile, 'flags': sorted(t.flags), 'mips': t.mips}
    if mats is not None:
        r['m'] = mats.get(t.tex or '', t.rs)
    return r


def s8(b):
    return b - 256 if b > 127 else b


def light_dir(raw):
    """Light/LookAt struct (gbi.h Light_t: col[3], pad, colc[3], pad, dir[3] s8, pad) -> dir."""
    return [s8(b) for b in raw[8:11]] if raw and len(raw) >= 11 else None


def extract(ram, n):
    objs, names = all_objects(ram)
    body_nm = 'CAR%dFRAME1' % n
    if body_nm not in names:
        raise RuntimeError('%s not resident in this dump' % body_nm)
    import material
    mats = material.Table()
    body, wheels, root, sheen_draw = find_car_draw(ram, n, objs, with_sheen=True)
    if body is None:
        raise RuntimeError('%s is resident but not drawn in either frame DL' % body_nm)
    if len(wheels) != 4:
        raise RuntimeError('%s: found %d wheel draws after the body (need 4)' % (body_nm, len(wheels)))
    lod = body['lod']
    textures, fails = {}, {}
    tris = []
    btris, bw = walk_part(ram, names[body_nm]['cmds'], body['state'])
    textures.update(bw.textures)
    fails.update(bw.tex_errors)
    for t in btris:
        tris.append(tri_rec(t, 'body', mats=mats))
    binv = inv4(body['mv'])
    wheel_rel = []
    for wd in wheels:
        rel = framedl.mul(wd['mv'], binv)
        wt, ww = walk_part(ram, wd['target'], wd['state'])
        textures.update(ww.textures)
        fails.update(ww.tex_errors)
        wheel_rel.append({'object': wd['name'], 'lod': wd['lod'], 'rel': rel,
                          'tex': sorted({t.tex for t in wt if t.tex not in (None, dlwalk.SHADE)}),
                          'tiles': sorted({t.tile for t in wt if t.tex not in (None, dlwalk.SHADE)})})
        for t in wt:
            tris.append(tri_rec(t, 'wheel', rel, mats=mats))
    parts = {}
    sheen = None
    for pn in ('SHEEN', 'HOOD'):
        nm = 'CAR%d%s' % (n, pn)
        if nm in names:
            # SHEEN: walked from the state of its OWN frame-DL call (texgen setup,
            # environment texture, decal/translucent render mode, references/display-lists-and-textures.md).
            # HOOD is not drawn in the race frames observed: walked from the body's state.
            src = sheen_draw if (pn == 'SHEEN' and sheen_draw is not None) else body
            pt, pw = walk_part(ram, names[nm]['cmds'], src['state'])
            if pn == 'SHEEN':
                textures.update(pw.textures)
                fails.update(pw.tex_errors)
            parts[pn.lower()] = [{'p': [list(v[:3]) for v in t.v], 'c': [list(v[5]) for v in t.v],
                                  'uv': [[v[3], v[4]] for v in t.v], 'tex': t.tex or '',
                                  'flags': sorted(t.flags)} for t in pt]
            if pn == 'SHEEN' and sheen_draw is not None:
                rel = framedl.mul(sheen_draw['mv'], binv)
                lt = sheen_draw.get('lights', {})
                sheen = {'object': nm, 'lod': sheen_draw['lod'], 'drawn': True,
                         'mv_relative_to_body': [[round(x, 6) for x in r] for r in rel],
                         'lookat_x_dir': light_dir(lt.get(0)), 'lookat_y_dir': light_dir(lt.get(24)),
                         'triangles': []}
                for t in pt:
                    r = tri_rec(t, 'sheen', mats=mats)
                    # vertex colour bytes are the normal (s8 x, y, z) + alpha when G_LIGHTING is on
                    r['n'] = [[s8(v[5][0]), s8(v[5][1]), s8(v[5][2])] for v in t.v]
                    sheen['triangles'].append(r)
    if any(not w['tex'] for w in wheel_rel):
        raise RuntimeError('%s: wheel drawn without a texture' % body_nm)
    stale = sum(1 for t in tris if t['tex'] == '')
    report = {'car': n, 'name': CAR_NAMES[n - 1], 'body_lod_drawn': lod, 'frame_start': '%08X' % root,
              'body_cmds': '%08X' % names[body_nm]['cmds'], 'body_tris': len(btris),
              'wheels': [{'object': w['object'], 'lod': w['lod'], 'textures': w['tex'], 'tiles': w['tiles'],
                          'translation': [round(x, 3) for x in w['rel'][3][:3]],
                          'rot': [[round(x, 4) for x in r[:3]] for r in w['rel'][:3]]} for w in wheel_rel],
              'texture_failures': fails, 'stale_tmem_tris': stale,
              'shade_tris': sum(1 for t in tris if t['tex'] == dlwalk.SHADE),
              'nonzero_tile_tris': sum(1 for t in tris if t['tex'] not in ('', dlwalk.SHADE) and t['tile'] != 0),
              'untextured_body_tris': sum(1 for t in tris if t['part'] == 'body' and t['tex'] == dlwalk.SHADE),
              'triangles': len(tris)}
    report['sheen'] = ({'object': sheen['object'], 'triangles': len(sheen['triangles']),
                        'textures': sorted({t['tex'] for t in sheen['triangles']}),
                        'lookat_x_dir': sheen['lookat_x_dir'], 'lookat_y_dir': sheen['lookat_y_dir']}
                       if sheen else None)
    report['materials'] = material.summary(mats.list)
    return tris, textures, parts, report, mats.list, sheen
