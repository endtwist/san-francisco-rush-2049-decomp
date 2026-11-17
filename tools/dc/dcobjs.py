"""Reader for the Dreamcast Rush 2049 OBJS resource container (.ROM, or .LZS once
decompressed). Little-endian sibling of the N64 container (tools/census/objs.py).

Container: u32 dir_offset, u32 n ; directory n x {char tag[4] (stored byte-reversed),
u32 offset, u32 count}. Tags: IMAG (texel pool, +8), OBHD (object headers, 0x48 B),
PLHD (palettes), TXHD (texture headers, 0x30 B), OBJS (strip command streams).
See references/arcade-and-dreamcast-editions.md for the field meanings."""
import struct

def directory(d):
    off, n = struct.unpack_from('<II', d, 0)
    if n > 16 or off + 12 * n > len(d): raise ValueError('not an OBJS container')
    ents = {}
    for k in range(n):
        tag, o, c = struct.unpack_from('<4sII', d, off + 12 * k)
        ents[tag[::-1].decode('ascii', 'replace')] = (o, c)
    return ents

def cstr(b):
    return b.split(b'\0')[0].decode('ascii', 'replace')

def objects(d):
    e = directory(d)
    o, n = e['OBHD']
    out = []
    for k in range(n):
        r = d[o + 0x48 * k:o + 0x48 * (k + 1)]
        name = cstr(r[:16])
        radius, flags, z0 = struct.unpack_from('<fII', r, 16)
        lods = []
        for j in range(2):
            dist, ptr, a, b = struct.unpack_from('<fIII', r, 0x1C + 16 * j)
            if ptr: lods.append(dict(dist=dist, off=ptr, a=a, b=b))
        out.append(dict(name=name, radius=radius, flags=flags, lods=lods, raw=r.hex()))
    return out

def textures(d):
    e = directory(d)
    o, n = e['TXHD']
    img0 = e['IMAG'][0]
    out = []
    for k in range(n):
        r = d[o + 0x30 * k:o + 0x30 * (k + 1)]
        name = cstr(r[:16])
        w, h, fmt, pal, off, tcw, tsp = struct.unpack_from('<HHHhIII', r, 16)
        out.append(dict(name=name, w=w, h=h, fmt=fmt, pal=pal, unit=off, off=img0 + off,
                        w24=tcw, w28=tsp, tail=r[0x2C:0x30].hex()))
    return out

def palettes(d):
    e = directory(d)
    o, n = e.get('PLHD', (0, 0))
    return [d[o + 24 * k:o + 24 * (k + 1)] for k in range(n)]

class Strip:
    __slots__ = ('tex', 'hdr', 'v')
    def __init__(self, tex, hdr):
        self.tex, self.hdr, self.v = tex, hdr, []

def parse_stream(d, off, end=None, strict=True):
    """Walk one object's command stream. Returns (strips, end_offset).
    Header word (b3 & 0x80): u16 texture (0xffff = none), u8, u8 flags; + u32 mode.
    Vertex word: u8 colour slot, u8 uv slot, u8 seq, u8 flags; float xyz;
    float uv[2] unless flags&8; u32 colour (RGBA bytes) unless flags&4; flags&0x20 = end of strip.
    Stream ends at a header word whose b3 == 0 after a strip end... (we stop on 0xFFFFFFFF/unknown)."""
    strips = []; cur = None
    pos = [(0.0, 0.0, 0.0)] * 256; uvs = [(0.0, 0.0)] * 256; cols = [(255, 255, 255, 255)] * 256
    p = off; end = end or len(d)
    nverts = 0
    while p + 4 <= end:
        b0, b1, b2, fl = d[p], d[p + 1], d[p + 2], d[p + 3]
        if fl == 0xe0:
            p += 8  # end-of-object word (+u32)
            break
        if fl & 0x80:
            tex, = struct.unpack_from('<H', d, p)
            mode, = struct.unpack_from('<I', d, p + 4)
            if fl not in (0xa0, 0x80, 0xa1, 0x81):
                if strict: raise ValueError('header flags %02x at %x' % (fl, p))
            if fl & 0x01 or (b2 != 0):
                pass
            cur = Strip(tex if tex != 0xffff else None, (b2, fl, mode))
            strips.append(cur)
            p += 8
            continue
        if fl & ~0x3c or cur is None:
            break  # not a vertex word: end of this object's stream
        q = p + 4
        if not fl & 0x10:
            pos[b2] = struct.unpack_from('<fff', d, q); q += 12
        if not fl & 8:
            uvs[b1] = struct.unpack_from('<ff', d, q); q += 8
        if not fl & 4:
            cols[b0] = tuple(d[q:q + 4]); q += 4
        cur.v.append((pos[b2], uvs[b1], cols[b0], bool(fl & 0x20), b2))
        nverts += 1
        p = q
    return strips, p

def strip_tris(strip):
    """Split on end-of-strip flags; emit triangle strips with alternating winding."""
    tris = []; run = []
    for v in strip.v:
        run.append(v)
        if v[3]:
            for i in range(len(run) - 2):
                a, b, c = run[i], run[i + 1], run[i + 2]
                tris.append((a, b, c) if i % 2 == 0 else (b, a, c))
            run = []
    for i in range(len(run) - 2):
        a, b, c = run[i], run[i + 1], run[i + 2]
        tris.append((a, b, c) if i % 2 == 0 else (b, a, c))
    return tris
