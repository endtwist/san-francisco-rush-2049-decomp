"""Minimal reader for the game's OBJS resource container (ROM resources with type word 6/8).

Layout (big-endian), derived from the decoded resources:
  u32 dir_offset, u32 n_entries ; directory at dir_offset: n x {char tag[4], u32 offset, u32 count}
  tags: IMAG (texel+palette pool, starts at +8), TXLD (texture-load display lists), OBHD (object
  headers), PLHD (palettes: name[16], u16 ncolors-1, u16 flags, u32 offset into IMAG), TXHD
  (textures: name[16], u16 w, u16 h, u16 flags (0x100 = 8-bit CI, else 4-bit CI), u16 palette,
  u32 offset into IMAG, 4 x u16 tile params), OBJS (this directory).
Texture decoding: CI4/CI8 linear rows, palette RGBA5551. Rows are written exactly as stored; an
odd-row 32-bit-pair swap (LOADBLOCK dxt interleave) is applied when the TXLD program says so
(swap_odd=True) - checked visually per asset."""
import struct, zlib

def directory(d):
    off, n = struct.unpack_from('>II', d, 0)
    if n > 16 or off + 12 * n > len(d): raise ValueError('not an OBJS container')
    ents = {}
    for k in range(n):
        tag, o, c = struct.unpack_from('>4sII', d, off + 12 * k)
        ents[tag.decode('ascii', 'replace')] = (o, c)
    return ents

def textures(d):
    e = directory(d)
    img0 = e['IMAG'][0]
    pals = []
    p, pc = e.get('PLHD', (0, 0))
    for k in range(pc):
        nm = d[p + 24 * k:p + 24 * k + 16].split(b'\0')[0].decode()
        ncol, fl, off = struct.unpack_from('>HHI', d, p + 24 * k + 16)
        pals.append(dict(name=nm, n=ncol + 1, flags=fl, off=img0 + off))
    t = e['TXHD'][0]; end = e['OBJS'][0]
    tex = []
    o = t
    while o + 36 <= end:
        nm = d[o:o + 16].split(b'\0')[0].decode('ascii', 'replace')
        w, h, fl, pal, off, a, b, c, dd = struct.unpack_from('>HHHHIHHHH', d, o + 16)
        tex.append(dict(name=nm, w=w, h=h, flags=fl, pal=pal, off=img0 + off, bits=8 if fl & 0x100 else 4, tile=(a, b, c, dd)))
        o += 36
    return tex, pals

def rgba5551(v):
    r = (v >> 11) & 31; g = (v >> 6) & 31; b = (v >> 1) & 31; a = v & 1
    return (r * 255 // 31, g * 255 // 31, b * 255 // 31, 255 if a else 0)

def decode(d, t, pals, swap_odd=False, flip=True):
    """flip: rows are stored bottom-up (verified on the localized HUD text, references/rom-and-resources.md)."""
    pal = pals[t['pal']] if t['pal'] < len(pals) else None
    cols = [rgba5551(struct.unpack_from('>H', d, pal['off'] + 2 * i)[0]) for i in range(pal['n'])] if pal else [(i * 17, i * 17, i * 17, 255) for i in range(256)]
    w, h, bits = t['w'], t['h'], t['bits']
    rowbytes = w * bits // 8
    px = []
    for y in range(h):
        row = bytearray(d[t['off'] + y * rowbytes:t['off'] + (y + 1) * rowbytes])
        if swap_odd and y & 1:
            for i in range(0, len(row) - 7, 8):
                row[i:i + 8] = row[i + 4:i + 8] + row[i:i + 4]
        out = []
        for x in range(w):
            if bits == 8: ix = row[x]
            else: ix = (row[x >> 1] >> (4 if x % 2 == 0 else 0)) & 15
            out.append(cols[ix] if ix < len(cols) else (255, 0, 255, 255))
        px.append(out)
    return px[::-1] if flip else px

def png(path, px):
    h = len(px); w = len(px[0])
    raw = b''.join(b'\0' + bytes(c for p in row for c in p) for row in px)
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) +
                           chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))

def scale(px, k):
    return [[p for p in row for _ in range(k)] for row in px for _ in range(k)]

def sheet(images, pad=4, bg=(40, 40, 48, 255), width=None):
    """Stack images (lists of rows) into rows of a contact sheet."""
    width = width or max(len(i[0]) for i in images)
    rows = []; line = []; lw = 0
    for im in images:
        w = len(im[0])
        if line and lw + w + pad > width:
            rows.append(line); line = []; lw = 0
        line.append(im); lw += w + pad
    if line: rows.append(line)
    W = max(sum(len(i[0]) + pad for i in ln) for ln in rows) + pad
    out = []
    for ln in rows:
        H = max(len(i) for i in ln)
        for _ in range(pad): out.append([bg] * W)
        for y in range(H):
            r = [bg] * pad
            for im in ln:
                src = im[y] if y < len(im) else [bg] * len(im[0])
                r += [p if p[3] else bg for p in src] + [bg] * pad
            r += [bg] * (W - len(r))
            out.append(r)
    for _ in range(pad): out.append([bg] * W)
    return out

def object_names(d):
    """OBHD records are 88 bytes; the name is NUL-terminated at the start (12+ chars may run into
    the following format half-word, as references/tracks-and-roads.md noted for 13-char names)."""
    e = directory(d)
    if 'OBHD' not in e: return []
    o, c = e['OBHD']
    out = []
    for k in range(c):
        rec = d[o + 88 * k:o + 88 * (k + 1)]
        nm = rec[:16].split(b'\0')[0]
        # names longer than 12 chars overlap the u16 at +12 (high byte 0x00/0x10/0x20...): keep printable run
        s = ''
        for ch in nm:
            if 32 < ch < 127: s += chr(ch)
            else: break
        out.append(s)
    return out

def placement_names(d):
    e = directory(d)
    o, c = e['WOBJ']
    return [d[o + 0x68 * k:o + 0x68 * k + 16].split(b'\0')[0].decode('ascii', 'replace') for k in range(c)]
