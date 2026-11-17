#!/opt/homebrew/bin/python3.13
"""Parser for the N64 road/collision resource (resource ids 139..157, `NNN_road_<LEVEL>.bin`).

Layout (references/tracks-and-roads.md; loader = N64 0x800AB638 `road_tables_init`, decomp src/blob/func_800AB638.c),
big-endian, as the loader leaves it in RDRAM:

  header 16 B   u16 count[6], u32 polylist_bytes
                count[0] = road segments    (D_80152034, 0x84 B each; count read via [[0x801526F0]])
                count[1] = quadtree nodes   (D_80124EEC, 0x14 B)
                count[2] = polys            (D_801497F8, 0x18 B)
                count[3] = vertices         (D_8015201C, 8 B)
                count[4] = moving-surface records (D_801525EC, 0x20 B; count D_8015267C)
                count[5] = vertex-index-list bytes (D_80152568)
                then the poly-list bytes (D_80152460) to the end (u32 at +12)
  sections in that order, no padding.
"""
import struct
import numpy as np

SEG_SIZE = 0x84
SEG_FIELDS = ['origin', 'frame', 've', 'vl', 'vr', 'fwidth', 'w', 'm0', 'm1', 'wl', 'ml', 'wr', 'mr',
              'm0l', 'm0r', 'm1l', 'm1r']


def header(d):
    c = struct.unpack_from('>6H', d, 0)
    pl, = struct.unpack_from('>I', d, 12)
    return dict(segs=c[0], nodes=c[1], polys=c[2], verts=c[3], movers=c[4], vidx=c[5], polylist=pl)


def layout(h):
    o, L = 16, {}
    for k, sz in (('segs', SEG_SIZE), ('nodes', 20), ('polys', 24), ('verts', 8), ('movers', 32)):
        L[k] = (o, h[k]); o += h[k] * sz
    L['vidx'] = (o, h['vidx']); o += h['vidx']
    L['polylist'] = (o, h['polylist']); o += h['polylist']
    L['end'] = o
    return L


def decode_vidx(b, p, n):
    """N64 0x800AD5D0: BE u16 start index, optional run byte 0xE0|r; trailing BE u16 = segment index."""
    out = []
    while n > 0:
        v = (b[p] << 8) | b[p + 1]; p += 2
        run = 0
        if n >= 2 and b[p] >= 0xE0:
            run = b[p] & 0x1F; p += 1
        n -= run + 1
        out += [v + k for k in range(run + 1)]
    return out, (b[p] << 8) | b[p + 1], p + 2


def decode_polylist(b, p):
    """N64 0x800ADCE0 (order not applied): u8 count, then BE u16 3-bit run / 13-bit index."""
    n = b[p]; p += 1; out = []
    while len(out) < n:
        v = (b[p] << 8) | b[p + 1]; p += 2
        out += [(v & 0x1FFF) + k for k in range((v >> 13) + 1)]
    return out, p


def parse(d):
    h = header(d)
    L = layout(h)
    if L['end'] != len(d):
        raise ValueError('size mismatch: layout %d, file %d' % (L['end'], len(d)))
    o, n = L['segs']
    segs = np.frombuffer(d, '>f4', 33 * n, o).reshape(n, 33).astype(np.float64)
    o, n = L['nodes']
    nodes = [struct.unpack_from('>hBB4h4H', d, o + 20 * k) for k in range(n)]
    o, n = L['polys']
    P = np.frombuffer(d, '>u2', 12 * n, o).reshape(n, 12)
    polys = dict(flags=P[:, 0].astype(np.int64), attr=P[:, 1].astype(np.int64),
                 frame=P[:, 2:11].astype(np.int16).astype(np.float64) / 16384.0,
                 frame_raw=P[:, 2:11].astype(np.int16), vidx=P[:, 11].astype(np.int64))
    o, n = L['verts']
    V = np.frombuffer(d, '>u2', 4 * n, o).reshape(n, 4)
    xyz = V[:, :3].astype(np.int16).astype(np.float64)
    f = V[:, 3].astype(np.int64)
    verts = np.c_[xyz[:, 0] + ((f >> 10) & 31) / 32.0, xyz[:, 1] + ((f >> 5) & 31) / 32.0, xyz[:, 2] + (f & 31) / 32.0]
    o, n = L['movers']
    movers = []
    for k in range(n):
        r = struct.unpack_from('>HH9hH3hH', d, o + 32 * k)
        movers.append(dict(tag=r[0], poly=r[1], rot=r[2:11], vert=r[11], pos=r[12:15], frac=r[15]))
    vb = d[L['vidx'][0]:]          # the last list's trailing segment u16 may run into the poly-list bytes
    pb = d[L['polylist'][0]:L['polylist'][0] + L['polylist'][1]]
    # per-poly decode
    vl, seg = [], np.zeros(len(polys['flags']), np.int64)
    for i in range(len(polys['flags'])):
        idx, s, _ = decode_vidx(vb, int(polys['vidx'][i]), int(polys['attr'][i] & 15))
        vl.append(idx); seg[i] = s
    polys['verts'] = vl; polys['seg'] = seg
    return dict(header=h, layout=L, segs=segs, nodes=nodes, polys=polys, verts=verts, movers=movers,
                vidx_bytes=vb, polylist_bytes=pb)


def world_polys(r):
    """List of (n,3) world-space point arrays: vertex 0 is world; the others are plane-frame
    offsets from vertex 0 (world = v0 + M^T local, M rows = frame)."""
    out = []
    P = r['polys']
    for i, idx in enumerate(P['verts']):
        M = P['frame'][i].reshape(3, 3)
        v0 = r['verts'][idx[0]]
        pts = [v0] + [v0 + M.T @ r['verts'][k] for k in idx[1:]]
        out.append(np.array(pts))
    return out


def seg_dict(row):
    r = dict(origin=row[0:3], frame=row[3:12], ve=row[12:15], vl=row[15:18], vr=row[18:21])
    for k, nm in enumerate(SEG_FIELDS[5:]):
        r[nm] = row[21 + k]
    return r


if __name__ == '__main__':
    import sys, collections
    d = open(sys.argv[1], 'rb').read()
    r = parse(d)
    print(r['header'])
    P = r['polys']
    print('flags', collections.Counter(P['flags'].tolist()).most_common(12))
    print('nverts', collections.Counter((P['attr'] & 15).tolist()))
    print('attr hi', collections.Counter((P['attr'] >> 4).tolist()).most_common(12))
    sm = P['flags'] & 0x1000
    print('smooth polys', int((sm != 0).sum()), 'distinct segs used by smooth', len(set(P['seg'][sm != 0].tolist())))
    print('seg idx range', P['seg'].min(), P['seg'].max())
    print('movers', len(r['movers']), r['movers'][:2])
