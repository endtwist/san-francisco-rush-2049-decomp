#!/usr/bin/env python3
"""Export game meshes (track pieces, scenery props) as textured glTF/OBJ for
hand-tests with image-to-3D / retexture tools, and render them for checking.
Pure Python 3 (zlib/struct only); geometry comes from tools/remaster/export_mesh.c.

  export_mesh.py build  --dump D.bin.gz --exe EXPORT_MESH --out DIR --nodes 15,16 [--name N] [--renders]
  export_mesh.py survey --dump D.bin.gz --exe EXPORT_MESH --out SHEET.png --nodes 1-40 [--cell 160]

build writes model.glb, model.obj/.mtl (+ model.png = the most-used texture,
tex_N.png = the others), preview.png (rendered back from model.glb), info.txt
and, with --renders, render_{front,back,left,threequarter}.png (1024 px, plain
background, for image-to-3D).

Coordinates. The game is left-handed, feet, x east / y up / z north; a scene
node places its model as  world = R * (v/16) + pos  (R = 3x3 by rows at node
+0x08, applied to row vectors; v = s16 model units of 1/16 ft). The export is
glTF-style right-handed Y-up in metres: (x, y, z)_gltf = 0.3048 * (x, y, -z)_game,
triangle order as in the display list (front = counter-clockwise, checked against the
triangles the game's own back-face culling keeps), origin at the base centre of the bounding
box (bbox centre in x/z, bbox minimum in y). Texture UVs keep the image
convention (v down) in the GLB; the OBJ flips v.

ROM: none (reads a dump the caller supplies; outputs are ROM-derived, keep them out of the repo)
"""
import argparse, hashlib, json, math, os, struct, subprocess, sys, tempfile, zlib

FT = 0.3048


# ---------------------------------------------------------------- PNG
def read_png(data):
    assert data[:8] == b'\x89PNG\r\n\x1a\n'
    p, idat = 8, b''
    while p < len(data):
        n, t = struct.unpack('>I4s', data[p:p + 8])
        body = data[p + 8:p + 8 + n]
        if t == b'IHDR':
            w, h, bd, ct = struct.unpack('>IIBB', body[:10])
            assert bd == 8 and ct in (2, 6), 'only 8-bit RGB/RGBA'
        elif t == b'IDAT':
            idat += body
        p += 12 + n
    bpp = 4 if ct == 6 else 3
    raw = zlib.decompress(idat)
    stride = w * bpp
    out = bytearray(w * h * 4)
    prev = bytearray(stride)
    q = 0
    for y in range(h):
        ft = raw[q]; line = bytearray(raw[q + 1:q + 1 + stride]); q += 1 + stride
        if ft == 1:
            for i in range(bpp, stride): line[i] = (line[i] + line[i - bpp]) & 255
        elif ft == 2:
            for i in range(stride): line[i] = (line[i] + prev[i]) & 255
        elif ft == 3:
            for i in range(stride): line[i] = (line[i] + (((line[i - bpp] if i >= bpp else 0) + prev[i]) >> 1)) & 255
        elif ft == 4:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0; b = prev[i]; c = prev[i - bpp] if i >= bpp else 0
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                pr = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
                line[i] = (line[i] + pr) & 255
        prev = line
        if bpp == 4:
            out[y * w * 4:(y + 1) * w * 4] = line
        else:
            for x in range(w):
                out[(y * w + x) * 4:(y * w + x) * 4 + 3] = line[x * 3:x * 3 + 3]; out[(y * w + x) * 4 + 3] = 255
    return w, h, bytes(out)


def png_bytes(w, h, rgba, alpha=True):
    bpp = 4 if alpha else 3
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        if alpha:
            raw += rgba[y * w * 4:(y + 1) * w * 4]
        else:
            row = rgba[y * w * 4:(y + 1) * w * 4]
            for x in range(w): raw += row[x * 4:x * 4 + 3]

    def chunk(t, d):
        c = struct.pack('>I', len(d)) + t + d
        return c + struct.pack('>I', zlib.crc32(t + d) & 0xFFFFFFFF)
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6 if alpha else 2, 0, 0, 0)) +
            chunk(b'IDAT', zlib.compress(bytes(raw), 6)) + chunk(b'IEND', b''))


# ---------------------------------------------------------------- mesh
class Mesh:
    """mats: dicts {png: bytes, w, h, rgba, ms, mt (0 wrap/1 mirror/2 clamp), mask}; png None = untextured.
    groups: one per material: {mat: index, pos: [(x,y,z)], uv: [(u,v)], col: [(r,g,b)], idx: [i...]}"""
    def __init__(self):
        self.mats, self.groups = [], []

    def bbox(self):
        lo, hi = [1e30] * 3, [-1e30] * 3
        for g in self.groups:
            for p in g['pos']:
                for a in range(3):
                    lo[a] = min(lo[a], p[a]); hi[a] = max(hi[a], p[a])
        return lo, hi

    def counts(self):
        return sum(len(g['idx']) // 3 for g in self.groups), sum(len(g['pos']) for g in self.groups)

    def shift(self, d):
        for g in self.groups:
            g['pos'] = [(p[0] - d[0], p[1] - d[1], p[2] - d[2]) for p in g['pos']]


def load_exports(dirs):
    """Load export_mesh outputs and place them in world space (game feet), returned as an RH metre mesh
    plus per-export info. Duplicate vertices are merged per material."""
    mesh = Mesh()
    matidx, gidx, infos = {}, {}, []
    for d in dirs:
        meta = json.load(open(os.path.join(d, 'meta.json')))
        vb = open(os.path.join(d, 'verts.bin'), 'rb').read()
        R, P = meta['rot'], meta['pos']
        tex = []
        for t in meta['textures']:
            data = open(os.path.join(d, t['file']), 'rb').read() if t['ok'] else None
            tex.append((data, t))
        for dr in meta['draws']:
            ti = dr['tex']
            if ti >= 0 and tex[ti][0]:
                data, t = tex[ti]
                key = (hashlib.sha1(data).hexdigest(), t['mode_s'], t['mode_t'])
            else:
                data, t, key = None, None, ('vc', 0, 0)
            if key not in matidx:
                m = {'png': data, 'w': 0, 'h': 0, 'rgba': None, 'ms': 0, 'mt': 0, 'mask': False}
                if data:
                    m['w'], m['h'], m['rgba'] = read_png(data)
                    m['ms'], m['mt'] = t['mode_s'], t['mode_t']
                    m['mask'] = min(m['rgba'][3::4]) < 128
                matidx[key] = len(mesh.mats); mesh.mats.append(m)
                gidx[key] = len(mesh.groups)
                mesh.groups.append({'mat': matidx[key], 'pos': [], 'uv': [], 'col': [], 'idx': [], 'map': {}})
            g = mesh.groups[gidx[key]]
            tri = []
            for i in range(dr['first'], dr['first'] + dr['n']):
                x, y, z, u, v, r, gg, b, a = struct.unpack_from('<5f4B', vb, i * 24)
                x, y, z = x / 16.0, y / 16.0, z / 16.0
                wx = x * R[0] + y * R[3] + z * R[6] + P[0]
                wy = x * R[1] + y * R[4] + z * R[7] + P[1]
                wz = x * R[2] + y * R[5] + z * R[8] + P[2]
                pos = (round(wx * FT, 5), round(wy * FT, 5), round(-wz * FT, 5))
                k = (pos, round(u, 5), round(v, 5), r, gg, b)
                j = g['map'].get(k)
                if j is None:
                    j = g['map'][k] = len(g['pos'])
                    g['pos'].append(pos); g['uv'].append((u, v)); g['col'].append((r, gg, b))
                tri.append(j)
                if len(tri) == 3:
                    if len({tri[0], tri[1], tri[2]}) == 3:
                        g['idx'] += tri       # original order is front-facing (CCW) in glTF: the x-mirrored game view
                                                  # and the z negation here are both reflections, together a rotation
                    tri = []
        infos.append(meta)
    for g in mesh.groups: del g['map']
    return mesh, infos


def recentre(mesh):
    lo, hi = mesh.bbox()
    org = ((lo[0] + hi[0]) / 2, lo[1], (lo[2] + hi[2]) / 2)
    mesh.shift(org)
    return org


# ---------------------------------------------------------------- GLB
def write_glb(path, mesh):
    binb = bytearray()
    views, accs, imgs, texs, samps, mats, prims = [], [], [], [], [], [], []

    def view(data, target=None):
        while len(binb) % 4: binb.append(0)
        v = {'buffer': 0, 'byteOffset': len(binb), 'byteLength': len(data)}
        if target: v['target'] = target
        binb.extend(data); views.append(v)
        return len(views) - 1

    def acc(vi, ctype, count, typ, lo=None, hi=None, norm=False):
        a = {'bufferView': vi, 'componentType': ctype, 'count': count, 'type': typ}
        if lo is not None: a['min'], a['max'] = lo, hi
        if norm: a['normalized'] = True
        accs.append(a)
        return len(accs) - 1
    wrap = {0: 10497, 1: 33648, 2: 33071}
    for mi, m in enumerate(mesh.mats):
        mat = {'name': 'mat%d' % mi, 'doubleSided': True,
               'pbrMetallicRoughness': {'baseColorFactor': [1, 1, 1, 1], 'metallicFactor': 0.0, 'roughnessFactor': 1.0}}
        if m['mask']: mat['alphaMode'] = 'MASK'; mat['alphaCutoff'] = 0.5
        if m['png']:
            imgs.append({'bufferView': view(m['png']), 'mimeType': 'image/png'})
            samps.append({'magFilter': 9729, 'minFilter': 9987, 'wrapS': wrap[m['ms']], 'wrapT': wrap[m['mt']]})
            texs.append({'source': len(imgs) - 1, 'sampler': len(samps) - 1})
            mat['pbrMetallicRoughness']['baseColorTexture'] = {'index': len(texs) - 1}
        mats.append(mat)
    for g in mesh.groups:
        if not g['idx']: continue
        n = len(g['pos'])
        lo = [min(p[a] for p in g['pos']) for a in range(3)]; hi = [max(p[a] for p in g['pos']) for a in range(3)]
        a_pos = acc(view(b''.join(struct.pack('<3f', *p) for p in g['pos']), 34962), 5126, n, 'VEC3', lo, hi)
        a_uv = acc(view(b''.join(struct.pack('<2f', *u) for u in g['uv']), 34962), 5126, n, 'VEC2')
        a_col = acc(view(b''.join(struct.pack('<4B', c[0], c[1], c[2], 255) for c in g['col']), 34962), 5121, n, 'VEC4', norm=True)
        a_idx = acc(view(struct.pack('<%dI' % len(g['idx']), *g['idx']), 34963), 5125, len(g['idx']), 'SCALAR')
        attrs = {'POSITION': a_pos, 'COLOR_0': a_col}
        if mesh.mats[g['mat']]['png']: attrs['TEXCOORD_0'] = a_uv
        prims.append({'attributes': attrs, 'indices': a_idx, 'material': g['mat'], 'mode': 4})
    doc = {'asset': {'version': '2.0', 'generator': 'tools/remaster/export_mesh.py'},
           'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0, 'name': 'model'}], 'meshes': [{'primitives': prims, 'name': 'model'}],
           'materials': mats, 'accessors': accs, 'bufferViews': views, 'buffers': [{'byteLength': len(binb)}]}
    if imgs: doc['images'], doc['textures'], doc['samplers'] = imgs, texs, samps
    js = json.dumps(doc, separators=(',', ':')).encode()
    js += b' ' * (-len(js) % 4)
    while len(binb) % 4: binb.append(0)
    with open(path, 'wb') as f:
        f.write(struct.pack('<4sII', b'glTF', 2, 12 + 8 + len(js) + 8 + len(binb)))
        f.write(struct.pack('<I4s', len(js), b'JSON') + js + struct.pack('<I4s', len(binb), b'BIN\0') + bytes(binb))


def read_glb(path):
    d = open(path, 'rb').read()
    magic, ver, tot = struct.unpack_from('<4sII', d, 0)
    assert magic == b'glTF' and ver == 2
    jl, _ = struct.unpack_from('<I4s', d, 12)
    doc = json.loads(d[20:20 + jl])
    bl, _ = struct.unpack_from('<I4s', d, 20 + jl)
    binb = d[28 + jl:28 + jl + bl]

    def arr(ai, fmt, nc):
        a = doc['accessors'][ai]; v = doc['bufferViews'][a['bufferView']]
        n = a['count']
        flat = struct.unpack_from('<%d%s' % (n * nc, fmt), binb, v['byteOffset'] + a.get('byteOffset', 0))
        return [flat[i * nc:(i + 1) * nc] for i in range(n)] if nc > 1 else list(flat)
    mesh = Mesh()
    for m in doc['materials']:
        pb = m['pbrMetallicRoughness']
        e = {'png': None, 'w': 0, 'h': 0, 'rgba': None, 'ms': 0, 'mt': 0, 'mask': m.get('alphaMode') == 'MASK'}
        if 'baseColorTexture' in pb:
            t = doc['textures'][pb['baseColorTexture']['index']]
            v = doc['bufferViews'][doc['images'][t['source']]['bufferView']]
            e['png'] = binb[v['byteOffset']:v['byteOffset'] + v['byteLength']]
            e['w'], e['h'], e['rgba'] = read_png(e['png'])
            s = doc['samplers'][t['sampler']]
            inv = {10497: 0, 33648: 1, 33071: 2}
            e['ms'], e['mt'] = inv[s['wrapS']], inv[s['wrapT']]
        mesh.mats.append(e)
    for p in doc['meshes'][0]['primitives']:
        at = p['attributes']
        g = {'mat': p['material'], 'pos': arr(at['POSITION'], 'f', 3),
             'uv': arr(at['TEXCOORD_0'], 'f', 2) if 'TEXCOORD_0' in at else [(0, 0)] * doc['accessors'][at['POSITION']]['count'],
             'col': [c[:3] for c in arr(at['COLOR_0'], 'B', 4)], 'idx': arr(p['indices'], 'I', 1)}
        mesh.groups.append(g)
    return mesh


# ---------------------------------------------------------------- OBJ
def write_obj(outdir, mesh, base='model'):
    names = []
    # most-used texture -> model.png, others tex_N.png
    use = {}
    for g in mesh.groups: use[g['mat']] = use.get(g['mat'], 0) + len(g['idx']) // 3
    tex_ids = [i for i, m in enumerate(mesh.mats) if m['png']]
    main = max(tex_ids, key=lambda i: use.get(i, 0)) if tex_ids else None
    fn = {}
    for i in tex_ids:
        fn[i] = base + '.png' if i == main else 'tex_%d.png' % i
        open(os.path.join(outdir, fn[i]), 'wb').write(mesh.mats[i]['png'])
    with open(os.path.join(outdir, base + '.mtl'), 'w') as f:
        for i, m in enumerate(mesh.mats):
            f.write('newmtl mat%d\nKa 1 1 1\nKd 1 1 1\nKs 0 0 0\nd 1\nillum 1\n' % i)
            if i in fn: f.write('map_Kd %s\n' % fn[i])
            f.write('\n')
    with open(os.path.join(outdir, base + '.obj'), 'w') as f:
        f.write('# units: metres, Y up, right-handed; origin at base centre\nmtllib %s.mtl\n' % base)
        off = 0
        for g in mesh.groups:
            if not g['idx']: continue
            f.write('o mat%d\nusemtl mat%d\n' % (g['mat'], g['mat']))
            for p in g['pos']: f.write('v %.5f %.5f %.5f\n' % p)
            for u in g['uv']: f.write('vt %.6f %.6f\n' % (u[0], 1.0 - u[1]))
            for k in range(0, len(g['idx']), 3):
                a, b, c = (off + j + 1 for j in g['idx'][k:k + 3])
                f.write('f %d/%d %d/%d %d/%d\n' % (a, a, b, b, c, c))
            off += len(g['pos'])


# ---------------------------------------------------------------- rasterizer
def _sample(m, u, v):
    w, h, px = m['w'], m['h'], m['rgba']
    fx, fy = u * w - 0.5, v * h - 0.5
    x0, y0 = math.floor(fx), math.floor(fy)
    tx, ty = fx - x0, fy - y0
    out = [0, 0, 0, 0]
    for dy, wy in ((0, 1 - ty), (1, ty)):
        yy = _wrap(y0 + dy, h, m['mt'])
        for dx, wx in ((0, 1 - tx), (1, tx)):
            xx = _wrap(x0 + dx, w, m['ms'])
            o = (yy * w + xx) * 4
            ww = wx * wy
            out[0] += px[o] * ww; out[1] += px[o + 1] * ww; out[2] += px[o + 2] * ww; out[3] += px[o + 3] * ww
    return out


def _wrap(i, n, mode):
    if mode == 2: return 0 if i < 0 else (n - 1 if i >= n else i)
    if mode == 1:
        i %= 2 * n
        return i if i < n else 2 * n - 1 - i
    return i % n


def _norm(a):
    l = math.sqrt(sum(x * x for x in a)) or 1.0
    return [x / l for x in a]


def _cross(a, b): return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
def _sub(a, b): return [a[i] - b[i] for i in range(3)]
def _dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def render(mesh, W, H, eye, target, fov=32.0, ss=2, bg=(200, 200, 200), shade=True):
    """Software render (perspective, z-buffer, bilinear textures, vertex colour, soft directional shading). Returns RGBA bytes W*H*4."""
    w2, h2 = W * ss, H * ss
    fwd = _norm(_sub(target, eye)); right = _norm(_cross(fwd, [0, 1, 0])); up = _cross(right, fwd)
    f = 1.0 / math.tan(math.radians(fov) / 2) * h2 / 2
    light = _norm([-0.5 * right[i] + 0.8 * up[i] - 0.6 * fwd[i] for i in range(3)])
    zb = [0.0] * (w2 * h2)
    col = bytearray(bytes(bg) * (w2 * h2)) if False else bytearray(w2 * h2 * 3)
    for i in range(w2 * h2): col[i * 3:i * 3 + 3] = bytes(bg)
    for g in mesh.groups:
        m = mesh.mats[g['mat']]
        tex = m['rgba'] is not None
        pr = []
        for p in g['pos']:
            d = _sub(p, eye)
            x, y, z = _dot(d, right), _dot(d, up), _dot(d, fwd)
            pr.append((w2 / 2 + f * x / z, h2 / 2 - f * y / z, 1.0 / z) if z > 0.01 else None)
        for k in range(0, len(g['idx']), 3):
            ia, ib, ic = g['idx'][k:k + 3]
            A, B, C = pr[ia], pr[ib], pr[ic]
            if not (A and B and C): continue
            area = (B[0] - A[0]) * (C[1] - A[1]) - (C[0] - A[0]) * (B[1] - A[1])
            if abs(area) < 1e-9: continue
            sh = 1.0
            if shade:
                n = _norm(_cross(_sub(g['pos'][ib], g['pos'][ia]), _sub(g['pos'][ic], g['pos'][ia])))
                sh = 0.62 + 0.38 * abs(_dot(n, light))
            ymin = max(0, int(math.floor(min(A[1], B[1], C[1])))); ymax = min(h2 - 1, int(math.ceil(max(A[1], B[1], C[1]))))
            xl, xh = max(0, int(math.floor(min(A[0], B[0], C[0])))), min(w2 - 1, int(math.ceil(max(A[0], B[0], C[0]))))
            inv = 1.0 / area
            # barycentric: l0 = ((B-P)x(C-P)) ...; use edge functions
            e0a, e0b = (B[1] - C[1]) * inv, (C[0] - B[0]) * inv; e0c = (B[0] * C[1] - C[0] * B[1]) * inv
            e1a, e1b = (C[1] - A[1]) * inv, (A[0] - C[0]) * inv; e1c = (C[0] * A[1] - A[0] * C[1]) * inv
            u0, v0 = g['uv'][ia]; u1, v1 = g['uv'][ib]; u2, v2 = g['uv'][ic]
            c0, c1, c2 = g['col'][ia], g['col'][ib], g['col'][ic]
            iw0, iw1, iw2 = A[2], B[2], C[2]
            for y in range(ymin, ymax + 1):
                py = y + 0.5
                # l0 >= 0, l1 >= 0, l2 = 1-l0-l1 >= 0 -> span in x
                lo, hi = xl, xh
                ok = True
                for a_, b_, c_, kind in ((e0a, e0b, e0c, 0), (e1a, e1b, e1c, 0), (-(e0a + e1a), -(e0b + e1b), 1 - (e0c + e1c), 0)):
                    base = b_ * py + c_            # l = a_*x + base >= 0
                    if abs(a_) < 1e-12:
                        if base < 0: ok = False; break
                    else:
                        x0 = -base / a_
                        if a_ > 0: lo = max(lo, int(math.ceil(x0 - 0.5)))
                        else: hi = min(hi, int(math.floor(x0 - 0.5)))
                if not ok or lo > hi: continue
                row = y * w2
                for x in range(lo, hi + 1):
                    px_ = x + 0.5
                    l0 = e0a * px_ + e0b * py + e0c; l1 = e1a * px_ + e1b * py + e1c; l2 = 1 - l0 - l1
                    iw = l0 * iw0 + l1 * iw1 + l2 * iw2
                    if iw <= zb[row + x]: continue
                    r_ = (l0 * c0[0] * iw0 + l1 * c1[0] * iw1 + l2 * c2[0] * iw2) / iw
                    g_ = (l0 * c0[1] * iw0 + l1 * c1[1] * iw1 + l2 * c2[1] * iw2) / iw
                    b_ = (l0 * c0[2] * iw0 + l1 * c1[2] * iw1 + l2 * c2[2] * iw2) / iw
                    if tex:
                        u = (l0 * u0 * iw0 + l1 * u1 * iw1 + l2 * u2 * iw2) / iw
                        v = (l0 * v0 * iw0 + l1 * v1 * iw1 + l2 * v2 * iw2) / iw
                        t = _sample(m, u, v)
                        if m['mask'] and t[3] < 128: continue
                        r_, g_, b_ = r_ * t[0] / 255, g_ * t[1] / 255, b_ * t[2] / 255
                    zb[row + x] = iw
                    o = (row + x) * 3
                    col[o] = min(255, int(r_ * sh)); col[o + 1] = min(255, int(g_ * sh)); col[o + 2] = min(255, int(b_ * sh))
    if ss == 1:
        rgb = bytes(col)
    else:   # box downsample
        rgb = bytearray(W * H * 3)
        n = ss * ss
        for y in range(H):
            rows = [col[((y * ss + j) * w2) * 3:((y * ss + j + 1) * w2) * 3] for j in range(ss)]
            for c in range(3):
                for x in range(W):
                    s = 0
                    for r in rows:
                        for i in range(ss): s += r[(x * ss + i) * 3 + c]
                    rgb[(y * W + x) * 3 + c] = s // n
    out = bytearray(W * H * 4)
    out[0::4] = rgb[0::3]; out[1::4] = rgb[1::3]; out[2::4] = rgb[2::3]; out[3::4] = b'\xff' * (W * H)
    return bytes(out)


def view_cam(mesh, az, el, fov=32.0, fill=1.0):
    """Camera looking at the bbox centre from azimuth az (deg; 0 = +Z side, 90 = +X) and elevation el, fitted to the bounding sphere."""
    lo, hi = mesh.bbox()
    c = [(lo[i] + hi[i]) / 2 for i in range(3)]
    r = 0.5 * math.sqrt(sum((hi[i] - lo[i]) ** 2 for i in range(3)))
    dist = r / math.sin(math.radians(fov) / 2) * fill
    a, e = math.radians(az), math.radians(el)
    eye = [c[0] + dist * math.cos(e) * math.sin(a), c[1] + dist * math.sin(e), c[2] + dist * math.cos(e) * math.cos(a)]
    return eye, c


# ---------------------------------------------------------------- driver
def run_exports(exe, dump, nodes, lod, workdir):
    dirs = []
    for n in nodes:
        d = os.path.join(workdir, 'n%d' % n)
        out = subprocess.run([exe, dump, '--node', str(n), '--lod', str(lod), '--out', d], capture_output=True, text=True)
        if out.returncode: raise SystemExit('export_mesh failed for node %d: %s' % (n, out.stderr))
        dirs.append(d)
    return dirs


def parse_nodes(s):
    out = []
    for part in s.split(','):
        if '-' in part: a, b = part.split('-'); out += list(range(int(a), int(b) + 1))
        else: out.append(int(part))
    return out


def cmd_build(a):
    os.makedirs(a.out, exist_ok=True)
    work = tempfile.mkdtemp(prefix='export_mesh_')
    nodes = parse_nodes(a.nodes)
    dirs = run_exports(a.exe, a.dump, nodes, a.lod, work)
    mesh, infos = load_exports(dirs)
    # draw-time sanity: winding. Fraction of triangles whose normal points up (|ny| dominant) with ny>0
    up = tot = 0
    for g in mesh.groups:
        P = g['pos']
        for k in range(0, len(g['idx']), 3):
            p0, p1, p2 = (P[j] for j in g['idx'][k:k + 3])
            n = _cross(_sub(p1, p0), _sub(p2, p0))
            if abs(n[1]) > math.hypot(n[0], n[2]):
                tot += 1; up += n[1] > 0
    lo0, hi0 = mesh.bbox()
    org = recentre(mesh)
    glb = os.path.join(a.out, 'model.glb')
    write_glb(glb, mesh)
    write_obj(a.out, mesh)
    back = read_glb(glb)
    tris, verts = back.counts()
    lo, hi = back.bbox()
    # preview: 3/4 aerial from the GLB
    eye, tgt = view_cam(back, a.preview_az, a.preview_el, fill=a.fill)
    open(os.path.join(a.out, 'preview.png'), 'wb').write(png_bytes(a.preview_w, a.preview_h, render(back, a.preview_w, a.preview_h, eye, tgt, ss=2)))
    if a.renders:
        for name, az in (('front', 0), ('back', 180), ('left', -90), ('threequarter', 40)):
            eye, tgt = view_cam(back, az, 12 if name != 'threequarter' else 22, fill=0.8)
            open(os.path.join(a.out, 'render_%s.png' % name), 'wb').write(png_bytes(1024, 1024, render(back, 1024, 1024, eye, tgt, ss=2, bg=(205, 205, 205))))
    first = infos[0]
    with open(os.path.join(a.out, 'info.txt'), 'w') as f:
        f.write('%s\n' % (a.name or os.path.basename(a.out.rstrip('/'))))
        f.write('source dump: %s (Track 1 race capture)\n' % os.path.basename(a.dump))
        for i in infos:
            f.write('  scene node %d @%s: model %s (OBHD record %s), LOD%d display list %s, placement record %s\n' %
                    (i['node'], i['node_addr'], i['name'], i['model_record'], i['lod'], i['stream'], i['placement_addr']))
            R, P = i['rot'], i['pos']
            yaw = math.degrees(math.atan2(R[2], R[0]))
            f.write('    world position (game ft, x east / y up / z north, left-handed): %.2f %.2f %.2f\n' % tuple(P))
            f.write('    rotation rows: %s  (yaw about Y %.1f deg)\n' % (' | '.join(' '.join('%g' % v for v in R[r * 3:r * 3 + 3]) for r in range(3)), yaw))
        f.write('triangles: %d   vertices (duplicates merged): %d   materials: %d (%d textured)\n' %
                (tris, verts, len(back.mats), sum(1 for m in back.mats if m['png'])))
        f.write('bounding box after export (m, glTF Y-up right-handed, origin = base centre): min %.3f %.3f %.3f  max %.3f %.3f %.3f\n' % (*lo, *hi))
        f.write('size (m): %.2f x %.2f x %.2f  (w x h x d)   in ft: %.1f x %.1f x %.1f\n' % (hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2],
                (hi[0] - lo[0]) / FT, (hi[1] - lo[1]) / FT, (hi[2] - lo[2]) / FT))
        f.write('origin (base centre) in game world ft: x %.2f  y %.2f  z %.2f   (glTF x = game x, y = game y, z = -game z; metres = 0.3048 ft)\n' %
                (org[0] / FT, org[1] / FT, -org[2] / FT))
        if a.ref:
            rx, ry, rz = (float(v) for v in a.ref.split(',')[:3])
            ox, oy, oz = org[0] / FT, org[1] / FT, -org[2] / FT
            dx, dz = ox - rx, oz - rz
            f.write('relative to reference point %s ft: %.0f ft away (dx %.0f east, dy %.0f up, dz %.0f north); compass bearing %.0f deg (0 = north, 90 = east)\n' %
                    (a.ref, math.sqrt(dx * dx + dz * dz), dx, oy - ry, dz, math.degrees(math.atan2(dx, dz)) % 360))
        f.write('note: x/z are in the game convention mirrored for glTF (see export_mesh.py); front faces are counter-clockwise as in the display list\n')
    print('wrote %s: %d tris, %d verts, size %.1f x %.1f x %.1f m' % (a.out, tris, verts, hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]))
    return mesh


def cmd_survey(a):
    work = tempfile.mkdtemp(prefix='export_mesh_')
    nodes = parse_nodes(a.nodes)
    cols = a.cols; cell = a.cell
    rows = (len(nodes) + cols - 1) // cols
    sheet = bytearray(b'\xc8' * (cols * cell * rows * cell * 4))
    for i, n in enumerate(nodes):
        try:
            d = run_exports(a.exe, a.dump, [n], 0, work)
            mesh, _ = load_exports(d)
            if not mesh.groups: continue
            recentre(mesh)
            eye, tgt = view_cam(mesh, 35, 28)
            img = render(mesh, cell, cell, eye, tgt, ss=1)
        except Exception as e:
            print('node', n, 'failed', e); continue
        ox, oy = (i % cols) * cell, (i // cols) * cell
        for y in range(cell):
            o = ((oy + y) * cols * cell + ox) * 4
            sheet[o:o + cell * 4] = img[y * cell * 4:(y + 1) * cell * 4]
        for x in range(cell):                      # 1px frame
            for yy in (0, cell - 1):
                o = ((oy + yy) * cols * cell + ox + x) * 4; sheet[o:o + 3] = b'\x20\x20\x20'
    open(a.out, 'wb').write(png_bytes(cols * cell, rows * cell, bytes(sheet)))
    print('sheet %s: nodes %s (row-major, %d columns)' % (a.out, a.nodes, cols))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest='cmd', required=True)
    for name in ('build', 'survey'):
        p = sp.add_parser(name)
        p.add_argument('--dump', required=True); p.add_argument('--exe', required=True)
        p.add_argument('--out', required=True); p.add_argument('--nodes', required=True)
    b = sp.choices['build']
    b.add_argument('--lod', type=int, default=0); b.add_argument('--name'); b.add_argument('--renders', action='store_true')
    b.add_argument('--preview-w', type=int, default=1024); b.add_argument('--preview-h', type=int, default=768)
    b.add_argument('--preview-az', type=float, default=35); b.add_argument('--preview-el', type=float, default=28)
    b.add_argument('--fill', type=float, default=0.82)
    b.add_argument('--ref', help='x,y,z game ft of a reference point (e.g. the start grid) to report the offset from')
    s = sp.choices['survey']
    s.add_argument('--cell', type=int, default=160); s.add_argument('--cols', type=int, default=8)
    a = ap.parse_args()
    {'build': cmd_build, 'survey': cmd_survey}[a.cmd](a)


if __name__ == '__main__':
    main()
