#!/opt/homebrew/bin/python3.13
"""Decoder for the textures of a San Francisco Rush 2049 arcade object list
(`objects.rom` + `textures.rom`), which are 3dfx Glide / Voodoo texture images.

Written from public knowledge of the Voodoo Graphics texture formats (the Glide
2.x `GrTextureFormat_t` list and the documented NCC register layout); no code
was taken from any other project.

objects.rom texture headers (`RomTex`, 80 bytes each; the layout is documented
in the rushtherock `MB/mb_struct.h` header, which is a read-only reference):
    u8  HighLOD, LowLOD      Glide GrLOD_t of the largest / smallest mip (0 = 256, 8 = 1)
    u8  Format               Glide GrTextureFormat_t; the track art uses only 1 and 9:
                               1 = GR_TEXFMT_YIQ_422   (8-bit NCC index)
                               9 = GR_TEXFMT_AYIQ_8422 (16-bit: low byte NCC index, high byte alpha)
                             (TRACK1-7 minimaps are 12 = ARGB_4444; the plain Glide formats
                             are decoded too, but only 1 and 9 matter for the cut courses)
    u8  Flags                (always 0 in the files read so far)
    u16 Width, Height        size of the top mip level
    u32 TexBase              byte offset of the top mip level in textures.rom
    u32 TexBaseSST, TexModeSST, TexLodSST   values for the Voodoo registers
    s32 ChromaKey            (0 in every file read so far)
    u32 TexBaseSSTReloc
    u32 TexPal[12]           the NCC table in its packed hardware-register form

The header list follows the object headers: offset 104 + 140 * ObjCount.
TexDef (name[16], u16 w, u16 h; 20 bytes) is at RomObjectList.TexDefIdx.

NCC ("narrow channel compression") table, packed form, 12 x u32:
    regs 0..3   Y[0..15]   four unsigned 8-bit luma values per register, low byte first
    regs 4..7   I[0..3]    each register = signed 9-bit R (bits 26..18), G (17..9), B (8..0)
    regs 8..11  Q[0..3]    same packing as I
    texel byte t: Y = t >> 4, I = (t >> 2) & 3, Q = t & 3
    colour channel = clamp(Y[y] + I[i].ch + Q[q].ch, 0, 255)
Mip levels are stored largest first and contiguously, so the top level is the
Width * Height * bytes-per-texel bytes at TexBase.

TexModeSST bit 6 = clamp S, bit 7 = clamp T (otherwise wrap); bits 8..11 repeat
the format.

usage: ncc.py <objects.rom> <textures.rom> <out_dir>      (writes <NAME>.png)
"""
import os, struct, sys
import numpy as np

FORMAT_NAMES = {0: 'RGB_332', 1: 'YIQ_422', 2: 'ALPHA_8', 3: 'INTENSITY_8', 4: 'ALPHA_INTENSITY_44',
                8: 'ARGB_8332', 9: 'AYIQ_8422', 10: 'RGB_565', 11: 'ARGB_1555', 12: 'ARGB_4444',
                13: 'ALPHA_INTENSITY_88'}
BPP = {0: 1, 1: 1, 2: 1, 3: 1, 4: 1, 8: 2, 9: 2, 10: 2, 11: 2, 12: 2, 13: 2}


def _bits(v, shift, n):
    """Extract an n-bit field and expand it to 0..255 by bit replication."""
    x = (v >> shift) & ((1 << n) - 1)
    x = x.astype(np.uint32)
    out = np.zeros_like(x)
    filled = 0
    while filled < 8:
        out = (out << n) | x
        filled += n
    return (out >> (filled - 8)).astype(np.uint8)


def s9(v):
    v &= 0x1FF
    return v - 0x200 if v & 0x100 else v


def ncc_palette(regs):
    """Packed 12-register NCC table -> 256 x 3 uint8 RGB palette."""
    y = []
    for r in regs[0:4]:
        y += [(r >> (8 * k)) & 0xFF for k in range(4)]
    iq = [(s9(r >> 18), s9(r >> 9), s9(r)) for r in regs[4:12]]
    I, Q = iq[0:4], iq[4:8]
    pal = np.zeros((256, 3), np.int32)
    for t in range(256):
        yy, ii, qq = y[t >> 4], I[(t >> 2) & 3], Q[t & 3]
        pal[t] = [yy + ii[c] + qq[c] for c in range(3)]
    return np.clip(pal, 0, 255).astype(np.uint8)


def read_texture_headers(objects):
    d = objects
    aidx, acnt, maxtex, odi, tdi, oc, tc = struct.unpack_from('<IiIIIii', d, 76)
    base = 104 + 140 * oc
    out = []
    for i in range(tc):
        o = base + 80 * i
        hi, lo, fmt, flags, w, h, tbase, bsst, msst, lsst, ck, rel = struct.unpack_from('<BBBBHHIIIIiI', d, o)
        regs = struct.unpack_from('<12I', d, o + 32)
        name = d[tdi + 20 * i:tdi + 20 * i + 16].split(b'\0')[0].decode('latin-1')
        dw, dh = struct.unpack_from('<HH', d, tdi + 20 * i + 16)
        out.append(dict(index=i, name=name, w=w, h=h, def_w=dw, def_h=dh, high_lod=hi, low_lod=lo,
                        format=fmt, flags=flags, base=tbase, tex_mode=msst, chroma_key=ck,
                        clamp_s=bool(msst & 0x40), clamp_t=bool(msst & 0x80), regs=regs))
    return out


def decode(t, textures):
    """Return an (h, w, 4) uint8 RGBA array for the top mip level, or raise ValueError."""
    w, h, fmt = t['w'], t['h'], t['format']
    if fmt not in FORMAT_NAMES:
        raise ValueError('format %d not supported' % fmt)
    bpp = BPP[fmt]
    n = w * h * bpp
    if t['base'] + n > len(textures):
        raise ValueError('texture data past end of textures.rom')
    raw = np.frombuffer(textures, np.uint8, n, t['base'])
    rgba = np.empty((w * h, 4), np.uint8)
    rgba[:, 3] = 255
    if fmt in (1, 9):                       # NCC, the formats the track art uses
        pal = ncc_palette(t['regs'])
        idx = raw if fmt == 1 else raw[0::2]
        rgba[:, :3] = pal[idx]
        if fmt == 9:
            rgba[:, 3] = raw[1::2]
        return rgba.reshape(h, w, 4)
    # Plain formats (seen only outside the two cut courses, e.g. ARGB_4444 minimaps).
    v = raw.astype(np.uint32) if bpp == 1 else np.frombuffer(textures, '<u2', w * h, t['base']).astype(np.uint32)
    if fmt == 0:
        rgba[:, 0], rgba[:, 1], rgba[:, 2] = _bits(v, 5, 3), _bits(v, 2, 3), _bits(v, 0, 2)
    elif fmt == 2:
        rgba[:, :3] = 255; rgba[:, 3] = v
    elif fmt == 3:
        rgba[:, :3] = v[:, None]
    elif fmt == 4:
        rgba[:, :3] = _bits(v, 0, 4)[:, None]; rgba[:, 3] = _bits(v, 4, 4)
    elif fmt == 8:
        rgba[:, 0], rgba[:, 1], rgba[:, 2] = _bits(v, 5, 3), _bits(v, 2, 3), _bits(v, 0, 2)
        rgba[:, 3] = v >> 8
    elif fmt == 10:
        rgba[:, 0], rgba[:, 1], rgba[:, 2] = _bits(v, 11, 5), _bits(v, 5, 6), _bits(v, 0, 5)
    elif fmt == 11:
        rgba[:, 0], rgba[:, 1], rgba[:, 2] = _bits(v, 10, 5), _bits(v, 5, 5), _bits(v, 0, 5)
        rgba[:, 3] = np.where(v & 0x8000, 255, 0)
    elif fmt == 12:
        rgba[:, 0], rgba[:, 1], rgba[:, 2] = _bits(v, 8, 4), _bits(v, 4, 4), _bits(v, 0, 4)
        rgba[:, 3] = _bits(v, 12, 4)
    elif fmt == 13:
        rgba[:, :3] = (v & 0xFF)[:, None]; rgba[:, 3] = v >> 8
    return rgba.reshape(h, w, 4)


def mip_chain_bytes(t):
    """Bytes the full mip chain should occupy (for consistency checks)."""
    w, h = t['w'], t['h']
    bpp = BPP.get(t['format'], 1)
    tot = 0
    for _ in range(t['low_lod'] - t['high_lod'] + 1):
        tot += w * h * bpp
        w, h = max(1, w // 2), max(1, h // 2)
    return tot


def main():
    from PIL import Image
    objf, texf, out = sys.argv[1:4]
    o = open(objf, 'rb').read(); t = open(texf, 'rb').read()
    os.makedirs(out, exist_ok=True)
    for th in read_texture_headers(o):
        try:
            Image.fromarray(decode(th, t), 'RGBA').save(os.path.join(out, th['name'] + '.png'))
        except ValueError as e:
            print('skip', th['name'], e)


if __name__ == '__main__':
    main()
