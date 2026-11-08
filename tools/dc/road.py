"""DMnROAD (collision) files: same layout as the N64 road/collision resource
(docs/044 sec. 1.2 tables), DC copies stored little-endian.

  header 16 B: u16 0, u16 n_nodes, u16 n_polys, u16 n_verts, u16 n_segs(0 in arenas),
               u16 vidx_bytes, u32 polylist_bytes
  nodes  n_nodes x 20 B : s16 parent, u8 , u8 childmask|bigoffset, s16 xmin,xmax,zmin,zmax, u16 child[4]
  polys  n_polys x 24 B : u16 flags, u16 attr, s16 frame[9] (x 2^-14), u16 vidx_offset
  verts  n_verts x 8 B  : s16 x,y,z, u16 5:5:5 fractions (1/32 ft)
  segs   n_segs x 0x84  : (tracks only; not present in any arena)
  vidx bytes, polylist bytes : byte streams (endian-neutral; BE u16 inside)

to_be(): LE -> BE conversion (byte-exact against the N64 ROM for DM1/DM3/DM4, test.py)."""
import struct

def header(d, E):
    z, nn, npo, nv, ns, plb = struct.unpack_from(E + '6H', d, 0)
    vb, = struct.unpack_from(E + 'I', d, 12)
    return dict(zero=z, nodes=nn, polys=npo, verts=nv, segs=ns, vidx=plb, polylist=vb)

def detect(d):
    for E in ('<', '>'):
        h = header(d, E)
        if 16 + h['nodes'] * 20 + h['polys'] * 24 + h['verts'] * 8 + h['segs'] * 0x84 + h['polylist'] + h['vidx'] == len(d):
            return E, h
    raise ValueError('not a road file (sizes do not add up)')

def layout(h):
    o = 16; L = {}
    for k, sz in (('nodes', 20), ('polys', 24), ('verts', 8), ('segs', 0x84)):
        L[k] = (o, h[k]); o += h[k] * sz
    L['vidx'] = (o, h['vidx']); o += h['vidx']
    L['polylist'] = (o, h['polylist'])
    return L

def to_be(d):
    E, h = detect(d)
    if E == '>': return bytes(d)
    if h['segs']: raise NotImplementedError('road segments (0x84 B) field widths not mapped')
    out = bytearray(d)
    def sw16(a, b):
        for i in range(a, b, 2): out[i], out[i + 1] = d[i + 1], d[i]
    sw16(0, 12); out[12:16] = d[12:16][::-1]
    L = layout(h)
    o, n = L['nodes']
    for k in range(n):
        r = o + 20 * k
        sw16(r, r + 2); sw16(r + 4, r + 20)
    o, n = L['polys']; sw16(o, o + 24 * n)
    o, n = L['verts']; sw16(o, o + 8 * n)
    return bytes(out)

def parse(d):
    E, h = detect(d)
    L = layout(h)
    o, n = L['verts']
    verts = []
    for k in range(n):
        x, y, z, f = struct.unpack_from(E + 'hhhH', d, o + 8 * k)
        verts.append((x + ((f >> 10) & 31) / 32.0, y + ((f >> 5) & 31) / 32.0, z + (f & 31) / 32.0))
    o, n = L['polys']
    polys = []
    vo, vn = L['vidx']
    for k in range(n):
        fl, attr = struct.unpack_from(E + 'HH', d, o + 24 * k)
        fr = struct.unpack_from(E + '9h', d, o + 24 * k + 4)
        vi, = struct.unpack_from(E + 'H', d, o + 24 * k + 22)
        polys.append(dict(flags=fl, attr=attr, nverts=attr & 15, frame=[x / 16384.0 for x in fr], vidx=vi))
    o, n = L['nodes']
    nodes = [struct.unpack_from(E + 'hBB4h4H', d, o + 20 * k) for k in range(n)]
    return dict(endian=E, header=h, layout=L, verts=verts, polys=polys, nodes=nodes,
                vidx_bytes=d[vo:], polylist_bytes=d[L['polylist'][0]:L['polylist'][0] + L['polylist'][1]])

def decode_vidx(b, p, n):
    """Port of N64 0x800AD5D0 (gamecore/track/track_collision.c trk_vidx_decode):
    BE u16 start index, optional run byte 0xE0|r (r more consecutive indices);
    trailing BE u16 = road segment index."""
    out = []
    while n > 0:
        v = (b[p] << 8) | b[p + 1]; p += 2
        run = 0
        if n >= 2 and b[p] >= 0xE0:
            run = b[p] & 0x1F; p += 1
        n -= run + 1
        out += [v + k for k in range(run + 1)]
    return out, (b[p] << 8) | b[p + 1]

def world_polys(r):
    """Polygons in world space: vertex 0 is world, the others are in the poly's
    plane frame relative to vertex 0 (docs/044): world = v0 + M^T * local."""
    out = []
    for pl in r['polys']:
        idx, seg = decode_vidx(r['vidx_bytes'], pl['vidx'], pl['nverts'])
        if not idx: continue
        v0 = r['verts'][idx[0]]; M = pl['frame']
        pts = [list(v0)]
        for i in idx[1:]:
            lx, ly, lz = r['verts'][i]
            pts.append([v0[a] + M[0 + a] * lx + M[3 + a] * ly + M[6 + a] * lz for a in range(3)])
        out.append(dict(type=pl['flags'] & 15, flags=pl['flags'], pts=pts, seg=seg))
    return out
