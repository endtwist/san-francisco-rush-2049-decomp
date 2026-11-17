#!/opt/homebrew/bin/python3.13
"""Regenerate assets/arcade_cut/{track8_sf,dev_track8_isleman}/ from the
San Francisco Rush 2049 SE hard-disk image (MAME CHD).

    rip_track8.py [--chd sf2049-chd/sf2049se.chd] [--te sf2049-chd/sf2049te.chd]
                  [--only track8_sf|dev_track8_isleman] [--no-previews] [--sheet]

The raw .rom files are extracted to a temporary directory outside the repo and
deleted afterwards; only decoded outputs are written to assets/arcade_cut/.
--te additionally hashes the same files on the TE image and records whether
they are byte-identical.

Outputs per course (see the README.md in each folder):
    textures/<NAME>.png        top mip level of every texture (ncc.py)
    <course>.gltf/.bin         world objects placed by worlds.rom, LOD0, UVs, vertex colours
    <course>_collision.gltf/.bin   roaddat surfaces by class + PATH line strip
    paths.json                 roaddat PATH nodes, loop, checkpoints, xpath/dpath
    textures_sheet.png         contact sheet, only with --sheet (not kept in the repo: it duplicates textures/)
    previews/*.png             top-down and perspective renders (tools/content/render.py)
    report.json                counts, md5s, decode results
"""
import argparse, hashlib, json, math, os, re, shutil, struct, sys, tempfile
import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, 'tools', 'content'))
import fsys, ncc
import export_gltf as E
from dpath_plot import read_xpath

COURSES = {
    'track8_sf': dict(
        title='Rush 2049 SE/TE /TRACKS/TRACK8 (unnamed San Francisco circuit, collision block STUNT_TRACK2)',
        dir='/TRACKS/TRACK8',
        files=['objects.rom', 'textures.rom', 'worlds.rom', 'roaddat.rom', 'dpath.rom', 'dobs.rom',
               'vlut.rom', 'vl_zpath.rom'],
        xpaths=[],
        sky=r'^(SKY0\dA|SKYTOP1)$',   # sky box walls + lid (y up to 19,520 ft)
        dpath_note='byte-identical to the original (1999) 2049 TRACK6 placeholder dpath.rom; it is NOT a drone '
                   'path for this course (it covers ~4% of the collision, references/arcade-and-dreamcast-editions.md)'),
    'dev_track8_isleman': dict(
        title='Rush 2049 SE/TE /TRACKS/DEV/TRACK8 (village circuit, collision block ISLE_MAN)',
        dir='/TRACKS/DEV/TRACK8',
        files=['objects.rom', 'textures.rom', 'worlds.rom', 'roaddat.rom', 'progress.rom', 'dpath.rom',
               'dobs.rom'],
        xpaths=['/XPATH/xpath8.rwm', '/XPATH/dev_xpath8.rwm'],
        sky=r'^M_CLD',
        dpath_note='byte-identical to /TRACKS/TRACK1/dpath.rom; it is NOT a drone path for this course'),
}


def md5(b):
    return hashlib.md5(b).hexdigest()


def extract(fs, path, tmp):
    fid, h = fs.lookup(path)
    out = os.path.join(tmp, path.strip('/').replace('/', '_'))
    fs.extract(h, out)
    return out


# ------------------------------------------------------------------ textures
def decode_textures(objects, textures, outdir):
    os.makedirs(outdir, exist_ok=True)
    heads = ncc.read_texture_headers(objects)
    info, rows, failed = {}, [], []
    for t in heads:
        row = dict(index=t['index'], name=t['name'], w=t['w'], h=t['h'], format=t['format'],
                   format_name=ncc.FORMAT_NAMES.get(t['format'], '?'), mip_levels=t['low_lod'] - t['high_lod'] + 1,
                   clamp_s=t['clamp_s'], clamp_t=t['clamp_t'], chroma_key=t['chroma_key'], flags=t['flags'])
        try:
            a = ncc.decode(t, textures)
        except ValueError as e:
            row['error'] = str(e); failed.append(t['name']); rows.append(row)
            info[t['index']] = dict(name=t['name'], png=None, w=t['w'], h=t['h'], clamp_s=t['clamp_s'],
                                    clamp_t=t['clamp_t'])
            continue
        alpha = np.unique(a[:, :, 3])
        mode = 'OPAQUE' if alpha.tolist() == [255] else ('MASK' if set(alpha.tolist()) <= {0, 255} else 'BLEND')
        Image.fromarray(a, 'RGBA').save(os.path.join(outdir, t['name'] + '.png'), optimize=True)
        row.update(png='textures/%s.png' % t['name'], alpha_mode=mode)
        rows.append(row)
        info[t['index']] = dict(name=t['name'], png='textures/%s.png' % t['name'], w=t['w'], h=t['h'],
                                clamp_s=t['clamp_s'], clamp_t=t['clamp_t'], alpha_mode=mode, rgba=a)
    return heads, info, rows, failed


def contact_sheet(info, out, title, cell=112, cols=12):
    items = [info[k] for k in sorted(info, key=lambda k: info[k]['name'])]
    rows = (len(items) + cols - 1) // cols
    W, H = cols * cell, rows * (cell + 22) + 24
    im = Image.new('RGB', (W, H), (250, 250, 250))
    dr = ImageDraw.Draw(im)
    dr.text((6, 6), title + ' - %d textures, top mip level, checkerboard = transparent' % len(items), fill=(0, 0, 0))
    chk = np.indices((cell, cell)).sum(0) // 8 % 2
    for k, t in enumerate(items):
        x, y = (k % cols) * cell, 24 + (k // cols) * (cell + 22)
        if t.get('rgba') is None:
            dr.rectangle([x + 4, y + 4, x + cell - 4, y + cell - 4], outline=(200, 0, 0))
            dr.text((x + 8, y + 40), 'not decoded', fill=(200, 0, 0))
        else:
            src = Image.fromarray(t['rgba'], 'RGBA')
            s = (cell - 8) / max(src.size)
            src = src.resize((max(1, round(src.size[0] * s)), max(1, round(src.size[1] * s))), Image.NEAREST)
            bg = Image.fromarray(np.where(chk[..., None], 200, 255).astype(np.uint8).repeat(3, 2)).convert('RGBA')
            bg = bg.crop((0, 0) + src.size); bg.alpha_composite(src)
            im.paste(bg.convert('RGB'), (x + 4, y + 4))
        dr.text((x + 3, y + cell - 2), t['name'][:18], fill=(0, 0, 0))
        dr.text((x + 3, y + cell + 9), '%dx%d' % (t['w'], t['h']), fill=(90, 90, 90))
    im.save(out, optimize=True)


# ---------------------------------------------------------------- previews
def build_render_mesh(objects, worlds, info, skip_re=None, lod=0):
    tris = []
    pos = {i['name']: i for w in worlds for i in w['instances']}
    names_tex = {k: v['name'] for k, v in info.items()}
    for ob in objects:
        if ob['name'] not in pos or len(ob['lods']) <= lod:
            continue
        L = ob['lods'][lod]
        if skip_re and len(L['tex']) and all(re.search(skip_re, names_tex.get(t, '')) for t in set(L['tex'].tolist())):
            continue
        inst = pos[ob['name']]
        P = E.world_to_gltf(L['pos'] @ np.array(inst['matrix']).T + np.array(inst['pos']))   # v' = M v + pos
        for (a, b, c), ti in zip(L['tris'], L['tex']):
            t = info.get(int(ti))
            su, sv = E.uv_scale(t['w'], t['h']) if t else (256, 256)
            uv = [[L['st'][v, 0] / su * t['w'] * 32, L['st'][v, 1] / sv * t['h'] * 32] if t else [0, 0] for v in (a, b, c)]
            tris.append(dict(p=[P[a].tolist(), P[b].tolist(), P[c].tolist()],
                             c=[L['rgba'][v].tolist() for v in (a, b, c)], uv=uv, tex=int(ti)))
    return dict(triangles=tris)


def render_tex(info):
    out = {}
    for k, t in info.items():
        if t.get('rgba') is not None:
            out[k] = (t['rgba'].astype(np.float32) / 255.0, 2 if t['clamp_s'] else 0, 2 if t['clamp_t'] else 0)
    return out


def annotate(im, lines):
    d = ImageDraw.Draw(im)
    h = 14 * len(lines) + 6
    d.rectangle((0, 0, im.size[0], h), fill=(0, 0, 0))
    for k, s in enumerate(lines):
        d.text((5, 3 + 14 * k), s, fill=(255, 255, 255))
    return im


def previews(name, cfg, objects, worlds, info, blocks, route, outdir, log):
    import render
    os.makedirs(outdir, exist_ok=True)
    tex = render_tex(info)
    full = build_render_mesh(objects, worlds, info)
    nosky = build_render_mesh(objects, worlds, info, cfg['sky'])
    P = np.array([p for t in nosky['triangles'] for p in t['p']])
    lo, hi = P.min(0), P.max(0)
    span = hi - lo
    # top-down (orthographic), north (-Z) up, east (+X) right; sky objects left out
    W = 1400
    H = int(W * span[2] / span[0]) if span[0] > span[2] else 1400
    if span[2] > span[0]:
        H = 1800; W = int(H * span[0] / span[2])
    log('  render top %dx%d (%d tris)' % (W, H, len(nosky['triangles'])))
    im = render.render(nosky, None, tex, W, H, top=True, mirror_z=False, bg=(30, 40, 60))
    # overlay route + collision PATH
    sc = min((W - 20) / (span[0] + 1e-6), (H - 20) / (span[2] + 1e-6))
    T = lambda g: ((g[0] - lo[0]) * sc + 10, (g[2] - lo[2]) * sc + 10)
    im2 = im.copy(); d = ImageDraw.Draw(im2)
    if route is not None and len(route) > 1:
        d.line([T(g) for g in route] + [T(route[0])], fill=(255, 60, 60), width=2)
    for c in cfg.get('_checkpoints', []):
        x, y = T(c['gltf']); d.ellipse((x - 6, y - 6, x + 6, y + 6), outline=(255, 255, 0), width=2)
        d.text((x + 8, y - 6), c['label'], fill=(255, 255, 0))
    d.line([(20, H - 20), (20 + 1000 * sc, H - 20)], fill=(255, 255, 255), width=3)
    d.text((20, H - 36), '1000 ft', fill=(255, 255, 255))
    annotate(im, [cfg['title'], 'top-down, orthographic, LOD0, sky/cloud objects hidden; +X (road +y) right, -Z up'])
    im.save(os.path.join(outdir, name + '_top.png'), optimize=True)
    annotate(im2, [cfg['title'], 'top-down with route (red) and checkpoints (yellow); 1000 ft scale bar'])
    im2.save(os.path.join(outdir, name + '_top_route.png'), optimize=True)
    # perspective views
    c = (lo + hi) / 2
    R = max(span[0], span[2])
    cams = [('oblique', nosky, (c[0] + 0.45 * R, hi[1] + 0.55 * R, c[2] + 0.75 * R), (c[0], lo[1], c[2]), 50,
             'overview from the south-east, sky hidden')]
    if route is not None and len(route) > 8:
        n = len(route)
        for k, frac in enumerate(cfg.get('street_views', (0.0, 0.5))):
            i = int(frac * n) % n
            a, b = np.array(route[i]), np.array(route[(i + 6) % n])
            dirv = (b - a); dirv[1] = 0; dirv /= (np.linalg.norm(dirv) + 1e-9)
            eye = a - dirv * 60 + np.array([0, 28, 0]); tgt = a + dirv * 200 + np.array([0, 8, 0])
            cams.append(('street%d' % (k + 1), full, tuple(eye), tuple(tgt), 70,
                         'driver-height view along the route at %.0f%% of the lap' % (100 * frac)))
    for tag, mesh, eye, tgt, fov, desc in cams:
        log('  render %s' % tag)
        im = render.render(mesh, None, tex, 1024, 640, cam=(eye, tgt), fov=fov, mirror_z=False, bg=(120, 150, 190),
                           near=2.0)
        annotate(im, [cfg['title'], desc + '; perspective, LOD0, nearest-texel, texture x vertex colour'])
        im.save(os.path.join(outdir, '%s_%s.png' % (name, tag)), optimize=True)
    # collision layer top view (flat colours by surface class)
    cimg = Image.new('RGB', (W, H), (25, 25, 30)); d = ImageDraw.Draw(cimg)
    cols = {n: col[:3] for n, _, col in E.SURF_CLASSES}
    for b in blocks:
        for s in sorted(b['surfs'], key=lambda s: s['pts'][:, 2].min()):
            g = E.road_to_gltf(s['pts'])
            d.polygon([T(q) for q in g], fill=cols[E.surf_class(s['flags'])])
        Pp = E.road_to_gltf(np.array([p['fpos'] for p in b['paths']]))
        for q in Pp:
            x, y = T(q); d.ellipse((x - 2, y - 2, x + 2, y + 2), fill=(255, 0, 0))
    annotate(cimg, [cfg['title'] + ' - collision (roaddat) surfaces, same framing as _top.png',
                    'grey pavement, slate = pavement+INTERP bit, brown dirt, red wall/collide, blue water, yellow boost; '
                    'red dots = PATH nodes'])
    cimg.save(os.path.join(outdir, name + '_collision_top.png'), optimize=True)


# --------------------------------------------------------------------- paths
def path_json(cfg, blocks, worlds, objects, info, xpaths, dpath_bytes):
    b = max(blocks, key=lambda b: b['snum'])
    P = np.array([p['fpos'] for p in b['paths']])
    nodes = []
    for i, p in enumerate(b['paths']):
        r = dict(index=i, road_ft=[round(v, 3) for v in p['fpos']],
                 gltf=[round(float(v), 3) for v in E.road_to_gltf(np.array(p['fpos']))],
                 fwidth=p['fwidth'], width_raw=p['width'], fuvs=p['fuvs'], ve=p['ve'], vl=p['vl'], vr=p['vr'])
        for k in E.PATH_FIELDS[6:]:
            r[k] = p[k]
        nodes.append(r)
    seg = np.linalg.norm(np.diff(P, axis=0), axis=1)
    out = dict(
        frames=dict(road='roaddat frame: x north, y east, z DOWN; feet (S32 / 40); right-handed',
                    world='objects/worlds frame: x east, y up, z north (left-handed); road (x, y, z) = world (z, x, -y)',
                    gltf='glTF frame of the .gltf files: (X, Y, Z) = (east, up, south) = road (y, -z, -x) = '
                         'world (x, y, -z); feet'),
        roaddat_path=dict(block=b['name'], node_count=len(nodes), pathstart=b['pathstart'], pathend=b['pathend'],
                          pathloop=b['pathloop'],
                          jumps_over_150ft=[dict(after_node=int(j), length_ft=round(float(seg[j]), 1))
                                            for j in np.where(seg > 150)[0]],
                          nodes=nodes))
    return out, b, P


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--chd', default=os.path.join(ROOT, 'sf2049-chd', 'sf2049se.chd'))
    ap.add_argument('--te', default=None)
    ap.add_argument('--only', default=None)
    ap.add_argument('--no-previews', action='store_true')
    ap.add_argument('--sheet', action='store_true', help='also write textures_sheet.png (a review aid; duplicates textures/)')
    ap.add_argument('--out', default=os.path.join(ROOT, 'assets', 'arcade_cut'))
    a = ap.parse_args()
    log = lambda s: print(s, flush=True)
    fs = fsys.Fsys(a.chd)
    fte = fsys.Fsys(a.te) if a.te else None
    tmp = tempfile.mkdtemp(prefix='rip_track8_')
    try:
        for name, cfg in COURSES.items():
            if a.only and a.only != name:
                continue
            log('== ' + name)
            outdir = os.path.join(a.out, name)
            os.makedirs(outdir, exist_ok=True)
            raw, prov = {}, []
            for fn in cfg['files'] + cfg['xpaths']:
                path = fn if fn.startswith('/') else cfg['dir'] + '/' + fn
                p = extract(fs, path, tmp)
                data = open(p, 'rb').read(); os.remove(p)
                ent = dict(path=path, bytes=len(data), md5=md5(data))
                if fn.startswith('vl'):
                    ent['all_zero'] = not any(data)
                if fte:
                    p2 = extract(fte, path, tmp); d2 = open(p2, 'rb').read(); os.remove(p2)
                    ent['te_identical'] = d2 == data
                prov.append(ent)
                if not fn.startswith('vl'):
                    raw[fn] = data
            hdr, objects = E.parse_objects(raw['objects.rom'])
            worlds = E.parse_worlds(raw['worlds.rom'])
            blocks, consumed = E.parse_roaddat(raw['roaddat.rom'])
            heads, info, texrows, failed = decode_textures(raw['objects.rom'], raw['textures.rom'],
                                                           os.path.join(outdir, 'textures'))
            log('  textures %d decoded, %d failed' % (len(texrows) - len(failed), len(failed)))
            if a.sheet:
                contact_sheet(info, os.path.join(outdir, 'textures_sheet.png'), cfg['title'])
            vstats = E.export_visual(objects, worlds, info, os.path.join(outdir, name + '.gltf'), cfg['title'])
            lodstats = {}
            for k in (1, 2, 3):
                if any(len(o['lods']) > k for o in objects):
                    lodstats[k] = E.export_visual(objects, worlds, info, os.path.join(outdir, '%s_lod%d.gltf' % (name, k)),
                                                  cfg['title'] + ' - LOD%d (only objects that have this LOD)' % k, lod=k)
            cstats = E.export_collision(blocks, os.path.join(outdir, name + '_collision.gltf'), cfg['title'])
            log('  visual %s' % vstats)
            log('  collision %s' % cstats)
            # ---- paths
            pj, b, P = path_json(cfg, blocks, worlds, objects, info, None, raw['dpath.rom'])
            inst = {i['name']: i for w in worlds for i in w['instances']}
            texname = {k: v['name'] for k, v in info.items()}
            route = None
            checkpoints = []
            if name == 'track8_sf':
                lp, le = b['pathloop'], b['pathend']
                loop = list(range(lp, le + 1))
                L = float(np.linalg.norm(np.diff(P[loop], axis=0), axis=1).sum() + np.linalg.norm(P[le] - P[lp]))
                pj['loop'] = dict(source='roaddat PATH', nodes=[lp, le], closed_by='node %d -> node %d' % (le, lp),
                                  length_ft=round(L, 1), length_miles=round(L / 5280, 2),
                                  note='nodes %d..%d run once round the circuit and node %d returns to node %d; '
                                       'nodes 0..%d are a separate short segment on the southern spur' %
                                       (lp, le, le, lp, lp - 1))
                route = [E.road_to_gltf(P[i]).tolist() for i in loop]
                for nm in sorted(k for k in inst if re.match(r'^CHK_\d\d$', k)):
                    w = inst[nm]; g = E.world_to_gltf(w['pos']); r = E.gltf_to_road(g)
                    di = np.linalg.norm(P[:, :2] - r[:2], axis=1)
                    checkpoints.append(dict(label=nm, source='worlds.rom instance ' + nm,
                                            world=w['pos'], road_ft=[round(float(v), 2) for v in r],
                                            gltf=[round(float(v), 2) for v in g], nearest_path_node=int(di.argmin()),
                                            nearest_path_node_dist_ft=round(float(di.min()), 1)))
                pj['checkpoints'] = checkpoints
                pj['checkpoints_note'] = ('CHK_01..CHK_06 are the checkpoint objects placed in worlds.rom. They lie '
                                          'within a median 14 ft of the rushtherock source list for its "track 2" '
                                          '(game/cpinit.c InitTrack1CPs), see references/arcade-and-dreamcast-editions.md. No 2049 checkpoint table '
                                          'for this slot was found.')
                pj['xpath'] = dict(note='No XPATH belongs to this course: /XPATH/xpath8.rwm and dev_xpath8.rwm trace '
                                        'DEV/TRACK8 (ISLE_MAN) and cover <=9% of this collision.')
            else:
                xp = {}
                for xpth in cfg['xpaths']:
                    pts = read_xpath(raw[xpth])
                    road = np.array([(z, x, -y) for x, z, y in pts])     # read_xpath gives (fx, fz, fy)
                    g = E.road_to_gltf(road)
                    seg = np.linalg.norm(np.diff(road, axis=0), axis=1)
                    big = np.where(seg > 500)[0]
                    n_ok = int(big[0]) + 1 if len(big) else len(road)     # records before the first >500 ft jump
                    from scipy.spatial import cKDTree
                    S = np.concatenate([s['pts'] for s in b['surfs']])
                    dd, ii = cKDTree(S[:, :2]).query(road[:, :2])
                    xp[os.path.basename(xpth)] = dict(
                        points=len(pts), first_jump_over_500ft_after_point=int(big[0]) if len(big) else None,
                        continuous_points=n_ok,
                        continuous_length_ft=round(float(seg[:n_ok - 1].sum()), 1),
                        closing_gap_ft=round(float(np.linalg.norm(road[n_ok - 1] - road[0])), 1),
                        share_within_50ft_of_a_collision_vertex=round(float((dd < 50).mean()), 3),
                        median_height_above_nearest_collision_vertex_ft=round(float(np.median(S[ii, 2] - road[:, 2])), 2),
                        road_ft=[[round(float(v), 2) for v in q] for q in road],
                        gltf=[[round(float(v), 2) for v in q] for q in g])
                pj['xpath'] = dict(format_note='XPATH/*.rwm: 100-byte records after a variable header; only the '
                                               'position triple (world frame x, y up, z) of each record is decoded; '
                                               'road (x, y, z) = file (z, x, -y). Other record fields are unknown.',
                                   **xp)
                main_x = xp['xpath8.rwm']
                n_ok = main_x['continuous_points']
                L = main_x['continuous_length_ft'] + main_x['closing_gap_ft']
                pj['loop'] = dict(source='/XPATH/xpath8.rwm (recorded drone path), points 0..%d' % (n_ok - 1),
                                  length_ft=round(L, 1), length_miles=round(L / 5280, 2),
                                  closing_gap_ft=main_x['closing_gap_ft'],
                                  dropped_points=main_x['points'] - n_ok,
                                  note='The roaddat PATH of this course is not one continuous polyline in file order '
                                       '(see roaddat_path.jumps_over_150ft; pathstart/end/loop = %d/%d/%d), so the lap '
                                       'is taken from xpath8, which follows the collision road. Its last %d record(s) '
                                       'lie after a >500 ft jump and are left out of the lap.' %
                                       (b['pathstart'], b['pathend'], b['pathloop'], main_x['points'] - n_ok))
                main_x = dict(main_x, gltf=main_x['gltf'][:n_ok])
                route = main_x['gltf']
                for nm, ob in ((o['name'], o) for o in objects):
                    if nm not in inst or not ob['lods']:
                        continue
                    tx = sorted({texname.get(int(t), '?') for t in ob['lods'][0]['tex']})
                    hit = [t for t in tx if t in ('START', 'FINISH', 'CKPT')]
                    if hit:
                        w = inst[nm]
                        cen = ob['lods'][0]['pos'].mean(0) + np.array(w['pos'])
                        g = E.world_to_gltf(cen); r = E.gltf_to_road(g)
                        checkpoints.append(dict(label='/'.join(hit), object=nm, textures=tx,
                                                source='worlds.rom instance whose LOD0 uses %s art' % '/'.join(hit),
                                                road_ft=[round(float(v), 2) for v in r],
                                                gltf=[round(float(v), 2) for v in g]))
                pj['checkpoints'] = checkpoints
                pj['checkpoints_note'] = ('INFERRED: positions of the placed objects that carry START / FINISH / CKPT '
                                          'texture art (object centroid). The course has no CHK_ objects and no known '
                                          'checkpoint table; progress.rom (%d bytes) probably holds lap-progress data '
                                          'but its format is not decoded.' % len(raw['progress.rom']))
            cfg['_checkpoints'] = [dict(label=c['label'], gltf=c['gltf']) for c in checkpoints]
            # dpath (foreign)
            dp = raw['dpath.rom']
            n0, act, pri, dummy, ls, le_, nil = struct.unpack_from('<iibbhhh', dp, 0)
            recs = []
            for i in range(n0):
                x, y, z, spd, hints, b2p, p2b = struct.unpack_from('<4fihh', dp, 24 + 24 * i)
                recs.append([round(x, 2), round(y, 2), round(z, 2), round(spd, 2), hints, b2p, p2b])
            pj['dpath'] = dict(note=cfg['dpath_note'], md5=md5(dp),
                               header=dict(num_points=n0, mpath_active=act, priority=pri, lap_start=ls,
                                           lap_end=le_, num_in_lap=nil),
                               format_note='MPHEADER (24 B) then MPATH records {f32 pos[3] (road frame), f32 speed, '
                                           's32 hints, s16 base_to_path, s16 path_to_base}; further records follow '
                                           'the first path, their grouping into the other paths is not decoded',
                               first_path_records=recs)
            with open(os.path.join(outdir, 'paths.json'), 'w') as f:
                json.dump(pj, f, indent=1)
            # ---- report
            lodtris = [sum(len(o['lods'][k]['tris']) for o in objects if len(o['lods']) > k) for k in range(4)]
            used = sorted({int(t) for o in objects if o['lods'] for t in o['lods'][0]['tex']})
            rep = dict(course=name, title=cfg['title'], source_image=os.path.basename(a.chd),
                       te_image=os.path.basename(a.te) if a.te else None, files=prov,
                       objects_header={k: v for k, v in hdr.items()},
                       objects=len(objects), instances=sum(len(w['instances']) for w in worlds),
                       worlds=[dict(name=w['name'], instances=len(w['instances'])) for w in worlds],
                       lod_count_histogram={str(k): sum(1 for o in objects if o['lod_count'] == k) for k in range(5)},
                       triangles_by_lod=lodtris, gltf_visual=vstats, gltf_collision=cstats,
                       gltf_lower_lods={'lod%d' % k: v for k, v in lodstats.items()},
                       parse_coverage=dict(objects_rom_unexplained_bytes=E.objects_coverage(raw['objects.rom'], hdr, objects),
                                           worlds_rom_end=max(w['end'] for w in worlds),
                                           worlds_rom_size=len(raw['worlds.rom']),
                                           roaddat_consumed=consumed, roaddat_size=len(raw['roaddat.rom'])),
                       roaddat_bytes_consumed=consumed,
                       textures=dict(count=len(texrows), decoded=len(texrows) - len(failed), failed=failed,
                                     formats={str(k): sum(1 for r in texrows if r['format'] == k)
                                              for k in sorted({r['format'] for r in texrows})},
                                     unused_by_lod0=[texname[k] for k in sorted(info) if k not in used],
                                     list=texrows),
                       checkpoints=len(checkpoints))
            with open(os.path.join(outdir, 'report.json'), 'w') as f:
                json.dump(rep, f, indent=1)
            if not a.no_previews:
                previews(name, cfg, objects, worlds, info, blocks,
                         np.array(route) if route is not None else None, os.path.join(outdir, 'previews'), log)
    finally:
        shutil.rmtree(tmp, True)


if __name__ == '__main__':
    main()
