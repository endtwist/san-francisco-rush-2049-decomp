#!/opt/homebrew/bin/python3.13
"""Software rasterizer for validating extracted meshes (needs numpy + PIL,
available in /opt/homebrew/bin/python3.13). Nearest-texel sampling with the
tile's own wrap mode (cms/cmt: 0 wrap, 1 mirror, 2 clamp), texture x vertex
colour (the game's common combiner), alpha test at 0.5.

usage: render.py <mesh.json> <manifest.json> <texdir> <out.png> --cam ex ey ez tx ty tz [--fov 60] [--size 640x480]
       render.py <mesh.json> <manifest.json> <texdir> <out.png> --top
"""
import json, sys, os, math
import numpy as np
from PIL import Image

RES_ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../..', 'Rush2049-Mac', 'Resources')


def load_textures(manifest, texdir):
    man = json.load(open(manifest))
    tex = {}
    for k, e in man.items():
        if 'png' in e:      # png = textures/<KEY>.png in the app's resources folder (meshes: tools/content/meshes)
            p = os.path.join(RES_ROOT, e['png'])
            if not os.path.exists(p):
                continue
            a = np.asarray(Image.open(p).convert('RGBA'), dtype=np.uint8).reshape(-1)
        else:
            p = os.path.join(texdir, e['file'])
            if not os.path.exists(p):
                continue
            a = np.frombuffer(open(p, 'rb').read(), dtype=np.uint8)
        if a.size != e['w'] * e['h'] * 4:
            continue
        tex[k] = (a.reshape(e['h'], e['w'], 4).astype(np.float32) / 255.0, e.get('cms', 0), e.get('cmt', 0))
    return man, tex


def wrap(i, n, mode):
    if mode & 2:          # clamp
        return np.clip(i, 0, n - 1)
    if mode & 1:          # mirror
        m = np.mod(i, 2 * n)
        return np.where(m >= n, 2 * n - 1 - m, m)
    return np.mod(i, n)


def look_at(eye, tgt, up=(0, 1, 0)):
    eye, tgt, up = map(lambda v: np.array(v, dtype=np.float64), (eye, tgt, up))
    f = tgt - eye
    f /= np.linalg.norm(f)
    s = np.cross(f, up)
    s /= np.linalg.norm(s)
    u = np.cross(s, f)
    return eye, s, u, f


def render(mesh, man, tex, W=640, H=480, cam=None, fov=60.0, top=False, bg=(40, 40, 60), mirror_z=True, near=1.0,
           clip=None, bilinear=False):
    """mirror_z: the game's world frame is LEFT-handed when read as (x, y up, z):
    rendering raw coordinates with a right-handed camera gives a mirror image
    of the emulator (reversed sign text, validated on track2, references/tracks-and-roads.md).
    Negating z (same as the app's (x, z, y) mapping with z = north) fixes it.

    clip: a 4x4 world(ft)->clip matrix in the N64 row-vector
    convention (gamecam.world_to_clip, the game's own projection.modelview).
    Then no mirror is applied (the game's matrices already produce the
    emulator image), clipping is against w > near, and the full-screen
    viewport maps NDC to pixels."""
    if clip is not None:
        mirror_z = False
    tris = mesh['triangles']
    P = np.array([t['p'] for t in tris], dtype=np.float64)          # n,3,3
    if mirror_z:
        P[:, :, 2] *= -1
        if cam is not None:
            cam = ((cam[0][0], cam[0][1], -cam[0][2]), (cam[1][0], cam[1][1], -cam[1][2]))
    C = np.array([t['c'] for t in tris], dtype=np.float32) / 255.0  # n,3,4
    UV = np.array([t['uv'] for t in tris], dtype=np.float64)         # n,3,2
    keys = [t['tex'] for t in tris]
    if top:
        lo, hi = P.reshape(-1, 3).min(0), P.reshape(-1, 3).max(0)
        sc = min((W - 20) / (hi[0] - lo[0] + 1e-6), (H - 20) / (hi[2] - lo[2] + 1e-6))
        X = (P[:, :, 0] - lo[0]) * sc + 10
        Y = (P[:, :, 2] - lo[2]) * sc + 10
        Z = -P[:, :, 1]                                   # nearer = higher
        iw = np.ones_like(X)
    else:
        if clip is not None:
            Hc = P @ np.asarray(clip)[:3, :] + np.asarray(clip)[3, :]      # n,3,4
            xc, yc, zc = Hc[..., 0], Hc[..., 1], Hc[..., 3]
        else:
            eye, s, u, f = look_at(cam[0], cam[1])
            R = P - eye
            xc, yc, zc = R @ s, R @ u, R @ f
        # near-plane clipping (Sutherland-Hodgman on the 3 vertices)
        inside = zc > near
        allin = inside.all(axis=1)
        some = inside.any(axis=1) & ~allin
        nxc, nyc, nzc, nC, nUV, nkeys = [xc[allin]], [yc[allin]], [zc[allin]], [C[allin]], [UV[allin]], \
            [k for k, kk in zip(keys, allin) if kk]
        for i in np.nonzero(some)[0]:
            poly = []
            for j in range(3):
                a, b = j, (j + 1) % 3
                va = (xc[i, a], yc[i, a], zc[i, a], C[i, a], UV[i, a])
                vb = (xc[i, b], yc[i, b], zc[i, b], C[i, b], UV[i, b])
                if va[2] > near:
                    poly.append(va)
                if (va[2] > near) != (vb[2] > near):
                    t = (near - va[2]) / (vb[2] - va[2])
                    poly.append(tuple(va[q] + (vb[q] - va[q]) * t for q in range(5)))
            for q in range(1, len(poly) - 1):
                tri = (poly[0], poly[q], poly[q + 1])
                nxc.append(np.array([[v[0] for v in tri]])); nyc.append(np.array([[v[1] for v in tri]]))
                nzc.append(np.array([[v[2] for v in tri]])); nC.append(np.array([[v[3] for v in tri]], np.float32))
                nUV.append(np.array([[v[4] for v in tri]])); nkeys.append(keys[i])
        xc, yc, zc = np.concatenate(nxc), np.concatenate(nyc), np.concatenate(nzc)
        C, UV, keys = np.concatenate(nC), np.concatenate(nUV), nkeys
        if clip is not None:
            X = W / 2 + (W / 2) * xc / zc
            Y = H / 2 - (H / 2) * yc / zc
        else:
            fl = (W / 2) / math.tan(math.radians(fov) / 2)
            X = W / 2 + fl * xc / zc
            Y = H / 2 - fl * yc / zc
        Z = zc
        iw = 1.0 / zc
    img = np.zeros((H, W, 3), np.float32)
    img[:] = np.array(bg, np.float32) / 255.0
    zb = np.full((H, W), np.inf)
    for i in range(len(keys)):
        x, y = X[i], Y[i]
        x0, x1 = int(max(0, math.floor(x.min()))), int(min(W - 1, math.ceil(x.max())))
        y0, y1 = int(max(0, math.floor(y.min()))), int(min(H - 1, math.ceil(y.max())))
        if x0 > x1 or y0 > y1:
            continue
        if (x1 - x0) * (y1 - y0) > W * H * 4:
            continue
        gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        d = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0])
        if abs(d) < 1e-9:
            continue
        w1 = ((gx - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (gy - y[0])) / d
        w2 = ((x[1] - x[0]) * (gy - y[0]) - (gx - x[0]) * (y[1] - y[0])) / d
        w0 = 1 - w1 - w2
        m = (w0 >= 0) & (w1 >= 0) & (w2 >= 0)
        if not m.any():
            continue
        # perspective-correct barycentrics
        pw = np.stack([w0 * iw[i][0], w1 * iw[i][1], w2 * iw[i][2]])
        sw = pw.sum(0)
        b = pw / sw
        z = (b[0] * Z[i][0] + b[1] * Z[i][1] + b[2] * Z[i][2])
        sub = zb[y0:y1 + 1, x0:x1 + 1]
        m &= z < sub
        if not m.any():
            continue
        col = (b[0][..., None] * C[i][0] + b[1][..., None] * C[i][1] + b[2][..., None] * C[i][2])
        t = tex.get(keys[i])
        if t is not None:
            arr, cms, cmt = t
            th, tw = arr.shape[:2]
            uu = (b[0] * UV[i][0][0] + b[1] * UV[i][1][0] + b[2] * UV[i][2][0]) / 32.0
            vv = (b[0] * UV[i][0][1] + b[1] * UV[i][1][1] + b[2] * UV[i][2][1]) / 32.0
            if bilinear:     # emulator-like filtering (references/tracks-and-roads.md pixel diff only)
                fu, fv = uu - 0.5, vv - 0.5
                iu, iv = np.floor(fu).astype(np.int64), np.floor(fv).astype(np.int64)
                au, av = (fu - iu)[..., None], (fv - iv)[..., None]
                tx0, tx1 = wrap(iu, tw, cms), wrap(iu + 1, tw, cms)
                y0_, y1_ = wrap(iv, th, cmt), wrap(iv + 1, th, cmt)
                tc = ((arr[y0_, tx0] * (1 - au) + arr[y0_, tx1] * au) * (1 - av)
                      + (arr[y1_, tx0] * (1 - au) + arr[y1_, tx1] * au) * av)
            else:
                tx = wrap(np.floor(uu).astype(np.int64), tw, cms)
                ty = wrap(np.floor(vv).astype(np.int64), th, cmt)
                tc = arr[ty, tx]
            col = col * tc
        m &= col[..., 3] >= 0.5
        sub[m] = z[m]
        img[y0:y1 + 1, x0:x1 + 1][m] = col[..., :3][m]
    return Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8))


if __name__ == '__main__':
    a = sys.argv
    mesh = json.load(open(a[1]))
    man, tex = load_textures(a[2], a[3])
    W, H = 640, 480
    if '--size' in a:
        W, H = map(int, a[a.index('--size') + 1].split('x'))
    fov = float(a[a.index('--fov') + 1]) if '--fov' in a else 60.0
    if '--top' in a:
        im = render(mesh, man, tex, W, H, top=True)
    else:
        i = a.index('--cam')
        v = list(map(float, a[i + 1:i + 7]))
        im = render(mesh, man, tex, W, H, cam=(v[:3], v[3:]), fov=fov)
    im.save(a[4])
