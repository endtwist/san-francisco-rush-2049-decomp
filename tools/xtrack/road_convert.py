#!/opt/homebrew/bin/python3.13
"""Arcade San Francisco Rush 2049 `roaddat.rom` (one collision block) -> N64 road/collision
resource (the `NNN_road_<LEVEL>.bin` layout, docs/093-n64-road-format.md).

    road_convert.py ROADDAT OUT.bin [--block NAME|INDEX] [--report OUT.json]

Extra, non-original content tooling (docs/094). Every rule below is either a straight
re-encoding of the arcade data or was measured on arcade TE TRACK1 against the N64 ROM's own
track1 road resource (docs/093-n64-road-format.md sec. 3). Rules marked SYNTH are synthesized; each says why.

Sections written (N64 order: header, segments, quadtree nodes, polys, vertices, movers,
vertex-index lists, poly lists):

segments (0x84 B)   = arcade PATH records, 33 floats, re-encoded:
    origin = T fpos;  frame = T fuvs^T T^T;  ve = T ve                       (data, exact)
    vl, vr = normalize(T lerp(vl, vr, 1/4)), normalize(T lerp(vl, vr, 3/4))  (data, measured rule)
    fwidth, wl, ml, wr, mr halved; w, m0, m1 unchanged                       (data, measured rule)
    m0l, m0r = lerp(m0l, m0r, 1/4), lerp(m0l, m0r, 3/4); m1l/m1r the same    (data, measured rule)
    T = road (x north, y east, z down) -> N64 (x east, y up, z north), no translation.
    Order: N64 wraps segment n-1 to 0, the arcade wraps the last PATH to `pathloop`.
    SYNTH (only if pathloop > 0): segments are rotated to start at pathloop and one copy of
    the pathloop record is inserted after the last one, so every arcade p0 -> p1 pair is the
    same pair on N64.
polys (24 B)        = arcade SURF records:
    flags: type = f & 0xF; vis nibble kept except on walls (type 5 -> 0x05, measured 0x55 -> 0x05);
           water vis (0x2_) -> type 2 + vis 2 (measured 0x21 -> 0x22; 16 = 16 on TRACK1);
           0x1000 smooth kept; arcade 0x0F00 (boost) dropped: N64 0x0F00 is a bank/slope code
           with different meaning (SYNTH: drop, reported).
    attr = vertex count (low nibble). SYNTH: N64 upper attr bits (skid-mark / sound class,
           0x30 / 0x7F0) have no arcade source; 0 = the most common N64 value (78% on track1).
    frame = T U^T T^T (S16, exact integer re-arrangement of the arcade uvs; the same rule as
    the segments). Arcade vertex k = vertex 0 + uvs @ v_k (tools/arcade/export_gltf.py uses
    uvs^T @ v_k, which misplaces every non-first vertex: docs/093-n64-road-format.md sec. 3.3).
    surfaces with < 3 vertices or vertices beyond 30,000 ft are dropped (degenerate, garbage
    uvs; 6 on TRACK1, 0 on the two cut courses); surfaces with > 15
    vertices are split into fans of <= 15 (N64 attr nibble / idx[16] limit). SYNTH, reported.
vertices (8 B)      = vertex 0 world (T * arcade world), others local = frame * (p - v0),
    quantised to 1/32 ft (s16 + 5-bit fractions). Identical triples are shared.
vertex-index lists  = N64 run-length encoding + trailing u16 segment index (= the arcade
    vlist's trailing PATH index, remapped by the segment order above; the arcade stores it only
    for smooth 0x1000 surfaces, the N64 always: 0 is written for the others, which never read it).
quadtree + poly lists: SYNTH (N64-format quadtree rebuilt from the geometry; the arcade STREE
    has the same descent rule but 1/40 ft bounds). Rules measured on N64 track1: child bounds =
    the parent's quadrant (mid = (a+b)>>1), a leaf list holds exactly the polys whose xz
    footprint intersects the closed quadrant (97.8% of track1 leaves equal, 99.7% superset),
    split while a quadrant holds > 10 polys (> 20 below 37 ft), down to ~5 ft.
movers (32 B)       = none (count 0). SYNTH: the arcade moving collision blocks are separate
    roaddat blocks driven by arcade code; the two cut courses have none.
"""
import argparse, json, math, os, struct, sys
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import frames as FR

S16ONE = 16384.0
UNITS = 40.0


# ------------------------------------------------------------------ arcade parse
def parse_blocks(d):
    """Arcade roaddat blocks (2049 layout, see tools/arcade/export_gltf.py), keeping the
    trailing PATH index of smooth surfaces' vertex lists, with vertex k = v0 + uvs @ v_k."""
    o, blocks = 0, []
    while o + 64 <= len(d):
        tb, tn, sn, vn, pn, sl, vl = struct.unpack_from('<7i', d, o)
        if tn <= 0 or sn <= 0 or vn <= 0:
            break
        name = d[o + 0x1C:o + 0x2C].split(b'\0')[0].decode('latin-1')
        ps, pe, pl = struct.unpack_from('<3h', d, o + 0x3A)
        t = o + 64; s = t + 36 * tn; v = s + 28 * sn; p = v + 12 * vn; slo = p + 164 * pn; vlo = slo + 2 * sl
        end = vlo + 2 * vl
        V = np.frombuffer(d, '<i4', 3 * vn, v).reshape(vn, 3).astype(np.float64)
        surfs = []
        for i in range(sn):
            fl, snd, cut = struct.unpack_from('<3H', d, s + 28 * i)
            uv = struct.unpack_from('<9h', d, s + 28 * i + 6)
            vli, = struct.unpack_from('<i', d, s + 28 * i + 24)
            cnt, = struct.unpack_from('<H', d, vlo + 2 * vli)
            idx = struct.unpack_from('<%dH' % cnt, d, vlo + 2 * vli + 2)
            # the trailing PATH index is present only for smooth (0x1000) surfaces
            pidx = struct.unpack_from('<H', d, vlo + 2 * (vli + 1 + cnt))[0] if fl & 0x1000 else None
            U = np.array(uv, np.float64).reshape(3, 3) / S16ONE
            x0 = V[idx[0]]
            pts = [x0] + [x0 + U @ V[k] for k in idx[1:]]      # uvs @ v (docs/093-n64-road-format.md sec. 3.3)
            surfs.append(dict(flags=fl, snd=snd, cut=cut, uvs=uv, pts=np.array(pts) / UNITS, path=pidx))
        paths = []
        for i in range(pn):
            f = struct.unpack_from('<33f', d, p + 164 * i)
            paths.append(np.array(f, np.float64))
        blocks.append(dict(name=name, snum=sn, pnum=pn, pathstart=ps, pathend=pe, pathloop=pl,
                           surfs=surfs, paths=paths))
        o = (end + 3) & ~3
    return blocks


# ------------------------------------------------------------------ segments
def convert_path(f):
    """One arcade PATH (33 floats: fpos, fuvs, ve, vl, vr, fwidth, w, m0, m1, wl, ml, wr, mr,
    m0l, m0r, m1l, m1r) -> one N64 segment (33 floats, same field order)."""
    out = np.zeros(33)
    out[0:3] = FR.pos(f[0:3])
    out[3:12] = FR.frame_path(f[3:12]).reshape(-1)
    out[12:15] = FR.pos(f[12:15])
    vl, vr = f[15:18], f[18:21]
    for k, u in ((15, 0.25), (18, 0.75)):
        v = FR.pos(vl * (1 - u) + vr * u)
        n = math.sqrt(float(v @ v))
        out[k:k + 3] = v / n if n > 0 else v
    fwidth, w, m0, m1, wl, ml, wr, mr, m0l, m0r, m1l, m1r = f[21:33]
    out[21:25] = (fwidth / 2, w, m0, m1)
    out[25:29] = (wl / 2, ml / 2, wr / 2, mr / 2)
    out[29:33] = (m0l * .75 + m0r * .25, m0l * .25 + m0r * .75, m1l * .75 + m1r * .25, m1l * .25 + m1r * .75)
    return out


def segment_order(pnum, loop):
    """-> (list of arcade indices in N64 order, arcade index -> N64 index)."""
    if loop <= 0 or loop >= pnum:
        order = list(range(pnum))
    else:
        order = list(range(loop, pnum)) + [loop] + list(range(0, loop))
    remap = {}
    for n, a in enumerate(order):
        remap.setdefault(a, n)
    return order, remap


# ------------------------------------------------------------------ polys
def map_flags(f, rep):
    typ, vis = f & 0xF, (f >> 4) & 0xF
    out = f & 0x1000
    if f & 0x0F00:
        rep['dropped_boost_bits'] = rep.get('dropped_boost_bits', 0) + 1
    if f & ~0x1FFF & 0xFFFF:
        rep['dropped_high_bits'] = rep.get('dropped_high_bits', 0) + 1
    if typ == 5:
        out |= 5
    elif vis == 2:
        out |= 0x22
    else:
        out |= typ | (vis << 4)
    return out


def q32(x):
    i = np.round(np.asarray(x, np.float64) * 32.0).astype(np.int64)
    return i


def pack_vert(i3):
    x, y, z = (int(v) for v in i3)
    for c in (x, y, z):
        if not (-32768 * 32 <= c < 32768 * 32):
            raise ValueError('vertex out of s16 range: %r' % ((x, y, z),))
    frac = ((x & 31) << 10) | ((y & 31) << 5) | (z & 31)
    return struct.pack('>3hH', x >> 5, y >> 5, z >> 5, frac)


def enc_vidx(idx, seg):
    b = bytearray()
    i = 0
    while i < len(idx):
        run = 0
        while i + run + 1 < len(idx) and idx[i + run + 1] == idx[i] + run + 1 and run < 31:
            run += 1
        if idx[i] >= 0xE000:
            raise ValueError('vertex index too large for the run-length code')
        b += struct.pack('>H', idx[i])
        if run:
            b.append(0xE0 | run)
        i += run + 1
    b += struct.pack('>H', seg)
    return bytes(b)


def enc_polylist(lst):
    lst = sorted(set(lst))
    if len(lst) > 255:
        raise ValueError('poly list longer than 255')
    out = bytearray([len(lst)])
    i = 0
    while i < len(lst):
        run = 0
        while i + run + 1 < len(lst) and lst[i + run + 1] == lst[i] + run + 1 and run < 7:
            run += 1
        if lst[i] > 0x1FFF:
            raise ValueError('poly index > 8191')
        out += struct.pack('>H', (run << 13) | lst[i])
        i += run + 1
    return bytes(out)


# ------------------------------------------------------------------ quadtree (SYNTH)
def sat_rect(poly, x0, x1, z0, z1):
    if poly[:, 0].max() < x0 or poly[:, 0].min() > x1 or poly[:, 1].max() < z0 or poly[:, 1].min() > z1:
        return False
    rc = np.array([[x0, z0], [x1, z0], [x1, z1], [x0, z1]], np.float64)
    n = len(poly)
    for k in range(n):
        e = poly[(k + 1) % n] - poly[k]
        ax = np.array([-e[1], e[0]])
        if not ax.any():
            continue
        a = poly @ ax; b = rc @ ax
        if a.max() < b.min() or b.max() < a.min():
            return False
    return True


def mid(a, b):
    s = a + b
    if s < 0:
        s += 1
    return s >> 1


def build_quadtree(foot, split_big=10, split_small=20, small_ext=37, min_ext=5):
    """foot: list of (n,2) xz footprints (N64 world). Returns node tuples and leaf lists."""
    allp = np.concatenate(foot)
    x0, z0 = (int(math.floor(v)) - 1 for v in allp.min(0))
    x1, z1 = (int(math.ceil(v)) + 1 for v in allp.max(0))
    if not (-32768 <= x0 and x1 < 32768 and -32768 <= z0 and z1 < 32768):
        raise ValueError('course exceeds the s16 quadtree range')
    bb = np.array([[p[:, 0].min(), p[:, 0].max(), p[:, 1].min(), p[:, 1].max()] for p in foot])
    nodes = []          # [parent, x0, x1, z0, z1, kids(list of 4: ('node', i) / ('list', [...]) / None)]

    def members(cand, qx0, qx1, qz0, qz1):
        c = cand[(bb[cand, 1] >= qx0) & (bb[cand, 0] <= qx1) & (bb[cand, 3] >= qz0) & (bb[cand, 2] <= qz1)]
        return np.array([k for k in c if sat_rect(foot[k], qx0, qx1, qz0, qz1)], np.int64)

    def make(parent, nx0, nx1, nz0, nz1, cand):
        me = len(nodes)
        nodes.append([parent, nx0, nx1, nz0, nz1, [None] * 4])
        mx, mz = mid(nx0, nx1), mid(nz0, nz1)
        for q in range(4):
            qx = (mx, nx1) if q & 1 else (nx0, mx)
            qz = (nz0, mz) if q & 2 else (mz, nz1)
            m = members(cand, qx[0], qx[1], qz[0], qz[1])
            ext = max(qx[1] - qx[0], qz[1] - qz[0])
            lim = split_big if ext >= small_ext else split_small
            if len(m) > lim and ext > min_ext:
                k = make(me, qx[0], qx[1], qz[0], qz[1], m)
                nodes[me][5][q] = ('node', k)
            elif len(m):
                nodes[me][5][q] = ('list', m.tolist())
        return me

    make(-1, x0, x1, z0, z1, np.arange(len(foot)))
    return nodes


def encode_quadtree(nodes):
    pl = bytearray(b'\0')       # offset 0 = "no ground"; first list at offset 1 (as on track1)
    cache = {}
    out = bytearray()
    for n in nodes:
        parent, x0, x1, z0, z1, kids = n
        cm, ch = 0, [0, 0, 0, 0]
        for q, k in enumerate(kids):
            if k is None:
                continue
            if k[0] == 'node':
                cm |= 1 << q; ch[q] = k[1]
            else:
                key = tuple(k[1])
                if key not in cache:
                    cache[key] = len(pl); pl += enc_polylist(k[1])
                off = cache[key]
                if off > 0x1FFFF:
                    raise ValueError('poly-list bytes exceed 128 KB')
                if off & 0x10000:
                    cm |= 0x10 << q
                ch[q] = off & 0xFFFF
        out += struct.pack('>hBB4h4H', parent, 0, cm, x0, x1, z0, z1, *ch)
    if len(nodes) > 0xFFFF:
        raise ValueError('too many quadtree nodes')
    return bytes(out), bytes(pl)


# ------------------------------------------------------------------ main conversion
def convert(block, rep=None):
    rep = {} if rep is None else rep
    order, remap = segment_order(block['pnum'], block['pathloop'])
    segs = np.array([convert_path(block['paths'][a]) for a in order]) if order else np.zeros((0, 33))
    rep['segments'] = len(segs); rep['segment_copy_inserted'] = len(order) - block['pnum']

    verts, vmap = [], {}

    def vid(i3):
        k = tuple(int(v) for v in i3)
        if k not in vmap:
            vmap[k] = len(verts); verts.append(k)
        return vmap[k]

    polys, vidx, foot, src = bytearray(), bytearray(), [], []
    rep['dropped_degenerate'] = 0; rep['split_large'] = 0
    for si, s in enumerate(block['surfs']):
        p = FR.pos(s['pts'])
        if len(p) < 3 or not np.all(np.abs(p) < 30000):
            rep['dropped_degenerate'] += 1      # < 3 vertices, or garbage far outside the course
            continue
        U = np.array(s['uvs'], np.float64).reshape(3, 3)
        Mi = FR.frame_surf_s16(U)                  # s16 integers
        M = Mi / S16ONE
        pieces = [list(range(len(p)))]
        if len(p) > 15:
            rep['split_large'] += 1
            pieces, k = [], 1
            while k < len(p) - 1:
                e = min(k + 13, len(p) - 1)
                pieces.append([0] + list(range(k, e + 1))); k = e
        for pc in pieces:
            q = p[pc]
            v0 = q32(q[0])
            v0w = v0 / 32.0
            loc = (M @ (q[1:] - v0w).T).T
            ids = [vid(v0)] + [vid(q32(l)) for l in loc]
            seg = remap[s['path']] if s['path'] is not None else 0
            off = len(vidx)
            if off > 0xFFFF:
                raise ValueError('vertex-index lists exceed 64 KB')
            vidx += enc_vidx(ids, seg)
            fl = map_flags(s['flags'], rep)
            polys += struct.pack('>HH9hH', fl, len(pc), *[int(x) for x in Mi.reshape(-1)], off)
            foot.append(q[:, [0, 2]]); src.append(si)
    npoly = len(polys) // 24
    if npoly > 0x2000:
        raise ValueError('more than 8192 polys (13-bit poly-list index)')
    if len(verts) > 0xE000:
        raise ValueError('too many vertices')
    nodes = build_quadtree(foot)
    nb, pl = encode_quadtree(nodes)
    vb = b''.join(pack_vert(v) for v in verts)
    hdr = struct.pack('>6HI', len(segs), len(nodes), npoly, len(verts), 0, len(vidx), len(pl))
    sb = b''.join(struct.pack('>33f', *row) for row in segs)
    out = hdr + sb + nb + bytes(polys) + vb + bytes(vidx) + pl
    rep.update(polys=npoly, vertices=len(verts), nodes=len(nodes), vidx_bytes=len(vidx), polylist_bytes=len(pl),
               bytes=len(out))
    leaves = [len(k[1]) for n in nodes for k in n[5] if k and k[0] == 'list']
    rep['leaves'] = len(leaves); rep['leaf_list_max'] = max(leaves) if leaves else 0
    rep['leaf_list_mean'] = float(np.mean(leaves)) if leaves else 0.0
    rep['poly_source_surface'] = src
    return out, rep


def requadtree(d):
    """Control for the quadtree synthesis: an N64 road resource with its own quadtree and poly
    lists replaced by build_quadtree's; every other section byte-identical."""
    import n64road as N
    r = N.parse(d)
    foot = [p[:, [0, 2]] for p in N.world_polys(r)]
    nodes = build_quadtree(foot)
    nb, pl = encode_quadtree(nodes)
    L, h = r['layout'], r['header']
    seg = d[L['segs'][0]:L['segs'][0] + 0x84 * h['segs']]
    mid_ = d[L['polys'][0]:L['vidx'][0] + h['vidx']]
    hdr = struct.pack('>6HI', h['segs'], len(nodes), h['polys'], h['verts'], h['movers'], h['vidx'], len(pl))
    return hdr + seg + nb + mid_ + pl, dict(nodes=len(nodes), polylist_bytes=len(pl))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('roaddat'); ap.add_argument('out')
    ap.add_argument('--block', default='0')
    ap.add_argument('--report')
    ap.add_argument('--requadtree', action='store_true', help='input is an N64 road resource: rebuild its quadtree only')
    a = ap.parse_args()
    if a.requadtree:
        out, rep = requadtree(open(a.roaddat, 'rb').read())
        open(a.out, 'wb').write(out); print(rep); return
    blocks = parse_blocks(open(a.roaddat, 'rb').read())
    b = blocks[int(a.block)] if a.block.isdigit() else next(x for x in blocks if x['name'] == a.block)
    out, rep = convert(b)
    open(a.out, 'wb').write(out)
    rep['block'] = b['name']
    if a.report:
        r2 = dict(rep); r2.pop('poly_source_surface', None)
        json.dump(r2, open(a.report, 'w'), indent=1)
    print({k: v for k, v in rep.items() if k != 'poly_source_surface'})


if __name__ == '__main__':
    main()
