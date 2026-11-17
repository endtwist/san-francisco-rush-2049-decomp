#!/opt/homebrew/bin/python3.13
"""Re-render a dumped frame from its own display list and compare it with
the emulator screenshot of that frame, PER OBJECT.

Replays a frame DL with dlwalk (frame mode: the game's projection and
modelview matrices, the RDP texture state, emulated TMEM), rasterizes every
3D triangle (perspective-correct UV, z-buffer, mip level per triangle from
the G_TEXTURE level chain, bilinear sampling with the tile's address modes,
texture x vertex colour, alpha test 0.5; lit/texgen overlays and 2D
rectangles are skipped) and crops each drawn object instance (one OBHD call
= one instance, e.g. each of a car's 4 wheels) to the screen box its own
triangles cover. Crop error = mean |ours - emulator| (RGB, 0..255) over the
pixels the object itself wins in our z-buffer, after a 3x3 box blur of both.

legacy=True renders with the pre-references/display-lists-and-textures.md texture model (every triangle
samples tile 0 of the last texture program, i.e. the wheel tread gets the
hubcap) -- the negative control the comparator must reject.
usage: framerender.py <rdram.bin> <screenshot.png> <out_prefix> [--objects WHEEL,CAR]
"""
import sys, os, json
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from rdram import RDRAM
import dlwalk, locate, rdp


def all_objects(ram):
    objs = {}
    for b, n in locate.find_catalogs(ram, min_len=1):
        for nm, o in locate.read_obhd(ram, b, n).items():
            for li, l in enumerate(o['lods']):
                objs.setdefault(l['cmds'], (nm, li))
    return objs


class LegacyWalker(dlwalk.Walker):
    """Pre-references/display-lists-and-textures.md model: tile 0 of the current texture state, whatever G_TEXTURE says."""
    def current_texture(self):
        save = self.st.tex_tile, self.st.tex_level
        if self.st.tex_tile != 0:
            self.st.tex_tile, self.st.tex_level = 0, 1
        try:
            return super().current_texture()
        finally:
            self.st.tex_tile, self.st.tex_level = save


def replay(ram, start, objs, legacy=False):
    w = (LegacyWalker if legacy else dlwalk.Walker)(ram, frame=True)
    cur = {'name': '-', 'inst': -1}
    n = [0]

    def oc(wk, tgt, at):
        if tgt in objs:
            n[0] += 1
            cur['name'] = '%s/LOD%d' % objs[tgt]
            cur['inst'] = n[0]
        return False
    w.on_call = oc
    tris = []

    def emit(t):
        if any(c is None for c in t.clip):
            return
        t.obj = (cur['name'], cur['inst'])
        tris.append(t)
    w.run(start, emit)
    return tris, w


def _tex_arrays(w):
    out = {}
    for k, d in w.textures.items():
        a = np.frombuffer(d['rgba'], dtype=np.uint8).reshape(d['h'], d['w'], 4).astype(np.float32) / 255.0
        out[k] = (a, d['mode_s'], d['mode_t'])
    return out


def _wrap(i, n, mode):
    if mode == 2:
        return np.clip(i, 0, n - 1)
    if mode == 1:
        m = np.mod(i, 2 * n)
        return np.where(m >= n, 2 * n - 1 - m, m)
    return np.mod(i, n)


def _sample(tex, u, v):
    a, ms, mt = tex
    h, w = a.shape[:2]
    x, y = u - 0.5, v - 0.5
    x0, y0 = np.floor(x).astype(np.int64), np.floor(y).astype(np.int64)
    fx, fy = (x - x0)[:, None], (y - y0)[:, None]
    xa, xb = _wrap(x0, w, ms), _wrap(x0 + 1, w, ms)
    ya, yb = _wrap(y0, h, mt), _wrap(y0 + 1, h, mt)
    return (a[ya, xa] * (1 - fx) * (1 - fy) + a[ya, xb] * fx * (1 - fy) +
            a[yb, xa] * (1 - fx) * fy + a[yb, xb] * fx * fy)


def _clip_near(poly):
    """Sutherland-Hodgman against z + w >= 0 (N64 clip space). poly: list of (clip4, attrs)."""
    out = []
    for i in range(len(poly)):
        a, b = poly[i], poly[(i + 1) % len(poly)]
        da, db = a[0][2] + a[0][3], b[0][2] + b[0][3]
        if da >= 0:
            out.append(a)
        if (da >= 0) != (db >= 0):
            t = da / (da - db)
            out.append(([a[0][k] + (b[0][k] - a[0][k]) * t for k in range(4)],
                        [a[1][k] + (b[1][k] - a[1][k]) * t for k in range(len(a[1]))]))
    return out


def render(tris, w, W=640, H=480, nomip=False, levelmap=None):
    """nomip: sample the base tile even where the RDP would pick a mip level
    (negative control for the mip chain); levelmap: optional HxW int8 array that
    receives the LOD level each pixel was sampled at (-1 untextured)."""
    tex = _tex_arrays(w)
    img = np.zeros((H, W, 3), np.float32)
    zb = np.full((H, W), np.inf, np.float32)
    owner = np.full((H, W), -1, np.int32)        # index into insts
    tilemap = np.full((H, W), -1, np.int8)      # G_TEXTURE tile of the winning triangle
    insts = []
    inst_ix = {}
    for t in tris:
        if t.flags & {'lit', 'texgen'}:
            continue
        if t.tex is None:
            continue
        key = t.obj
        if key not in inst_ix:
            inst_ix[key] = len(insts)
            insts.append({'name': key[0], 'inst': key[1], 'bbox': None, 'tiles': set()})
        oi = inst_ix[key]
        uvs = [dlwalk.apply_uv(v, t.uvx) for v in t.v]
        poly = [(list(t.clip[i]), [uvs[i][0] / 32.0, uvs[i][1] / 32.0] + [c / 255.0 for c in t.v[i][5]])
                for i in range(3)]
        poly = _clip_near(poly)
        if len(poly) < 3:
            continue
        sp = []
        for c, at in poly:
            iw = 1.0 / c[3] if c[3] > 1e-6 else 1e6
            sp.append(((c[0] * iw * 0.5 + 0.5) * W, (0.5 - c[1] * iw * 0.5) * H, c[2] * iw, iw, at))
        textured = t.tex != dlwalk.SHADE and t.tex in tex
        tx = tex.get(t.tex) if textured else None
        # mip level from texel / pixel area (whole triangle)
        level_tex = tx
        lvl = 0
        if textured and t.mips:
            (x0, y0, _, _, a0), (x1, y1, _, _, a1), (x2, y2, _, _, a2) = sp[0], sp[1], sp[2]
            parea = abs((x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)) / 4.0   # 640x480 -> N64 320x240 pixels
            tarea = abs((a1[0] - a0[0]) * (a2[1] - a0[1]) - (a2[0] - a0[0]) * (a1[1] - a0[1]))
            lod = 0.5 * np.log2(tarea / parea) if parea > 1e-9 and tarea > 0 else 0
            lvl = int(min(max(np.floor(lod), 0), len(t.mips)))
            if nomip:
                lvl = 0
            if lvl > 0 and t.mips[lvl - 1] in tex:
                level_tex = tex[t.mips[lvl - 1]]
                base = w.textures[t.tex]
                md = w.textures[t.mips[lvl - 1]]
                sx, sy = md['tile_w'] / base['tile_w'], md['tile_h'] / base['tile_h']
                sp = [(a, b, c, d, [e[0] * sx, e[1] * sy] + e[2:]) for a, b, c, d, e in sp]
        for k in range(1, len(sp) - 1):
            _raster(sp[0], sp[k], sp[k + 1], img, zb, owner, oi, level_tex, W, H, insts[oi], tilemap, t.tile,
                    levelmap, lvl if textured else -1)
        if t.tile:
            insts[oi]['tiles'].add(t.tile)
    return img, zb, owner, insts, tilemap


def _raster(p0, p1, p2, img, zb, owner, oi, tx, W, H, inst, tilemap, tile, levelmap=None, lvl=0):
    xs = (p0[0], p1[0], p2[0])
    ys = (p0[1], p1[1], p2[1])
    xa, xb = max(int(np.floor(min(xs))), 0), min(int(np.ceil(max(xs))), W - 1)
    ya, yb = max(int(np.floor(min(ys))), 0), min(int(np.ceil(max(ys))), H - 1)
    if xa > xb or ya > yb:
        return
    den = (p1[1] - p2[1]) * (p0[0] - p2[0]) + (p2[0] - p1[0]) * (p0[1] - p2[1])
    if abs(den) < 1e-9:
        return
    gx, gy = np.meshgrid(np.arange(xa, xb + 1) + 0.5, np.arange(ya, yb + 1) + 0.5)
    l0 = ((p1[1] - p2[1]) * (gx - p2[0]) + (p2[0] - p1[0]) * (gy - p2[1])) / den
    l1 = ((p2[1] - p0[1]) * (gx - p2[0]) + (p0[0] - p2[0]) * (gy - p2[1])) / den
    l2 = 1 - l0 - l1
    m = (l0 >= 0) & (l1 >= 0) & (l2 >= 0)
    if not m.any():
        return
    l0, l1, l2, gx, gy = l0[m], l1[m], l2[m], gx[m], gy[m]
    z = l0 * p0[2] + l1 * p1[2] + l2 * p2[2]
    iw = l0 * p0[3] + l1 * p1[3] + l2 * p2[3]
    X, Y = gx.astype(np.int64), gy.astype(np.int64)
    vis = z < zb[Y, X]
    if not vis.any():
        return
    l0, l1, l2, z, iw, X, Y = l0[vis], l1[vis], l2[vis], z[vis], iw[vis], X[vis], Y[vis]
    att = [(l0 * p0[4][k] * p0[3] + l1 * p1[4][k] * p1[3] + l2 * p2[4][k] * p2[3]) / iw for k in range(6)]
    shade = np.stack(att[2:5], 1)
    alpha = att[5]
    if tx is not None:
        tc = _sample(tx, att[0], att[1])
        col = tc[:, :3] * shade
        alpha = tc[:, 3] * alpha
    else:
        col = shade
    keep = alpha >= 0.5 if tx is not None else np.ones(len(z), bool)
    X, Y, z, col = X[keep], Y[keep], z[keep], col[keep]
    if len(X) == 0:
        return
    zb[Y, X] = z
    img[Y, X] = col
    owner[Y, X] = oi
    tilemap[Y, X] = tile
    if levelmap is not None:
        levelmap[Y, X] = lvl
    b = inst['bbox']
    bb = (int(X.min()), int(Y.min()), int(X.max()), int(Y.max()))
    inst['bbox'] = bb if b is None else (min(b[0], bb[0]), min(b[1], bb[1]), max(b[2], bb[2]), max(b[3], bb[3]))


def blur(a):
    p = np.pad(a, ((1, 1), (1, 1), (0, 0)), mode='edge')
    return sum(p[dy:dy + a.shape[0], dx:dx + a.shape[1]] for dy in range(3) for dx in range(3)) / 9.0


def compare(img, owner, insts, shot, names=None, min_px=60, tilemap=None, mask_from=None):
    """-> per-instance crop errors {name#inst: dict(px, mae, bbox, tiles, tile2_px, tile2_mae)}.
    tile2_* = the same over the pixels drawn by tile-2 triangles (the tread).
    mask_from=(owner, tilemap, insts) of ANOTHER render: also report the error
    of this render over that render's tile-2 pixels (legacy vs the true tread
    footprint: tile2_mae_at)."""
    ours = blur(img * 255.0)
    emu = blur(shot)
    out = {}
    for oi, ins in enumerate(insts):
        if names and not any(n in ins['name'] for n in names):
            continue
        m = owner == oi
        px = int(m.sum())
        if px < min_px:
            continue
        err = np.abs(ours[m] - emu[m]).mean()
        r = {'px': px, 'mae': round(float(err), 2), 'bbox': ins['bbox'], 'tiles': sorted(ins['tiles'])}
        if tilemap is not None:
            m2 = m & (tilemap == 2)
            r['tile2_px'] = int(m2.sum())
            if m2.any():
                r['tile2_mae'] = round(float(np.abs(ours[m2] - emu[m2]).mean()), 2)
        if mask_from is not None:
            o2, t2, ins2 = mask_from
            key = (ins['name'], ins['inst'])
            j = [q for q, x in enumerate(ins2) if (x['name'], x['inst']) == key]
            if j:
                m3 = (o2 == j[0]) & (t2 == 2)
                if m3.any():
                    r['tile2_mae_at'] = round(float(np.abs(ours[m3] - emu[m3]).mean()), 2)
        out['%s#%d' % (ins['name'], ins['inst'])] = r
    return out


def mip_eval(dump, shot_path, W=640, H=480):
    """Mip chain vs emulator: render the frame DL whose replay
    is closest to the screenshot twice -- with the G_TEXTURE level chain (mip
    level per triangle) and with the base tile only -- and compare both with
    the screenshot over the pixels the mip render sampled at level >= 1."""
    ram = RDRAM(dump)
    objs = all_objects(ram)
    shot = np.asarray(Image.open(shot_path).convert('RGB').resize((W, H)), np.float32)
    emu = blur(shot)
    best = None
    for start, root in dlwalk.find_frame_starts(ram):
        try:
            tris, w = replay(ram, start, objs)
        except dlwalk.UnknownCommand:
            continue
        lm = np.full((H, W), -1, np.int8)
        img, zb, owner, insts, tilemap = render(tris, w, W, H, levelmap=lm)
        cov = owner >= 0
        tot = float(np.abs(blur(img * 255.0)[cov] - emu[cov]).mean()) if cov.any() else 1e9
        if best is None or tot < best[0]:
            best = (tot, start, tris, w, img, owner, lm)
    tot, start, tris, w, img, owner, lm = best
    img0, zb0, owner0, insts0, tm0 = render(tris, w, W, H, nomip=True)
    m = (lm >= 1) & (owner == owner0)
    out = {'frame_start': '%08X' % start, 'mip_px': int(m.sum()),
           'levels': {int(l): int((lm == l).sum()) for l in np.unique(lm) if l >= 0}}
    if m.any():
        a, b = blur(img * 255.0), blur(img0 * 255.0)
        out['mae_mip'] = round(float(np.abs(a[m] - emu[m]).mean()), 3)
        out['mae_base'] = round(float(np.abs(b[m] - emu[m]).mean()), 3)
    return out


def frame_eval(dump, shot_path, names=None, legacy=False, W=640, H=480, mask_from=None):
    """Render both frame DLs, keep the one closer to the screenshot overall.
    -> (result, img, shot, (owner, tilemap, insts, frame_start))"""
    ram = RDRAM(dump)
    objs = all_objects(ram)
    shot = np.asarray(Image.open(shot_path).convert('RGB').resize((W, H)), np.float32)
    best = None
    for start, root in dlwalk.find_frame_starts(ram):
        if mask_from is not None and '%08X' % start != mask_from[3]:
            continue
        try:
            tris, w = replay(ram, start, objs, legacy)
        except dlwalk.UnknownCommand:
            continue
        img, zb, owner, insts, tilemap = render(tris, w, W, H)
        cov = owner >= 0
        tot = float(np.abs(blur(img * 255.0)[cov] - blur(shot)[cov]).mean()) if cov.any() else 1e9
        if best is None or tot < best[0]:
            best = (tot, start, img, owner, insts, tilemap)
    tot, start, img, owner, insts, tilemap = best
    res = {'frame_start': '%08X' % start, 'frame_mae': round(tot, 2),
           'objects': compare(img, owner, insts, shot, names, tilemap=tilemap,
                              mask_from=mask_from[:3] if mask_from else None)}
    return res, img, shot, (owner, tilemap, insts, '%08X' % start)


def main():
    a = sys.argv[1:]
    names = a[a.index('--objects') + 1].split(',') if '--objects' in a else None
    dump, shot, prefix = a[0], a[1], a[2]
    res = {}
    ref = None
    for legacy in (False, True):
        r, img, sh, ref2 = frame_eval(dump, shot, names, legacy, mask_from=ref)
        ref = ref or ref2
        res['legacy' if legacy else 'tmem'] = r
        Image.fromarray(np.clip(img * 255, 0, 255).astype(np.uint8)).save(prefix + ('_legacy' if legacy else '_tmem') + '.png')
    print(json.dumps(res, indent=1))


if __name__ == '__main__':
    main()
